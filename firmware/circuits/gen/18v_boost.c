/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* 18V Boost: written by firmware/circuits/kit.py from specs/18v_boost.py; do not edit. */

#define PW 0.002f
#define N_VER 2
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_PG, M_PB, M_PT, M_PV, M_H, M_RS, M_N };
static const float parts[N_VER][M_N] = {
    { /* Later */ 120.0f, 150.0f, 4.7f, 1.8f, 0.47f, 1.2f, 12.0f, 4.7f, 4.7f, 39.0f, 5.6f, 180.0f, 33.0f, 3.9f, 1.0f, 0.22f, 22.0f, 0.00022f, 10.0f, 22.0f, 0.1f, 0.01f, 0.01f, 0.1f, 22.0f, 0.0001f, 10.0f, 0.22f, 1.0f, 100.0f, 100.0f, 100.0f, 400.0f, 1.0f },
    { /* Early */ 120.0f, 150.0f, 4.7f, 1.8f, 0.47f, 1.2f, 12.0f, 4.7f, 4.7f, 39.0f, 5.6f, 180.0f, 33.0f, 3.9f, 1.0f, 0.22f, 22.0f, 0.00022f, 4.7f, 22.0f, 0.1f, 0.01f, 0.01f, 0.1f, 22.0f, 0.0001f, 4.7f, 4.7f, 1.0f, 100.0f, 100.0f, 100.0f, 400.0f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 14
enum { P_DRIVE, P_TREBLE, P_BASS, P_VOL, P_VERSION, P_K_C1, P_K_C2, P_K_R7, P_K_C3, P_K_C7, P_K_C6, P_K_H, P_K_RS, P_SUPPLY };
#define NET_N 21
#define NET_M 11
#define NET_P 6
#define NET_S 1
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
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 6
#define CMASK { { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ, CJ }
#define CIDLE 3
#define CMID 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 11, OS_LOG2 };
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
    popt(p[P_K_C2], 0.1f, 100.0f, 1.0f, &r[M_C2]);
    popt(p[P_K_R7], 1.0f, 100.0f, 1.0f, &r[M_R7]);
    popt(p[P_K_C3], 10.0f, 2000.0f, 1e-06f, &r[M_C3]);
    popt(p[P_K_C7], 1.0f, 47.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_C7], 1.0f, 47.0f, 0.001f, &r[M_C8]);
    popt(p[P_K_C6], 10.0f, 470.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_H], 50.0f, 1000.0f, 1.0f, &r[M_H]);
    popt(p[P_K_RS], 0.1f, 50.0f, 1.0f, &r[M_RS]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VH = ((2.0f * va) - 0.7f);

    /* 1: preamplifier and tone stage | nodes 1 IN 2 i 3 b 4 c 5 e 6 k 7 g 8 c2 9 e2 10 n 11 b1 12 bw 13 b2 14 f 15 s 16 t1 17 tw 18 t2 19 d 20 c3 21 e3 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 21);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_RS]);
    net_cap(2, 3, r[M_C1]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_rail(4, v_VH, r[M_R1]);
    net_res(3, 6, r[M_R2]);
    net_res(5, 0, r[M_R3]);
    net_res(5, 7, pot((r[M_PG] * k_alog((100.0f - p[P_DRIVE])))));
    net_cap(7, 0, r[M_C2]);
    net_bjta(1, 8, 4, 9, 2e-11f, r[M_H]);
    net_cap(4, 8, r[M_C3]);
    net_rail(8, v_VH, r[M_R4]);
    net_res(9, 6, r[M_R5]);
    net_res(6, 0, r[M_R6]);
    net_cap(6, 0, r[M_C5]);
    net_res(8, 5, r[M_R7]);
    net_cap(8, 10, r[M_C4]);
    net_res(10, 11, r[M_R8]);
    net_res(11, 12, pot((r[M_PB] * (1.0f - k_lin(p[P_BASS])))));
    net_res(12, 13, pot((r[M_PB] * k_lin(p[P_BASS]))));
    net_cap(11, 13, r[M_C6]);
    net_res(13, 14, r[M_R9]);
    net_res(12, 15, r[M_R10]);
    net_cap(10, 16, r[M_C7]);
    net_res(16, 17, pot((r[M_PT] * (1.0f - k_lin(p[P_TREBLE])))));
    net_res(17, 18, pot((r[M_PT] * k_lin(p[P_TREBLE]))));
    net_cap(18, 14, r[M_C8]);
    net_res(17, 15, r[M_R11]);
    net_cap(15, 19, r[M_C9]);
    net_rail(19, v_VH, r[M_R12]);
    net_res(19, 0, r[M_R13]);
    net_bjta(1, 20, 19, 21, 2e-11f, r[M_H]);
    net_rail(20, v_VH, r[M_R14]);
    net_res(21, 0, r[M_R15]);
    net_cap(21, 0, r[M_C12]);
    net_cap(19, 20, r[M_C11]);
    net_short(20, 14, r[M_C10]);
    net_bjtc(1, 8, 4, 9, 2e-11f, 5.0f);
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_bjtc(1, 20, 19, 21, 2e-11f, 5.0f);
    net_finish(&S.s[0], 3, 20, 1.0f, full, 0);

    /* 2: volume | nodes 1 IN 2 v 3 w */
    net_begin(2.0 * 44.1, 3);
    net_in(1, 1.0f, va);
    net_short(1, 2, r[M_C13]);
    net_res(2, 3, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(3, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_finish(&S.s[1], 0, 3, 0.5f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 11, 6, newton0, (const uint32_t[]){ 1535, 1535, 2038, 1526, 1535, 1526 },
                         (const uint32_t[]){ 27, 63, 63, 27, 63, 63, 63, 63, 63, 36, 63 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64, 128, 256, 512, 1024 }, 19u, 9u, 1526u, 63u, 0, 3);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 0, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0 }, 0u, 0u, 0u, 0u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
}

static void run_low(float *x, int n)
{
    run1(&S.s[1], x, n);
}
