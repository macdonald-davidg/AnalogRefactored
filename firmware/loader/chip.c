/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Used by both programs.
 * The chip's side: memory, clocks, pins, shift registers, display. NXP i.MX RT1062; register names after NXP's reference manual. */
#include "loader.h"

/* Changes some bits of a 32 bit register.
 * needs:   a register that may be read and written, aligned to 4.
 * gives:   the bits of `clear` are 0 and those of `set` are 1; `set` wins; all others as before.
 * touches: that register.
 * fails:   never. */
void put(uint32_t a, uint32_t clear, uint32_t set) { IO(a) = (IO(a) & ~clear) | set; }

/* Waits.
 * needs:   the core at 600 MHz or slower, us below 7 million.
 * gives:   at least `us` microseconds have gone by: a turn of the loop takes one of the core's cycles at the least, mostly two.
 * touches: nothing.
 * fails:   never. */
void waste(uint32_t us) { for (uint32_t n = us * 600; n; n--) __asm volatile("nop"); }

/* Restarts the pedal.
 * needs:   nothing; may be called from anywhere, also after a fault.
 * gives:   does not return. The word at 0x400a4000 tells the boot loader's first part: STAY, back into the updater; LEAVE, on to the firmware if there is one.
 * touches: the word at 0x400a4000, the reset register.
 * fails:   never: tries until the restart comes. */
__attribute__((noreturn)) void restart(uint32_t word) {
#ifdef TRIAL                                                                                 /* only in the trial's updater: after an install back to the downloader, which then brings the start to try */
    static uint8_t once; if (word == LEAVE && !once) { once = 1; rom(); }
#endif
    __asm volatile("cpsid i"); IO(0x400a4000) = word; DSB(); for (;;) { IO(SCS + 0xd0c) = (IO(SCS + 0xd0c) & 0x700) | 0x05fa0004; DSB(); } }

/* The watchdog: from now on the pedal restarts by itself when alive() stays away.
 * needs:   calm(), which has turned the watchdogs off; to be called once: it cannot be turned off again but by a restart.
 * gives:   a restart after 10.5 seconds without alive(). The start mark decides what comes up then: the updater, if an update was under way.
 * touches: WDOG1.
 * fails:   never. */
void watch(void) { IO16(0x400b8000) = 20 << 8 | 0x34; alive(); }

/* Tells the watchdog that all is well.
 * needs:   nothing; does no harm while the watchdog is off.
 * gives:   10.5 seconds more.
 * touches: WDOG1.
 * fails:   never. */
void alive(void) { IO16(0x400b8002) = 0x5555; IO16(0x400b8002) = 0xaaaa; }

/* Sets the third watchdog (RTWDOG) anew.
 * needs:   interrupts off; its last setting older than 2.5 of its clocks, 80 microseconds (NXP's manual, 58.4).
 * gives:   ms 0: it is off; else a restart after ms, up to 500,000, unless it is set anew. It may be set anew at any time.
 * touches: RTWDOG.
 * fails:   each wait ends after a while: then the old setting stands. Without the waits it does (seen on the pedal, 2026-12-27: it could not be turned off). */
void leash(uint32_t ms) {
    enum { DOG = 0x400bc000 }; if (IO(DOG) & 0x2000) IO(DOG + 4) = 0xd928c520; else { IO16(DOG + 4) = 0xc520; IO16(DOG + 4) = 0xd928; } for (int i = 0; i < 1000 && !(IO(DOG) & 0x800); i++) { }          /* ULK: it takes a setting now */
    IO(DOG + 8) = ms ? (ms * 128 + 999) / 1000 : 0xffff; IO(DOG) = ms ? 0x31a0 : 0x2120; for (int i = 0; i < 100000 && !(IO(DOG) & 0x400); i++) { }          /* 32 kHz by 256; RCS: the setting holds */
}

/* The core as after a reset: watchdogs and caches off, nothing held back in them, whatever ran before us.
 * needs:   interrupts off. held 0 or 1.
 * gives:   both caches written back, empty and off; SysTick off; floating point on; WDOG1 and WDOG2 off. The third watchdog, RTWDOG: off when held is 0; when it is 1 it is not touched (the start sets it next).
 * touches: CCR, cache commands, CPACR, SysTick, the watchdogs.
 * fails:   never. */
void calm(int held) {
    IO(SCS + 0x10) = 0; put(SCS + 0xd88, 0, 0xf00000); DSB(); ISB();
    for (int i = 0; i < 2; i++) { uint32_t dog = i ? 0x400d0000 : 0x400b8000; IO16(dog + 8) = (uint16_t)(IO16(dog + 8) & ~1); IO16(dog) = (uint16_t)(IO16(dog) & ~4); }
    if (!held && IO(0x400bc000) & 0x80) leash(0);
    int on = IO(SCS + 0xd14) >> 16 & 1; put(SCS + 0xd14, 1 << 16, 0); DSB(); IO(SCS + 0xd84) = 0; DSB(); uint32_t id = IO(SCS + 0xd80), op = on ? SCS + 0xf74 : SCS + 0xf60;          /* write back what a running cache holds; one that was off holds noise */
    for (uint32_t s = 0; s <= (id >> 13 & 0x7fff); s++) for (uint32_t w = 0; w <= (id >> 3 & 0x3ff); w++) IO(op) = s << 5 | w << 30;
    DSB(); put(SCS + 0xd14, 1 << 17, 0); IO(SCS + 0xf50) = 0; DSB(); ISB();
}

/* The updater's kinds of memory: nothing cached, everything closed but what it needs.
 * needs:   to run from the code memory; interrupts off.
 * gives:   calm(); the memory map open for code memory, work memory, OCRAM, SDRAM, flash and registers only; vectors at 0.
 * touches: see calm(); MPU, VTOR.
 * fails:   never. */
void memory(void) {
    IO(SCS + 0xd08) = 0; calm(0);
    static const uint32_t R[][2] = { { 0, 0x1310003f }, { 0x80000000, 0x03080031 }, { 0x60000000, 0x0308002d }, { 0, 0x03080025 }, { 0x20000000, 0x13080025 }, { 0x20200000, 0x13080025 }, { 0x40000000, 0x1310003b } };          /* start; kind, rights, size: SDRAM 32 MB, flash 8 MB, code 512 KB, work 512 KB, OCRAM 512 KB, registers */
    IO(SCS + 0xd94) = 0; DSB(); for (uint32_t i = 0; i < 16; i++) { IO(SCS + 0xd98) = i; IO(SCS + 0xda0) = 0; if (i < sizeof R / sizeof *R) { IO(SCS + 0xd9c) = R[i][0]; IO(SCS + 0xda0) = R[i][1]; } } DSB(); IO(SCS + 0xd94) = 5; DSB(); ISB();
}

/* Leaves everything to the chip's ROM: its USB downloader, to which a computer can give a program for the RAM (rescue/sdp.cs). The call as NXP's manual has it (9.13.3).
 * needs:   nothing; may be called from any state.
 * gives:   does not return. The computer sees a new device, 1fc9:0135, a second later.
 * touches: USB, display and all interrupts stop; caches written back and off; memory map open.
 * fails:   a restart when the ROM's table is not where it is known to be. */
__attribute__((noreturn)) void rom(void) {
    static uint32_t arg = 0xeb100000; __asm volatile("cpsid i"); for (uint32_t i = 0; i < 8; i++) { IO(SCS + 0x180 + 4 * i) = ~0u; IO(SCS + 0x280 + 4 * i) = ~0u; } IO(0x402b8008) = 1; IO(0x402e0140) &= ~1u; IO(0x402e0148) = 0;
    calm(0); put(SCS + 0xd14, 0, 1 << 17); DSB(); ISB(); waste(300000);          /* without USB for .3 s at 600 MHz, longer when the core is slower, so that the computer sees us go. The watchdogs are off by now, and the instruction cache is on: without both this ended in a restart or took half a minute at the ROM's clock (seen on the pedal) */
    calm(0); IO(SCS + 0xd94) = 0; DSB(); ISB(); uint32_t t = IO(0x0020001c); if (t < 0x200000 || t > 0x21fff0) restart(LEAVE); uint32_t f = IO(t + 8); if (f < 0x200000 || f > 0x21ffff || !(f & 1)) restart(LEAVE);
    __asm volatile("mov r0, #0\n msr basepri, r0\n msr control, r0\n isb\n cpsie i" ::: "r0"); ((void (*)(void *))(uintptr_t)f)(&arg); restart(LEAVE);
}

/* The display's clock, 9 MHz, from the video PLL; clock for every part we use. The core, the SDRAM and the flash stay as the first part and the chip's ROM have set them: their waits fit those clocks.
 * needs:   the crystal running (always, once the ROM has started us).
 * gives:   LCDIF at 1080 / 8 / 15 MHz.
 * touches: PLL_VIDEO, MISC2, CSCDR2, CBCMR (display bits only), CCGR0..7.
 * fails:   a PLL that does not hold within about 10 ms is used as it is: the screen may stay dark, the rest works. */
void clocks(void) {
    for (uint32_t i = 0; i < 8; i++) IO(CCM + 0x68 + 4 * i) = 0xffffffff;
    put(ANA + 0xa0, 3 << 14, 1 << 16); IO(ANA + 0xb0) = 0; IO(ANA + 0xc0) = 1; put(ANA + 0x170, 0, 0xc0000000); put(ANA + 0xa0, 0x18107f, 0x82000 | 45);
    for (int i = 0; i < 1000000 && !(IO(ANA + 0xa0) >> 31); i++) { } put(ANA + 0xa0, 1 << 16, 0);
    put(CCM + 0x38, 0x3f000, 2 << 15 | 4 << 12); put(CCM + 0x18, 7 << 23, 2 << 23);
}

/* The pins we use: display, its reset, shift registers. The flash's and the SDRAM's are the ROM's.
 * needs:   clocks().
 * gives:   20 display pins, GPIO1.0 .1 and GPIO3.4 .5, GPIO2.22 as outputs, low; GPIO1.2 as input.
 * touches: their settings in IOMUXC, GPIO1, GPIO2, GPIO3.
 * fails:   never. */
void pins(void) {
    static const uint8_t PIN[] = { 42, 43, 44, 116, 117, 96, 110 };                          /* AD_B0_00 .01 .02, SD_B1_04 .05, B1_06; SD_B0_04, the display's light, as the original updater leaves it */
    for (uint32_t i = 0; i < sizeof PIN; i++) { IO(0x401f8014 + 4 * PIN[i]) = i == 6 ? 0x11 : 0x15; IO(0x401f8204 + 4 * PIN[i]) = 0x1b0b0; }
    for (uint32_t i = 74; i < 94; i++) { IO(0x401f8014 + 4 * i) = 0; IO(0x401f8204 + 4 * i) = 0x1b008; }
    static const uint32_t G[3][3] = { { GPIO1, 7, 3 }, { GPIO2, 0x400000, 0x400000 }, { GPIO3, 0x30, 0x30 } };
    for (int i = 0; i < 3; i++) { uint32_t p = G[i][0]; put(p + 0x14, G[i][1], 0); put(p, G[i][2], 0); put(p + 4, G[i][1], G[i][2]); }
}

/* One round of the shift registers: the 48 outputs are set, one on and all others off, and the keys are read.
 * needs:   the pins (pins(), or the start's own); any number.
 * gives:   the outputs change together; output `lit` is on, none for 48 and more. Returns the first 32 inputs, a bit each, 1 for a key that is down, by their number in the scan (10 BACK; 14, 16 and 19 the three for the updater).
 * touches: GPIO1, GPIO3.
 * fails:   never; without the registers it reads what the open pin says. */
uint32_t panel(uint32_t lit) {
    uint32_t down = 0; put(GPIO3, 0x10, 0); waste(1); put(GPIO3, 0, 0x10); waste(1);
    for (uint32_t i = 0; i < 48; i++) { put(GPIO1, 2, (i ^ 7) == lit ? 2 : 0); waste(1); if (i < 32 && !(IO(GPIO1) & 4)) down |= 1u << (i ^ 7); put(GPIO1, 0, 1); waste(1); put(GPIO1, 1, 0); }          /* byte by byte, highest bit first */
    put(GPIO3, 0, 0x20); waste(1); put(GPIO3, 0x20, 0); return down;
}

/* The display shows the frame at FRAME from now on.
 * needs:   clocks(), pins(); W * HGT words at FRAME drawn already, or noise is seen.
 * gives:   480 x 272, 32 bits a point (00RRGGBB), about 58 pictures a second, without interrupts.
 * touches: LCDIF, output 43 of the shift registers.
 * fails:   a controller that does not leave its reset within about 10 ms is set up all the same. */
void display(void) {
    enum { LCD = 0x402b8000 }; IO(LCD + 8) = 0xc0000000; IO(LCD + 4) = 0x80000000; for (int i = 0; i < 1000000 && !(IO(LCD) >> 30 & 1); i++) { } IO(LCD + 8) = 0xc0000000;
    panel(43); IO(LCD) = 0xa0320; IO(LCD + 0x10) = 0x70000; IO(LCD + 0x30) = HGT << 16 | W; IO(LCD + 0x70) = 0x11300001; IO(LCD + 0x80) = 0x125; IO(LCD + 0x90) = 0x4020e; IO(LCD + 0xa0) = 0x29000b; IO(LCD + 0xb0) = 0x40000 | W;
    IO(LCD + 0x40) = FRAME; IO(LCD + 0x50) = FRAME; IO(LCD + 4) = 0x20001;
}
