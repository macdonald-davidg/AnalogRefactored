/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Wide Fuzz: written by firmware/circuits/kit.py from specs/wide_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 2
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R27, M_R28, M_R29, M_R30, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_PE, M_PO, M_PB, M_ND, M_HA, M_HB, M_RS, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 22.0f, 100.0f, 100.0f, 1.8f, 47.0f, 470.0f, 10.0f, 47.0f, 3.3f, 220.0f, 150.0f, 10.0f, 10.0f, 0.47f, 0.47f, 100.0f, 22.0f, 10.0f, 1.8f, 22.0f, 100.0f, 47.0f, 10.0f, 22.0f, 10.0f, 100.0f, 15.0f, 10.0f, 1.0f, 100.0f, 10.0f, 0.0022f, 10.0f, 0.1f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 0.001f, 0.1f, 10.0f, 10.0f, 50.0f, 10.0f, 50.0f, 2.0f, 120.0f, 56.0f, 1.0f },
    { /* Later */ 100.0f, 100.0f, 100.0f, 1.8f, 47.0f, 470.0f, 10.0f, 47.0f, 0.002f, 220.0f, 150.0f, 10.0f, 10.0f, 0.47f, 0.47f, 100.0f, 22.0f, 10.0f, 2.0f, 22.0f, 100.0f, 47.0f, 10.0f, 22.0f, 10.0f, 100.0f, 15.0f, 10.0f, 1.0f, 100.0f, 10.0f, 0.001f, 10.0f, 0.1f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 0.001f, 0.1f, 10.0f, 10.0f, 50.0f, 10.0f, 50.0f, 2.0f, 120.0f, 56.0f, 1.0f },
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
enum { P_BAL, P_EXP, P_VERSION, P_TONE, P_OCT, P_K_ND, P_K_C1, P_K_C2, P_K_C13, P_K_C12, P_K_HA, P_K_HB, P_K_RS, P_SUPPLY };
#define NET_N 21
#define NET_M 10
#define NET_P 7
#define NET_S 1
#ifndef NET_WORK
#define NET_WORK 200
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
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 3
#define CMASK { { 3, 3, 3 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 7
#define CMASK { { 3, 0, 0, 3, 0, 3, 3 }, { 3, 3, 0, 3, 3, 3, 3 }, { 0, 3, 3, 3, 3, 3, 2 }, { 3, 3, 0, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3, 3 }, { 3, 3, 0, 2, 3, 2, 3 } }
#define CTYPE { CJ, CJ, CA, CJ, CJ, CJ, CJ }
#define CIDLE 3
#define CMID 2
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[3]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 4, OS_LOG2 };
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
    popt(p[P_K_C1], 0.01f, 10.0f, 1.0f, &r[M_C1]);
    popt(p[P_K_C2], 0.1f, 47.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_C13], 1.0f, 470.0f, 0.001f, &r[M_C13]);
    popt(p[P_K_C12], 0.1f, 22.0f, 0.001f, &r[M_C12]);
    popt(p[P_K_HA], 50.0f, 600.0f, 1.0f, &r[M_HA]);
    popt(p[P_K_HB], 20.0f, 400.0f, 1.0f, &r[M_HB]);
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

    /* 1: preamplifier | nodes 1 IN 2 i 3 b 4 k 5 VA 6 c 7 e2 8 e 9 j */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, 0.0f);
    net_rail(5, va, 1e-6f);
    net_res(1, 2, r[M_R1] + r[M_RS]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 4, r[M_R2]);
    net_res(3, 0, r[M_R3]);
    net_bjta(1, 5, 6, 7, 2e-11f, r[M_HA]);
    net_res(8, 0, r[M_R4]);
    net_res(5, 6, r[M_R5]);
    net_cap(5, 6, r[M_C2]);
    net_bjta(1, 6, 3, 8, 2e-11f, r[M_HA]);
    net_res(7, 0, r[M_R7]);
    net_res(7, 4, r[M_R6]);
    net_cap(7, 9, r[M_C3]);
    net_res(9, 4, r[M_R8]);
    net_cap(4, 0, r[M_C4]);
    net_bjtc(1, 6, 3, 8, 2e-11f, 5.0f);
    net_finish(&S.s[0], 2, 7, 1.0f, full, 0);

    /* 2: phase splitter, octave pair, clippers, tone switch | nodes 1 IN 2 x 3 y 4 r 5 b 6 c 7 e 8 f 9 b4 10 g 11 b5 12 s 13 q 14 d 15 t 16 u 17 m 18 v 19 z 20 w 21 a */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 21);
    net_in(1, 1.0f, 1.0f);
    net_cap(1, 2, r[M_C5]);
    net_res(2, 3, pot((r[M_PE] * (1.0f - k_lin(p[P_EXP])))));
    net_res(3, 4, pot((r[M_PE] * k_lin(p[P_EXP]))));
    net_res(4, 0, r[M_R9]);
    net_cap(3, 5, r[M_C6]);
    net_rail(5, va, r[M_R10]);
    net_res(5, 0, r[M_R11]);
    net_bjta(1, 6, 5, 7, 2e-11f, r[M_HA]);
    net_rail(6, va, r[M_R12]);
    net_res(7, 0, r[M_R13]);
    net_cap(6, 8, r[M_C7]);
    net_res(8, 9, r[M_R15]);
    net_cap(7, 10, r[M_C8]);
    net_res(10, 11, r[M_R14]);
    net_rail(9, va, r[M_R16]);
    net_res(9, 0, pot((r[M_R17] + (r[M_PO] * k_lin(p[P_OCT])))));
    net_rail(11, va, r[M_R21]);
    net_res(11, 0, pot((r[M_R20] + (r[M_PO] * (1.0f - k_lin(p[P_OCT]))))));
    net_bjta(1, 12, 9, 13, 2e-11f, r[M_HB] * 1.1f);
    net_res(13, 0, r[M_R19]);
    net_cap(13, 0, r[M_C9]);
    net_rail(12, va, r[M_R18]);
    net_cap(12, 14, r[M_C10]);
    net_dio(CA, 14, 0, d_ND[0], d_ND[1]);
    net_cap(14, 15, r[M_C11]);
    net_res(15, 16, r[M_R22]);
    net_res(16, 0, r[M_R23]);
    net_res(15, 17, r[M_R24]);
    net_cap(17, 0, r[M_C13]);
    net_res(17, 18, r[M_R25]);
    net_cap(15, 18, r[M_C12]);
    net_res(16, 19, pot(k_ifgt(p[P_TONE], 0.5f, 1000000.0f, 0.002f)));
    net_res(18, 19, pot(k_ifgt(p[P_TONE], 0.5f, 0.002f, 1000000.0f)));
    net_res(19, 20, pot((r[M_PB] * (1.0f - k_lin(p[P_BAL])))));
    net_res(20, 0, pot((r[M_PB] * k_lin(p[P_BAL]))));
    net_cap(20, 21, r[M_C14]);
    net_res(21, 0, 10.5f);
    net_bjta(1, 12, 11, 13, 2e-11f, r[M_HB] * 0.9f);
    net_bjtc(1, 12, 9, 13, 2e-11f, 5.0f);
    net_bjtc(1, 12, 11, 13, 2e-11f, 5.0f);
    net_bjtc(1, 6, 5, 7, 2e-11f, 5.0f);
    net_finish(&S.s[1], 4, 20, 1.0f, full, 0);

    /* 3: output stage | nodes 1 IN 2 b 3 c 4 e 5 out */
    net_begin(2.0 * 44.1, 5);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C14]);
    net_rail(2, va, r[M_R26]);
    net_res(2, 0, r[M_R27]);
    net_bjta(1, 3, 2, 4, 2e-11f, 52.0f);
    net_rail(3, va, r[M_R28]);
    net_res(4, 0, r[M_R29]);
    net_short(3, 5, r[M_C15]);
    net_res(5, 0, r[M_R30]);
    net_bjtc(1, 3, 2, 4, 2e-11f, 5.0f);
    net_finish(&S.s[2], 1, 5, 1.9f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 3, newton0, (const uint32_t[]){ 15, 13, 15 },
                         (const uint32_t[]){ 7, 7, 7, 7 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 7u, 13u, 13u, 7u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 10, 7, newton1, (const uint32_t[]){ 11, 20, 992, 24, 996, 1000, 7 },
                         (const uint32_t[]){ 65, 65, 83, 105, 58, 62, 62, 62, 62, 62 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64, 128, 256, 512 }, 65u, 3u, 992u, 62u, 0, 3);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 1, 2, newton2, (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1 }, 3u, 1u, 0u, 3u, 0, 1);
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
