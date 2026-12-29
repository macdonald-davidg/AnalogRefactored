/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Twin Boost: written by firmware/circuits/kit.py from specs/twin_boost.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_C1, M_C2, M_C3, M_C4, M_PG, M_PV, M_BM, M_VT, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10000.0f, 10000.0f, 5.1f, 100.0f, 10000.0f, 10000.0f, 5.1f, 0.1f, 10.0f, 0.1f, 10.0f, 5.0f, 50.0f, 60.0f, 1.9f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define PEDAL_RATES
#ifndef RATE0
#define RATE0 1
#endif
#define RT0 (RATE0 < OS_LOG2 ? RATE0 : OS_LOG2)
#ifndef RATE1
#define RATE1 0
#endif
#define RT1 (RATE1 < OS_LOG2 ? RATE1 : OS_LOG2)
#define NK 10
enum { P_GAIN, P_VOL, P_SECOND, P_GAINB, P_K_C1, P_K_C3, P_K_R3, P_K_PG, P_K_VT, P_SUPPLY };
#define NET_N 6
#define NET_M 2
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
#define CFTOL 0.005f
#endif
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CF, CF }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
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
    popt(p[P_K_C3], 1.0f, 470.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_R3], 1.0f, 47.0f, 1.0f, &r[M_R3]);
    popt(p[P_K_R3], 1.0f, 47.0f, 1.0f, &r[M_R7]);
    popt(p[P_K_PG], 0.5f, 50.0f, 1.0f, &r[M_PG]);
    popt(p[P_K_VT], 0.8f, 3.5f, 1.0f, &r[M_VT]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: first MOSFET | nodes 1 IN 2 g 3 d 4 s 5 q */
    net_begin(2.0 * 44.1 * (1 << RT0), 5);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 0, r[M_R1]);
    net_res(2, 3, r[M_R2]);
    net_fet(1, 3, 2, 4, r[M_BM], r[M_VT]);
    net_rail(3, va, r[M_R3]);
    net_res(4, 0, pot((r[M_PG] * k_alog((100.0f - p[P_GAIN])))));
    net_short(3, 5, r[M_C2]);
    net_res(5, 0, r[M_R4]);
    net_res(5, 0, pot(k_ifgt(p[P_SECOND], 0.5f, 1000000.0f, r[M_PV])));
    net_finish(&S.s[0], 2, 5, 1.0f, full, 0);

    /* 2: second MOSFET, volume | nodes 1 IN 2 g 3 d 4 s 5 v 6 w */
    net_begin(2.0 * 44.1 * (1 << RT1), 6);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C3]);
    net_res(2, 0, r[M_R5]);
    net_res(2, 3, r[M_R6]);
    net_fet(1, 3, 2, 4, r[M_BM], r[M_VT]);
    net_rail(3, va, r[M_R7]);
    net_res(4, 0, pot((r[M_PG] * k_alog((100.0f - p[P_GAINB])))));
    net_cap(3, 5, (r[M_C4] * k_ifgt(p[P_SECOND], 0.5f, 1.0f, 0.0f)));
    net_res(1, 5, pot(k_ifgt(p[P_SECOND], 0.5f, 10000000.0f, 0.01f)));
    net_res(5, 6, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_res(6, 0, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_finish(&S.s[1], 2, 6, 0.5f, full, 0);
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
        x[i] = net_fstep(c, x[i], 2, 2, newton0, (const uint32_t[]){ 3, 3 },
                         (const uint32_t[]){ 3, 3 },
                         (const uint32_t[]){ 1, 2 }, 3u, 3u, 3u, 3u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    rate(x, n, 0, RT0);
    run0(&S.s[0], x, n << RT0);
    rate(x, n, RT0, RT1);
    run1(&S.s[1], x, n << RT1);
    rate(x, n, RT1, 0);
}
