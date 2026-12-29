/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* One Trans.: written by firmware/circuits/kit.py from specs/one_trans.py; do not edit. */

#define PW 0.002f
#define N_VER 3
enum { M_R1, M_R2, M_R3, M_RX, M_C1, M_C2, M_C3, M_CX, M_CW, M_RP, M_RS, M_RG, M_PV, M_H, M_ND, M_NE, M_N };
static const float parts[N_VER][M_N] = {
    { /* Round */ 910.0f, 0.15f, 5.6f, 0.0f, 0.068f, 0.15f, 0.0f, 0.0f, 0.0f, 0.0f, 33.0f, 2.0f, 100.0f, 200.0f, 2.0f, 2.0f },
    { /* Open */ 680.0f, 0.082f, 3.9f, 0.0f, 0.012f, 0.1f, 0.0f, 0.0f, 22.0f, 1.5f, 0.0f, 2.0f, 100.0f, 400.0f, 3.0f, 3.0f },
    { /* Heavy */ 1200.0f, 0.18f, 8.2f, 0.0f, 0.15f, 0.082f, 0.0f, 0.0f, 47.0f, 3.3f, 0.0f, 2.0f, 100.0f, 400.0f, 2.0f, 7.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f }, { 0.0002f, 2.6f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 14
enum { P_DRIVE, P_VOL, P_VERSION, P_K_C1, P_K_R3, P_K_R2, P_K_R1, P_K_C2, P_K_C3, P_K_RG, P_K_ND, P_K_NE, P_K_H, P_SUPPLY };
#define NET_N 10
#define NET_M 4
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
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ }
#define CIDLE 1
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
    int ver = pick(p[P_VERSION], N_VER);
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_C1], 0.5f, 5000.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_R3], 1.0f, 47.0f, 1.0f, &r[M_R3]);
    popt(p[P_K_R2], 10.0f, 2000.0f, 0.001f, &r[M_R2]);
    popt(p[P_K_R1], 200.0f, 5000.0f, 1.0f, &r[M_R1]);
    popt(p[P_K_C2], 0.5f, 1000.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_C3], 0.1f, 220.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_RG], 0.1f, 200.0f, 1.0f, &r[M_RG]);
    popt(p[P_K_H], 30.0f, 800.0f, 1.0f, &r[M_H]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    int n_NE = pick(p[P_K_NE], 8);
    const float *d_NE = dio[(n_NE ? n_NE : (int)r[M_NE]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: the transistor and the diodes | nodes 1 IN 2 i 3 b 4 c 5 e 6 x 7 y 8 z 9 o 10 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, pot((r[M_RG] + (r[M_RS] * (1.0f - k_lin(p[P_DRIVE]))))));
    net_cap(2, 3, r[M_C1]);
    net_res(3, 4, r[M_R1]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_rail(4, va, r[M_R3]);
    net_res(5, 6, r[M_R2] + 0.002f);
    net_res(6, 7, r[M_RX] + 0.002f);
    net_res(7, 8, pot(((r[M_RP] * (1.0f - k_lin(p[P_DRIVE]))) + 0.002f)));
    net_cap(8, 0, r[M_CW]);
    net_res(8, 0, pot((k_ifgt(r[M_CW], 0.0f, (r[M_RP] * k_lin(p[P_DRIVE])), 0.0f) + 0.002f)));
    net_cap(4, 9, r[M_C2]);
    net_dio(CJ, 9, 0, d_ND[0], d_ND[1]);
    net_dio(CJ, 0, 9, d_NE[0], d_NE[1]);
    net_cap(9, 0, r[M_C3]);
    net_res(9, 10, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(10, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_finish(&S.s[0], 3, 10, 2.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 4, newton0, (const uint32_t[]){ 15, 13, 13, 13 },
                         (const uint32_t[]){ 15, 9, 15, 15 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 15u, 13u, 13u, 15u, 1, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
}
