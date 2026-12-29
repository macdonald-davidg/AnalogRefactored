/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Clear Blues: written by firmware/circuits/kit.py from specs/clear_blues.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_PD, M_PB, M_PT, M_PL, M_ND, M_NB, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1000.0f, 10.0f, 1.2f, 3.3f, 0.68f, 4.7f, 4.7f, 0.1f, 4.7e-05f, 0.0033f, 0.047f, 0.015f, 0.018f, 0.022f, 1.5f, 0.068f, 0.0001f, 1.5f, 1000.0f, 50.0f, 10.0f, 10.0f, 6.0f, 6.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define PEDAL_RATES
#ifndef RATE0
#define RATE0 1
#endif
#define RT0 (RATE0 < OS_LOG2 ? RATE0 : OS_LOG2)
#ifndef RATE1
#define RATE1 1
#endif
#define RT1 (RATE1 < OS_LOG2 ? RATE1 : OS_LOG2)
#ifndef RATE2
#define RATE2 0
#endif
#define RT2 (RATE2 < OS_LOG2 ? RATE2 : OS_LOG2)
#define NK 14
enum { P_DRIVE, P_BASS, P_TREBLE, P_VOL, P_EDGE, P_MID, P_K_ND, P_K_NB, P_K_R3, P_K_R4, P_K_C2, P_K_C9, P_K_C8, P_SUPPLY };
#define NET_N 9
#define NET_M 5
#define NET_P 2
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_TIGHT 1
#define COFFMAX 1
#define NET_OPSOFF
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CA, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[3]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 5, OS_LOG2 };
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
    popt(p[P_K_R3], 0.1f, 22.0f, 1.0f, &r[M_R3]);
    popt(p[P_K_R4], 0.1f, 47.0f, 1.0f, &r[M_R4]);
    popt(p[P_K_C2], 10.0f, 2000.0f, 1e-06f, &r[M_C2]);
    popt(p[P_K_C9], 1.0f, 470.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_C8], 0.01f, 10.0f, 1.0f, &r[M_C8]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_NB = pick(p[P_K_NB], 8);
    const float *d_NB = dio[(n_NB ? n_NB : (int)r[M_NB]) - 1];
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;
    const float l_ce = (r[M_C3] + k_ifgt(p[P_EDGE], 1.5f, r[M_C4], k_ifgt(p[P_EDGE], 0.5f, r[M_C5], 0.0f)));
    const float l_cm = (k_ifgt(p[P_MID], 1.5f, r[M_C6], 0.0f) + k_ifgt(__builtin_fabsf((p[P_MID] - 2.0f)), 0.5f, k_ifgt(p[P_MID], 0.5f, r[M_C7], 0.0f), 0.0f));

    /* 1: clipping stage | nodes 1 IN 2 p 3 m 4 o 5 VB 6 e 7 b 8 h */
    net_begin(2.0 * 44.1 * (1 << RT0), 8);
    net_in(1, 1.0f, 0.0f);
    net_rail(5, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 5, r[M_R1]);
    net_cap(3, 4, r[M_C2]);
    net_dio(CA, 3, 4, d_ND[0], d_ND[1]);
    net_res(3, 4, pot((r[M_R2] + (r[M_PD] * k_alog(p[P_DRIVE])))));
    net_res(3, 6, r[M_R3]);
    net_cap(6, 5, l_ce);
    net_res(3, 7, r[M_R4]);
    net_cap(7, 5, l_cm);
    net_res(7, 8, pot((r[M_PB] * k_alog((100.0f - p[P_BASS])))));
    net_cap(8, 5, r[M_C8]);
    net_opsat(2, 3, 4, 5, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[0], 1, 4, 1.0f, full, 0);

    /* 2: treble cut, second stage | nodes 1 IN 2 p 3 m 4 o 5 VB */
    net_begin(2.0 * 44.1 * (1 << RT1), 5);
    net_in(1, 1.0f, v_VB);
    net_rail(5, v_VB, 1e-6f);
    net_res(1, 2, pot((r[M_R5] + (r[M_PT] * k_alog((100.0f - p[P_TREBLE]))))));
    net_cap(2, 0, r[M_C9]);
    net_dio(CA, 3, 4, d_NB[0], d_NB[1]);
    net_cap(3, 4, r[M_C10]);
    net_res(3, 4, r[M_R6]);
    net_res(3, 5, r[M_R7]);
    net_opsat(2, 3, 4, 5, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[1], 1, 4, 1.0f, full, 0);

    /* 3: volume | nodes 1 IN 2 a 3 w */
    net_begin(2.0 * 44.1 * (1 << RT2), 3);
    net_in(1, 1.0f, v_VB);
    net_cap(1, 2, r[M_C11]);
    net_res(2, 3, pot((r[M_PL] * (1.0f - k_alog(p[P_VOL])))));
    net_res(3, 0, pot((r[M_PL] * k_alog(p[P_VOL]))));
    net_finish(&S.s[2], 0, 3, 1.2f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 2, newton0, (const uint32_t[]){ 31, 31 },
                         (const uint32_t[]){ 0, 3, 2, 2, 2 },
                         (const uint32_t[]){ 1, 31, 29, 29, 29 }, 3u, 31u, 31u, 3u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 2, newton0, (const uint32_t[]){ 3, 3 },
                         (const uint32_t[]){ 0, 3 },
                         (const uint32_t[]){ 1, 3 }, 3u, 3u, 3u, 3u, 1, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 1, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 1 }, 0u, 1u, 1u, 0u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    rate(x, n, 0, RT0);
    run0(&S.s[0], x, n << RT0);
    rate(x, n, RT0, RT1);
    run1(&S.s[1], x, n << RT1);
    rate(x, n, RT1, RT2);
    run2(&S.s[2], x, n << RT2);
    rate(x, n, RT2, 0);
}
