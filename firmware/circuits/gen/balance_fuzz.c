/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Balance Fuzz: written by firmware/circuits/kit.py from specs/balance_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_PQ, M_PS, M_PB, M_PT, M_PV, M_HA, M_HB, M_LA, M_LB, M_RS, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 100.0f, 470.0f, 1.0f, 10.0f, 3.3f, 15.0f, 27.0f, 10.0f, 0.1f, 0.0001f, 4.7f, 4.7f, 0.1f, 0.001f, 50.0f, 100.0f, 10.0f, 100.0f, 100.0f, 75.0f, 105.0f, 0.05f, 0.2f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 14
enum { P_VOL, P_TIMBRE, P_BAL, P_SUS, P_BIAS, P_K_C1, P_K_C4, P_K_C6, P_K_C5, P_K_HA, P_K_HB, P_K_LB, P_K_RS, P_SUPPLY };
#define NET_N 15
#define NET_M 6
#define NET_P 7
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_TIGHT 1
#define NET_CALL INL
#ifndef CLOOSE
#define CLOOSE 1.5f
#endif                                               /* a costly circuit: samples that need many iterations may stop earlier */
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 7
#define CMASK { { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 2, 2, 2, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ, CJ, CJ }
#define CIDLE 2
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
    popt(p[P_K_C1], 1.0f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C4], 0.1f, 47.0f, 1.0f, &r[M_C4]);
    popt(p[P_K_C6], 0.1f, 47.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C5], 1.0f, 470.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_HA], 20.0f, 300.0f, 1.0f, &r[M_HA]);
    popt(p[P_K_HB], 20.0f, 300.0f, 1.0f, &r[M_HB]);
    popt(p[P_K_LB], 0.02f, 0.5f, 1.0f, &r[M_LB]);
    popt(p[P_K_RS], 0.1f, 50.0f, 1.0f, &r[M_RS]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VN = -va;

    /* 1: the whole pedal | nodes 1 IN 2 i 3 b 4 c 5 e 6 e2 7 x 8 b3 9 c3 10 y 11 z 12 t 13 u 14 v 15 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 15);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_RS]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 0, r[M_R1]);
    net_rail(3, v_VN, r[M_R2]);
    net_cap(3, 4, r[M_C2]);
    net_rail(4, v_VN, pot((r[M_R3] + (r[M_PQ] * k_lin(p[P_BIAS])))));
    net_res(5, 0, r[M_R4]);
    net_bjta(-1, 4, 3, 5, 0.0055f, r[M_HA]);
    net_bjta(-1, 4, 5, 6, 0.0055f, r[M_HA]);
    net_res(6, 0, r[M_R5]);
    net_cap(6, 0, r[M_C4]);
    net_cap(4, 7, r[M_C3]);
    net_res(7, 8, pot((r[M_PS] * (1.0f - k_lin(p[P_SUS])))));
    net_res(8, 0, pot((r[M_PS] * k_lin(p[P_SUS]))));
    net_dio(CJ, 8, 0, 0.0002f, 1.3f);
    net_bjta(-1, 9, 8, 0, 0.0055f, r[M_HB]);
    net_res(9, 10, r[M_R6]);
    net_res(10, 11, pot((r[M_PB] * (1.0f - k_lin(p[P_BAL])))));
    net_res(10, 0, pot((r[M_PB] * k_lin(p[P_BAL]))));
    net_rail(11, v_VN, r[M_R7]);
    net_cap(9, 12, r[M_C5]);
    net_cap(9, 13, r[M_C6]);
    net_res(13, 0, r[M_R8]);
    net_res(12, 14, pot((r[M_PT] * (1.0f - k_lin(p[P_TIMBRE])))));
    net_res(14, 13, pot((r[M_PT] * k_lin(p[P_TIMBRE]))));
    net_res(14, 15, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(15, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_bjtc(-1, 9, 8, 0, 0.0055f, (r[M_HB] + 1.0f) * 0.0055f / k_max(r[M_LB] - 0.0055f, 0.000275f));
    net_bjtc(-1, 4, 3, 5, 0.0055f, (r[M_HA] + 1.0f) * 0.0055f / k_max(r[M_LA] - 0.0055f, 0.000275f));
    net_bjtc(-1, 4, 5, 6, 0.0055f, (r[M_HA] + 1.0f) * 0.0055f / k_max(r[M_LA] - 0.0055f, 0.000275f));
    net_finish(&S.s[0], 5, 15, 6.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 7, newton0, (const uint32_t[]){ 11, 4, 11, 11, 59, 11, 11 },
                         (const uint32_t[]){ 127, 127, 66, 127, 24, 24 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32 }, 125u, 11u, 48u, 24u, 0, 2);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
}
