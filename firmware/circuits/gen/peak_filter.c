/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Peak Filter: written by firmware/circuits/kit.py from specs/peak_filter.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_PB, M_PF, M_PG, M_PV, M_JB, M_JV, M_RL, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1.0f, 10000.0f, 22.0f, 22.0f, 27.0f, 5.1f, 10.0f, 20.0f, 0.51f, 100.0f, 2.2f, 1.0f, 1.0f, 0.0022f, 1.0f, 0.047f, 10.0f, 0.047f, 10.0f, 10.0f, 10.0f, 0.1f, 5.0f, 50.0f, 50.0f, 50.0f, 0.5f, -3.5f, 1000.0f },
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
enum { P_FREQ, P_SHARP, P_GAIN, P_VOL, P_K_C1, P_K_C3, P_K_R5, P_K_R6, P_K_C8, P_SUPPLY };
#define NET_N 20
#define NET_M 7
#define NET_P 5
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
#define NET_OPSOFF
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 5
#define CMASK { { 3, 3, 3, 0, 0 }, { 0, 2, 0, 0, 0 }, { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 } }
#define CTYPE { CF, CF, CA, CA, CA }
#define CIDLE 3
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 7, OS_LOG2 };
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
    popt(p[P_K_C1], 0.1f, 47.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C3], 5.0f, 470.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C3], 5.0f, 470.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_R5], 1.0f, 100.0f, 1.0f, &r[M_R5]);
    popt(p[P_K_R6], 1.0f, 100.0f, 1.0f, &r[M_R6]);
    popt(p[P_K_C8], 0.1f, 47.0f, 1.0f, &r[M_C8]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: JFET follower, state-variable filter | nodes 1 IN 2 a 3 g 4 VA 5 s 6 d 7 m 8 VB 9 y 10 w 11 k 12 n 13 q 14 r 15 v 16 f 17 z */
    net_begin(2.0 * 44.1 * (1 << RT0), 17);
    net_in(1, 1.0f, 0.0f);
    net_rail(4, va, 1e-6f);
    net_rail(8, v_VB, 1e-6f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 0, r[M_R2]);
    net_fet(1, 4, 3, 5, r[M_JB], r[M_JV]);
    net_res(5, 0, r[M_R3]);
    net_res(5, 6, r[M_R4]);
    net_cap(6, 7, r[M_C2]);
    net_cap(7, 9, r[M_C3]);
    net_res(7, 9, r[M_R5]);
    net_res(7, 10, r[M_R6]);
    net_res(9, 10, pot((r[M_PB] * k_lin(p[P_SHARP]))));
    net_res(10, 11, pot((r[M_PB] * (1.0f - k_lin(p[P_SHARP])))));
    net_cap(11, 0, r[M_C4]);
    net_res(9, 12, r[M_R7]);
    net_cap(12, 13, r[M_C5]);
    net_res(13, 14, r[M_R8]);
    net_res(14, 16, pot(((r[M_PF] * k_alog(p[P_FREQ])) + r[M_R9])));
    net_cap(16, 17, r[M_C6]);
    net_cap(15, 17, r[M_C7]);
    net_res(17, 0, r[M_R10]);
    net_res(15, 7, r[M_R11]);
    net_opsat(8, 7, 9, 8, k_max(0.5f * va - 1.2f, 0.5f));
    net_opsat(8, 12, 13, 8, k_max(0.5f * va - 1.2f, 0.5f));
    net_opsat(8, 14, 15, 8, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[0], 2, 9, 1.0f, full, 0);

    /* 2: Gain, Volume | nodes 1 IN 2 m 3 o 4 VB 5 k 6 p 7 q 8 out */
    net_begin(2.0 * 44.1 * (1 << RT1), 8);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_res(2, 3, pot((r[M_PG] * k_alog(p[P_GAIN]))));
    net_res(2, 5, r[M_R12]);
    net_cap(5, 0, r[M_C8]);
    net_res(3, 6, r[M_R13]);
    net_cap(6, 7, r[M_C9]);
    net_res(7, 8, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(8, 0, pot(k_par((r[M_PV] * k_alog(p[P_VOL])), r[M_RL])));
    net_opsat(1, 2, 3, 4, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[1], 0, 8, 3.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 7, 5, newton0, (const uint32_t[]){ 3, 1, 126, 126, 126 },
                         (const uint32_t[]){ 0, 7, 31, 31, 31, 31, 31 },
                         (const uint32_t[]){ 1, 2, 126, 126, 126, 126, 126 }, 3u, 1u, 126u, 31u, 0, 3);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 1, newton1, (const uint32_t[]){ 1 },
                         (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 1, 3 }, 1u, 3u, 3u, 1u, 1, 1);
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
