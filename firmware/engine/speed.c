/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* How fast this chip really is. Runs only when a message asks for it
 * (0x3007, editor.c), one piece at a time with interrupts off for at most some 30 us, so the sound goes on. The pieces are copied into the unused end of our room in the code memory, where effects run; they touch that room, the stack, the unused last 4 KB
 * behind the library in the SDRAM and, reading only, the library itself and the effects' OCRAM. */
#include "core.h"
#define STR_(x) #x
#define STR(x) STR_(x)
/* r0 data, r1 more data, r2 how often. The body stands REP times in the loop */
#define PIECE(name, rep, body) __attribute__((naked, noinline, aligned(8), section(".text.speed." #name))) static void name(void *a, const void *b, unsigned n) { (void)a; (void)b; (void)n; \
    __asm volatile("push {r4-r11, lr}\n vpush {d8-d15}\n vmov.f32 s31, #1.0\n vmov.f32 s30, #0.5\n vsub.f32 s28, s31, s31\n movs r3, #0\n movs r4, #0\n movs r5, #0\n movs r6, #0\n movs r7, #1\n movs r12, #0\n" \
    " vmov.f32 s0, #1.0\n vmov.f32 s1, #1.0\n vmov.f32 s2, #1.0\n vmov.f32 s3, #1.0\n vmov.f32 s4, #1.0\n vmov.f32 s5, #1.0\n vmov.f32 s6, #1.0\n vmov.f32 s7, #1.0\n" \
    " vmov.f32 s8, #1.0\n vmov.f32 s9, #1.0\n vmov.f32 s10, #1.0\n vmov.f32 s11, #1.0\n vmov.f32 s12, #1.0\n vmov.f32 s13, #1.0\n vmov.f32 s14, #1.0\n vmov.f32 s15, #1.0\n" \
    " .p2align 3\n1:\n .rept " STR(rep) "\n" body " .endr\n subs r2, r2, #1\n bne.w 1b\n vpop {d8-d15}\n pop {r4-r11, pc}\n .p2align 2\n .word 0x5a5aa5a5\n"); }
PIECE(sp_none, 1, " nop\n")
PIECE(sp_alu, 8, " adds r3, r3, #1\n adds r4, r4, #1\n adds r5, r5, #1\n adds r6, r6, #1\n")
PIECE(sp_add, 4, " vadd.f32 s0, s31, s30\n vadd.f32 s1, s31, s30\n vadd.f32 s2, s31, s30\n vadd.f32 s3, s31, s30\n vadd.f32 s4, s31, s30\n vadd.f32 s5, s31, s30\n vadd.f32 s6, s31, s30\n vadd.f32 s7, s31, s30\n")
PIECE(sp_mul, 4, " vmul.f32 s0, s31, s30\n vmul.f32 s1, s31, s30\n vmul.f32 s2, s31, s30\n vmul.f32 s3, s31, s30\n vmul.f32 s4, s31, s30\n vmul.f32 s5, s31, s30\n vmul.f32 s6, s31, s30\n vmul.f32 s7, s31, s30\n")
PIECE(sp_fma, 4, " vfma.f32 s0, s31, s30\n vfma.f32 s1, s31, s30\n vfma.f32 s2, s31, s30\n vfma.f32 s3, s31, s30\n vfma.f32 s4, s31, s30\n vfma.f32 s5, s31, s30\n vfma.f32 s6, s31, s30\n vfma.f32 s7, s31, s30\n")
PIECE(sp_addmul, 4, " vadd.f32 s0, s31, s30\n vmul.f32 s1, s31, s30\n vadd.f32 s2, s31, s30\n vmul.f32 s3, s31, s30\n vadd.f32 s4, s31, s30\n vmul.f32 s5, s31, s30\n vadd.f32 s6, s31, s30\n vmul.f32 s7, s31, s30\n")
PIECE(sp_fmaadd, 4, " vfma.f32 s0, s31, s30\n vadd.f32 s1, s31, s30\n vfma.f32 s2, s31, s30\n vadd.f32 s3, s31, s30\n vfma.f32 s4, s31, s30\n vadd.f32 s5, s31, s30\n vfma.f32 s6, s31, s30\n vadd.f32 s7, s31, s30\n")
PIECE(sp_fmamul, 4, " vfma.f32 s0, s31, s30\n vmul.f32 s1, s31, s30\n vfma.f32 s2, s31, s30\n vmul.f32 s3, s31, s30\n vfma.f32 s4, s31, s30\n vmul.f32 s5, s31, s30\n vfma.f32 s6, s31, s30\n vmul.f32 s7, s31, s30\n")
PIECE(sp_add_c, 16, " vadd.f32 s0, s0, s30\n")                                              /* each waits for the one before */
PIECE(sp_mul_c, 16, " vmul.f32 s0, s0, s31\n")
PIECE(sp_fma_c, 16, " vfma.f32 s0, s31, s30\n")                                              /* through the sum */
PIECE(sp_fma_f, 16, " vfma.f32 s0, s1, s28\n vfma.f32 s1, s0, s28\n")                        /* through a factor and the sum */
PIECE(sp_mul_add_c, 16, " vmul.f32 s1, s0, s31\n vadd.f32 s0, s1, s30\n")
PIECE(sp_fma3, 6, " vfma.f32 s0, s31, s30\n vfma.f32 s1, s31, s30\n vfma.f32 s2, s31, s30\n")          /* three sums in turn */
PIECE(sp_fma_alu, 4, " vfma.f32 s0, s31, s30\n adds r3, r3, #1\n vfma.f32 s1, s31, s30\n adds r4, r4, #1\n vfma.f32 s2, s31, s30\n adds r5, r5, #1\n vfma.f32 s3, s31, s30\n adds r6, r6, #1\n")
PIECE(sp_add_alu, 4, " vadd.f32 s0, s31, s30\n adds r3, r3, #1\n vadd.f32 s1, s31, s30\n adds r4, r4, #1\n vadd.f32 s2, s31, s30\n adds r5, r5, #1\n vadd.f32 s3, s31, s30\n adds r6, r6, #1\n")
PIECE(sp_fma_mov, 4, " vfma.f32 s0, s31, s30\n vmov.f32 s8, s31\n vfma.f32 s1, s31, s30\n vmov.f32 s9, s31\n vfma.f32 s2, s31, s30\n vmov.f32 s10, s31\n vfma.f32 s3, s31, s30\n vmov.f32 s11, s31\n")
PIECE(sp_add_mov, 4, " vadd.f32 s0, s31, s30\n vmov.f32 s8, s31\n vadd.f32 s1, s31, s30\n vmov.f32 s9, s31\n vadd.f32 s2, s31, s30\n vmov.f32 s10, s31\n vadd.f32 s3, s31, s30\n vmov.f32 s11, s31\n")
PIECE(sp_ld, 4, " vldr s0, [r0]\n vldr s1, [r0, #4]\n vldr s2, [r0, #8]\n vldr s3, [r0, #12]\n vldr s4, [r0, #16]\n vldr s5, [r0, #20]\n vldr s6, [r0, #24]\n vldr s7, [r0, #28]\n")
PIECE(sp_ldd, 4, " vldr d0, [r0]\n vldr d1, [r0, #8]\n vldr d2, [r0, #16]\n vldr d3, [r0, #24]\n")
PIECE(sp_ldm, 4, " vldmia r0, {s0-s7}\n")
PIECE(sp_st, 4, " vstr s0, [r0]\n vstr s1, [r0, #4]\n vstr s2, [r0, #8]\n vstr s3, [r0, #12]\n vstr s4, [r0, #16]\n vstr s5, [r0, #20]\n vstr s6, [r0, #24]\n vstr s7, [r0, #28]\n")
PIECE(sp_ld_fma, 4, " vfma.f32 s0, s31, s30\n vldr s8, [r0]\n vfma.f32 s1, s31, s30\n vldr s9, [r0, #4]\n vfma.f32 s2, s31, s30\n vldr s10, [r0, #8]\n vfma.f32 s3, s31, s30\n vldr s11, [r0, #12]\n")
PIECE(sp_ld_add, 4, " vadd.f32 s0, s31, s30\n vldr s8, [r0]\n vadd.f32 s1, s31, s30\n vldr s9, [r0, #4]\n vadd.f32 s2, s31, s30\n vldr s10, [r0, #8]\n vadd.f32 s3, s31, s30\n vldr s11, [r0, #12]\n")
PIECE(sp_ld_mul, 4, " vmul.f32 s0, s31, s30\n vldr s8, [r0]\n vmul.f32 s1, s31, s30\n vldr s9, [r0, #4]\n vmul.f32 s2, s31, s30\n vldr s10, [r0, #8]\n vmul.f32 s3, s31, s30\n vldr s11, [r0, #12]\n")
PIECE(sp_st_fma, 4, " vfma.f32 s0, s31, s30\n vstr s8, [r0]\n vfma.f32 s1, s31, s30\n vstr s9, [r0, #4]\n vfma.f32 s2, s31, s30\n vstr s10, [r0, #8]\n vfma.f32 s3, s31, s30\n vstr s11, [r0, #12]\n")
PIECE(sp_use_add, 16, " vldr s0, [r0]\n vadd.f32 s1, s0, s30\n vstr s1, [r0]\n")            /* load, use, store, round and round */
PIECE(sp_dot1, 4, " vldr s8, [r0]\n vldr s9, [r1]\n vfma.f32 s0, s8, s9\n vldr s10, [r0, #4]\n vldr s11, [r1, #4]\n vfma.f32 s0, s10, s11\n")                      /* a sum of products as the compiler writes it */
PIECE(sp_dot_m, 4, " vldr s8, [r0]\n vldr s9, [r1]\n vmul.f32 s8, s8, s9\n vadd.f32 s0, s0, s8\n vldr s10, [r0, #4]\n vldr s11, [r1, #4]\n vmul.f32 s10, s10, s11\n vadd.f32 s0, s0, s10\n")
PIECE(sp_dot4, 4, " vldmia r0, {s8-s11}\n vldmia r1, {s12-s15}\n vfma.f32 s0, s8, s12\n vfma.f32 s1, s9, s13\n vfma.f32 s2, s10, s14\n vfma.f32 s3, s11, s15\n")   /* first all loads, then all sums */
PIECE(sp_dot4m, 4, " vldmia r0, {s8-s11}\n vldmia r1, {s12-s15}\n vmul.f32 s8, s8, s12\n vmul.f32 s9, s9, s13\n vmul.f32 s10, s10, s14\n vmul.f32 s11, s11, s15\n vadd.f32 s0, s0, s8\n vadd.f32 s1, s1, s9\n vadd.f32 s2, s2, s10\n vadd.f32 s3, s3, s11\n")
PIECE(sp_div, 8, " vdiv.f32 s0, s0, s31\n")
PIECE(sp_div_fma, 2, " vdiv.f32 s8, s31, s30\n vfma.f32 s0, s31, s30\n vfma.f32 s1, s31, s30\n vfma.f32 s2, s31, s30\n vfma.f32 s3, s31, s30\n vfma.f32 s4, s31, s30\n vfma.f32 s5, s31, s30\n vfma.f32 s6, s31, s30\n vfma.f32 s7, s31, s30\n")
PIECE(sp_sqrt, 8, " vsqrt.f32 s0, s0\n")
PIECE(sp_cmp, 8, " vcmp.f32 s0, s31\n vmrs APSR_nzcv, fpscr\n it gt\n vmovgt.f32 s1, s2\n")
PIECE(sp_max, 8, " vmaxnm.f32 s0, s0, s30\n vminnm.f32 s0, s0, s31\n")
PIECE(sp_cvt, 8, " vcvt.s32.f32 s1, s0\n vcvt.f32.s32 s2, s1\n")
PIECE(sp_r_s, 8, " vmov r3, s0\n vmov s1, r3\n")
PIECE(sp_jump, 8, " cmp r7, #0\n beq 2f\n nop\n2:\n")                                       /* a jump not taken */
PIECE(sp_jump_t, 8, " cmp r7, #0\n bne 2f\n nop\n nop\n2:\n")                                /* taken */
PIECE(sp_jump_x, 4, " eor r3, r3, r3, lsl #13\n eor r3, r3, r3, lsr #17\n eor r3, r3, r3, lsl #5\n adds r3, #77\n lsls r4, r3, #15\n bpl 2f\n nop\n2:\n")               /* nobody can tell */
PIECE(sp_jump_y, 4, " eor r3, r3, r3, lsl #13\n eor r3, r3, r3, lsr #17\n eor r3, r3, r3, lsl #5\n adds r3, #77\n lsls r4, r3, #15\n it mi\n nopmi\n")                /* the same without the jump */
PIECE(sp_far, 1, " vldr s0, [r0]\n adds r0, r0, #32\n vadd.f32 s1, s1, s0\n")                /* a new cache line each time */
PIECE(sp_far2, 1, " vldr s0, [r0]\n vldr s1, [r0, #4]\n vldr s2, [r0, #8]\n vldr s3, [r0, #12]\n vldr s4, [r0, #16]\n vldr s5, [r0, #20]\n vldr s6, [r0, #24]\n vldr s7, [r0, #28]\n adds r0, r0, #32\n")          /* a whole line */
PIECE(sp_biquad, 2, " vldr s0, [r0]\n vfma.f32 s1, s0, s30\n vmul.f32 s2, s0, s30\n vmul.f32 s3, s0, s30\n vfms.f32 s2, s1, s30\n vfms.f32 s3, s1, s30\n vstr s1, [r0]\n vadd.f32 s1, s2, s4\n vmov.f32 s4, s3\n")

/* what a line of the SDRAM costs when there is other work to do: 128 sums a line, alone, with a read, with a read asked for a line ahead (PLD), with the line written whole, and with sixteen sums only */
#define WORK_ " .rept 16\n vadd.f32 s0, s31, s30\n vadd.f32 s1, s31, s30\n vadd.f32 s2, s31, s30\n vadd.f32 s3, s31, s30\n vadd.f32 s4, s31, s30\n vadd.f32 s5, s31, s30\n vadd.f32 s6, s31, s30\n vadd.f32 s7, s31, s30\n .endr\n"
PIECE(sp_work, 1, " adds r0, r0, #32\n" WORK_)
PIECE(sp_work_r, 1, " vldr s8, [r0]\n adds r0, r0, #32\n" WORK_)
PIECE(sp_work_p, 1, " pld [r0, #32]\n vldr s8, [r0]\n adds r0, r0, #32\n" WORK_)
PIECE(sp_work_w, 1, " vstmia r0!, {s8-s15}\n" WORK_)
PIECE(sp_put, 1, " vstmia r0!, {s8-s15}\n vadd.f32 s0, s31, s30\n vadd.f32 s1, s31, s30\n")

enum { STACK, FAST_, OC, SD, SDW };                                                               /* where the data lies: DTCM, code memory, OCRAM (cached), SDRAM (cached), the last 4 KB of the library's room in the SDRAM, which nothing uses: for writing */
static const struct { void (*f)(void *, const void *, unsigned); uint16_t n; uint8_t where, cold; } PIECES[] = {
    { sp_none, 200, 0, 0 }, { sp_alu, 100, 0, 0 }, { sp_add, 100, 0, 0 }, { sp_mul, 100, 0, 0 }, { sp_fma, 100, 0, 0 }, { sp_addmul, 100, 0, 0 }, { sp_fmaadd, 60, 0, 0 }, { sp_fmamul, 60, 0, 0 }, { sp_add_c, 60, 0, 0 }, { sp_mul_c, 60, 0, 0 },
    { sp_fma_c, 60, 0, 0 }, { sp_fma_f, 30, 0, 0 }, { sp_mul_add_c, 30, 0, 0 }, { sp_fma3, 60, 0, 0 }, { sp_fma_alu, 60, 0, 0 }, { sp_add_alu, 100, 0, 0 }, { sp_fma_mov, 60, 0, 0 }, { sp_add_mov, 100, 0, 0 }, { sp_ld, 60, STACK, 0 }, { sp_ldd, 60, STACK, 0 },
    { sp_ldm, 60, STACK, 0 }, { sp_st, 60, STACK, 0 }, { sp_ld_fma, 60, STACK, 0 }, { sp_ld_add, 60, STACK, 0 }, { sp_ld_mul, 60, STACK, 0 }, { sp_st_fma, 60, STACK, 0 }, { sp_use_add, 30, STACK, 0 }, { sp_dot1, 60, STACK, 0 }, { sp_dot_m, 60, STACK, 0 }, { sp_dot4, 60, STACK, 0 },
    { sp_dot4m, 60, STACK, 0 }, { sp_div, 30, 0, 0 }, { sp_div_fma, 30, 0, 0 }, { sp_sqrt, 30, 0, 0 }, { sp_cmp, 60, 0, 0 }, { sp_max, 60, 0, 0 }, { sp_cvt, 60, 0, 0 }, { sp_r_s, 60, 0, 0 }, { sp_jump, 60, 0, 0 }, { sp_jump_t, 60, 0, 0 },
    { sp_jump_x, 60, 0, 0 }, { sp_jump_y, 60, 0, 0 }, { sp_biquad, 60, STACK, 0 }, { sp_ld, 60, FAST_, 0 }, { sp_ld, 60, OC, 0 }, { sp_ld, 60, SD, 0 }, { sp_ldd, 60, FAST_, 0 }, { sp_ldd, 60, OC, 0 }, { sp_ld_mul, 60, FAST_, 0 }, { sp_ld_mul, 60, OC, 0 },
    { sp_ld_fma, 60, FAST_, 0 }, { sp_ld_fma, 60, OC, 0 }, { sp_dot1, 60, FAST_, 0 }, { sp_dot1, 60, OC, 0 }, { sp_dot4, 60, FAST_, 0 }, { sp_dot4, 60, OC, 0 }, { sp_use_add, 30, FAST_, 0 }, { sp_biquad, 60, FAST_, 0 }, { sp_far, 200, OC, 1 }, { sp_far, 100, SD, 1 }, { sp_far2, 200, OC, 1 }, { sp_far2, 100, SD, 1 },
    { sp_work, 60, SD, 1 }, { sp_work_r, 60, SD, 1 }, { sp_work_p, 60, SD, 1 }, { sp_work_w, 60, SDW, 1 }, { sp_put, 100, SDW, 1 }, { sp_work_p, 60, OC, 1 }, { sp_work_r, 60, OC, 1 },
};
#define SPEEDS (int)(sizeof PIECES / sizeof *PIECES)
extern uint32_t _f2e;                                                                        /* the end of our second piece of code memory (build/program.py); its room ends at 0x15800 */
int speed_run(int k, uint32_t *least, uint32_t *most) {                                       /* cycles for the whole of piece k, the least and the most of five; how often its loop ran */
    if (k < 0 || k >= SPEEDS) return 0; uint32_t at = ((uint32_t)(uintptr_t)&_f2e + 7) & ~7u, len = 0; volatile uint32_t *to = (volatile uint32_t *)(uintptr_t)at; const uint32_t *from = (const uint32_t *)((uintptr_t)PIECES[k].f & ~1u);
    float data[32] __attribute__((aligned(32))); for (int i = 0; i < 32; i++) data[i] = 1;
    while (len < 200 && from[len] != 0x5a5aa5a5u) len++; if (len >= 200 || at + 4 * len + 192 > 0x15800) return 0; for (uint32_t i = 0; i < len; i++) to[i] = from[i];
    float *fast = (float *)(uintptr_t)((at + 4 * len + 63) & ~31u); for (int i = 0; i < 32; i++) ((volatile float *)fast)[i] = 1; __asm volatile("dsb\n isb");
    int where = PIECES[k].where, cold = PIECES[k].cold; void *p = where == STACK ? (void *)data : where == FAST_ ? (void *)fast : where == OC ? (void *)0x20205000 : where == SDW ? (void *)0x815b9000 : (void *)0x813bb000; void (*f)(void *, const void *, unsigned) = (void (*)(void *, const void *, unsigned))(uintptr_t)(at | 1);
    *least = ~0u; *most = 0; for (int i = 0; i < 5; i++) {
        if (cold) { volatile const uint32_t *q = (volatile const uint32_t *)0x81400000; for (int j = 0; j < 0x14000 / 4; j += 8) (void)q[j]; }          /* fill the cache with something else */
        uint32_t g = v_lock(), t = *(volatile uint32_t *)0xe000e018; f(p, p, PIECES[k].n); t = (t - *(volatile uint32_t *)0xe000e018) & 0xffffff; v_unlock(g); if (t < *least) *least = t; if (t > *most) *most = t;
    }
    for (uint32_t a = at; a < 0x15800; a += 4) *(volatile uint32_t *)(uintptr_t)a = 0xdefedefeu; return PIECES[k].n;
}
