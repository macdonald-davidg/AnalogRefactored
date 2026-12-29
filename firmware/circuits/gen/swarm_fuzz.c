/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Swarm Fuzz: written by firmware/circuits/kit.py from specs/swarm_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 2
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_PM, M_PS, M_PT, M_PV, M_RL, M_H, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 1.0f, 1.0f, 100.0f, 18.0f, 1.8f, 10.0f, 220.0f, 10.0f, 100.0f, 15.0f, 1.5f, 10.0f, 100.0f, 15.0f, 1.5f, 10.0f, 33.0f, 47.0f, 10.0f, 47.0f, 22.0f, 68.0f, 47.0f, 1.0f, 1.0f, 0.0001f, 10.0f, 1.0f, 0.0068f, 1.0f, 0.0047f, 10.0f, 1.0f, 0.0f, 10.0f, 1.0f, 0.0022f, 0.1f, 0.0022f, 0.022f, 25.0f, 100.0f, 100.0f, 100.0f, 1000.0f, 400.0f },
    { /* Dark caps */ 10.0f, 1.0f, 1.0f, 100.0f, 18.0f, 1.8f, 10.0f, 220.0f, 10.0f, 100.0f, 15.0f, 1.5f, 10.0f, 100.0f, 15.0f, 1.5f, 10.0f, 33.0f, 47.0f, 10.0f, 47.0f, 22.0f, 68.0f, 47.0f, 1.0f, 1.0f, 0.0001f, 10.0f, 1.0f, 0.0068f, 1.0f, 0.0047f, 10.0f, 1.0f, 0.0047f, 10.0f, 1.0f, 0.0047f, 0.1f, 0.0022f, 0.022f, 25.0f, 100.0f, 100.0f, 100.0f, 1000.0f, 400.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 15
enum { P_SUS, P_TONE, P_VOL, P_MIDS, P_VERSION, P_MODE, P_K_C1, P_K_C7, P_K_C10, P_K_C6, P_K_C14, P_K_C15, P_K_C5, P_K_R13, P_SUPPLY };
#define NET_N 17
#define NET_M 12
#define NET_P 6
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_TIGHT 1
#define COFFMAX 1
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 6
#define CMASK { { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ, CJ }
#define CIDLE 3
#define CMID 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 12, OS_LOG2 };
static void design(const float *p, int full);
static void run(float *x, int n);
#include "../../effects/sdk/pedal.h"

#pragma GCC push_options
#pragma GCC optimize("Os")
static void design(const float *p, int full)
{
    float r[M_N], va = 9.0f;
    int ver = pick(p[P_VERSION], N_VER);
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_C1], 1.0f, 1000.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C7], 0.1f, 47.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_C10], 0.1f, 47.0f, 0.001f, &r[M_C10]);
    popt(p[P_K_C6], 5.0f, 1000.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C6], 5.0f, 1000.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_C14], 5.0f, 1000.0f, 0.001f, &r[M_C14]);
    popt(p[P_K_C15], 0.1f, 47.0f, 0.001f, &r[M_C15]);
    popt(p[P_K_C5], 0.5f, 220.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_R13], 2.0f, 47.0f, 1.0f, &r[M_R13]);
    popt(p[P_K_R13], 2.0f, 47.0f, 1.0f, &r[M_R17]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VC = ((va + ((r[M_R25] * 0.6f) / r[M_R6])) / ((1.0f + (r[M_R25] / (r[M_R4] + r[M_R5]))) + ((r[M_R25] * r[M_R5]) / ((r[M_R4] + r[M_R5]) * r[M_R6]))));

    /* 1: three transistors | nodes 1 IN 2 i 3 j 4 b 5 c 6 e 7 p 8 f 9 b2 10 c2 11 e2 12 b3 13 c3 14 e3 15 t 16 h 17 y0 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 17);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, pot((r[M_PS] * (1.0f - k_alog(p[P_SUS])))));
    net_res(2, 0, pot(((r[M_PS] * k_alog(p[P_SUS])) + k_ifgt(p[P_MODE], 1.5f, r[M_R1], r[M_R2]))));
    net_res(2, 3, r[M_R3]);
    net_cap(3, 4, r[M_C1]);
    net_rail(4, v_VC, r[M_R4]);
    net_res(4, 0, r[M_R5]);
    net_cap(5, 4, r[M_C2]);
    net_bjta(1, 5, 4, 6, 2e-11f, r[M_H]);
    net_rail(5, v_VC, r[M_R7]);
    net_res(6, 0, r[M_R6]);
    net_cap(6, 0, r[M_C3]);
    net_cap(5, 7, r[M_C4]);
    net_res(7, 8, pot(k_ifgt(p[P_MODE], 1.5f, 1000000.0f, 0.002f)));
    net_cap(8, 9, r[M_C6]);
    net_rail(9, va, r[M_R10]);
    net_res(9, 0, r[M_R11]);
    net_cap(10, 9, r[M_C7]);
    net_bjta(1, 10, 9, 11, 2e-11f, r[M_H]);
    net_rail(10, va, r[M_R13]);
    net_res(11, 0, r[M_R12]);
    net_cap(11, 0, r[M_C8]);
    net_cap(10, 12, r[M_C9]);
    net_rail(12, va, r[M_R14]);
    net_res(12, 0, r[M_R15]);
    net_cap(13, 12, r[M_C10]);
    net_bjta(1, 13, 12, 14, 2e-11f, r[M_H]);
    net_rail(13, va, r[M_R17]);
    net_res(14, 0, r[M_R16]);
    net_cap(14, 0, r[M_C11]);
    net_cap(13, 15, r[M_C12]);
    net_res(15, 0, pot(k_par((r[M_R18] + r[M_R20]), (r[M_R21] + (r[M_PM] * k_lin(p[P_MIDS]))))));
    net_cap(15, 16, r[M_C15]);
    net_res(16, 0, pot(k_par(r[M_R22], k_ifgt(p[P_MODE], 0.5f, 1000000.0f, ((r[M_PT] * k_alog(p[P_TONE])) + 0.3f)))));
    net_res(7, 0, pot(k_ifgt(p[P_MODE], 1.5f, k_par(r[M_R8], ((r[M_R9] + r[M_R24]) + 10.0f)), 1000000.0f)));
    net_res(15, 17, pot(k_ifgt(p[P_MODE], 1.5f, 1000000.0f, 0.002f)));
    net_res(7, 17, pot(k_ifgt(p[P_MODE], 1.5f, 0.002f, 1000000.0f)));
    net_bjtc(1, 13, 12, 14, 2e-11f, 5.0f);
    net_bjtc(1, 5, 4, 6, 2e-11f, 5.0f);
    net_bjtc(1, 10, 9, 11, 2e-11f, 5.0f);
    net_finish(&S.s[0], 3, 17, 1.0f, full, 0);

    /* 2: tone network or the boost's way out | nodes 1 IN 2 t2 3 t1 4 u 5 v 6 n 7 y 8 s 9 w 10 x 11 z 12 out 13 q 14 r */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 14);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, pot(k_ifgt(p[P_MODE], 1.5f, 1000000.0f, 0.002f)));
    net_cap(2, 3, r[M_C13]);
    net_res(3, 4, r[M_R19]);
    net_res(2, 4, r[M_R18]);
    net_res(4, 0, r[M_R20]);
    net_res(2, 5, r[M_R21]);
    net_res(5, 6, pot((r[M_PM] * k_lin(p[P_MIDS]))));
    net_cap(6, 0, r[M_C14]);
    net_cap(2, 7, r[M_C15]);
    net_res(7, 5, r[M_R22]);
    net_res(4, 8, pot(k_ifgt(p[P_MODE], 0.5f, 0.002f, 1000000.0f)));
    net_res(7, 8, pot(k_ifgt(p[P_MODE], 0.5f, 1000000.0f, 0.002f)));
    net_res(8, 9, pot((r[M_PT] * (1.0f - k_alog(p[P_TONE])))));
    net_cap(8, 9, r[M_C16]);
    net_res(9, 0, pot((r[M_PT] * k_alog(p[P_TONE]))));
    net_res(8, 10, r[M_R23]);
    net_res(10, 11, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(11, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_res(11, 12, r[M_R24]);
    net_res(1, 13, pot(k_ifgt(p[P_MODE], 1.5f, 0.002f, 1000000.0f)));
    net_res(13, 0, r[M_R8]);
    net_cap(13, 14, r[M_C5]);
    net_res(14, 12, r[M_R9]);
    net_res(12, 0, r[M_RL]);
    net_finish(&S.s[1], 0, 12, 2.0f * (k_ifgt(p[P_MODE], 1.5f, 0.35f, 1.0f)), full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 12, 6, newton0, (const uint32_t[]){ 3519, 3579, 4027, 3515, 3515, 3515 },
                         (const uint32_t[]){ 63, 63, 17, 63, 63, 63, 34, 63, 63, 12, 63, 63 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048 }, 63u, 3515u, 3515u, 63u, 1, 3);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0, 0, 0, 0, 0 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16 }, 0u, 31u, 31u, 0u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
