/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The first steps after the updater has put our program into memory: in place of the vendor's reset routine, NXP's SystemInit and the C library's start (0x4e8, 0x19e7c, 0x80000000). The processor's vector 1 points to 0x4e8 as before, where build/program.py puts a jump
 * to reset_. All of it lies in the chip's fast memory: what the updater wrote to the SDRAM may still be in the data cache until v_cache has written it back. */
__attribute__((naked, used, section(".fast2"))) void reset_(void) {
    __asm volatile("cpsid i\n movs r1, #0\n ldr r0, =0xe000ed08\n str r1, [r0]\n ldr r0, =0x20008000\n msr msp, r0\n ldr r0, =0xe000ed88\n ldr r2, [r0]\n orr r2, r2, #0xf00000\n str r2, [r0]\n dsb\n isb\n mov r0, #0x3000000\n vmsr fpscr, r0\n b begin_\n .ltorg");          /* vectors at 0, the stack, the floating point unit: no numbers too small to matter */
}
__attribute__((used, noreturn)) INSIDE void begin_(void) {
    static const INSIDE_TABLE uint32_t EMPTY[3][2] = { { 0x20200000, 0x20202a80 }, { 0x2025e000, 0x202776e4 }, { 0x803dcdf4, 0x8130c348 } };          /* what counts on being zero: the DMA's and USB's corner, the state, what lies between the program and the effects */
    static const INSIDE_TABLE uint32_t DOG[2] = { 0x400b8000, 0x400d0000 }; for (int i = 0; i < 2; i++) { set16(DOG[i] + 8, 1, 0); if (IO16(DOG[i]) & 4) set16(DOG[i], 4, 0); }          /* three watchdogs, all off */
    if (IO(0x400bc000) & 0x2000) IO(0x400bc004) = 0xd928c520; else { IO16(0x400bc004) = 0xc520; IO16(0x400bc004) = 0xd928; } for (int i = 0; i < 1000 && !(IO(0x400bc000) & 0x800); i++) { }          /* it has to say that it is unlocked, or it does not listen (NXP's manual 58.4; seen on the pedal) */
    IO(0x400bc008) = 0xffff; IO(0x400bc000) = 0x2120; IO(SCS + 0x10) = 0;
    if (!(IO(0xe000ed14) >> 16 & 1)) ways(0xe000ef60); v_cache();                            /* a cache that was off holds nothing but noise */
    uint32_t v7 = 0x1c; __asm("" : "+r"(v7)); uint32_t n = IO(v7), from = n && n < 0x3dcdf4 ? 0x80000000 + (n & ~3u) : EMPTY[2][0];          /* vector 7, which the processor does not use: how much of our part for the SDRAM the boot loader has copied (build/program.py leaves out the zeros at the end). Behind that lies noise */
    for (int k = 0; k < 3; k++) for (uint32_t *p = (uint32_t *)(uintptr_t)(k == 2 ? from : EMPTY[k][0]); p < (uint32_t *)(uintptr_t)EMPTY[k][1]; p++) *(volatile uint32_t *)p = 0;
    DSB(); irq_clean(); v_unlock(0); boot();
}
