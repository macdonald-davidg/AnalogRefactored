/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* MOS Drive: written by firmware/circuits/kit.py from specs/mos_drive.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_C1, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_PD, M_PM, M_PB, M_PT, M_PL, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1.0f, 510.0f, 9.1f, 22.0f, 10.0f, 0.22f, 1000.0f, 2.7f, 47.0f, 10.0f, 1000.0f, 10.0f, 47.0f, 1.0f, 510.0f, 10.0f, 0.47f, 100.0f, 0.022f, 1.0f, 5.1e-05f, 0.22f, 0.068f, 0.033f, 0.015f, 0.00033f, 1.0f, 0.001f, 1.0f, 0.1f, 1.0f, 500.0f, 50.0f, 250.0f, 250.0f, 100.0f, 6.0f },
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
#define NK 13
enum { P_DIST, P_TREBLE, P_MID, P_BASS, P_LEVEL, P_K_ND, P_K_R8, P_K_C5, P_K_C4, P_K_C9, P_K_C6, P_K_R9, P_SUPPLY };
#define NET_N 12
#define NET_M 6
#define NET_P 2
#define NET_S 3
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
#define NET_OPSOFF
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CA, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[3]; int ver; } S;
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
    popt(p[P_K_R8], 0.1f, 47.0f, 1.0f, &r[M_R8]);
    popt(p[P_K_C5], 1.0f, 2200.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_C4], 10.0f, 2000.0f, 1e-06f, &r[M_C4]);
    popt(p[P_K_C9], 50.0f, 3000.0f, 1e-06f, &r[M_C9]);
    popt(p[P_K_C6], 1.0f, 470.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_R9], 5.0f, 220.0f, 1.0f, &r[M_R9]);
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
    const float v_VC = ((va * r[M_R4]) / (r[M_R3] + r[M_R4]));

    /* 1: buffer, clipping stage | nodes 1 IN 2 a 3 b 4 e 5 f 6 p 7 m 8 o 9 MID 10 g */
    net_begin(2.0 * 44.1 * (1 << RT0), 10);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 3, r[M_R1]);
    net_rail(3, v_VC, r[M_R2]);
    net_opamp(3, 4, 4);
    net_short(4, 5, r[M_C3]);
    net_res(5, 6, r[M_R6]);
    net_rail(6, v_VB, r[M_R7]);
    net_res(7, 10, r[M_R8]);
    net_cap(10, 0, r[M_C5]);
    net_cap(7, 8, r[M_C4]);
    net_dio(CA, 7, 8, d_ND[0], d_ND[1]);
    net_res(7, 8, pot((r[M_PD] * k_alog(p[P_DIST]))));
    net_rail(9, v_VB, 1e-6f);
    net_opsat(6, 7, 8, 9, ((va / 2.0f) - 0.1f));
    net_finish(&S.s[0], 1, 8, 1.0f, full, 0);

    /* 2: tone control and recovery stage | nodes 1 IN 2 a 3 g 4 d 5 h 6 t 7 p 8 m 9 o 10 MID 11 n */
    net_begin(2.0 * 44.1 * (1 << RT1), 11);
    net_in(1, 1.0f, v_VB);
    net_res(1, 2, r[M_R9]);
    net_cap(2, 3, r[M_C6]);
    net_cap(3, 0, r[M_C8]);
    net_rail(3, v_VB, pot((r[M_PM] * k_alog(p[P_MID]))));
    net_cap(2, 4, r[M_C7]);
    net_res(4, 5, r[M_R10]);
    net_rail(5, v_VB, pot((r[M_PB] * k_alog(p[P_BASS]))));
    net_cap(1, 6, r[M_C9]);
    net_res(6, 7, pot((r[M_PT] * (1.0f - k_alog(p[P_TREBLE])))));
    net_res(7, 4, pot((r[M_PT] * k_alog(p[P_TREBLE]))));
    net_rail(7, v_VB, r[M_R11]);
    net_res(8, 11, r[M_R12]);
    net_cap(11, 0, r[M_C10]);
    net_res(8, 9, r[M_R13]);
    net_cap(8, 9, r[M_C11]);
    net_rail(10, v_VB, 1e-6f);
    net_opsat(7, 8, 9, 10, ((va / 2.0f) - 0.1f));
    net_finish(&S.s[1], 0, 9, 1.0f, full, 0);

    /* 3: level and output buffer | nodes 1 IN 2 a 3 b 4 w 5 g 6 e 7 q 8 out */
    net_begin(2.0 * 44.1 * (1 << RT2), 8);
    net_in(1, 1.0f, v_VB);
    net_short(1, 2, r[M_C12]);
    net_res(2, 3, r[M_R14]);
    net_res(3, 4, pot((r[M_PL] * (1.0f - k_lin(p[P_LEVEL])))));
    net_rail(4, v_VB, pot((r[M_PL] * k_lin(p[P_LEVEL]))));
    net_short(4, 5, r[M_C13]);
    net_rail(5, v_VB, r[M_R15]);
    net_opamp(5, 6, 6);
    net_res(6, 0, r[M_R16]);
    net_res(6, 7, r[M_R17]);
    net_short(7, 8, r[M_C14]);
    net_res(8, 0, r[M_R18]);
    net_finish(&S.s[2], 0, 8, 0.65f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 2, newton0, (const uint32_t[]){ 7, 7 },
                         (const uint32_t[]){ 0, 2, 3 },
                         (const uint32_t[]){ 1, 3, 7 }, 3u, 7u, 7u, 3u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 1, newton1, (const uint32_t[]){ 63 },
                         (const uint32_t[]){ 0, 0, 0, 0, 1, 1 },
                         (const uint32_t[]){ 1, 2, 4, 8, 31, 63 }, 1u, 63u, 63u, 1u, 1, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 0, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0 }, 0u, 0u, 0u, 0u, 1, 0);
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
