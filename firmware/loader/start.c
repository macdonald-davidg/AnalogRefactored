/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The START: the first of our code that runs. The chip's ROM has read the flash's description (0x0) and set up the SDRAM (config.py), then it begins at the table below.
 * It carries itself into the chip's OCRAM, sets a watchdog of 10 seconds over itself, brings the core to 600 MHz, guards the boot loader's flash, looks at the keys, and starts the firmware if that is whole, else the updater, of which there are two.
 * Nothing here writes to the flash's memory. What it leaves behind (clocks, memory map, caches, pins) is what the original start leaves, so that every firmware there is finds what it expects. */
#include "loader.h"
extern uint32_t _flash_text[], _text[], _text_end[], _sbss[], _sbss_end[];
#define FIRST __attribute__((section(".first")))
/* after the USB downloader nobody has set up the flash: its pins, the controller from nothing, then the window on one line, as the ROM does it when it starts from the flash */
#define PINS do { for (uint32_t i = 118; i < 124; i++) { IO(0x401f8014 + 4 * i) = 1; IO(0x401f8204 + 4 * i) = 0x10f1; } for (uint32_t a = 0x401f84a8; a <= 0x401f84b4; a += 4) IO(a) = 0; } while (0)
#define WAKE do { flash_start(); IO(FX + 0x80) &= ~15u; } while (0)
#ifdef RESCUE                                                                                /* the rescue program: the same code, brought into the RAM over USB by the chip's own downloader when nothing in the flash starts any more (rescue/). It starts the updater that came with it and never looks at the flash */
#define WINDOW (0x20260000u - SLOT_A)
#define AFTER "go"
#else
#define WINDOW 0x60000000u                                                                   /* the flash as the processor reads it */
#define AFTER "lift"
#ifdef TRIAL                                                                                 /* the start itself, tried on a pedal without writing it: brought into the RAM like the rescue program, it does all it would do out of the flash */
#define TABLE 0x20250000u
#elif !defined TABLE                                                                         /* given: the start at another place of the flash, begun there by a small program in the RAM (STUB) as the ROM begins it at 0x2000 */
#define TABLE (WINDOW + 0x2000)
#endif
#endif
static uint32_t crc_t[4][256], can_;                                                      /* can_: vector 10 of the program fetched last: what it can */

/* Any fault in the start itself, and any interrupt although none is on.
 * needs:   nothing.
 * gives:   does not return: a restart. The words that outlast a restart stay as they are, so a firmware that causes this three times is given up.
 * touches: the reset register.
 * fails:   never. */
FIRST __attribute__((used, noreturn)) static void broken(void) { for (;;) { IO(SCS + 0xd0c) = 0x05fa0004; DSB(); } }

#ifndef RESCUE
/* Carries the start from the flash into the OCRAM and goes on there.
 * needs:   to be the first C code; runs in the flash and calls nothing.
 * gives:   does not return: go() runs in the OCRAM, its own memory cleared, instructions fetched anew.
 * touches: the OCRAM from 0x20240000 on; interrupts' and SysTick's switches; both caches, if the ROM left them on.
 * fails:   never. */
FIRST __attribute__((used, noreturn)) static void lift(void) {
    void go(void); IO(SCS + 0xd08) = TABLE; IO(SCS + 0x10) = 0; const volatile uint32_t *s = _flash_text; for (volatile uint32_t *d = _text; d < _text_end; d++) *d = *s++;
    for (volatile uint32_t *d = _sbss; d < _sbss_end; d++) *d = 0; DSB();
    if (IO(SCS + 0xd14) >> 16 & 1) { IO(SCS + 0xd84) = 0; DSB(); uint32_t id = IO(SCS + 0xd80); for (uint32_t i = 0; i <= (id >> 13 & 0x7fff); i++) for (uint32_t w = 0; w <= (id >> 3 & 0x3ff); w++) IO(SCS + 0xf74) = i << 5 | w << 30; DSB(); }
    IO(SCS + 0xf50) = 0; DSB(); ISB(); void (*volatile to)(void) = go; to(); for (;;) { }
}

#endif
/* The first instruction of all.
 * needs:   nothing.
 * gives:   goes on in lift(); in the rescue program, which is where it belongs already, in go().
 * touches: the stack pointer; interrupts off.
 * fails:   never. */
FIRST __attribute__((used, naked, noreturn)) static void first(void) { __asm volatile("cpsid i\n ldr r0, =0x2027fe00\n msr msp, r0\n b " AFTER "\n .ltorg"); }

/* What the ROM looks for at 0x60002000: stack, first instruction, the faults. */
__attribute__((section(".vectors"), used)) void (*const FIRST_VECTORS[16])(void) = { (void (*)(void))0x2027fe00, first, broken, broken, broken, broken, broken, broken, broken, broken, broken, broken, broken, broken, broken, broken };

/* The caches written back and empty.
 * needs:   nothing.
 * gives:   what was written is in the memories; what is read or run next comes from there.
 * touches: both caches; whether they are on stays.
 * fails:   never. */
static void settle(void) { DSB(); IO(SCS + 0xd84) = 0; DSB(); uint32_t id = IO(SCS + 0xd80); for (uint32_t i = 0; i <= (id >> 13 & 0x7fff); i++) for (uint32_t w = 0; w <= (id >> 3 & 0x3ff); w++) IO(SCS + 0xf74) = i << 5 | w << 30; DSB(); IO(SCS + 0xf50) = 0; DSB(); ISB(); }

/* The memories: 480 KB for code, 32 KB for work, nine regions, both caches on; exactly as the original start leaves them.
 * needs:   calm() before it (the caches off and empty); to run from the OCRAM: code and work memory change places.
 * gives:   the regions below; the SDRAM is written through.
 * touches: GPR16, GPR17, the memory protection, the caches. What stood in code and work memory is lost.
 * fails:   never. */
static void regions(void) {
    static const uint32_t R[9][2] = { { 0, 0x1310003f }, { 0x80000000, 0x0310003b }, { 0x60000000, 0x03020039 }, { 0, 0x03080039 }, { 0x20000000, 0x03080025 }, { 0x20200000, 0x030b0025 }, { 0x20200000, 0x03080019 }, { 0x80000000, 0x030b0031 }, { 0x80000000, 0x03020031 } };
    IO(0x400ac040) = 0x200007; IO(0x400ac044) = 0xbfffffff; DSB(); ISB(); IO(SCS + 0xd94) = 0; DSB(); for (uint32_t i = 0; i < 16; i++) { IO(SCS + 0xd98) = i; IO(SCS + 0xda0) = 0; if (i < 9) { IO(SCS + 0xd9c) = R[i][0]; IO(SCS + 0xda0) = R[i][1]; } }
    DSB(); IO(SCS + 0xd94) = 5; put(SCS + 0xd24, 0, 0x10000); DSB(); ISB(); settle(); put(SCS + 0xd14, 0, 0x30000); DSB(); ISB();
}

/* Waits until dividers and switches of the clocks have handed over.
 * needs:   nothing.
 * gives:   no handover is under way.
 * touches: nothing.
 * fails:   goes on after about a millisecond. */
static void handed(void) { for (int i = 0; i < 100000 && IO(CCM + 0x48) & 0x1002a; i++) { } }

/* The core to 600 MHz, its bus to 150.
 * needs:   the ROM's clocks; nobody uses the SDRAM.
 * gives:   ARM PLL 1200 MHz by 2; the core's voltage 1.275 V before that; every part of the chip has its clock; timers from the crystal. The SDRAM runs at 198 MHz then instead of 163.9 and gets the waits for that first: 9 cycles from opening a row to closing it, 12 for a refresh, as its data sheet asks.
 * touches: CCM, PLL_ARM, DCDC, two registers of SEMC.
 * fails:   a PLL or a voltage that does not report within about 10 ms is used as it is. */
static void quick(void) {
    enum { CBCDR = CCM + 0x14, CBCMR = CCM + 0x18 }; put(0x402f0044, 0xf01f00, 8 << 20 | 11 << 8); put(0x402f0048, 0xff00, 11 << 8); DSB(); put(CBCMR, 3 << 12, 1 << 12); put(CBCDR, 0, 1 << 25); handed();                          /* everything off the crystal while the PLL changes */
    put(0x4008000c, 31, 0x13); for (int i = 0; i < 100000 && !(IO(0x40080000) >> 31); i++) { } put(ANA, 3 << 14, 1 << 16); put(ANA, 0x107f, 0x2000 | 100); for (int i = 0; i < 100000 && !(IO(ANA) >> 31); i++) { } put(ANA, 1 << 16, 0);
    put(CCM + 0x10, 7, 1); handed(); put(CBCDR, 7 << 10, 0); handed(); put(CBCDR, 0, 3 << 8); put(CBCMR, 0, 3 << 18); put(CBCDR, 1 << 25, 0); handed(); put(CCM + 0x1c, 0x3f, 0x40); for (uint32_t i = 0; i < 8; i++) IO(CCM + 0x68 + 4 * i) = 0xffffffff;
}

/* The five pins of the shift registers behind the keys.
 * needs:   the clocks of GPIO and IOMUXC: quick().
 * gives:   GPIO1.0 .1, GPIO3.4 .5 outputs, low; GPIO1.2 input.
 * touches: their settings, GPIO1, GPIO3.
 * fails:   never. */
static void wires(void) {
    static const uint8_t PIN[5] = { 42, 43, 44, 116, 117 }; for (int i = 0; i < 5; i++) { IO(0x401f8014 + 4u * PIN[i]) = 0x15; IO(0x401f8204 + 4u * PIN[i]) = 0x1b0b0; }
    put(GPIO1 + 0x14, 7, 0); put(GPIO1, 3, 0); put(GPIO1 + 4, 7, 3); put(GPIO3 + 0x14, 0x30, 0); put(GPIO3, 0x30, 0); put(GPIO3 + 4, 0, 0x30);
}

/* The flash chip guards the boot loader's 128 KB: until the power goes, it carries out no order to clear or write there, whoever gives it.
 * needs:   to run from the OCRAM: the flash is spoken to directly.
 * gives:   the status registers 1, 2, 3 as they stand afterwards, a byte each. TB and BP0 set, volatile (order 50 before 01): nothing in the chip is worn or lasts.
 * touches: three free places of the controller's table, put back as they were; the chip's volatile guard bits.
 * fails:   bit 31 set: the chip did not answer, or did not take the bits, or has a kind of protection set that we do not know. The pedal starts all the same. */
static uint32_t guard(void) {
    static const uint32_t T[3] = { 0x450, 0x20010401, 0x24010405 }; uint32_t was[12], out = 0; uint8_t b[4] = { 0x24 }, s[4] = { 0 }; int bad = 0; static const uint8_t ASK[3] = { 0x05, 0x35, 0x15 };
    IO(FX + 0xb8) = 0; IO(FX + 0xbc) = 0; IO(FX + 0x18) = 0x5af05af0; IO(FX + 0x1c) = 2; for (int i = 0; i < 12; i++) was[i] = IO(LUT + 13 * 16 + 4 * i); for (int i = 0; i < 12; i++) IO(LUT + 13 * 16 + 4 * i) = i & 3 ? 0 : T[i >> 2];
    for (int turn = 0; turn < 2; turn++) {                                                   /* look; if need be set, and look again */
        for (uint32_t k = 0; k < 3; k++) { IO(LUT + 15 * 16) = 0x24010400 | ASK[k]; bad |= flash_do(15, 0, IN, s, 1); out = (out & ~(255u << 8 * k)) | (uint32_t)s[0] << 8 * k; }
        if (bad || (out & 0x04407c) == 0x24) break; if (turn || out & 0x044000 || flash_do(13, 0, PLAIN, 0, 0) || flash_do(14, 0, OUT, b, 1)) { bad = 1; break; }
    }
    for (int i = 0; i < 12; i++) IO(LUT + 13 * 16 + 4 * i) = was[i]; IO(FX + 0x18) = 0x5af05af0; IO(FX + 0x1c) = 1; return out | (bad ? 1u << 31 : 0);
}

/* The processor's window onto the flash reads on four lines instead of one: four times as fast.
 * needs:   guard() has found QE set (without it the chip has no four lines); to run from the OCRAM; the caches on.
 * gives:   the window reads with order 6b on four lines, if that gives the same 1 KB as before; otherwise as the ROM has set it. Call with on = 0 to put the ROM's order back.
 * touches: the place of the controller's table by which the window reads; the pins of the lines 2 and 3; the caches.
 * fails:   stays slow. */
static void wide(int on) {
    static uint32_t was[4], look[256]; const volatile uint32_t *f = (const volatile uint32_t *)(uintptr_t)(0x60000000u + IMAGE); const uint32_t at = LUT + 16 * (IO(FX + 0x80) & 15);          /* the place the window reads by; 0 after the ROM */
    if (on) { for (int i = 0; i < 4; i++) was[i] = IO(at + 4 * i); for (int i = 0; i < 256; i++) look[i] = f[i]; for (int i = 118; i < 124; i++) IO(0x401f8014 + 4u * (uint32_t)i) = 1; }
    for (int turn = !on; turn < 2; turn++) {
        IO(FX + 0x18) = 0x5af05af0; IO(FX + 0x1c) = 2; for (int i = 0; i < 4; i++) IO(at + 4 * i) = turn ? was[i] : i > 1 ? 0 : i ? 0x26043208 : 0x0818046b; IO(FX + 0x18) = 0x5af05af0; IO(FX + 0x1c) = 1; settle(); (void)IO(LUT);
        int same = 1; for (int i = 0; !turn && i < 256; i++) same &= f[i] == look[i]; if (same) return;
    }
}

/* CRC-32, four bytes at a time.
 * needs:   n bytes at p. The first call fills the tables.
 * gives:   the same as crc_of(), about five times as fast.
 * touches: crc_t.
 * fails:   never. */
static uint32_t crc_fast(uint32_t crc, const uint8_t *p, uint32_t n) {
    if (!crc_t[0][1]) { for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xedb88320 : c >> 1; crc_t[0][i] = c; } for (uint32_t i = 0; i < 256; i++) for (int t = 1; t < 4; t++) crc_t[t][i] = crc_t[t - 1][i] >> 8 ^ crc_t[0][crc_t[t - 1][i] & 255]; }
    crc = ~crc; for (; n && (uintptr_t)p & 3; n--) crc = crc >> 8 ^ crc_t[0][(crc ^ *p++) & 255];
    for (; n >= 4; n -= 4, p += 4) { crc ^= *(const uint32_t *)(const void *)p; crc = crc_t[3][crc & 255] ^ crc_t[2][crc >> 8 & 255] ^ crc_t[1][crc >> 16 & 255] ^ crc_t[0][crc >> 24]; }
    while (n--) crc = crc >> 8 ^ crc_t[0][(crc ^ *p++) & 255]; return ~crc;
}

/* Copies a piece of a program out of the flash.
 * needs:   n bytes at `from` in the flash, room at `to`, which is a multiple of 4.
 * gives:   they stand at `to`.
 * touches: those bytes, and up to 3 behind them.
 * fails:   never. */
static void carry(uint32_t from, uint32_t to, uint32_t n) { const volatile uint32_t *s = (const volatile uint32_t *)(uintptr_t)(WINDOW + from); volatile uint32_t *d = (volatile uint32_t *)(uintptr_t)to; __asm("" : "+r"(d)); for (uint32_t i = (n + 3) / 4; i; i--) *d++ = *s++; }

/* Is there a program at this place of the flash, and is it whole? If so it is in its memory afterwards, ready to run.
 * needs:   regions(); at: IMAGE, SLOT_A or SLOT_B; room: how much of the flash belongs to it (the first copy may go to the end of our 128 KB: the original updater is that long).
 * gives:   0 when there is none (no mark, or a head that makes no sense), 1 when it is there and carries no check sum of ours: vectors 8 to 10 are 0 (the original's; ours before 0.9.1), 2 when its CRC-32 fits what now stands in the memories, -1 when it does not, or when the seal itself is damaged. want and got are the two sums.
 * touches: code memory and SDRAM, where the program belongs; the caches; want, got, can_.
 * fails:   see the values. A place that cannot be read ends in broken(). */
static int fetch(uint32_t at, uint32_t room, uint32_t *want, uint32_t *got) {
    const volatile uint32_t *h = (const volatile uint32_t *)(uintptr_t)(WINDOW + at); if (h[0] != STAY || h[1] != 0xffffffff) return 0;
    uint32_t a = h[4], n = h[5], a2 = h[7], n2 = h[8]; if (a < at + 0x28 || a >= at + room || n < 64 || n > 0x78000 || n > at + room - a || h[6]) return 0; if (n2 && (a2 < at + 0x28 || a2 >= at + room || n2 > at + room - a2 || h[9] != 0x80000000)) return 0;
    carry(a, 0, n); if (n2) carry(a2, 0x80000000, n2); settle(); const volatile uint32_t *v = 0; __asm("" : "+r"(v)); uint32_t sp = v[0], pc = v[1]; if (sp < 0x20000000 || sp > 0x20280000 || !(pc & 1) || pc >= n) return 0; if (v[8] != SEAL) return v[8] | v[9] | v[10] ? -1 : 1;
    uint32_t head[6], none = 0; for (int i = 0; i < 6; i++) head[i] = h[4 + i]; const uint8_t *p = (const uint8_t *)(uintptr_t)v; uint32_t c = crc_fast(0, (const uint8_t *)head, 24); c = crc_fast(c, p, 36); c = crc_fast(c, (const uint8_t *)&none, 4); c = crc_fast(c, p + 40, n - 40); if (n2) c = crc_fast(c, (const uint8_t *)(uintptr_t)0x80000000, n2);
    can_ = v[10]; *want = v[9]; *got = c; return c == v[9] ? 2 : -1;
}

/* Runs the program that fetch() has put into memory.
 * needs:   fetch() gave 1 or 2.
 * gives:   does not return.
 * touches: FALLS: the start has come to its end; the caches are written back; vectors at 0; the stack is the program's.
 * fails:   never by itself. */
__attribute__((noreturn)) static void leap(void) { IO(FALLS) = FELL; settle(); IO(SCS + 0xd08) = 0; __asm volatile("movs r1, #0\n ldr r0, [r1]\n msr msp, r0\n ldr r0, [r1, #4]\n dsb\n isb\n bx r0" ::: "r0", "r1"); for (;;) { } }

/* The start.
 * needs:   lift().
 * gives:   does not return: the firmware runs; or the updater, with a NOTE that says why:
 *            the three keys are down on three looks, 5 ms apart          W_keys
 *            the word STAY at 0x400a4000 (our editor, the original's too)     W_asked
 *            no firmware, or an update that did not come to its end      W_empty
 *            the firmware's check sum does not fit                       W_damaged
 *            a firmware that tells when it is up did not, three times    W_tries
 *          When the start itself came to no end three times (a fault, or the watchdog bit), the fourth goes to rom() at once: whatever is wrong in the rest of it cannot shut the user out.
 * touches: all of the above; TRIES; FALLS; NOTE.
 *          The watchdog stays on for our updater and for a firmware that says it can turn it off; for all others, the original updater too, it is off again.
 *          With FORWARD (only out of the RAM, from the editor's page) the word and the count are put back first: the user has asked for the firmware just now.
 *          The rescue program knows only one way: the updater beside it in the RAM; its NOTE has no reason and in place of the sums the cycles 64 KB of flash took on one line and on four.
 * fails:   the first copy of the updater damaged: the second; neither right: one without a sum, as the original's; none: rom(). */
__attribute__((used, noreturn)) void go(void) {
#ifdef STUB                                                                                  /* only to try a start that lies elsewhere in the flash: does what the ROM does before it begins one, and begins it */
    calm(0); for (uint32_t i = 0; i < 8; i++) IO(CCM + 0x68 + 4 * i) = 0xffffffff; PINS; WAKE; settle(); __asm volatile("ldr r1, [%0]\n msr msp, r1\n ldr r1, [%0, #4]\n dsb\n isb\n bx r1" :: "r"(STUB) : "r1"); for (;;) { }
#elif defined RESCUE
    calm(1); leash(10000); quick(); regions(); wires(); PINS;
    uint32_t w, g; if (fetch(SLOT_A, SLOT, &w, &g) != 2) rom(); WAKE;
    uint32_t bits = guard(), t[2] = { 0 }; put(SCS + 0xdfc, 0, 1 << 24); IO(0xe0001fb0) = 0xc5acce55; put(0xe0001000, 0, 1);
    for (int i = 0; i < 2; i++) { if (i) { if (bits >> 31 || !(bits >> 9 & 1)) { bits |= 1u << 30; break; } wide(1); } settle(); uint32_t c = IO(0xe0001004), x = 0; for (uint32_t a = 0; a < 0x10000; a += 4) x += IO(0x60000000u + IMAGE + a); __asm("" :: "r"(x)); t[i] = IO(0xe0001004) - c; }          /* how long 64 KB take on one line and on four: for the page, and to see this work on a pedal */
    if (!(bits >> 30)) wide(0); volatile note_t *o = &NOTE; o->magic = NOTED; o->why = W_none; o->tries = 0; o->want = t[0]; o->got = t[1]; o->slot = 0; o->guard = bits; o->version = START_VERSION; o->sum = NOTED ^ t[0] ^ t[1] ^ bits ^ START_VERSION; leap();
#else
    enum { THREE = 1 << 14 | 1 << 16 | 1 << 19 }; calm(1); leash(10000); uint32_t f = IO(FALLS); f = (f & 0xffff0000) == FELL ? f & 0xffff : 0; if (f >= 3) { IO(FALLS) = FELL; waste(1000); rom(); } IO(FALLS) = FELL + f + 1; quick(); regions(); wires();
#ifdef TRIAL
    PINS; WAKE;
#endif
#ifdef FORWARD                                                                               /* the editor's page, "Start the firmware": whatever was asked for or counted before the pedal came to the downloader is done with */
    IO(WORD) = LEAVE; IO(TRIES) = COUNT;
#endif
    uint32_t bits = guard(), why = W_none, want = 0, got = 0, slot = SLOT_A, n = IO(TRIES); n = (n & 0xffff0000) == COUNT ? n & 0xffff : 0;
    if (!(bits >> 31) && bits >> 9 & 1) wide(1); else bits |= 1u << 30;
    int k = 0; waste(500); while (k < 3 && (panel(48) & THREE) == THREE) if (++k < 3) waste(5000); if (k == 3) why = W_keys; else if (IO(WORD) == STAY) why = W_asked; else if (n >= 3) why = W_tries;
    if (!why) { int is = fetch(IMAGE, 0x4a5000, &want, &got); if (is > 0) { if (!(bits >> 30)) wide(0); IO(TRIES) = is == 2 && can_ & COUNTS ? COUNT + n + 1 : COUNT; if (is != 2 || !(can_ & LEASH)) leash(0); leap(); } why = is ? W_damaged : W_empty; }
    IO(TRIES) = COUNT; uint32_t w, g; int a = fetch(SLOT_A, BOOT - SLOT_A, &w, &g); if (a < 2) { int b = fetch(SLOT_B, SLOT, &w, &g); slot = SLOT_B; if (b < 2 && !(b > 0 && a <= 0)) { if (a > 0) { fetch(SLOT_A, BOOT - SLOT_A, &w, &g); slot = SLOT_A; } else rom(); } if (b < 2) leash(0); }
    volatile note_t *o = &NOTE; o->magic = NOTED; o->why = why; o->tries = n; o->want = want; o->got = got; o->slot = slot; o->guard = bits; o->version = START_VERSION; o->sum = NOTED ^ why ^ n ^ want ^ got ^ slot ^ bits ^ START_VERSION; if (!(bits >> 30)) wide(0); leap();
#endif
}
