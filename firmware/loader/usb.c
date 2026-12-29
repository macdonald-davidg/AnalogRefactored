/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* USB: a high speed device with MIDI and nothing else, asked in turn, without interrupts. It says of itself what the original updater says, so that the original program and older pages of ours find it. Structures after NXP's reference manual (queue heads, transfer descriptors). */
#include "loader.h"
enum { UB = 0x402e0000, CMD = UB + 0x140, STS = UB + 0x144, ADDR = UB + 0x154, LIST = UB + 0x158, PORT = UB + 0x184, MODE = UB + 0x1a8, SETUP = UB + 0x1ac, PRIME = UB + 0x1b0, FLUSH = UB + 0x1b4, WAITS = UB + 0x1b8, DONE = UB + 0x1bc, CTRL = UB + 0x1c0, PHY = 0x400d9000, PACKET = 512, BITS = 0xff00ff };
typedef volatile struct { uint32_t cap, now, next, info, page[5], x, setup[2], pad[4]; } qh_t; typedef volatile struct { uint32_t next, info, page[5], pad; } td_t;
static qh_t QH[16] __attribute__((aligned(2048), section(".shared"))); static td_t TD[8] __attribute__((aligned(32), section(".shared")));
static uint8_t in_[PACKET] __attribute__((aligned(4), section(".shared"))), out_[PACKET] __attribute__((aligned(4), section(".shared"))), answer[128] __attribute__((aligned(4), section(".shared")));
static struct { uint8_t busy[8], set, resets; uint16_t have, at; } us;                       /* q: endpoint * 2, + 1 towards the computer: 0, 1 control; 6 in from the computer; 7 out to it */
#define BIT(q) (1u << ((q) >> 1) << ((q) & 1) * 16)
#define W_(x) (x) & 255, (x) >> 8
static const uint8_t DEVICE[18] = { 18, 1, W_(0x200), 0, 0, 0, 64, W_(0x84ef), W_(0x2b), W_(0x100), 1, 2, 3, 1 };
static const uint8_t LAYOUT[83] = { 9, 2, W_(83), 1, 1, 4, 0x80, 32, 9, 4, 0, 0, 2, 1, 3, 0, 5, 7, 0x24, 1, W_(0x100), W_(65), 6, 0x24, 2, 1, 1, 0, 6, 0x24, 2, 2, 2, 0, 9, 0x24, 3, 1, 9, 1, 2, 1, 0, 9, 0x24, 3, 2, 10, 1, 1, 1, 0, 9, 5, 0x83, 2, W_(512), 0, 0, 0, 5, 0x25, 1, 1, 9, 9, 5, 3, 2, W_(512), 0, 0, 0, 5, 0x25, 1, 1, 1 };
static const char *const NAME[5] = { "Valeton", "GP-200", "V1.0.0", "GP-200 HS Config", "GP-200 MIDI" };

/* Hands a transfer to the controller.
 * needs:   q open; its last transfer over (else it is lost); n <= 512 bytes at `data`, in memory without a cache, untouched until it is done.
 * gives:   the transfer waits for the computer.
 * touches: the descriptor and queue head of q, PRIME, us.busy.
 * fails:   when a new request comes in between, the controller does not take it; request() clears that up. */
static void go(int q, volatile void *data, uint32_t n) {
    td_t *t = TD + q; uint32_t a = (uint32_t)(uintptr_t)data; t->next = 1; t->info = n << 16 | 0x8080; t->page[0] = a; for (uint32_t i = 1; i < 5; i++) t->page[i] = (a & ~0xfffu) + i * 0x1000;
    QH[q].next = (uint32_t)(uintptr_t)t; QH[q].info = 0; us.busy[q] = 1; DSB(); IO(PRIME) = BIT(q); for (int i = 0; i < 1000 && IO(PRIME) & BIT(q); i++) { }
}

/* Takes back what waits on some endpoints.
 * needs:   nothing.
 * gives:   nothing of theirs waits or is marked as done.
 * touches: FLUSH, DONE, us.busy.
 * fails:   gives up after 100 tries; what is left is then an old transfer that still may come. */
static void flush(uint32_t bits) { for (int i = 0; i < 100; i++) { IO(FLUSH) = bits; for (int k = 0; k < 1000 && IO(FLUSH) & bits; k++) { } if (!(IO(WAITS) & bits)) break; } IO(DONE) = bits; for (int q = 0; q < 8; q++) if (bits & BIT(q)) us.busy[q] = 0; }

/* Opens an endpoint.
 * needs:   nothing of it waits (flush()); most: 64 for control, 512 for MIDI.
 * gives:   it answers, counting its packets from the start.
 * touches: its queue head, CTRL.
 * fails:   never. */
static void open_(int q, uint32_t most) { QH[q].cap = most << 16 | 1u << 29 | (q < 2 ? 1u << 15 : 0); QH[q].next = 1; QH[q].info = 0; uint32_t s = q & 1 ? 16 : 0; put(CTRL + 4u * (uint32_t)(q >> 1), 0x8du << s, (q < 2 ? 0xc0u : 0xc8u) << s); }

/* As after a reset of the bus: no address, no configuration.
 * needs:   the controller running or about to.
 * gives:   only requests are answered.
 * touches: all endpoints, ADDR, us.
 * fails:   never. */
static void fresh(void) { flush(BITS); IO(ADDR) = 0; us.set = 0; us.have = 0; put(CTRL + 12, 0x8d008d, 0); open_(0, 64); open_(1, 64); }

/* Answers a request with a description.
 * needs:   what: high byte its kind, low byte its number.
 * gives:   its length, copied to `answer`; -1 when there is none of that kind.
 * touches: `answer`.
 * fails:   -1. */
static int describe(uint32_t what) {
    uint32_t kind = what >> 8, i = what & 255; const uint8_t *p = 0; int n = -1; static const uint8_t ENGLISH[4] = { 4, 3, W_(0x409) };
    if (kind == 1) { p = DEVICE; n = sizeof DEVICE; } else if (kind == 2 && !i) { p = LAYOUT; n = sizeof LAYOUT; } else if (kind == 3 && !i) { p = ENGLISH; n = 4; }
    else if (kind == 3 && i < 6) { n = 2; for (const char *s = NAME[i - 1]; *s; s++) { answer[n++] = (uint8_t)*s; answer[n++] = 0; } answer[0] = (uint8_t)n; answer[1] = 3; }
    if (p) for (int k = 0; k < n; k++) answer[k] = p[k]; return n;
}

/* One request of the computer.
 * needs:   SETUP says that one has come.
 * gives:   it is answered or refused; after SET_CONFIGURATION 1 the MIDI endpoints are open and listening.
 * touches: endpoints 0, 1, on a configuration 6, 7; ADDR; `answer`, us.
 * fails:   what we do not know is refused (stall); the next request lifts that. */
static void request(void) {
    IO(SETUP) = 1; uint32_t s[2]; int turns = 0; do { put(CMD, 0, 0x2000); s[0] = QH[0].setup[0]; s[1] = QH[0].setup[1]; } while (!(IO(CMD) & 0x2000) && ++turns < 1000); put(CMD, 0x2000, 0); flush(BIT(0) | BIT(1));
    uint32_t t = s[0] & 255, r = s[0] >> 8 & 255, v = s[0] >> 16, x = s[1] & 0xffff, most = s[1] >> 16; int n = -1, q = (int)((x & 15) * 2 + (x >> 7 & 1)); answer[1] = 0;
    if (!(t & 0x60)) switch (r) {
        case 0: answer[0] = (t & 31) == 2 && q < 8 ? IO(CTRL + 4u * (uint32_t)(q >> 1)) >> (q & 1 ? 16 : 0) & 1 : 0; if (!(t & 31)) answer[0] = 1; n = 2; break;
        case 1: if (q == 6 || q == 7) { flush(BIT(q)); open_(q, PACKET); if (q == 6 && us.set) go(6, in_, PACKET); } n = 0; break;          /* no longer halted: from the start again */
        case 5: IO(ADDR) = v << 25 | 1u << 24; n = 0; break;                                /* counts after this request */
        case 6: n = describe(v); break;
        case 8: answer[0] = us.set; n = 1; break;
        case 9: if (v > 1) break; flush(BIT(6) | BIT(7)); us.set = (uint8_t)v; us.have = 0; if (v) { open_(6, PACKET); open_(7, PACKET); go(6, in_, PACKET); } n = 0; break;
        case 10: answer[0] = 0; n = 1; break; case 11: n = v ? -1 : 0; break; }
    if (n < 0) { put(CTRL, 0, 0x10001); return; } if (n > (int)most) n = (int)most; int full = t & 0x80 && n && !(n & 63) && n < (int)most; QH[1].cap = 64u << 16 | 1u << 15 | (full ? 0 : 1u << 29); go(1, answer, (uint32_t)n); if (t & 0x80) go(0, in_, 0);          /* the empty yes of the computer; `in_` is not written */
}

/* Starts USB.
 * needs:   memory(), clocks(); the shared memory without a cache.
 * gives:   the computer sees a new device; from now on usb_turn() has to come round at least every 50 ms, but for the flash's work.
 * touches: the first USB controller and its transceiver, PLL 3's branch for it, `QH`, `TD`, us.
 * fails:   a controller that does not leave its reset in about 10 ms is set up all the same. */
void usb_start(void) {
    memset(&us, 0, sizeof us); put(ANA + 0x10, 0, 0x40); put(CMD, 1, 0); put(CMD, 0, 2); for (int i = 0; i < 1000000 && IO(CMD) & 2; i++) { }
    put(ANA + 0x120, 0x1f00, 0x1701); IO(ANA + 0x1b4) = 0x180000; IO(PHY + 0x38) = 0xc0000000; IO(PHY) = 0; put(PHY + 0x30, 0, 0x1cc000); put(PHY + 0x10, 0xf0f0f, 0x6060c); waste(2000);
    for (int q = 0; q < 16; q++) { QH[q].cap = 64 << 16; QH[q].next = 1; QH[q].info = 0; } IO(MODE) = 2 | 8; put(CMD, 0xff0000, 0); IO(LIST) = (uint32_t)(uintptr_t)QH; IO(UB + 0x148) = 0; IO(STS) = IO(STS); fresh(); put(CMD, 0, 1);
}

/* One round: resets, requests, transfers that are done.
 * needs:   usb_start().
 * gives:   all that has come up to now is dealt with; a packet of MIDI waits for usb_get().
 * touches: USB, us.
 * fails:   an empty packet or one with an error is thrown away and the next awaited. */
void usb_turn(void) {
    uint32_t s = IO(STS); IO(STS) = s; if (s & 0x40) { IO(SETUP) = IO(SETUP); fresh(); us.resets++; }
    if (IO(SETUP) & 1) request(); uint32_t d = IO(DONE); IO(DONE) = d;
    for (int q = 0; q < 8; q++) if (d & BIT(q) && us.busy[q] && !(TD[q].info & 0x80)) { us.busy[q] = 0; if (q == 6) { uint32_t n = PACKET - (TD[6].info >> 16 & 0x7fff); if (n && !(TD[6].info & 0x68)) { us.have = (uint16_t)n; us.at = 0; } else go(6, in_, PACKET); } }
}

/* The next bytes of MIDI, taken out of USB's groups of four.
 * needs:   usb_start(); room >= 3.
 * gives:   how many were put at `to`, up to room; 0 when nothing waits. Order and content as sent; messages may be cut anywhere.
 * touches: `to`, us; asks for the next packet when this one is used up.
 * fails:   groups that carry no MIDI are left out. */
int usb_get(uint8_t *to, int room) {
    static const uint8_t LONG[16] = { 0, 0, 2, 3, 3, 1, 2, 3, 3, 3, 3, 3, 2, 2, 3, 1 }; int n = 0; if (!us.have) return 0;
    while (us.at + 4 <= us.have) { int m = LONG[in_[us.at] & 15]; if (n + m > room) return n; for (int i = 1; i <= m; i++) to[n++] = in_[us.at + i]; us.at = (uint16_t)(us.at + 4); } us.have = 0; go(6, in_, PACKET); return n;
}

/* Sends one whole message to the computer.
 * needs:   m begins with f0 and ends with f7; n <= 384 (one packet).
 * gives:   n when it was taken by the controller.
 * touches: `out_`, endpoint 7.
 * fails:   0 when no computer has set us up, or the last message was not fetched for about 200 ms: this one is dropped, and the computer asks again. */
int usb_send(const uint8_t *m, int n) {
    if (!us.set || n < 2 || n > 384) return 0; uint8_t was = us.resets; for (int i = 0; us.busy[7] && i < 20000; i++) { waste(10); usb_turn(); } if (us.busy[7] || was != us.resets || !us.set) return 0;
    int k = 0; for (int i = 0; i < n; i += 3, k += 4) { int left = n - i; out_[k] = (uint8_t)(left > 3 ? 4 : 4 + left); for (int j = 0; j < 3; j++) out_[k + 1 + j] = j < left ? m[i + j] : 0; } go(7, out_, (uint32_t)k); return n;
}
