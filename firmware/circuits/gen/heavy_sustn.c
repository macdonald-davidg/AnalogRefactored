/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Heavy Sustn: written by firmware/circuits/kit.py from specs/heavy_sustn.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R23, M_R24, M_R25, M_R26, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_C18, M_PS, M_PB, M_PT, M_PV, M_ND, M_H, M_H2, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 47.0f, 100.0f, 470.0f, 0.13f, 22.0f, 1.0f, 10.0f, 470.0f, 470.0f, 0.13f, 22.0f, 10.0f, 470.0f, 470.0f, 0.13f, 22.0f, 100.0f, 2.2f, 100.0f, 2000.0f, 2000.0f, 470.0f, 100.0f, 22.0f, 2.2f, 0.1f, 0.0f, 0.47f, 0.1f, 0.001f, 0.1f, 0.00047f, 0.1f, 0.1f, 0.00047f, 0.1f, 0.00047f, 0.1f, 0.00047f, 0.0047f, 0.47f, 0.47f, 0.1f, 100.0f, 500.0f, 500.0f, 100.0f, 1.0f, 400.0f, 200.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 15
enum { P_VOL, P_BASS, P_TREBLE, P_SUS, P_K_ND, P_K_C1, P_K_C3, P_K_C5, P_K_C4, P_K_C8, P_K_C2, P_K_R10, P_K_C13, P_K_C15, P_SUPPLY };
#define NET_N 15
#define NET_M 7
#define NET_P 3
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
static struct { net_t s[4]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 7, OS_LOG2 };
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
    popt(p[P_K_C3], 1.0f, 2200.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C5], 0.1f, 47.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_C4], 1.0f, 1000.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C4], 1.0f, 1000.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C4], 1.0f, 1000.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_C8], 1.0f, 1000.0f, 0.001f, &r[M_C8]);
    popt(p[P_K_C8], 1.0f, 1000.0f, 0.001f, &r[M_C11]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C2]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C7]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C10]);
    popt(p[P_K_R10], 10.0f, 2000.0f, 0.001f, &r[M_R10]);
    popt(p[P_K_R10], 10.0f, 2000.0f, 0.001f, &r[M_R15]);
    popt(p[P_K_C13], 5.0f, 1000.0f, 0.001f, &r[M_C13]);
    popt(p[P_K_C15], 0.5f, 100.0f, 0.001f, &r[M_C15]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: booster, Sustain | nodes 1 IN 2 a 3 b 4 c 5 e 6 t 7 w 8 z 9 zb */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 3, r[M_R1]);
    net_res(3, 0, r[M_R2]);
    net_res(4, 3, r[M_R3]);
    net_cap(4, 3, r[M_C2]);
    net_rail(4, va, r[M_R5]);
    net_res(5, 0, r[M_R4]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_cap(5, 0, r[M_C3]);
    net_cap(4, 6, r[M_C4]);
    net_res(6, 7, pot((r[M_PS] * (1.0f - k_alog(p[P_SUS])))));
    net_cap(6, 7, r[M_C5]);
    net_res(7, 0, pot(((r[M_PS] * k_alog(p[P_SUS])) + r[M_R6])));
    net_cap(7, 8, r[M_C6]);
    net_res(8, 9, r[M_R7]);
    net_res(9, 0, k_par(k_par((r[M_R9] / ((0.55f * r[M_R11]) / (r[M_R10] + 0.06f))), r[M_R8]), (r[M_H] * (r[M_R10] + 0.06f))));
    net_cap(9, 0, (r[M_C7] * ((0.55f * r[M_R11]) / (r[M_R10] + 0.06f))));
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_finish(&S.s[0], 1, 7, 1.0f, full, 0);

    /* 2: first clipper | nodes 1 IN 2 a 3 b 4 c 5 e 6 h 7 z 8 zb */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C6]);
    net_res(2, 3, r[M_R7]);
    net_res(3, 0, r[M_R8]);
    net_res(4, 3, r[M_R9]);
    net_cap(4, 3, r[M_C7]);
    net_rail(4, va, r[M_R11]);
    net_res(5, 0, r[M_R10]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_cap(3, 6, r[M_C8]);
    net_dio(CA, 6, 4, d_ND[0], d_ND[1]);
    net_cap(4, 7, r[M_C9]);
    net_res(7, 8, r[M_R12]);
    net_res(8, 0, k_par(k_par((r[M_R14] / ((0.55f * r[M_R16]) / (r[M_R15] + 0.06f))), r[M_R13]), (r[M_H2] * (r[M_R15] + 0.06f))));
    net_cap(8, 0, (r[M_C10] * ((0.55f * r[M_R16]) / (r[M_R15] + 0.06f))));
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_finish(&S.s[1], 2, 4, 1.0f, full, 0);

    /* 3: second clipper | nodes 1 IN 2 a 3 b 4 c 5 e 6 h 7 p */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, va * 0.5f);
    net_cap(1, 2, r[M_C9]);
    net_res(2, 3, r[M_R12]);
    net_res(3, 0, r[M_R13]);
    net_res(4, 3, r[M_R14]);
    net_cap(4, 3, r[M_C10]);
    net_rail(4, va, r[M_R16]);
    net_res(5, 0, r[M_R15]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H2]);
    net_cap(3, 6, r[M_C11]);
    net_dio(CA, 6, 4, d_ND[0], d_ND[1]);
    net_res(4, 0, 200.0f);
    net_cap(4, 7, r[M_C14]);
    net_res(7, 0, 60.0f);
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_finish(&S.s[2], 2, 4, 1.0f, full, 0);

    /* 4: Bass and Treble, follower, last stage | nodes 1 IN 2 u 3 v 4 d 5 x 6 p 7 r 8 g 9 s 10 b 11 c 12 e 13 o 14 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 14);
    net_in(1, 1.0f, va * 0.5f);
    net_res(1, 2, r[M_R17]);
    net_res(2, 3, pot((r[M_PB] * (1.0f - k_alog(p[P_BASS])))));
    net_cap(2, 3, r[M_C12]);
    net_res(3, 4, pot((r[M_PB] * k_alog(p[P_BASS]))));
    net_cap(3, 4, r[M_C13]);
    net_res(4, 0, r[M_R18]);
    net_res(3, 5, r[M_R19]);
    net_cap(1, 6, r[M_C14]);
    net_res(6, 5, pot((r[M_PT] * (1.0f - k_lin(p[P_TREBLE])))));
    net_res(5, 7, pot((r[M_PT] * k_lin(p[P_TREBLE]))));
    net_cap(7, 0, r[M_C15]);
    net_short(5, 8, r[M_C16]);
    net_res(8, 0, k_par(r[M_R20], r[M_R21]));
    net_opamp(8, 9, 9);
    net_cap(9, 10, r[M_C17]);
    net_rail(10, va, r[M_R23]);
    net_res(10, 0, r[M_R24]);
    net_rail(11, va, r[M_R25]);
    net_res(12, 0, r[M_R26]);
    net_bjta(1, 11, 10, 12, 2e-11f, r[M_H2]);
    net_cap(11, 13, r[M_C18]);
    net_res(13, 14, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(14, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_bjtc(1, 11, 10, 12, 2e-11f, 5.0f);
    net_finish(&S.s[3], 1, 14, 4.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 7, 2, newton0, (const uint32_t[]){ 127, 123 },
                         (const uint32_t[]){ 3, 3, 3, 3, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64 }, 3u, 123u, 123u, 3u, 1, 1);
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
        x[i] = net_fstep(c, x[i], 4, 3, newton1, (const uint32_t[]){ 11, 15, 11 },
                         (const uint32_t[]){ 7, 7, 2, 7 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 7u, 11u, 11u, 7u, 1, 1);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 2, newton0, (const uint32_t[]){ 31, 63 },
                         (const uint32_t[]){ 0, 0, 0, 0, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8, 31, 32 }, 3u, 31u, 32u, 3u, 0, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
    run3(&S.s[3], x, n);
}
