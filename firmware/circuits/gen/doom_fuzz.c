/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Doom Fuzz: written by firmware/circuits/kit.py from specs/doom_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R27, M_R28, M_R29, M_R30, M_R31, M_R32, M_R33, M_R34, M_R35, M_R36, M_R37, M_R38, M_R39, M_R40, M_R41, M_R42, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_C18, M_C19, M_C20, M_C21, M_C22, M_C23, M_C24, M_C25, M_PG, M_PT, M_PB, M_PV, M_JB, M_JV, M_ND, M_HB, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 1000.0f, 10.0f, 22.0f, 4.7f, 2.2f, 1.5f, 2.2f, 1.0f, 10.0f, 220.0f, 100.0f, 4.7f, 10.0f, 1.0f, 100.0f, 27.0f, 1.0f, 100.0f, 27.0f, 1.8f, 10.0f, 10.0f, 47.0f, 10.0f, 10.0f, 120.0f, 1.0f, 10.0f, 10.0f, 27.0f, 1.0f, 100.0f, 10.0f, 3.3f, 3.3f, 100.0f, 10.0f, 100.0f, 10.0f, 100.0f, 1.0f, 0.047f, 1.0f, 2.2f, 4.7e-05f, 0.033f, 1.0f, 1.0f, 1.0f, 47.0f, 1.0f, 0.001f, 0.047f, 0.0047f, 1.0f, 4.7e-05f, 0.015f, 1.0f, 4.7e-05f, 0.015f, 0.15f, 0.047f, 4.7e-05f, 1.0f, 1.0f, 10.0f, 50.0f, 50.0f, 50.0f, 50.0f, 14.0f, -0.53f, 1.0f, 400.0f },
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
enum { P_VOL, P_BASS, P_TREBLE, P_GAIN, P_MODE, P_K_ND, P_K_C2, P_K_C5, P_K_C12, P_K_C16, P_K_C20, P_K_C19, P_SUPPLY };
#define NET_N 23
#define NET_M 13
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
#define COFFMAX 1
#define NET_CALL INL
#ifndef CLOOSE
#define CLOOSE 1.5f
#endif                                               /* a costly circuit: samples that need many iterations may stop earlier */
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 4
#define CMASK { { 3, 3, 0, 0 }, { 3, 3, 3, 3 }, { 3, 2, 3, 3 }, { 3, 2, 3, 3 } }
#define CTYPE { CF, CF, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 6
#define CMASK { { 3, 0, 3, 0, 0, 3 }, { 3, 3, 3, 0, 3, 3 }, { 3, 3, 3, 0, 3, 3 }, { 0, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CA, CJ, CJ }
#define CIDLE 2
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[4]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 3, OS_LOG2 };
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
    int ver = 0;
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_C2], 1.0f, 1000.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_C5], 1.0f, 470.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_C12], 1.0f, 470.0f, 0.001f, &r[M_C12]);
    popt(p[P_K_C16], 1.0f, 470.0f, 0.001f, &r[M_C16]);
    popt(p[P_K_C20], 10.0f, 1000.0f, 0.001f, &r[M_C20]);
    popt(p[P_K_C19], 1.0f, 220.0f, 0.001f, &r[M_C19]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: discrete op-amp | nodes 1 IN 2 a 3 b 4 f 5 g 6 d 7 s 8 VA 9 m 10 o 11 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 11);
    net_in(1, 1.0f, 0.0f);
    net_rail(8, va, 1e-6f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_rail(3, v_VB, r[M_R2]);
    net_opamp(3, 4, 4);
    net_cap(4, 5, r[M_C2]);
    net_rail(5, v_VB, r[M_R4]);
    net_jsat(6, 5, 7, r[M_JB], r[M_JV]);
    net_jsat(8, 9, 7, r[M_JB], r[M_JV]);
    net_res(7, 0, r[M_R5]);
    net_res(8, 6, r[M_R6]);
    net_bjta(-1, 10, 6, 8, 2e-11f, 200.0f);
    net_res(10, 0, r[M_R9]);
    net_res(9, 10, pot((r[M_R8] + (r[M_PG] * k_alog(p[P_GAIN])))));
    net_res(9, 11, r[M_R7]);
    net_cap(11, 0, r[M_C3]);
    net_bjtc(-1, 10, 6, 8, 2e-11f, 5.0f);
    const float g0[] = { -0.34f, -0.34f, 0.6f, (0.6f - (va / 2.0f)) };
    net_finish(&S.s[0], 3, 10, 1.0f, full, g0);

    /* 2: phase splitter, octave pair, clippers | nodes 1 IN 2 x 3 b 4 c 5 e 6 f 7 b4 8 g 9 b5 10 s 11 q 12 d 13 j 14 n 15 h 16 p 17 p0 18 u 19 v 20 VB 21 z 22 z2 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 22);
    net_in(1, 1.0f, v_VB);
    net_rail(20, v_VB, 1e-6f);
    net_res(1, 2, r[M_R10]);
    net_cap(2, 0, r[M_C5]);
    net_cap(2, 3, r[M_C6]);
    net_rail(3, va, r[M_R11]);
    net_res(3, 0, r[M_R12]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_HB]);
    net_rail(4, va, r[M_R13]);
    net_res(5, 0, r[M_R14]);
    net_cap(4, 6, r[M_C7]);
    net_res(6, 7, r[M_R15]);
    net_cap(5, 8, r[M_C8]);
    net_res(8, 9, r[M_R18]);
    net_rail(7, va, r[M_R16]);
    net_res(7, 0, r[M_R17]);
    net_rail(9, va, r[M_R19]);
    net_res(9, 0, r[M_R20]);
    net_bjta(1, 10, 7, 11, 2e-11f, r[M_HB]);
    net_bjta(1, 10, 9, 11, 2e-11f, r[M_HB]);
    net_res(11, 0, r[M_R21]);
    net_cap(11, 0, r[M_C9]);
    net_rail(10, va, r[M_R22]);
    net_cap(10, 12, r[M_C10]);
    net_dio(CA, 12, 0, d_ND[0], d_ND[1]);
    net_res(12, 13, r[M_R24]);
    net_cap(13, 0, r[M_C12]);
    net_res(13, 14, r[M_R25]);
    net_cap(14, 0, r[M_C13]);
    net_cap(12, 15, r[M_C11]);
    net_res(15, 14, r[M_R23]);
    net_cap(14, 16, r[M_C14]);
    net_res(16, 17, pot((r[M_R26] + k_ifgt(p[P_MODE], 0.5f, 1000000.0f, 0.0f))));
    net_res(12, 18, r[M_R29]);
    net_cap(18, 0, r[M_C16]);
    net_cap(18, 19, r[M_C17]);
    net_res(19, 17, pot((r[M_R30] + k_ifgt(p[P_MODE], 0.5f, 0.0f, 1000000.0f))));
    net_opamp(20, 17, 21);
    net_res(17, 21, pot(k_ifgt(p[P_MODE], 0.5f, r[M_R31], r[M_R27])));
    net_cap(17, 21, k_ifgt(p[P_MODE], 0.5f, r[M_C18], r[M_C15]));
    net_res(21, 22, pot(k_ifgt(p[P_MODE], 1.5f, 10000000.0f, k_ifgt(p[P_MODE], 0.5f, r[M_R32], r[M_R28]))));
    net_res(1, 22, pot(k_ifgt(p[P_MODE], 1.5f, 0.002f, 10000000.0f)));
    net_res(22, 20, r[M_R33]);
    net_bjtc(1, 10, 7, 11, 2e-11f, 5.0f);
    net_bjtc(1, 10, 9, 11, 2e-11f, 5.0f);
    net_finish(&S.s[1], 4, 22, 1.0f, full, 0);

    /* 3: Treble, Bass | nodes 1 IN 2 y 3 m 4 o 5 wt 6 t 7 wb 8 x 9 h 10 l */
    net_begin(2.0 * 44.1, 10);
    net_in(1, 1.0f, v_VB);
    net_rail(1, v_VB, r[M_R33]);
    net_res(1, 2, r[M_R34]);
    net_opamp(2, 3, 4);
    net_res(3, 4, r[M_R38]);
    net_res(2, 5, pot((r[M_PT] * (1.0f - k_lin(p[P_TREBLE])))));
    net_res(5, 3, pot((r[M_PT] * k_lin(p[P_TREBLE]))));
    net_cap(5, 6, r[M_C19]);
    net_res(6, 0, r[M_R35]);
    net_res(2, 7, pot((r[M_PB] * (1.0f - k_lin(p[P_BASS])))));
    net_res(7, 3, pot((r[M_PB] * k_lin(p[P_BASS]))));
    net_cap(7, 8, r[M_C20]);
    net_cap(8, 9, r[M_C21]);
    net_rail(9, v_VB, r[M_R37]);
    net_opamp(9, 10, 10);
    net_res(10, 8, r[M_R36]);
    net_finish(&S.s[2], 0, 4, 1.0f, full, 0);

    /* 4: Level | nodes 1 IN 2 k 3 w 4 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 4);
    net_in(1, 1.0f, v_VB);
    net_cap(1, 2, r[M_C23]);
    net_res(2, 3, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(3, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_short(3, 4, r[M_C24]);
    net_res(4, 0, r[M_R39]);
    net_finish(&S.s[3], 0, 4, 2.9f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 4, newton0, (const uint32_t[]){ 3, 4, 0, 4 },
                         (const uint32_t[]){ 0, 0, 12 },
                         (const uint32_t[]){ 1, 3, 4 }, 1u, 3u, 4u, 12u, 0, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 13, 6, newton1, (const uint32_t[]){ 11, 20, 24, 4064, 4068, 4072 },
                         (const uint32_t[]){ 1, 1, 19, 37, 54, 62, 62, 62, 62, 62, 62, 62, 62 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 4128, 4160, 4224, 4352, 4608, 5120, 6144, 8160 }, 1u, 3u, 8160u, 62u, 1, 2);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0, 0, 0 },
                         (const uint32_t[]){ 7, 7, 7 }, 0u, 7u, 7u, 0u, 1, 0);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 1, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 1 }, 0u, 1u, 1u, 0u, 1, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    for (int i = 0; i < n; i++)
        x[i] = clampf(x[i], -3.2f, 3.2f);
}

static void run_low(float *x, int n)
{
    run2(&S.s[2], x, n);
    for (int i = 0; i < n; i++)
        x[i] = clampf(x[i], -3.17f, 3.17f);
    run3(&S.s[3], x, n);
}
