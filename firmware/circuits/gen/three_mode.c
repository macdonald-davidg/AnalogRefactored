/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Three Mode: written by firmware/circuits/kit.py from specs/three_mode.py; do not edit. */

#define PW 0.002f
#define N_VER 3
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_PD, M_PT, M_PV, M_NU, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* First */ 1.0f, 510.0f, 10.0f, 10.0f, 18.0f, 4.7f, 1.0f, 10.0f, 0.22f, 1.0f, 150.0f, 1.0f, 510.0f, 10.0f, 0.1f, 10.0f, 0.022f, 1.0f, 4.7e-05f, 0.068f, 0.22f, 0.22f, 0.01f, 1.0f, 0.1f, 1.0f, 10.0f, 500.0f, 20.0f, 100.0f, 1.0f, 8.0f },
    { /* MOSFET */ 1.0f, 510.0f, 10.0f, 10.0f, 18.0f, 4.7f, 1.0f, 10.0f, 0.22f, 1.0f, 150.0f, 1.0f, 510.0f, 10.0f, 0.1f, 10.0f, 0.022f, 1.0f, 4.7e-05f, 0.068f, 0.22f, 0.22f, 0.01f, 1.0f, 0.1f, 1.0f, 10.0f, 500.0f, 20.0f, 100.0f, 7.0f, 7.0f },
    { /* LED */ 1.0f, 510.0f, 10.0f, 10.0f, 18.0f, 4.7f, 1.0f, 10.0f, 0.22f, 1.0f, 150.0f, 1.0f, 510.0f, 10.0f, 0.1f, 10.0f, 0.022f, 1.0f, 4.7e-05f, 0.068f, 0.22f, 0.22f, 0.01f, 1.0f, 0.1f, 1.0f, 10.0f, 500.0f, 20.0f, 100.0f, 3.0f, 3.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f }, { 7e-06f, 1.8f } };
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
#define NK 14
enum { P_VOL, P_TONE, P_DRIVE, P_VERSION, P_MODE, P_K_NU, P_K_ND, P_K_R6, P_K_C5, P_K_C4, P_K_PD, P_K_C6, P_K_R11, P_SUPPLY };
#define NET_N 19
#define NET_M 7
#define NET_P 4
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
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CA }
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
    int ver = pick(p[P_VERSION], N_VER);
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_R6], 0.5f, 47.0f, 1.0f, &r[M_R6]);
    popt(p[P_K_C5], 1.0f, 1000.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_C4], 10.0f, 2000.0f, 1e-06f, &r[M_C4]);
    popt(p[P_K_PD], 50.0f, 2000.0f, 1.0f, &r[M_PD]);
    popt(p[P_K_C6], 10.0f, 1000.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C6], 10.0f, 1000.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_R11], 10.0f, 1000.0f, 1.0f, &r[M_R11]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    int n_NU = pick(p[P_K_NU], 8);
    const float *d_NU = dio[(n_NU ? n_NU : (int)r[M_NU]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;
    const float l_on = k_ifgt(p[P_MODE], 1.5f, 1e+30f, 1.0f);

    /* 1: buffer, clipping stage, tone stage | nodes 1 IN 2 a 3 b 4 VA 5 e 6 p 7 m 8 o 9 VB 10 g 11 y 12 z 13 o2 14 p2 15 w 16 m2 17 h */
    net_begin(2.0 * 44.1 * (1 << RT0), 17);
    net_in(1, 1.0f, 0.0f);
    net_rail(4, va, 1e-6f);
    net_rail(9, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C2]);
    net_res(2, 3, r[M_R1]);
    net_res(3, 9, r[M_R2]);
    net_bjta(1, 4, 3, 5, 2e-11f, 400.0f);
    net_res(5, 0, r[M_R3]);
    net_cap(5, 6, r[M_C3]);
    net_res(6, 9, r[M_R4]);
    net_cap(7, 8, r[M_C4]);
    net_cap(7, 10, r[M_C5]);
    net_res(10, 9, r[M_R6]);
    net_res(7, 11, r[M_R5]);
    net_res(11, 8, pot((r[M_PD] * k_alog(p[P_DRIVE]))));
    net_cap(11, 12, (r[M_C8] * k_ifgt(__builtin_fabsf((p[P_MODE] - 1.0f)), 0.5f, 0.0f, 1.0f)));
    net_res(12, 13, r[M_R11]);
    net_dio(CJ, 7, 8, k_max(d_NU[0] / l_on, 1e-30f), d_NU[1]);
    net_dio(CJ, 8, 7, k_max(d_ND[0] / l_on, 1e-30f), d_ND[1]);
    net_res(8, 14, r[M_R7]);
    net_cap(14, 0, r[M_C6]);
    net_res(14, 9, r[M_R8]);
    net_res(14, 15, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_res(15, 16, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(15, 17, r[M_R9]);
    net_cap(17, 0, r[M_C7]);
    net_res(16, 13, r[M_R10]);
    net_opamp(14, 16, 13);
    net_opsat(6, 7, 8, 9, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[0], 3, 13, 1.0f, full, 0);

    /* 2: volume and output buffer | nodes 1 IN 2 a 3 b 4 w 5 g 6 e 7 q 8 out */
    net_begin(2.0 * 44.1 * (1 << RT1), 8);
    net_in(1, 1.0f, v_VB);
    net_cap(1, 2, r[M_C9]);
    net_res(2, 3, r[M_R12]);
    net_res(3, 4, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_rail(4, v_VB, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_cap(4, 5, r[M_C10]);
    net_rail(5, v_VB, r[M_R13]);
    net_opamp(5, 6, 6);
    net_res(6, 0, r[M_R14]);
    net_res(6, 7, r[M_R15]);
    net_short(7, 8, r[M_C11] + r[M_C12]);
    net_res(8, 0, r[M_R16]);
    net_finish(&S.s[1], 0, 8, 4.5f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 7, 4, newton0, (const uint32_t[]){ 111, 126, 126, 126 },
                         (const uint32_t[]){ 1, 1, 15, 9, 15, 15, 15 },
                         (const uint32_t[]){ 1, 2, 126, 42, 126, 126, 126 }, 1u, 1u, 126u, 15u, 0, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0, 0 },
                         (const uint32_t[]){ 3, 3 }, 0u, 3u, 3u, 0u, 1, 0);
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
