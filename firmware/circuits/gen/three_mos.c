/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Three MOS: written by firmware/circuits/kit.py from specs/three_mos.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_CS, M_C10, M_C11, M_C12, M_C13, M_PG, M_PT, M_PV, M_BM, M_VT, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1000.0f, 1000.0f, 5.1f, 470.0f, 1000.0f, 1000.0f, 0.18f, 5.1f, 1000.0f, 1000.0f, 5.1f, 0.33f, 0.39f, 47.0f, 82.0f, 10.0f, 10.0f, 0.1f, 0.022f, 0.00047f, 0.022f, 0.056f, 0.047f, 0.82f, 0.022f, 0.1f, 0.002f, 0.002f, 5.0f, 100.0f, 100.0f, 60.0f, 1.9f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 13
enum { P_VOL, P_TONE, P_DRIVE, P_HI, P_SUB, P_K_C1, P_K_C3, P_K_C4, P_K_C5, P_K_C10, P_K_C11, P_K_C12, P_SUPPLY };
#define NET_N 11
#define NET_M 6
#define NET_P 2
#define NET_S 1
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
#define NET_CALL INL
#ifndef CTOL
#define CTOL 0.15f
#endif
#ifndef CFTOL
#define CFTOL 0.01f
#endif
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CF, CF }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[3]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 1, OS_LOG2 };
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
    popt(p[P_K_C1], 1.0f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C3], 50.0f, 10000.0f, 1e-06f, &r[M_C3]);
    popt(p[P_K_C4], 1.0f, 220.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C5], 5.0f, 1000.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_C10], 1.0f, 220.0f, 0.001f, &r[M_C10]);
    popt(p[P_K_C11], 1.0f, 470.0f, 0.001f, &r[M_C11]);
    popt(p[P_K_C12], 0.1f, 47.0f, 0.001f, &r[M_C12]);
    popt(p[P_K_C12], 0.1f, 47.0f, 0.001f, &r[M_C13]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: first MOSFET | nodes 1 IN 2 g 3 d 4 s 5 h */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 0, r[M_R1]);
    net_res(2, 3, r[M_R2]);
    net_fet(1, 3, 2, 4, r[M_BM], r[M_VT]);
    net_rail(3, va, r[M_R3]);
    net_res(4, 0, pot((r[M_PG] * k_alog((100.0f - p[P_DRIVE])))));
    net_short(3, 5, r[M_C2]);
    net_res(5, 0, 1000.0f);
    net_finish(&S.s[0], 2, 3, 1.0f, full, 0);

    /* 2: second MOSFET | nodes 1 IN 2 a 3 g 4 d 5 s 6 h */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, 3.0f);
    net_cap(1, 2, r[M_C2]);
    net_cap(2, 3, r[M_C3]);
    net_res(2, 3, r[M_R4]);
    net_res(3, 0, r[M_R5]);
    net_res(3, 4, r[M_R6]);
    net_fet(1, 4, 3, 5, r[M_BM], r[M_VT]);
    net_rail(4, va, r[M_R8]);
    net_res(5, 0, r[M_R7]);
    net_cap(4, 6, r[M_C4]);
    net_res(6, 0, 500.0f);
    net_finish(&S.s[1], 2, 4, 1.0f, full, 0);

    /* 3: third MOSFET, tone, filter, volume | nodes 1 IN 2 g 3 d 4 s 5 x 6 a 7 b 8 t 9 u 10 v 11 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 11);
    net_in(1, 1.0f, 3.0f);
    net_cap(1, 2, r[M_C4]);
    net_res(2, 0, r[M_R9]);
    net_res(2, 3, r[M_R10]);
    net_fet(1, 3, 2, 4, r[M_BM], r[M_VT]);
    net_rail(3, va, r[M_R11]);
    net_res(4, 0, pot(k_par(r[M_R12], k_ifgt(p[P_HI], 0.5f, r[M_R13], 0.0f))));
    net_cap(3, 5, (r[M_C5] + k_ifgt(p[P_SUB], 1.5f, r[M_CS], k_ifgt(p[P_SUB], 0.5f, r[M_C6], 0.0f))));
    net_res(5, 6, r[M_R14]);
    net_cap(6, 0, r[M_C10]);
    net_cap(5, 7, r[M_C11]);
    net_res(7, 0, r[M_R15]);
    net_res(6, 8, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_res(8, 7, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(8, 9, r[M_R16]);
    net_cap(9, 0, r[M_C12]);
    net_res(9, 10, r[M_R17]);
    net_cap(10, 0, r[M_C13]);
    net_res(10, 11, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_res(11, 0, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_finish(&S.s[2], 2, 11, 0.25f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 1, 2, newton0, (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1 }, 3u, 1u, 1u, 3u, 1, 0);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 2, newton0, (const uint32_t[]){ 7, 7 },
                         (const uint32_t[]){ 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4 }, 3u, 7u, 7u, 3u, 1, 0);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 2, newton0, (const uint32_t[]){ 63, 63 },
                         (const uint32_t[]){ 3, 3, 3, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32 }, 3u, 63u, 63u, 3u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
}
