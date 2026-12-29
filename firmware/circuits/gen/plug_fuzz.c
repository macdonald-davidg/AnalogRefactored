/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Plug Fuzz: written by firmware/circuits/kit.py from specs/plug_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_C1, M_C2, M_C3, M_C4, M_PA, M_PV, M_ND, M_H, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 33.0f, 6800.0f, 100.0f, 0.47f, 560.0f, 10.0f, 0.022f, 0.00022f, 0.022f, 0.022f, 100.0f, 100.0f, 1.0f, 100.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 11
enum { P_VOL, P_ATTACK, P_K_ND, P_K_R1, P_K_C1, P_K_C3, P_K_C4, P_K_C2, P_K_R4, P_K_H, P_SUPPLY };
#define NET_N 9
#define NET_M 4
#define NET_P 5
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 5
#define CMASK { { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CA, CJ, CJ }
#define CIDLE 2
#define CMID 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[1]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 4, OS_LOG2 };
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
    popt(p[P_K_R1], 0.1f, 220.0f, 1.0f, &r[M_R1]);
    popt(p[P_K_C1], 1.0f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C3], 1.0f, 470.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C4], 1.0f, 470.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C2]);
    popt(p[P_K_R4], 10.0f, 5000.0f, 0.001f, &r[M_R4]);
    popt(p[P_K_H], 30.0f, 600.0f, 1.0f, &r[M_H]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: the whole pedal | nodes 1 IN 2 a 3 b 4 c 5 e 6 b2 7 c2 8 d 9 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, pot((r[M_R1] + (r[M_PA] * (1.0f - k_lin(p[P_ATTACK]))))));
    net_res(2, 0, pot((r[M_PA] * k_lin(p[P_ATTACK]))));
    net_cap(2, 3, r[M_C1]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_res(3, 4, r[M_R2]);
    net_cap(3, 4, r[M_C2]);
    net_rail(4, va, r[M_R3]);
    net_res(5, 0, r[M_R4]);
    net_cap(4, 6, r[M_C3]);
    net_bjta(1, 7, 6, 0, 2e-11f, r[M_H]);
    net_res(6, 7, r[M_R5]);
    net_rail(7, va, r[M_R6]);
    net_cap(7, 8, r[M_C4]);
    net_dio(CA, 8, 0, d_ND[0], d_ND[1]);
    net_res(8, 9, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(9, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_bjtc(1, 7, 6, 0, 2e-11f, 5.0f);
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_finish(&S.s[0], 3, 9, 4.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 5, newton0, (const uint32_t[]){ 15, 15, 15, 15, 15 },
                         (const uint32_t[]){ 31, 31, 31, 31 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 31u, 15u, 15u, 31u, 1, 2);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
}
