/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The bus to the flash chip, our own: NXP i.MX RT1062, FlexSPI; register names after NXP's reference manual. No SDK code in here. What each register has to hold and the order of every access were read off the pedal's running firmware; */
#include "core.h"
#ifndef IO
#define IO(a) (*(volatile uint32_t *)(uintptr_t)(a))
#endif
#define put fx_put
static void put(uint32_t a, uint32_t clear, uint32_t set) { IO(a) = (IO(a) & ~clear) | set; }
enum { FX = 0x402a8000, MCR0 = FX, MCR1 = FX + 4, MCR2 = FX + 8, AHBCR = FX + 0xc, INTR = FX + 0x14, LUTKEY = FX + 0x18, LUTCR = FX + 0x1c, AHBRXBUF = FX + 0x20, FLSHCR0 = FX + 0x60, FLSHCR1 = FX + 0x70, FLSHCR2 = FX + 0x80, FLSHCR4 = FX + 0x94, IPCR0 = FX + 0xa0, IPCR1 = FX + 0xa4, IPCMD = FX + 0xb0, IPRXFCR = FX + 0xb8, IPTXFCR = FX + 0xbc, DLLCR = FX + 0xc0, STS0 = FX + 0xe0, IPRXFSTS = FX + 0xf0, RFDR = FX + 0x100, TFDR = FX + 0x180, LUTAT = FX + 0x200,
       ERRORS = 0x80a, RX_READY = 0x20, TX_ROOM = 0x40 };          /* INTR: a command that took too long, one that is not valid, one that got no turn; eight bytes came; room for eight */
static void fx_quiet(void) { while (!(IO(STS0) & 2) || !(IO(STS0) & 1)) { } }                      /* nothing under way */

/* the flash chip's commands, as steps of (command, pads, operand) for the controller; four words each: 0 read (four lines), 1 read slowly, 2 read in quad, 3 write enable, 4 status, 5 enable quad, 6 erase 4 KB, 8 whole chip, 9 write a page, 10 write in quad, 12 maker, 13 number */
#define STEP(c, p, o) ((uint32_t)(c) << 10 | (uint32_t)(p) << 8 | (o))
#define TWO(a, b) ((a) | (b) << 16)
enum { CMD = 1, ADDR = 2, WRITE8 = 8, READ8 = 9, DUMMY = 12, ONE = 0, FOUR = 2 };
static const uint32_t LUT[64] = {
    [0] = TWO(STEP(CMD, ONE, 0x03), STEP(ADDR, ONE, 24)), TWO(STEP(READ8, ONE, 4), 0u), [4] = TWO(STEP(CMD, ONE, 0x0b), STEP(ADDR, ONE, 24)), TWO(STEP(DUMMY, ONE, 8), STEP(READ8, ONE, 4)), [8] = TWO(STEP(CMD, ONE, 0x6b), STEP(ADDR, ONE, 24)), TWO(STEP(DUMMY, FOUR, 8), STEP(READ8, FOUR, 4)),
#ifndef FLASH_READ_ONLY                                                                          /*an image that cannot write */
    [12] = STEP(CMD, ONE, 0x06), [16] = TWO(STEP(CMD, ONE, 0x05), STEP(READ8, ONE, 4)), [20] = TWO(STEP(CMD, ONE, 0x31), STEP(WRITE8, ONE, 4)), [24] = TWO(STEP(CMD, ONE, 0x20), STEP(ADDR, ONE, 24)), [28] = STEP(CMD, ONE, 0x60),
    [32] = TWO(STEP(CMD, ONE, 0x02), STEP(ADDR, ONE, 24)), STEP(WRITE8, ONE, 4), [36] = TWO(STEP(CMD, ONE, 0x32), STEP(ADDR, ONE, 24)), STEP(WRITE8, FOUR, 4), [48] = TWO(STEP(CMD, ONE, 0x90), STEP(ADDR, ONE, 24)), STEP(READ8, ONE, 4),
    [52] = TWO(STEP(CMD, ONE, 0x4b), STEP(DUMMY, ONE, 32)), STEP(READ8, ONE, 4)
#endif
};
#ifndef FLASH_READ_ONLY
static int fx_fault(uint32_t s) {                                                                /* 0: none in what INTR said; else it is taken down and both queues are emptied */
    s &= ERRORS; if (!s) return 0; put(INTR, 0, s); put(IPTXFCR, 0, 1); put(IPRXFCR, 0, 1); return s & 0x800 ? 7001 : s & 8 ? 7002 : 7003;
}
static int fx_take(uint8_t *to, uint32_t n) {
    while (n) {
        int e; uint32_t s, m = n < 8 ? n : 8; if (n < 8) { while (n > (IO(IPRXFSTS) & 255) * 8) if ((e = fx_fault(IO(INTR)))) return e; } else while (!((s = IO(INTR)) & RX_READY)) if ((e = fx_fault(s))) return e;
        if ((e = fx_fault(IO(INTR)))) return e;
        for (uint32_t i = 0; i < m; i += 4) { uint32_t w = IO(RFDR + i); for (uint32_t k = i; k < i + 4 && k < m; k++, w >>= 8) *to++ = (uint8_t)w; }          /* no byte more than asked for */
        n -= m; put(INTR, 0, RX_READY);                                                     /* the queue moves on by eight */
    }
    return 0;
}
static int fx_give(const uint8_t *from, uint32_t n) {
    while (n) {
        int e; uint32_t s, m = n < 8 ? n : 8; while (!((s = IO(INTR)) & TX_ROOM)) { } if ((e = fx_fault(s))) return e;
        for (uint32_t i = 0; i < (m < 4 ? 4 : 8); i += 4) { uint32_t w = 0; for (uint32_t k = 0; k < 4; k++) w |= (uint32_t)(i + k < m ? *from++ : 255) << 8 * k; IO(TFDR + i) = w; }
        n -= m; put(INTR, 0, TX_ROOM);
    }
    return 0;
}
int v_flexspi(uint32_t base, const void *what) {                                             /* one command: kind 0 without data, 2 reads, 3 writes */
    const struct { uint32_t at; uint8_t port, kind, seq, n; void *data; uint32_t bytes; } *j = what; (void)base; int e = 0, moves = j->kind == 2 || j->kind == 3;
    put(FLSHCR2 + 4u * j->port, 0, 0x80000000); put(INTR, 0, 0x1e); IO(IPCR0) = j->at; put(IPTXFCR, 0, 1); put(IPRXFCR, 0, 1);
    IO(IPCR1) = (uint32_t)(j->seq & 15) << 16 | ((j->n - 1u) & 7) << 24 | (moves ? j->bytes & 0xffff : 0); put(IPCMD, 0, 1);
    if (j->kind == 3) e = fx_give(j->data, j->bytes); else if (j->kind == 2) e = fx_take(j->data, j->bytes);
    fx_quiet(); return j->kind ? e : fx_fault(IO(INTR));
}
#endif
int flash_start(void *dev, int x) {
    (void)x; struct { uint32_t base; uint8_t port, y[3]; uint32_t at, kb; uint16_t sector, page; } *d = dev; d->base = FX; d->port = 0; d->at = 0x60000000; d->kb = 0x2000; d->sector = 0x1000; d->page = 0x100;
    put(MCR0, 2, 0); put(MCR0, 0, 1); while (IO(MCR0) & 1) { }                              /* clock on, reset */
    IO(MCR0) = 0xffff1002; IO(MCR1) = 0xffffffff; put(MCR2, ~0xf777ffu, 0x20000000); put(AHBCR, 0x78, 0x70);          /* longest patience; reads through the bus are held back, cached and fetched ahead */
    for (uint32_t i = 0; i < 4; i++) put(AHBRXBUF + 4 * i, ~0x7cf0ff00u, i < 2 ? 0x800f0000 : 0x80000020);
    put(IPRXFCR, 0x3c, 0); put(IPTXFCR, 0x3c, 0); for (uint32_t i = 0; i < 4; i++) IO(FLSHCR0 + 4 * i) = 0;          /* both queues speak up at eight bytes */
    fx_quiet(); IO(FLSHCR0) = 0x2000; IO(FLSHCR1) = 0x20063; put(FLSHCR2, ~0x80001010u, 2); IO(DLLCR) = 0x100; put(FLSHCR4, 0, 1); put(FLSHCR4, 4, 0); put(MCR0, 2, 0);          /* 8 MB; select 3 clocks before and after, 2 between; bus reads by command 2 */
    fx_quiet(); IO(LUTKEY) = 0x5af05af0; IO(LUTCR) = 2; for (uint32_t i = 0; i < 64; i++) IO(LUTAT + 4 * i) = LUT[i]; IO(LUTKEY) = 0x5af05af0; IO(LUTCR) = 1; return 0;
}
#undef put
