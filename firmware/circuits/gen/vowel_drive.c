/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Vowel Drive: written by firmware/circuits/kit.py from specs/vowel_drive.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_PD, M_PQ, M_PV, M_JB, M_JV, M_ND, M_H, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 10000.0f, 3.3f, 15.0f, 300.0f, 0.22f, 5.1f, 2000.0f, 100.0f, 22.0f, 300.0f, 100.0f, 10.0f, 5.1f, 1000.0f, 0.001f, 10.0f, 0.022f, 0.022f, 10.0f, 0.1f, 10.0f, 0.1f, 0.1f, 50.0f, 50.0f, 50.0f, 0.5f, -3.5f, 1.0f, 400.0f },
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
#define NK 10
enum { P_VOL, P_EQ, P_DIST, P_K_ND, P_K_C1, P_K_C3, P_K_R5, P_K_R8, P_K_C6, P_SUPPLY };
#define NET_N 14
#define NET_M 6
#define NET_P 3
#define NET_S 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_OPSOFF
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 3
#define CMASK { { 3, 3, 3 }, { 0, 2, 0 }, { 3, 3, 3 } }
#define CTYPE { CF, CF, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 2
#define CMASK { { 3, 0 }, { 3, 3 } }
#define CTYPE { CA, CA }
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[3]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 6, OS_LOG2 };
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
    popt(p[P_K_C3], 1.0f, 220.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C3], 1.0f, 220.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_R5], 20.0f, 1000.0f, 1.0f, &r[M_R5]);
    popt(p[P_K_R8], 22.0f, 2000.0f, 1.0f, &r[M_R8]);
    popt(p[P_K_C6], 1.0f, 1000.0f, 0.001f, &r[M_C6]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: JFET follower, resonant filter, Distortion | nodes 1 IN 2 a 3 g 4 VA 5 s 6 t 7 x 8 m 9 o 10 VB 11 p 12 w 13 z */
    net_begin(2.0 * 44.1 * (1 << RT0), 13);
    net_in(1, 1.0f, 0.0f);
    net_rail(4, va, 1e-6f);
    net_rail(10, v_VB, 1e-6f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 0, r[M_R2]);
    net_fet(1, 4, 3, 5, r[M_JB], r[M_JV]);
    net_res(5, 0, r[M_R3]);
    net_cap(5, 6, r[M_C2]);
    net_res(6, 7, r[M_R4]);
    net_res(7, 0, pot(((r[M_PQ] * k_alog((100.0f - p[P_EQ]))) + r[M_R6])));
    net_cap(7, 8, r[M_C3]);
    net_cap(7, 9, r[M_C4]);
    net_res(8, 9, r[M_R5]);
    net_cap(9, 11, r[M_C5]);
    net_res(11, 12, pot((r[M_PD] * (1.0f - k_rlog(p[P_DIST])))));
    net_res(12, 0, pot((r[M_PD] * k_rlog(p[P_DIST]))));
    net_cap(12, 13, r[M_C6]);
    net_res(13, 0, r[M_R7]);
    net_opsat(10, 8, 9, 10, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[0], 2, 12, 1.0f, full, 0);

    /* 2: op-amp, diodes, Volume | nodes 1 IN 2 a 3 m 4 VB 5 o 6 b 7 d 8 v 9 z */
    net_begin(2.0 * 44.1 * (1 << RT1), 9);
    net_in(1, 1.0f, 0.0f);
    net_rail(4, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C6]);
    net_res(2, 3, r[M_R7]);
    net_opsat(4, 3, 5, 4, k_max(0.5f * va - 1.2f, 0.5f));
    net_res(3, 5, r[M_R8]);
    net_short(5, 6, r[M_C7]);
    net_res(6, 7, r[M_R10]);
    net_dio(CA, 7, 0, d_ND[0], d_ND[1]);
    net_res(7, 8, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(8, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_cap(8, 9, r[M_C8]);
    net_res(9, 0, 65.0f);
    net_finish(&S.s[1], 2, 8, 1.0f, full, 0);

    /* 3: output transistor | nodes 1 IN 2 b 3 c 4 e 5 out */
    net_begin(2.0 * 44.1 * (1 << RT2), 5);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C8]);
    net_rail(2, va, r[M_R11]);
    net_res(2, 0, r[M_R12]);
    net_rail(3, va, r[M_R13]);
    net_res(4, 0, r[M_R14]);
    net_bjta(1, 3, 2, 4, 2e-11f, r[M_H]);
    net_short(3, 5, r[M_C9]);
    net_res(5, 0, r[M_R15]);
    net_bjtc(1, 3, 2, 4, 2e-11f, 5.0f);
    net_finish(&S.s[2], 1, 5, 2.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 3, newton0, (const uint32_t[]){ 15, 1, 14 },
                         (const uint32_t[]){ 0, 7, 7, 7, 7, 7 },
                         (const uint32_t[]){ 1, 14, 14, 14, 62, 62 }, 3u, 1u, 62u, 7u, 0, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 2, newton1, (const uint32_t[]){ 1, 3 },
                         (const uint32_t[]){ 1, 3 },
                         (const uint32_t[]){ 1, 3 }, 3u, 3u, 3u, 3u, 1, 0);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 1, 2, newton2, (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1 }, 3u, 1u, 0u, 3u, 0, 1);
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
