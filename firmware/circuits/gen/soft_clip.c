/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Soft Clip: written by firmware/circuits/kit.py from specs/soft_clip.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_PD, M_PT, M_PV, M_H, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1.5f, 1000.0f, 120.0f, 1.2f, 2.2f, 0.15f, 1.2f, 10.0f, 1.2f, 10.0f, 10.0f, 22.0f, 0.01f, 0.047f, 0.047f, 0.0033f, 0.01f, 0.033f, 0.01f, 100.0f, 100.0f, 100.0f, 400.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 13
enum { P_DRIVE, P_TONE, P_VOL, P_SHIFT, P_K_C1, P_K_C2, P_K_R6, P_K_R8, P_K_R10, P_K_C4, P_K_C5, P_K_H, P_SUPPLY };
#define NET_N 13
#define NET_M 4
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
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ }
#define CIDLE 2
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 3
#define CMASK { { 3, 3, 3 }, { 3, 3, 3 }, { 0, 3, 3 } }
#define CTYPE { CJ, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 2, OS_LOG2 };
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
    popt(p[P_K_C2], 1.0f, 470.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_R6], 50.0f, 2000.0f, 0.001f, &r[M_R6]);
    popt(p[P_K_R8], 2.0f, 47.0f, 1.0f, &r[M_R8]);
    popt(p[P_K_R10], 2.0f, 47.0f, 1.0f, &r[M_R10]);
    popt(p[P_K_C4], 0.1f, 47.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C5], 1.0f, 220.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_H], 50.0f, 900.0f, 1.0f, &r[M_H]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: preamplifier | nodes 1 IN 2 i 3 b 4 c 5 e 6 n 7 h */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_rail(3, va, r[M_R2]);
    net_res(3, 0, r[M_R3]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_res(4, 6, r[M_R4]);
    net_rail(6, va, r[M_R5]);
    net_bjta(-1, 5, 4, 6, 2e-11f, 250.0f);
    net_res(5, 0, r[M_R6]);
    net_cap(6, 7, r[M_C2]);
    net_res(7, 0, 101.0f);
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_bjtc(-1, 5, 4, 6, 2e-11f, 5.0f);
    net_finish(&S.s[0], 2, 6, 1.0f, full, 0);

    /* 2: long-tailed pair and tone control | nodes 1 IN 2 a 3 b 4 VA 5 e 6 d 7 g 8 y 9 u 10 t 11 l 12 w 13 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 13);
    net_in(1, 1.0f, va - 1.0f);
    net_rail(4, va, 1e-6f);
    net_cap(1, 2, r[M_C2]);
    net_res(2, 3, pot((r[M_PD] * (1.0f - k_alog(p[P_DRIVE])))));
    net_rail(3, v_VB, pot((r[M_R7] + (r[M_PD] * k_alog(p[P_DRIVE])))));
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_bjta(1, 6, 7, 5, 2e-11f, r[M_H]);
    net_res(5, 0, r[M_R8]);
    net_rail(7, v_VB, r[M_R11]);
    net_res(6, 8, r[M_R9]);
    net_res(4, 8, r[M_R10]);
    net_cap(8, 9, r[M_C3]);
    net_cap(9, 10, r[M_C4]);
    net_res(9, 11, r[M_R12]);
    net_res(10, 12, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(12, 11, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_cap(11, 0, (r[M_C5] + k_ifgt(p[P_SHIFT], 1.5f, r[M_C7], k_ifgt(p[P_SHIFT], 0.5f, 0.0f, r[M_C6]))));
    net_res(12, 13, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_res(13, 0, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_bjtc(1, 6, 7, 5, 2e-11f, 5.0f);
    net_finish(&S.s[1], 2, 13, 1.1f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 4, newton0, (const uint32_t[]){ 1, 0, 3, 2 },
                         (const uint32_t[]){ 5, 15 },
                         (const uint32_t[]){ 1, 2 }, 5u, 1u, 2u, 15u, 0, 2);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 3, newton1, (const uint32_t[]){ 1, 0, 14 },
                         (const uint32_t[]){ 1, 6, 6, 6 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 1u, 1u, 14u, 6u, 0, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
