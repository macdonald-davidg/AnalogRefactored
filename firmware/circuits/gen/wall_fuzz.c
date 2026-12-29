/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Wall Fuzz: written by firmware/circuits/kit.py from specs/wall_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_PS, M_PT, M_PV, M_ND, M_RS, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 56.0f, 330.0f, 10.0f, 47.0f, 560.0f, 62.0f, 0.047f, 8.2f, 470.0f, 5.6f, 1.2f, 47.0f, 47.0f, 100.0f, 220.0f, 220.0f, 820.0f, 1000.0f, 0.15f, 0.01f, 0.0047f, 10.0f, 10.0f, 1.0f, 0.00033f, 1.0f, 0.1f, 0.12f, 0.15f, 10.0f, 10.0f, 100.0f, 8.0f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f }, { 2.52e-06f, 5.256f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 13
enum { P_VOL, P_TONE, P_SUS, P_BYP, P_K_ND, P_K_C1, P_K_R5, P_K_C7, P_K_C10, P_K_C9, P_K_R12, P_K_RS, P_SUPPLY };
#define NET_N 17
#define NET_M 6
#define NET_P 2
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
#define NET_OPSOFF
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 0 }, { 3, 3 } }
#define CTYPE { CA, CA }
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CA, CA }
#define CIDLE 1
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
    popt(p[P_K_C1], 1.0f, 1000.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_R5], 47.0f, 680.0f, 1.0f, &r[M_R5]);
    popt(p[P_K_C7], 10.0f, 5000.0f, 1e-06f, &r[M_C7]);
    popt(p[P_K_C10], 1.0f, 1000.0f, 0.001f, &r[M_C10]);
    popt(p[P_K_C9], 1.0f, 1000.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_R12], 0.1f, 47.0f, 1.0f, &r[M_R12]);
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
    const float v_VB = ((va * r[M_R17]) / (r[M_R16] + r[M_R17]));
    const float v_VC = ((va * r[M_R19]) / (r[M_R18] + r[M_R19]));

    /* 1: input op-amp, filter, gain op-amp, Sustain | nodes 1 IN 2 i 3 a 4 m1 5 VB 6 o1 7 x 8 o 9 p 10 m 11 k 12 s 13 w 14 k2 15 z */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 15);
    net_in(1, 1.0f, 0.0f);
    net_rail(5, v_VB, 1e-6f);
    net_res(1, 2, r[M_RS]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 4, r[M_R1]);
    net_opsat(5, 4, 6, 5, k_max(0.5f * va - 1.2f, 0.5f));
    net_res(4, 6, r[M_R2]);
    net_res(6, 7, r[M_R3]);
    net_cap(7, 8, r[M_C3]);
    net_res(7, 9, r[M_R4]);
    net_cap(9, 0, r[M_C2]);
    net_opsat(9, 10, 8, 5, k_max(0.5f * va - 1.2f, 0.5f));
    net_res(10, 8, r[M_R5]);
    net_res(10, 11, r[M_R6]);
    net_cap(11, 0, r[M_C4]);
    net_cap(8, 12, r[M_C5]);
    net_res(12, 13, pot((r[M_PS] * (1.0f - k_lin(p[P_SUS])))));
    net_res(13, 14, pot((r[M_PS] * k_lin(p[P_SUS]))));
    net_res(14, 11, r[M_R7]);
    net_cap(13, 15, r[M_C6]);
    net_rail(15, v_VC, r[M_R9]);
    net_finish(&S.s[0], 2, 13, 1.0f, full, 0);

    /* 2: diode op-amp | nodes 1 IN 2 a 3 m 4 VC 5 o 6 VB */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, va * 0.5f);
    net_rail(4, v_VC, 1e-6f);
    net_rail(6, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C6]);
    net_res(2, 3, r[M_R9]);
    net_cap(3, 5, r[M_C7]);
    net_res(3, 5, r[M_R10]);
    net_dio(CA, 3, 5, d_ND[0], d_ND[1]);
    net_opsat(4, 3, 5, 6, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[1], 1, 5, 1.0f, full, 0);

    /* 3: tone control, Volume | nodes 1 IN 2 h 3 y 4 l 5 t 6 g 7 n 8 v 9 out */
    net_begin(2.0 * 44.1, 9);
    net_in(1, 1.0f, v_VC);
    net_cap(1, 2, r[M_C9]);
    net_res(2, 0, r[M_R12]);
    net_cap(1, 3, r[M_C8]);
    net_res(3, 4, r[M_R11]);
    net_cap(4, 0, r[M_C10]);
    net_res(2, 5, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(5, 4, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_cap(1, 6, r[M_C11]);
    net_res(6, 7, r[M_R13]);
    net_res(7, 0, r[M_R14]);
    net_res(5, 8, pot(k_ifgt(p[P_BYP], 0.5f, 10000000.0f, 0.002f)));
    net_res(7, 8, pot(k_ifgt(p[P_BYP], 0.5f, 0.002f, 10000000.0f)));
    net_res(8, 9, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(9, 0, pot(k_par((r[M_PV] * k_alog(p[P_VOL])), r[M_R15])));
    net_finish(&S.s[2], 0, 9, 4.1f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 2, newton0, (const uint32_t[]){ 1, 63 },
                         (const uint32_t[]){ 1, 3, 3, 3, 3, 3 },
                         (const uint32_t[]){ 1, 63, 63, 63, 63, 63 }, 3u, 63u, 63u, 3u, 1, 0);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 2, newton1, (const uint32_t[]){ 3, 3 },
                         (const uint32_t[]){ 2, 3 },
                         (const uint32_t[]){ 1, 3 }, 3u, 3u, 3u, 3u, 1, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0, 0, 0, 0 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 0u, 15u, 15u, 0u, 1, 0);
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
