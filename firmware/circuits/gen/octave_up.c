/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Octave Up: written by firmware/circuits/kit.py from specs/octave_up.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R18, M_R19, M_R20, M_R21, M_C1, M_C2, M_C3, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C13, M_C14, M_PD, M_PT, M_PO, M_PV, M_H, M_RB, M_ND, M_RS, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 820.0f, 180.0f, 680.0f, 100.0f, 39.0f, 0.22f, 0.1f, 47.0f, 39.0f, 470.0f, 270.0f, 10.0f, 10.0f, 2200.0f, 820.0f, 1000.0f, 1000.0f, 10.0f, 150.0f, 0.01f, 0.00047f, 22.0f, 0.1f, 22.0f, 22.0f, 0.01f, 0.1f, 22.0f, 22.0f, 0.1f, 0.1f, 10.0f, 50.0f, 100.0f, 100.0f, 200.0f, 220.0f, 1.0f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 13
enum { P_VOL, P_TONE, P_DRIVE, P_OCT, P_TRIM, P_K_ND, P_K_C1, P_K_C2, P_K_C8, P_K_C5, P_K_H, P_K_RS, P_SUPPLY };
#define NET_N 16
#define NET_M 6
#define NET_P 7
#define NET_S 2
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 7
#define CMASK { { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 0, 3, 3, 3, 3, 3, 3 }, { 0, 0, 3, 3, 2, 3, 3 }, { 0, 3, 3, 2, 3, 3, 2 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ, CJ, CJ }
#define CIDLE 3
#define CMID 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 5
#define CMASK { { 3, 3, 0, 3, 3 }, { 3, 3, 0, 2, 3 }, { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CJ }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[3]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 6, OS_LOG2 };
static void design(const float *p, int full);
static void run(float *x, int n);
#define PEDAL_LOW
static void run_low(float *x, int n);
#include "../../effects/sdk/pedal.h"

#pragma GCC push_options
#pragma GCC optimize("Os")
static void design(const float *p, int full)
{
    float r[M_N], va = 9.0f;
    int ver = 0;
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_C1], 1.0f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C2]);
    popt(p[P_K_C8], 0.5f, 100.0f, 0.001f, &r[M_C8]);
    popt(p[P_K_C5], 1.0f, 1000.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_H], 50.0f, 900.0f, 1.0f, &r[M_H]);
    popt(p[P_K_RS], 0.1f, 50.0f, 1.0f, &r[M_RS]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: PNP and Darlington amplifier, Tone | nodes 1 IN 2 i 3 b 4 q 5 e 6 k 7 c2 8 j 9 c1 10 e2 11 t 12 u 13 b3 14 VA 15 z 16 d2 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 16);
    net_in(1, 1.0f, 0.0f);
    net_rail(14, va, 1e-6f);
    net_res(1, 2, r[M_RS]);
    net_cap(2, 3, r[M_C1]);
    net_res(14, 4, r[M_R2]);
    net_short(4, 0, r[M_C3]);
    net_res(4, 3, r[M_R1]);
    net_res(3, 0, r[M_R3]);
    net_cap(3, 0, r[M_C2]);
    net_res(5, 6, r[M_R7]);
    net_res(6, 7, r[M_R9]);
    net_cap(6, 8, r[M_C6]);
    net_res(8, 0, pot((r[M_R8] + (r[M_PD] * k_alog((100.0f - p[P_DRIVE]))))));
    net_res(9, 0, r[M_R4]);
    net_res(14, 7, r[M_R10]);
    net_res(10, 0, r[M_R6]);
    net_cap(10, 0, r[M_C5]);
    net_short(7, 11, r[M_C7]);
    net_res(11, 12, pot((r[M_PT] * k_alog((100.0f - p[P_TONE])))));
    net_cap(12, 0, r[M_C8]);
    net_cap(12, 13, r[M_C9]);
    net_res(14, 13, r[M_R11]);
    net_res(13, 0, pot((r[M_R12] + (r[M_PO] * (1.0f - k_lin(p[P_TRIM]))))));
    net_bjta(1, 14, 13, 15, 2e-11f, r[M_H] * 50.0f);
    net_res(15, 0, r[M_R14]);
    net_bjta(-1, 9, 3, 5, 2e-11f, r[M_H]);
    net_bjta(1, 7, 9, 16, 2e-11f, r[M_H]);
    net_bjta(1, 7, 16, 10, 2e-11f, r[M_H]);
    net_res(16, 10, r[M_RB]);
    net_bjtc(-1, 9, 3, 5, 2e-11f, 5.0f);
    net_bjtc(1, 7, 9, 16, 2e-11f, 5.0f);
    net_bjtc(1, 7, 16, 10, 2e-11f, 5.0f);
    net_finish(&S.s[0], 4, 13, 1.0f, full, 0);

    /* 2: phase splitter, two diodes, Volume | nodes 1 IN 2 c 3 d 4 e 5 x 6 y 7 w 8 z 9 v 10 b */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, va * 0.44f);
    net_bjta(1, 2, 1, 3, 2e-11f, r[M_H]);
    net_bjta(1, 2, 3, 4, 2e-11f, r[M_H]);
    net_res(3, 4, r[M_RB]);
    net_rail(2, va, r[M_R13]);
    net_res(4, 0, r[M_R14]);
    net_res(2, 5, r[M_R15]);
    net_cap(2, 5, r[M_C10]);
    net_res(4, 6, r[M_R16]);
    net_cap(4, 6, r[M_C11]);
    net_dio(CJ, 5, 7, d_ND[0], d_ND[1]);
    net_dio(CJ, 6, 8, d_ND[0], d_ND[1]);
    net_res(5, 8, pot(k_ifgt(p[P_OCT], 0.5f, 1000000.0f, 0.002f)));
    net_res(8, 7, pot(k_ifgt(p[P_OCT], 0.5f, 0.002f, 1000000.0f)));
    net_res(7, 9, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(9, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_short(9, 10, r[M_C13]);
    net_res(10, 0, k_par(r[M_R18], r[M_R19]));
    net_bjtc(1, 2, 3, 4, 2e-11f, 5.0f);
    const float g1[] = { 0.47f, 0.6f, 0.3f, 0.3f, ((-0.29f) * va) };
    net_finish(&S.s[1], 4, 9, 1.0f, full, g1);

    /* 3: output follower | nodes 1 IN 2 b 3 VA 4 e 5 out */
    net_begin(2.0 * 44.1, 5);
    net_in(1, 1.0f, 0.0f);
    net_rail(3, va, 1e-6f);
    net_cap(1, 2, r[M_C13]);
    net_res(3, 2, r[M_R18]);
    net_res(2, 0, r[M_R19]);
    net_bjta(1, 3, 2, 4, 2e-11f, r[M_H] * r[M_H]);
    net_res(4, 0, r[M_R20]);
    net_cap(4, 5, r[M_C14]);
    net_res(5, 0, r[M_R21]);
    net_finish(&S.s[2], 1, 5, 3.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 7, newton0, (const uint32_t[]){ 52, 55, 8, 0, 3, 52, 60 },
                         (const uint32_t[]){ 18, 18, 127, 108, 127, 127 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32 }, 18u, 3u, 52u, 127u, 0, 3);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 5, newton1, (const uint32_t[]){ 0, 0, 1, 3, 1 },
                         (const uint32_t[]){ 31, 8 },
                         (const uint32_t[]){ 1, 2 }, 1u, 0u, 1u, 31u, 0, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 1, newton2, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 1, 2 }, 1u, 1u, 2u, 1u, 0, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}

static void run_low(float *x, int n)
{
    run2(&S.s[2], x, n);
}
