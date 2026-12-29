/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Switch Oct: written by firmware/circuits/kit.py from specs/switch_oct.py; do not edit. */

#define PW 0.002f
#define N_VER 2
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_CM1, M_CM2, M_C13, M_C14, M_C15, M_PS, M_PT, M_PV, M_ND, M_H, M_RS, M_N };
static const float parts[N_VER][M_N] = {
    { /* Late red */ 1000.0f, 47.0f, 1.0f, 47.0f, 100.0f, 100.0f, 4.7f, 4.7f, 12.0f, 100.0f, 100.0f, 0.22f, 150.0f, 15.0f, 1.0f, 10.0f, 22.0f, 4.7f, 470.0f, 47.0f, 10.0f, 1.5f, 100.0f, 100.0f, 0.1f, 0.001f, 0.1f, 1.0f, 1.0f, 1.0f, 1.0f, 22.0f, 1.0f, 0.0027f, 0.0056f, 0.015f, 0.047f, 1.0f, 1.0f, 50.0f, 50.0f, 50.0f, 2.0f, 478.0f, 1.0f },
    { /* Early blue */ 1000.0f, 47.0f, 1.0f, 47.0f, 100.0f, 100.0f, 4.7f, 4.7f, 0.002f, 100.0f, 100.0f, 0.22f, 150.0f, 15.0f, 1.0f, 10.0f, 22.0f, 4.7f, 470.0f, 47.0f, 10.0f, 1.5f, 100.0f, 100.0f, 0.1f, 0.001f, 0.1f, 1.0f, 1.0f, 1.0f, 1.0f, 22.0f, 1.0f, 0.0033f, 0.0056f, 0.015f, 0.047f, 1.0f, 1.0f, 50.0f, 50.0f, 50.0f, 2.0f, 236.0f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 13
enum { P_VOL, P_TONE, P_SUS, P_VERSION, P_OCT, P_MID, P_K_ND, P_K_C1, P_K_C10, P_K_C13, P_K_H, P_K_RS, P_SUPPLY };
#define NET_N 17
#define NET_M 8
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
#define NET_CALL static
#ifndef CLOOSE
#define CLOOSE 1.5f
#endif                                               /* a costly circuit: samples that need many iterations may stop earlier */
#ifndef CTOL
#define CTOL 0.6f
#endif
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 7
#define CMASK { { 3, 0, 3, 0, 3, 3, 3 }, { 3, 3, 3, 3, 2, 2, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 2, 2, 3 }, { 3, 0, 3, 2, 3, 3, 3 }, { 3, 0, 3, 2, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ, CJ, CJ }
#define CIDLE 2
#define CMID 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 3
#define CMASK { { 3, 0, 3 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CJ, CA, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[3]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 8, OS_LOG2 };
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
    int ver = pick(p[P_VERSION], N_VER);
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_C1], 1.0f, 1000.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C10], 0.5f, 47.0f, 0.001f, &r[M_C10]);
    popt(p[P_K_C13], 1.0f, 470.0f, 0.001f, &r[M_C13]);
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

    /* 1: preamplifier, rectifier, Sustain | nodes 1 IN 2 i 3 b 4 c 5 e 6 c2 7 e2 8 k 9 p 10 q 11 r 12 s 13 f 14 w 15 y 16 VA 17 z */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 17);
    net_in(1, 1.0f, 0.0f);
    net_rail(16, va, 1e-6f);
    net_res(1, 2, r[M_RS]);
    net_cap(2, 3, r[M_C1]);
    net_res(2, 0, r[M_R1]);
    net_res(16, 4, r[M_R2]);
    net_res(5, 0, r[M_R3]);
    net_bjta(1, 6, 4, 7, 2e-11f, r[M_H]);
    net_res(16, 6, r[M_R8]);
    net_res(7, 0, r[M_R7]);
    net_cap(3, 7, r[M_C2]);
    net_res(3, 8, r[M_R4]);
    net_res(8, 7, r[M_R6]);
    net_res(8, 0, r[M_R5]);
    net_cap(8, 0, r[M_C3]);
    net_cap(6, 9, r[M_C4]);
    net_res(9, 0, r[M_R24]);
    net_dio(CJ, 10, 9, 0.0002f, 1.3f);
    net_cap(7, 11, r[M_C5]);
    net_res(11, 0, r[M_R11]);
    net_dio(CJ, 12, 11, 0.0002f, 1.3f);
    net_res(16, 12, r[M_R23]);
    net_res(16, 10, r[M_R10]);
    net_res(10, 9, pot(k_ifgt(p[P_OCT], 0.5f, 1000000.0f, 0.002f)));
    net_res(10, 12, pot(k_ifgt(p[P_OCT], 0.5f, 0.002f, 1000000.0f)));
    net_cap(10, 13, r[M_C6]);
    net_res(13, 14, pot((r[M_R9] + (r[M_PS] * (1.0f - k_lin(p[P_SUS]))))));
    net_res(14, 0, pot((r[M_R12] + (r[M_PS] * k_lin(p[P_SUS])))));
    net_cap(14, 15, r[M_C7]);
    net_res(16, 15, r[M_R13]);
    net_res(15, 0, r[M_R14]);
    net_bjta(1, 16, 15, 17, 2e-11f, r[M_H]);
    net_res(17, 0, r[M_R15]);
    net_cap(17, 0, r[M_C8]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_bjtc(1, 6, 4, 7, 2e-11f, 5.0f);
    net_finish(&S.s[0], 5, 14, 1.0f, full, 0);

    /* 2: clipping stage and tone control | nodes 1 IN 2 b 3 c 4 e 5 d 6 t 7 w 8 h 9 a */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C7]);
    net_rail(2, va, r[M_R13]);
    net_res(2, 0, r[M_R14]);
    net_bjta(1, 3, 2, 4, 2e-11f, r[M_H]);
    net_rail(3, va, r[M_R16]);
    net_res(4, 0, r[M_R15]);
    net_cap(4, 0, r[M_C8]);
    net_cap(3, 5, r[M_C9]);
    net_dio(CA, 5, 0, d_ND[0], d_ND[1]);
    net_cap(5, 6, (r[M_C10] + k_ifgt(p[P_MID], 1.5f, r[M_CM2], k_ifgt(p[P_MID], 0.5f, r[M_CM1], 0.0f))));
    net_res(6, 7, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(7, 8, pot(((r[M_PT] * k_lin(p[P_TONE])) + r[M_R18])));
    net_res(5, 8, r[M_R17]);
    net_cap(8, 0, r[M_C13]);
    net_cap(7, 9, r[M_C14]);
    net_res(9, 0, k_par(k_par(r[M_R19], r[M_R20]), (r[M_H] * 1.7f)));
    net_bjtc(1, 3, 2, 4, 2e-11f, 5.0f);
    net_finish(&S.s[1], 2, 7, 1.0f, full, 0);

    /* 3: output stage | nodes 1 IN 2 b 3 c 4 e 5 v 6 out */
    net_begin(2.0 * 44.1, 6);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C14]);
    net_rail(2, va, r[M_R19]);
    net_res(2, 0, r[M_R20]);
    net_bjta(1, 3, 2, 4, 2e-11f, r[M_H]);
    net_rail(3, va, r[M_R21]);
    net_res(4, 0, r[M_R22]);
    net_cap(3, 5, r[M_C15]);
    net_res(5, 6, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_res(6, 0, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_bjtc(1, 3, 2, 4, 2e-11f, 5.0f);
    net_finish(&S.s[2], 1, 6, 1.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 8, 7, newton0, (const uint32_t[]){ 23, 104, 127, 232, 23, 23, 104 },
                         (const uint32_t[]){ 117, 117, 117, 79, 117, 79, 79, 8 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64, 128 }, 53u, 23u, 104u, 79u, 0, 2);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 3, newton1, (const uint32_t[]){ 3, 60, 61 },
                         (const uint32_t[]){ 5, 5, 7, 7, 7, 7 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32 }, 5u, 1u, 60u, 7u, 0, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 2, newton2, (const uint32_t[]){ 1, 3 },
                         (const uint32_t[]){ 3, 3 },
                         (const uint32_t[]){ 1, 2 }, 3u, 1u, 2u, 3u, 0, 1);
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
