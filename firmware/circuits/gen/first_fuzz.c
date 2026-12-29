/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* First Fuzz: written by firmware/circuits/kit.py from specs/first_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R14, M_R20, M_R19, M_R29, M_R30, M_R261, M_R26, M_R33, M_R35, M_R38, M_C15, M_C24, M_C31, M_C37, M_PA, M_PV, M_H1, M_L1, M_H2, M_L2, M_H3, M_L3, M_VH, M_CQ, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 100.0f, 1000.0f, 10.0f, 2.2f, 22.0f, 470.0f, 1.5f, 10.0f, 10.0f, 56.0f, 0.01f, 20.0f, 20.0f, 0.0033f, 50.0f, 500.0f, 70.0f, 0.25f, 70.0f, 0.03f, 70.0f, 0.47f, 3.1f, 3e-05f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 11
enum { P_FUZZ, P_VOL, P_K_R14, P_K_R26, P_K_R35, P_K_C37, P_K_H1, P_K_L1, P_K_L2, P_K_L3, P_K_VH };
#define NET_N 12
#define NET_M 6
#define NET_P 6
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 6
#define CMASK { { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 2, 2, 2, 2, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[1]; int ver; } S;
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
    popt(p[P_K_R14], 1.0f, 470.0f, 1.0f, &r[M_R14]);
    popt(p[P_K_R26], 0.5f, 47.0f, 1.0f, &r[M_R26]);
    popt(p[P_K_R35], 1.0f, 100.0f, 1.0f, &r[M_R35]);
    popt(p[P_K_C37], 0.5f, 220.0f, 0.001f, &r[M_C37]);
    popt(p[P_K_H1], 20.0f, 300.0f, 1.0f, &r[M_H1]);
    popt(p[P_K_H1], 20.0f, 300.0f, 1.0f, &r[M_H2]);
    popt(p[P_K_H1], 20.0f, 300.0f, 1.0f, &r[M_H3]);
    popt(p[P_K_L1], 10.0f, 500.0f, 0.001f, &r[M_L1]);
    popt(p[P_K_L2], 10.0f, 500.0f, 0.001f, &r[M_L2]);
    popt(p[P_K_L3], 10.0f, 1000.0f, 0.001f, &r[M_L3]);
    popt(p[P_K_VH], 1.5f, 9.0f, 1.0f, &r[M_VH]);
    va -= 0.0f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VL = r[M_VH];

    /* 1: the whole pedal | nodes 1 IN 2 a 3 b 4 VL 5 e 6 b2 7 n 8 c2 9 b3 10 c3 11 o 12 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 12);
    net_in(1, -1.0f, 0.0f);
    net_rail(4, v_VL, 1e-6f);
    net_res(1, 2, r[M_R14]);
    net_cap(2, 3, r[M_C15]);
    net_res(3, 0, r[M_R20]);
    net_bjta(1, 4, 3, 5, 0.0055f, r[M_H1]);
    net_res(5, 0, r[M_R19]);
    net_cap(5, 6, r[M_C24]);
    net_res(4, 6, r[M_R261]);
    net_res(6, 7, r[M_R29]);
    net_res(7, 0, pot(k_par(r[M_R30], ((r[M_PA] * k_lin(p[P_FUZZ])) + 0.01f))));
    net_bjta(1, 8, 6, 0, 0.0055f, r[M_H2]);
    net_cap(8, 6, r[M_CQ]);
    net_res(4, 8, r[M_R26]);
    net_cap(8, 9, r[M_C31]);
    net_res(9, 0, r[M_R33]);
    net_bjta(1, 10, 9, 0, 0.0055f, r[M_H3]);
    net_cap(10, 9, r[M_CQ]);
    net_res(4, 10, r[M_R35]);
    net_cap(10, 11, r[M_C37]);
    net_res(11, 0, r[M_R38]);
    net_res(11, 12, pot(((r[M_PV] * (1.0f - k_alog(p[P_VOL]))) + 0.001f)));
    net_res(12, 0, pot(((r[M_PV] * k_alog(p[P_VOL])) + 0.001f)));
    net_bjtc(1, 8, 6, 0, 0.0055f, (r[M_H2] + 1.0f) * 0.0055f / k_max(r[M_L2] - 0.0055f, 0.000275f));
    net_bjtc(1, 10, 9, 0, 0.0055f, (r[M_H3] + 1.0f) * 0.0055f / k_max(r[M_L3] - 0.0055f, 0.000275f));
    net_bjtc(1, 4, 3, 5, 0.0055f, (r[M_H1] + 1.0f) * 0.0055f / k_max(r[M_L1] - 0.0055f, 0.000275f));
    net_finish(&S.s[0], 5, 12, 0.5f * (-1.0f), full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 6, newton0, (const uint32_t[]){ 63, 62, 62, 62, 62, 1 },
                         (const uint32_t[]){ 33, 63, 63, 63, 63, 63 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32 }, 33u, 1u, 62u, 63u, 0, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
}
