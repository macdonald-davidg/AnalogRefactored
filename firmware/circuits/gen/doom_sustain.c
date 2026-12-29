/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Doom Sustain: written by firmware/circuits/kit.py from specs/doom_sustain.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_PS, M_PH, M_PT, M_PV, M_ND, M_H, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 39.0f, 390.0f, 100.0f, 470.0f, 1.0f, 10.0f, 1.0f, 6.2f, 100.0f, 470.0f, 0.1f, 10.0f, 6.2f, 100.0f, 470.0f, 0.1f, 10.0f, 470.0f, 470.0f, 100.0f, 10.0f, 2.2f, 1.0f, 0.00047f, 0.47f, 0.47f, 0.00047f, 0.47f, 0.47f, 0.00047f, 0.47f, 0.01f, 0.022f, 0.47f, 1.0f, 100.0f, 25.0f, 250.0f, 100.0f, 1.0f, 450.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f }, { 0.0002f, 2.6f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 15
enum { P_VOL, P_TONE, P_FUZZ, P_HIGH, P_INP, P_GE, P_K_ND, P_K_C1, P_K_C3, P_K_C6, P_K_C2, P_K_R11, P_K_C11, P_K_C10, P_SUPPLY };
#define NET_N 9
#define NET_M 5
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
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 3
#define CMASK { { 3, 3, 3 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CJ, CA, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[4]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 5, OS_LOG2 };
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
    popt(p[P_K_C3], 1.0f, 1000.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C3], 1.0f, 1000.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C3], 1.0f, 1000.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_C6], 1.0f, 1000.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C6], 1.0f, 1000.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C2]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C5]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C8]);
    popt(p[P_K_R11], 10.0f, 2000.0f, 0.001f, &r[M_R11]);
    popt(p[P_K_R11], 10.0f, 2000.0f, 0.001f, &r[M_R16]);
    popt(p[P_K_C11], 1.0f, 220.0f, 0.001f, &r[M_C11]);
    popt(p[P_K_C10], 0.5f, 100.0f, 0.001f, &r[M_C10]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float l_NA = k_ifgt(p[P_GE], 0.5f, 2.0f, 1.0f);
    const float *d_NA = dio[(int)l_NA - 1];
    const float l_NB = k_ifgt(p[P_GE], 0.5f, 8.0f, 1.0f);
    const float *d_NB = dio[(int)l_NB - 1];

    /* 1: booster, Fuzz | nodes 1 IN 2 a 3 b 4 c 5 e 6 t 7 w 8 z 9 zb */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 3, pot(k_ifgt(p[P_INP], 0.5f, r[M_R2], r[M_R1])));
    net_res(3, 0, r[M_R3]);
    net_res(4, 3, r[M_R4]);
    net_cap(4, 3, r[M_C2]);
    net_rail(4, va, r[M_R6]);
    net_res(5, 0, r[M_R5]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_cap(4, 6, r[M_C3]);
    net_res(6, 7, pot((r[M_PS] * (1.0f - k_lin(p[P_FUZZ])))));
    net_res(7, 0, pot(((r[M_PS] * k_lin(p[P_FUZZ])) + r[M_R7])));
    net_cap(7, 8, r[M_C4]);
    net_res(8, 9, r[M_R8]);
    net_res(9, 0, k_par(k_par((r[M_R10] / ((0.55f * r[M_R12]) / (r[M_R11] + 0.06f))), r[M_R9]), (r[M_H] * (r[M_R11] + 0.06f))));
    net_cap(9, 0, (r[M_C5] * ((0.55f * r[M_R12]) / (r[M_R11] + 0.06f))));
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_finish(&S.s[0], 1, 7, 1.0f, full, 0);

    /* 2: first clipper | nodes 1 IN 2 a 3 b 4 c 5 e 6 h 7 z 8 zb */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C4]);
    net_res(2, 3, r[M_R8]);
    net_res(3, 0, r[M_R9]);
    net_res(4, 3, r[M_R10]);
    net_cap(4, 3, r[M_C5]);
    net_rail(4, va, r[M_R12]);
    net_res(5, 0, r[M_R11]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_cap(3, 6, r[M_C6]);
    net_dio(CA, 6, 4, d_ND[0], d_ND[1]);
    net_cap(4, 7, r[M_C7]);
    net_res(7, 8, r[M_R13]);
    net_res(8, 0, k_par(k_par((r[M_R15] / ((0.55f * r[M_R17]) / (r[M_R16] + 0.06f))), r[M_R14]), (r[M_H] * (r[M_R16] + 0.06f))));
    net_cap(8, 0, (r[M_C8] * ((0.55f * r[M_R17]) / (r[M_R16] + 0.06f))));
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_finish(&S.s[1], 2, 4, 1.0f, full, 0);

    /* 3: second clipper | nodes 1 IN 2 a 3 b 4 c 5 e 6 h 7 q 8 l */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, va * 0.5f);
    net_cap(1, 2, r[M_C7]);
    net_res(2, 3, r[M_R13]);
    net_res(3, 0, r[M_R14]);
    net_res(4, 3, r[M_R15]);
    net_cap(4, 3, r[M_C8]);
    net_rail(4, va, r[M_R17]);
    net_res(5, 0, r[M_R16]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_cap(3, 6, r[M_C9]);
    net_dio(CJ, 6, 4, d_NA[0], d_NA[1]);
    net_dio(CJ, 4, 6, d_NB[0], d_NB[1]);
    net_cap(4, 7, r[M_C10]);
    net_res(7, 0, k_par(r[M_R18], r[M_PT]));
    net_res(4, 8, pot((r[M_PH] * (1.0f - k_lin(p[P_HIGH])))));
    net_cap(8, 0, r[M_C11]);
    net_res(8, 0, r[M_PT]);
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_finish(&S.s[2], 3, 4, 1.0f, full, 0);

    /* 4: tone control with High, last stage | nodes 1 IN 2 q 3 l 4 x 5 b 6 c 7 e 8 o 9 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, va * 0.5f);
    net_cap(1, 2, r[M_C10]);
    net_res(2, 0, r[M_R18]);
    net_res(1, 3, pot((r[M_PH] * (1.0f - k_lin(p[P_HIGH])))));
    net_cap(3, 0, r[M_C11]);
    net_res(2, 4, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(4, 3, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_cap(4, 5, r[M_C12]);
    net_rail(5, va, r[M_R19]);
    net_res(5, 0, r[M_R20]);
    net_rail(6, va, r[M_R21]);
    net_res(7, 0, r[M_R22]);
    net_bjta(1, 6, 5, 7, 2e-11f, r[M_H]);
    net_cap(6, 8, r[M_C13]);
    net_res(8, 9, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(9, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_bjtc(1, 6, 5, 7, 2e-11f, 5.0f);
    net_finish(&S.s[3], 1, 9, 2.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 2, newton0, (const uint32_t[]){ 31, 31 },
                         (const uint32_t[]){ 3, 3, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16 }, 3u, 31u, 31u, 3u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 3, newton1, (const uint32_t[]){ 27, 31, 27 },
                         (const uint32_t[]){ 7, 7, 2, 7, 7 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16 }, 7u, 27u, 27u, 7u, 1, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 4, newton2, (const uint32_t[]){ 27, 31, 31, 27 },
                         (const uint32_t[]){ 15, 15, 6, 15, 15 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16 }, 15u, 27u, 27u, 15u, 1, 1);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 2, newton0, (const uint32_t[]){ 7, 15 },
                         (const uint32_t[]){ 3, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 3u, 7u, 8u, 3u, 0, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
    run3(&S.s[3], x, n);
}
