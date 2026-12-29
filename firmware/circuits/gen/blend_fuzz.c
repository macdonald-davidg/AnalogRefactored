/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Blend Fuzz: written by firmware/circuits/kit.py from specs/blend_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R27, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_PS, M_PT, M_PL, M_PB, M_ND, M_NE, M_H, M_RL, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 15.0f, 150.0f, 560.0f, 47.0f, 1.5f, 120.0f, 10.0f, 0.68f, 220.0f, 150.0f, 8.2f, 8.2f, 27.0f, 27.0f, 100.0f, 10.0f, 0.82f, 27.0f, 3.9f, 47.0f, 100.0f, 10.0f, 150.0f, 18.0f, 3.9f, 0.82f, 10.0f, 0.1f, 0.05f, 10.0f, 0.1f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 0.003f, 0.1f, 10.0f, 0.001f, 10.0f, 10.0f, 0.1f, 10.0f, 25.0f, 50.0f, 100.0f, 2.0f, 2.0f, 400.0f, 1000.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 14
enum { P_VOL, P_TONE, P_SUS, P_BLEND, P_BOOST, P_K_ND, P_K_NE, P_K_C1, P_K_C4, P_K_R15, P_K_C10, P_K_C11, P_K_H, P_SUPPLY };
#define NET_N 27
#define NET_M 12
#define NET_P 8
#define NET_S 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#ifndef NET_EXTRA
#define NET_EXTRA 400
#endif
#ifndef NET_LAST
#define NET_LAST 150
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_CALL static __attribute__((noinline))
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 3
#define CMASK { { 3, 3, 3 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 8
#define CMASK { { 3, 0, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 2, 2, 3, 3 }, { 3, 3, 3, 3, 2, 2, 3, 3 }, { 0, 3, 3, 3, 2, 2, 2, 3 }, { 3, 0, 2, 3, 3, 3, 3, 3 }, { 3, 0, 2, 3, 3, 3, 3, 3 }, { 3, 3, 2, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CA, CJ, CJ, CJ }
#define CIDLE 2
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 3, OS_LOG2 };
static void design(const float *p, int full);
static void run(float *x, int n);
#include "../../effects/sdk/pedal.h"

#pragma GCC push_options
#pragma GCC optimize("Os")
static void design(const float *p, int full)
{
    float r[M_N], va = 9.0f;
    int ver = 0;
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_C1], 1.0f, 1000.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C4], 1.0f, 1000.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_R15], 20.0f, 1000.0f, 1.0f, &r[M_R15]);
    popt(p[P_K_C10], 0.1f, 47.0f, 0.001f, &r[M_C10]);
    popt(p[P_K_C11], 1.0f, 1000.0f, 0.001f, &r[M_C11]);
    popt(p[P_K_H], 50.0f, 900.0f, 1.0f, &r[M_H]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    int n_NE = pick(p[P_K_NE], 8);
    const float *d_NE = dio[(n_NE ? n_NE : (int)r[M_NE]) - 1];
    va -= 0.0f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: input transistors | nodes 1 IN 2 a 3 b 4 f 5 c 6 e 7 VA 8 e2 9 s */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, 0.0f);
    net_rail(7, va, 1e-6f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 0, r[M_R2]);
    net_res(3, 4, r[M_R3]);
    net_res(7, 5, r[M_R4]);
    net_res(6, 0, r[M_R5]);
    net_bjta(1, 5, 3, 6, 2e-11f, r[M_H]);
    net_bjta(1, 7, 5, 8, 2e-11f, r[M_H]);
    net_res(8, 4, r[M_R6]);
    net_cap(4, 0, r[M_C2]);
    net_res(8, 0, r[M_R7]);
    net_cap(8, 9, r[M_C3]);
    net_res(9, 0, r[M_PS] + r[M_R8]);
    net_bjtc(1, 5, 3, 6, 2e-11f, 5.0f);
    net_finish(&S.s[0], 2, 9, 1.0f, full, 0);

    /* 2: Sustain, splitter, two diodes, clipper, tone control or Boost, Level, last transistor, Blend | nodes 1 IN 2 w0 3 k 4 b3 5 c3 6 e3 7 p 8 q 9 j 10 c4 11 e4 12 d 13 t 14 h 15 w 16 l 17 g 18 y 19 v 20 x 21 b5 22 m 23 c5 24 e5 25 u 26 i 27 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 27);
    net_in(1, 1.0f, va * 0.5f);
    net_res(1, 2, pot((r[M_PS] * (1.0f - k_alog(p[P_SUS])))));
    net_res(2, 3, pot((r[M_PS] * k_alog(p[P_SUS]))));
    net_res(3, 0, r[M_R8]);
    net_cap(2, 4, r[M_C4]);
    net_rail(4, va, r[M_R9]);
    net_res(4, 0, r[M_R10]);
    net_rail(5, va, r[M_R11]);
    net_res(6, 0, r[M_R12]);
    net_bjta(1, 5, 4, 6, 2e-11f, r[M_H]);
    net_cap(5, 7, r[M_C5]);
    net_res(7, 0, r[M_R13]);
    net_cap(6, 8, r[M_C6]);
    net_res(8, 0, r[M_R14]);
    net_rail(9, va, r[M_R15]);
    net_dio(CJ, 9, 7, d_ND[0], d_ND[1]);
    net_dio(CJ, 9, 8, d_ND[0], d_ND[1]);
    net_rail(10, va, r[M_R16]);
    net_res(11, 0, r[M_R17]);
    net_cap(11, 0, r[M_C7]);
    net_bjta(1, 10, 9, 11, 2e-11f, r[M_H]);
    net_cap(10, 12, r[M_C8]);
    net_dio(CA, 12, 0, d_NE[0], d_NE[1]);
    net_short(12, 13, r[M_C9]);
    net_cap(13, 14, r[M_C10]);
    net_res(14, 15, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(15, 16, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_res(16, 17, r[M_R19]);
    net_res(13, 17, r[M_R18]);
    net_cap(17, 0, r[M_C11]);
    net_res(13, 18, pot(k_ifgt(p[P_BOOST], 0.5f, r[M_R20], 100000000.0f)));
    net_res(15, 18, pot(k_ifgt(p[P_BOOST], 0.5f, r[M_R21], 10.0f)));
    net_res(18, 19, pot((r[M_PL] * (1.0f - k_alog(p[P_VOL])))));
    net_res(19, 0, pot((r[M_PL] * k_alog(p[P_VOL]))));
    net_cap(19, 20, r[M_C12]);
    net_res(20, 21, r[M_R22]);
    net_rail(21, va, r[M_R23]);
    net_res(21, 0, r[M_R24]);
    net_res(21, 22, r[M_R25]);
    net_cap(22, 23, r[M_C13]);
    net_rail(23, va, r[M_R27]);
    net_res(24, 0, r[M_R26]);
    net_cap(24, 0, r[M_C14]);
    net_bjta(1, 23, 21, 24, 2e-11f, r[M_H]);
    net_cap(23, 25, r[M_C15]);
    net_res(25, 26, pot((r[M_PB] * (1.0f - k_lin(p[P_BLEND])))));
    net_res(26, 3, pot((r[M_PB] * k_lin(p[P_BLEND]))));
    net_cap(26, 27, r[M_C16]);
    net_res(27, 0, r[M_RL]);
    net_bjtc(1, 5, 4, 6, 2e-11f, 5.0f);
    net_bjtc(1, 10, 9, 11, 2e-11f, 5.0f);
    net_finish(&S.s[1], 6, 27, 1.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 3, newton0, (const uint32_t[]){ 7, 7, 7 },
                         (const uint32_t[]){ 7, 7, 7 },
                         (const uint32_t[]){ 1, 2, 4 }, 7u, 7u, 7u, 7u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 12, 8, newton1, (const uint32_t[]){ 3573, 2, 4, 8, 3569, 4081, 3571, 3569 },
                         (const uint32_t[]){ 249, 67, 69, 136, 249, 249, 249, 249, 249, 32, 249, 249 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048 }, 241u, 3569u, 3569u, 249u, 1, 2);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
