/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Depth Fuzz: written by firmware/circuits/kit.py from specs/depth_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 3
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_PD, M_PV, M_H, M_RS, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 0.0f, 0.0f, 470.0f, 470.0f, 0.002f, 0.0f, 0.0f, 470.0f, 470.0f, 0.002f, 0.002f, 22.0f, 1200.0f, 100.0f, 0.047f, 0.0f, 0.047f, 0.0f, 0.0f, 0.0022f, 0.0047f, 0.0022f, 0.0047f, 500.0f, 50.0f, 200.0f, 1.0f },
    { /* Second */ 0.0f, 0.0f, 10000.0f, 22.0f, 0.002f, 0.0f, 0.0f, 1000.0f, 47.0f, 100.0f, 0.002f, 22.0f, 0.0f, 0.0f, 0.1f, 0.0f, 0.1f, 0.1f, 0.0f, 0.0022f, 0.0047f, 0.0022f, 0.0047f, 500.0f, 50.0f, 200.0f, 1.0f },
    { /* Third */ 470.0f, 47.0f, 0.0f, 22.0f, 0.68f, 470.0f, 47.0f, 0.0f, 47.0f, 0.002f, 0.68f, 22.0f, 0.0f, 0.0f, 0.1f, 47.0f, 0.1f, 0.0f, 4.7f, 0.0033f, 0.0047f, 0.0033f, 0.0047f, 500.0f, 50.0f, 200.0f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 14
enum { P_VOL, P_DEPTH, P_VERSION, P_MODE, P_K_C1, P_K_C3, P_K_C6, P_K_C8, P_K_R4, P_K_R9, P_K_R12, P_K_H, P_K_RS, P_SUPPLY };
#define NET_N 13
#define NET_M 7
#define NET_P 4
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_CALL INL
#ifndef CTOL
#define CTOL 0.15f
#endif
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ }
#define CIDLE 2
#define CMID 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[1]; int ver; } S;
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
    popt(p[P_K_C1], 1.0f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C3], 1.0f, 470.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C6], 0.5f, 100.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C8], 0.5f, 100.0f, 0.001f, &r[M_C8]);
    popt(p[P_K_R4], 5.0f, 1000.0f, 1.0f, &r[M_R4]);
    popt(p[P_K_R9], 5.0f, 1000.0f, 1.0f, &r[M_R9]);
    popt(p[P_K_R12], 1.0f, 470.0f, 1.0f, &r[M_R12]);
    popt(p[P_K_H], 50.0f, 800.0f, 1.0f, &r[M_H]);
    popt(p[P_K_RS], 0.1f, 50.0f, 1.0f, &r[M_RS]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: the whole pedal | nodes 1 IN 2 i 3 b 4 c 5 e 6 b2 7 c2 8 e2 9 k 10 t 11 u 12 x 13 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 13);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_RS]);
    net_cap(2, 3, r[M_C1]);
    net_rail(3, va, r[M_R1]);
    net_res(3, 0, r[M_R2]);
    net_res(3, 4, r[M_R3]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_rail(4, va, r[M_R4]);
    net_res(5, 0, r[M_R5]);
    net_cap(5, 0, r[M_C2]);
    net_cap(4, 6, r[M_C3]);
    net_rail(6, va, r[M_R6]);
    net_res(6, 0, r[M_R7]);
    net_res(6, 7, r[M_R8]);
    net_bjta(1, 7, 6, 8, 2e-11f, r[M_H]);
    net_res(8, 0, r[M_R11]);
    net_cap(8, 0, r[M_C5]);
    net_res(7, 9, r[M_R9]);
    net_rail(9, va, r[M_R10]);
    net_cap(9, 0, r[M_C4]);
    net_cap(7, 10, (r[M_C6] + k_ifgt(p[P_MODE], 0.5f, r[M_C7], 0.0f)));
    net_res(10, 0, r[M_R12]);
    net_res(10, 11, r[M_R13]);
    net_cap(4, 11, (r[M_C8] + k_ifgt(p[P_MODE], 0.5f, r[M_C9], 0.0f)));
    net_res(10, 12, pot((r[M_PD] * (1.0f - k_lin(p[P_DEPTH])))));
    net_res(12, 11, pot((r[M_PD] * k_lin(p[P_DEPTH]))));
    net_res(12, 0, r[M_R14]);
    net_res(12, 13, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(13, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_bjtc(1, 7, 6, 8, 2e-11f, 5.0f);
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_finish(&S.s[0], 2, 13, 8.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 7, 4, newton0, (const uint32_t[]){ 119, 125, 117, 117 },
                         (const uint32_t[]){ 15, 9, 15, 6, 15, 15, 15 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64 }, 15u, 117u, 117u, 15u, 1, 2);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
}
