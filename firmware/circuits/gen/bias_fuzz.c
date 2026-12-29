/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Bias Fuzz: written by firmware/circuits/kit.py from specs/bias_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_PD, M_PG, M_PV, M_PB, M_PC, M_PS, M_PF, M_PT, M_H1, M_H2, M_H3, M_LK, M_RS, M_CQ, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 120.0f, 10.0f, 47.0f, 0.47f, 5.1f, 220.0f, 10.0f, 0.01f, 10.0f, 10.0f, 10.0f, 0.018f, 10.0f, 10.0f, 5.0f, 100.0f, 10.0f, 10.0f, 100.0f, 10.0f, 250.0f, 80.0f, 120.0f, 0.1f, 1.0f, 0.0001f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 15
enum { P_VOL, P_GATE, P_COMP, P_DRIVE, P_STAB, P_SOFT, P_BODY, P_TONE, P_K_C1, P_K_C2, P_K_LK, P_K_H2, P_K_H3, P_K_RS, P_SUPPLY };
#define NET_N 15
#define NET_M 9
#define NET_P 6
#ifndef NET_WORK
#define NET_WORK 8
#endif
#ifndef NET_EXTRA
#define NET_EXTRA 120
#endif
#ifndef NET_LAST
#define NET_LAST 60
#endif
#ifndef NET_SKIP
#define NET_SKIP 1
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_CALL static
#ifndef CLOOSE
#define CLOOSE 1.5f
#endif                                               /* a costly circuit: samples that need many iterations may stop earlier */
#ifndef CTOL
#define CTOL 0.8f
#endif
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 6
#define CMASK { { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[1]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 9, OS_LOG2 };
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
    popt(p[P_K_C1], 0.01f, 10.0f, 1.0f, &r[M_C1]);
    popt(p[P_K_C2], 1.0f, 470.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_LK], 0.01f, 0.5f, 1.0f, &r[M_LK]);
    popt(p[P_K_H2], 20.0f, 300.0f, 1.0f, &r[M_H2]);
    popt(p[P_K_H3], 20.0f, 300.0f, 1.0f, &r[M_H3]);
    popt(p[P_K_RS], 0.1f, 50.0f, 1.0f, &r[M_RS]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: the whole pedal | nodes 1 IN 2 S 3 i 4 b 5 c 6 b2 7 h 8 c2 9 e3 10 c3 11 dw 12 v 13 q 14 tw 15 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 15);
    net_in(1, 1.0f, 0.0f);
    net_rail(2, va, pot((r[M_PS] * (1.0f - k_lin(p[P_STAB])))));
    net_res(1, 3, r[M_RS]);
    net_cap(3, 4, r[M_C1]);
    net_bjta(1, 5, 4, 0, 2e-11f, r[M_H1]);
    net_res(2, 5, r[M_R2]);
    net_res(5, 4, pot((r[M_R1] + (r[M_PF] * (1.0f - k_lin(p[P_SOFT]))))));
    net_cap(5, 6, r[M_C2]);
    net_res(5, 7, pot((r[M_PB] * k_lin(p[P_BODY]))));
    net_cap(7, 6, r[M_C3]);
    net_bjta(-1, 8, 6, 2, 0.0055f, r[M_H2]);
    net_res(8, 0, pot((r[M_R4] + (r[M_PG] * (1.0f - k_lin(p[P_GATE]))))));
    net_res(6, 9, r[M_R3]);
    net_bjta(-1, 10, 8, 9, 0.0055f, r[M_H3]);
    net_cap(8, 6, r[M_CQ]);
    net_cap(10, 8, r[M_CQ]);
    net_cap(5, 4, r[M_CQ] / 20.0f);
    net_res(2, 9, pot((r[M_PC] * (1.0f - k_lin(p[P_COMP])))));
    net_res(2, 11, pot((r[M_PD] * k_lin(p[P_DRIVE]))));
    net_res(11, 9, pot((r[M_PD] * (1.0f - k_lin(p[P_DRIVE])))));
    net_cap(2, 11, r[M_C4]);
    net_res(10, 12, pot((r[M_R5] + (r[M_PV] * (1.0f - k_lin(p[P_VOL]))))));
    net_res(12, 0, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_cap(12, 13, r[M_C5]);
    net_res(13, 0, r[M_R6]);
    net_res(13, 14, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_cap(14, 0, r[M_C6]);
    net_res(14, 15, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_res(15, 0, 1000.0f);
    net_bjtc(-1, 8, 6, 2, 0.0055f, (r[M_H2] + 1.0f) * 0.0055f / k_max(r[M_LK] - 0.0055f, 0.000275f));
    net_bjtc(-1, 10, 8, 9, 0.0055f, (r[M_H3] + 1.0f) * 0.0055f / k_max(r[M_LK] - 0.0055f, 0.000275f));
    net_bjtc(1, 5, 4, 0, 2e-11f, 5.0f);
    net_finish(&S.s[0], 5, 15, 0.4f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 9, 6, newton0, (const uint32_t[]){ 511, 511, 511, 511, 511, 511 },
                         (const uint32_t[]){ 63, 63, 63, 63, 63, 63, 63, 63, 63 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64, 128, 256 }, 63u, 511u, 511u, 63u, 1, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
}
