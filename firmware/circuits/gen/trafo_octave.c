/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Trafo Octave: written by firmware/circuits/kit.py from specs/trafo_octave.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_PD, M_PV, M_LM, M_RW, M_RS2, M_NR, M_H, M_ND, M_RS, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 820.0f, 180.0f, 680.0f, 220.0f, 0.22f, 22.0f, 0.47f, 1.0f, 47.0f, 1.2f, 0.1f, 0.00015f, 33.0f, 0.001f, 220.0f, 100.0f, 33.0f, 1.0f, 500.0f, 0.195f, 0.045f, 1.0f, 0.8625f, 200.0f, 2.0f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 12
enum { P_VOL, P_SUS, P_MODE, P_K_ND, P_K_C1, P_K_C2, P_K_C4, P_K_C6, P_K_LM, P_K_H, P_K_RS, P_SUPPLY };
#define NET_N 15
#define NET_M 7
#define NET_P 5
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
#define NET_CALL static
#ifndef CTOL
#define CTOL 0.15f
#endif
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 5
#define CMASK { { 3, 0, 3, 3, 3 }, { 3, 3, 3, 3, 3 }, { 0, 3, 3, 3, 2 }, { 3, 3, 3, 3, 3 }, { 3, 3, 2, 2, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ }
#define CIDLE 2
#define CMID 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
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
    popt(p[P_K_C1], 1.0f, 1000.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C2]);
    popt(p[P_K_C4], 0.1f, 47.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C6], 1.0f, 470.0f, 1.0f, &r[M_C6]);
    popt(p[P_K_LM], 0.05f, 10.0f, 1.0f, &r[M_LM]);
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

    /* 1: three transistors into the transformer | nodes 1 IN 2 i 3 b 4 q 5 e 6 k 7 c3 8 j 9 c1 10 y 11 e2 12 e3 13 z 14 t 15 VA */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 15);
    net_in(1, 1.0f, 0.0f);
    net_rail(15, va, 1e-6f);
    net_res(1, 2, r[M_RS]);
    net_cap(2, 3, r[M_C1]);
    net_res(15, 4, r[M_R2]);
    net_short(4, 0, r[M_C3]);
    net_res(4, 3, r[M_R1]);
    net_res(3, 0, r[M_R3]);
    net_cap(3, 0, r[M_C2]);
    net_res(5, 6, r[M_R8]);
    net_res(6, 7, r[M_R9]);
    net_cap(6, 8, r[M_C6]);
    net_res(8, 0, pot((r[M_PD] * k_alog((100.0f - p[P_SUS])))));
    net_res(9, 0, r[M_R4]);
    net_res(9, 10, r[M_R5]);
    net_cap(10, 0, r[M_C4]);
    net_res(11, 0, r[M_R6]);
    net_res(15, 7, r[M_R10]);
    net_res(12, 0, r[M_R7]);
    net_cap(12, 0, r[M_C5]);
    net_cap(7, 13, r[M_C7]);
    net_res(13, 14, r[M_RW]);
    net_ind(14, 0, r[M_LM]);
    net_bjta(-1, 9, 3, 5, 2e-11f, r[M_H]);
    net_bjta(1, 15, 9, 11, 2e-11f, r[M_H]);
    net_bjta(1, 7, 11, 12, 2e-11f, r[M_H]);
    net_bjtc(1, 7, 11, 12, 2e-11f, 5.0f);
    net_bjtc(-1, 9, 3, 5, 2e-11f, 5.0f);
    net_finish(&S.s[0], 3, 14, 1.0f, full, 0);

    /* 2: transformer halves, two diodes, Volume | nodes 1 IN 2 f 3 x 4 m 5 y 6 z 7 w 8 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_opamp(1, 2, 2);
    net_res(2, 3, (((1.0f - r[M_NR]) * r[M_RS2]) / (r[M_NR] * (1.0f - r[M_NR]))));
    net_res(3, 0, ((r[M_NR] * r[M_RS2]) / (r[M_NR] * (1.0f - r[M_NR]))));
    net_res(2, 4, r[M_RS2]);
    net_res(4, 5, r[M_RS2] * r[M_NR]);
    net_opamp(0, 4, 5);
    net_res(5, 6, pot((k_ifgt(p[P_MODE], 0.5f, 1000000.0f, 1.0f) * r[M_RS2])));
    net_dio(CJ, 3, 7, d_ND[0], d_ND[1]);
    net_dio(CJ, 6, 7, d_ND[0], d_ND[1]);
    net_res(3, 7, pot(k_ifgt(p[P_MODE], 1.5f, 0.01f, 1000000.0f)));
    net_res(7, 8, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(8, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_finish(&S.s[1], 2, 8, 0.66f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 7, 5, newton0, (const uint32_t[]){ 103, 8, 16, 100, 11 },
                         (const uint32_t[]){ 17, 17, 29, 19, 12, 29, 29 },
                         (const uint32_t[]){ 1, 2, 100, 8, 16, 100, 100 }, 17u, 3u, 100u, 29u, 0, 2);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 0, 2, newton1, (const uint32_t[]){ 0, 0 },
                         (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0 }, 3u, 0u, 0u, 3u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
