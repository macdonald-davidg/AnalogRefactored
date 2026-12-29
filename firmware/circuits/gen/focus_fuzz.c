/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Focus Fuzz: written by firmware/circuits/kit.py from specs/focus_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R27, M_R28, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_C18, M_PP, M_PF, M_PS, M_PM, M_PT, M_PV, M_ND, M_H, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1000.0f, 470.0f, 47.0f, 10.0f, 0.39f, 10.0f, 10.0f, 100.0f, 470.0f, 12.0f, 0.1f, 1.0f, 10.0f, 100.0f, 470.0f, 12.0f, 0.39f, 10.0f, 100.0f, 470.0f, 12.0f, 0.39f, 10.0f, 56.0f, 470.0f, 100.0f, 10.0f, 2.7f, 0.1f, 0.1f, 0.1f, 0.01f, 1.0f, 0.00047f, 0.1f, 0.1f, 0.00047f, 0.1f, 0.1f, 0.00047f, 0.1f, 0.0033f, 0.047f, 0.047f, 0.1f, 0.1f, 100.0f, 250.0f, 100.0f, 100.0f, 250.0f, 100.0f, 1.0f, 450.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 14
enum { P_VOL, P_TONE, P_SUS, P_PRE, P_FOCUS, P_MIDS, P_K_ND, P_K_C1, P_K_C10, P_K_C6, P_K_R17, P_K_C16, P_K_C14, P_SUPPLY };
#define NET_N 21
#define NET_M 12
#define NET_P 7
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
#define CP 7
#define CMASK { { 3, 0, 0, 0, 3, 0, 0 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CA, CJ, CJ, CJ }
#define CIDLE 3
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 5
#define CMASK { { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CA, CJ, CJ, CJ }
#define CIDLE 2
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 12, OS_LOG2 };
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
    popt(p[P_K_C10], 1.0f, 1000.0f, 0.001f, &r[M_C10]);
    popt(p[P_K_C10], 1.0f, 1000.0f, 0.001f, &r[M_C13]);
    popt(p[P_K_C6], 10.0f, 5000.0f, 1e-06f, &r[M_C6]);
    popt(p[P_K_C6], 10.0f, 5000.0f, 1e-06f, &r[M_C9]);
    popt(p[P_K_C6], 10.0f, 5000.0f, 1e-06f, &r[M_C12]);
    popt(p[P_K_R17], 10.0f, 2000.0f, 0.001f, &r[M_R17]);
    popt(p[P_K_R17], 10.0f, 2000.0f, 0.001f, &r[M_R22]);
    popt(p[P_K_C16], 1.0f, 220.0f, 0.001f, &r[M_C16]);
    popt(p[P_K_C14], 0.5f, 100.0f, 0.001f, &r[M_C14]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: the whole circuit | nodes 1 IN 2 sb0 3 sc0 4 se0 5 st0 6 sa0 7 sa 8 sf 9 sb 10 sg 11 sc 12 se 13 st 14 sw 15 ua 16 ub 17 uc 18 ue 19 uh 20 uz 21 uzb */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 21);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(1, 0, r[M_R1]);
    net_rail(2, va, r[M_R2]);
    net_res(2, 0, r[M_R3]);
    net_rail(3, va, r[M_R4]);
    net_res(4, 0, r[M_R5]);
    net_bjta(1, 3, 2, 4, 2e-11f, r[M_H]);
    net_cap(3, 5, r[M_C2]);
    net_res(5, 6, pot((r[M_PP] * (1.0f - k_alog(p[P_PRE])))));
    net_res(6, 0, pot(((r[M_PP] * k_alog(p[P_PRE])) + r[M_R6])));
    net_cap(6, 7, r[M_C3]);
    net_res(7, 8, r[M_R7]);
    net_cap(8, 9, r[M_C4]);
    net_res(8, 10, pot((r[M_PF] * k_lin(p[P_FOCUS]))));
    net_cap(10, 9, r[M_C5]);
    net_res(9, 0, r[M_R8]);
    net_res(11, 9, r[M_R9]);
    net_cap(11, 9, r[M_C6]);
    net_rail(11, va, r[M_R10]);
    net_res(12, 0, r[M_R11]);
    net_bjta(1, 11, 9, 12, 2e-11f, r[M_H]);
    net_cap(11, 13, r[M_C7]);
    net_res(13, 14, pot((r[M_PS] * (1.0f - k_alog(p[P_SUS])))));
    net_res(14, 0, pot(((r[M_PS] * k_alog(p[P_SUS])) + r[M_R12])));
    net_cap(14, 15, r[M_C8]);
    net_res(15, 16, r[M_R13]);
    net_res(16, 0, r[M_R14]);
    net_res(17, 16, r[M_R15]);
    net_cap(17, 16, r[M_C9]);
    net_rail(17, va, r[M_R16]);
    net_res(18, 0, r[M_R17]);
    net_bjta(1, 17, 16, 18, 2e-11f, r[M_H]);
    net_cap(16, 19, r[M_C10]);
    net_dio(CA, 19, 17, d_ND[0], d_ND[1]);
    net_cap(17, 20, r[M_C11]);
    net_res(20, 21, r[M_R18]);
    net_res(21, 0, k_par(k_par((r[M_R20] / ((0.55f * r[M_R21]) / (r[M_R22] + 0.06f))), r[M_R19]), (r[M_H] * (r[M_R22] + 0.06f))));
    net_cap(21, 0, (r[M_C12] * ((0.55f * r[M_R21]) / (r[M_R22] + 0.06f))));
    net_bjtc(1, 3, 2, 4, 2e-11f, 5.0f);
    net_bjtc(1, 11, 9, 12, 2e-11f, 5.0f);
    net_bjtc(1, 17, 16, 18, 2e-11f, 5.0f);
    net_finish(&S.s[0], 4, 17, 1.0f, full, 0);

    /* 2: the whole circuit | nodes 1 IN 2 sa 3 sb 4 sc 5 se 6 sh 7 uq 8 um 9 ul 10 ux 11 ub 12 uc 13 ue 14 uo 15 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 15);
    net_in(1, 1.0f, va * 0.5f);
    net_cap(1, 2, r[M_C11]);
    net_res(2, 3, r[M_R18]);
    net_res(3, 0, r[M_R19]);
    net_res(4, 3, r[M_R20]);
    net_cap(4, 3, r[M_C12]);
    net_rail(4, va, r[M_R21]);
    net_res(5, 0, r[M_R22]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_cap(3, 6, r[M_C13]);
    net_dio(CA, 6, 4, d_ND[0], d_ND[1]);
    net_cap(4, 7, r[M_C14]);
    net_res(4, 8, pot((r[M_PM] * (1.0f - k_alog(p[P_MIDS])))));
    net_cap(8, 7, r[M_C15]);
    net_res(7, 0, r[M_R24]);
    net_res(4, 9, r[M_R23]);
    net_cap(9, 0, r[M_C16]);
    net_res(7, 10, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(10, 9, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_cap(10, 11, r[M_C17]);
    net_rail(11, va, r[M_R25]);
    net_res(11, 0, r[M_R26]);
    net_rail(12, va, r[M_R27]);
    net_res(13, 0, r[M_R28]);
    net_bjta(1, 12, 11, 13, 2e-11f, r[M_H]);
    net_cap(12, 14, r[M_C18]);
    net_res(14, 15, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(15, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_bjtc(1, 12, 11, 13, 2e-11f, 5.0f);
    net_finish(&S.s[1], 3, 15, 2.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 12, 7, newton0, (const uint32_t[]){ 1, 3582, 3582, 4094, 3583, 3582, 3582 },
                         (const uint32_t[]){ 17, 127, 127, 127, 127, 127, 127, 127, 127, 8, 127, 127 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024, 2048 }, 17u, 1u, 3582u, 127u, 0, 3);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 8, 5, newton1, (const uint32_t[]){ 123, 127, 123, 123, 251 },
                         (const uint32_t[]){ 31, 31, 2, 31, 31, 31, 31, 20 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64, 128 }, 31u, 123u, 128u, 20u, 0, 2);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
