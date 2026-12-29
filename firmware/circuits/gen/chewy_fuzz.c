/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Chewy Fuzz: written by firmware/circuits/kit.py from specs/chewy_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R19, M_R20, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_PF, M_TR, M_PT, M_PV, M_H, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1.0f, 330.0f, 100.0f, 0.47f, 470.0f, 10.0f, 100.0f, 1.0f, 47.0f, 47.0f, 47.0f, 330.0f, 33.0f, 15.0f, 0.47f, 47.0f, 47.0f, 0.047f, 0.0015f, 0.047f, 4.7e-05f, 0.047f, 4.7f, 0.047f, 0.0022f, 0.0068f, 0.01f, 0.047f, 0.0001f, 0.1f, 4.7f, 4.7f, 1.0f, 0.5f, 100.0f, 10.0f, 450.0f, 1.0f },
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
enum { P_VOL, P_TONE, P_FUZZ, P_MODE, P_K_ND, P_K_C3, P_K_C7, P_K_C8, P_K_C10, P_K_TR, P_K_C4, P_K_H, P_SUPPLY };
#define NET_N 13
#define NET_M 7
#define NET_P 4
#define NET_S 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_OPSOFF
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ }
#define CIDLE 2
#define CMID 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[3]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 7, OS_LOG2 };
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
    popt(p[P_K_C3], 1.0f, 470.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C7], 1.0f, 470.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_C8], 0.5f, 100.0f, 0.001f, &r[M_C8]);
    popt(p[P_K_C10], 1.0f, 470.0f, 0.001f, &r[M_C10]);
    popt(p[P_K_TR], 0.1f, 10.0f, 1.0f, &r[M_TR]);
    popt(p[P_K_C4], 10.0f, 2000.0f, 1e-06f, &r[M_C4]);
    popt(p[P_K_H], 50.0f, 900.0f, 1.0f, &r[M_H]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: buffer, two transistors | nodes 1 IN 2 a 3 b 4 f 5 b1 6 e2 7 c1 8 e1 9 c2 10 y 11 w 12 z */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 12);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 3, r[M_R1]);
    net_cap(3, 0, r[M_C2]);
    net_rail(3, v_VB, r[M_R2]);
    net_opamp(3, 4, 4);
    net_cap(4, 5, r[M_C3]);
    net_res(5, 6, r[M_R7]);
    net_rail(7, va, r[M_R3]);
    net_res(8, 0, r[M_R4]);
    net_cap(7, 9, r[M_C4]);
    net_res(8, 10, r[M_R5]);
    net_cap(10, 9, r[M_C5]);
    net_rail(9, va, r[M_R6]);
    net_res(6, 11, pot((r[M_PF] * (1.0f - k_lin(p[P_FUZZ])))));
    net_res(11, 0, pot((r[M_PF] * k_lin(p[P_FUZZ]))));
    net_cap(11, 0, r[M_C6]);
    net_res(11, 0, pot(k_ifgt(p[P_MODE], 0.5f, 1000000.0f, (r[M_TR] + r[M_R8]))));
    net_cap(9, 12, r[M_C7]);
    net_res(12, 0, r[M_R9]);
    net_bjta(1, 7, 5, 8, 2e-11f, r[M_H]);
    net_bjta(1, 9, 7, 6, 2e-11f, r[M_H]);
    net_bjtc(1, 9, 7, 6, 2e-11f, 5.0f);
    net_bjtc(1, 7, 5, 8, 2e-11f, 5.0f);
    net_finish(&S.s[0], 2, 9, 1.0f, full, 0);

    /* 2: clippers, tone control | nodes 1 IN 2 a 3 d 4 h 5 l 6 t0 7 n 8 t 9 z */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, va * 0.6f);
    net_cap(1, 2, r[M_C7]);
    net_res(2, 3, r[M_R9]);
    net_dio(CA, 3, 0, d_ND[0], d_ND[1]);
    net_cap(3, 4, (r[M_C8] + k_ifgt(p[P_MODE], 1.5f, 0.0f, r[M_C9])));
    net_res(4, 0, r[M_R11]);
    net_res(3, 5, r[M_R10]);
    net_cap(5, 0, r[M_C10]);
    net_res(4, 6, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(6, 5, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_res(3, 7, r[M_R19]);
    net_res(7, 0, r[M_R20]);
    net_res(6, 8, pot(k_ifgt(p[P_MODE], 2.5f, 10000000.0f, 0.002f)));
    net_res(7, 8, pot(k_ifgt(p[P_MODE], 2.5f, 0.002f, 10000000.0f)));
    net_short(8, 9, r[M_C11]);
    net_res(9, 0, r[M_R12]);
    net_finish(&S.s[1], 1, 8, 1.0f, full, 0);

    /* 3: op-amp, Volume | nodes 1 IN 2 p 3 m 4 o 5 VB 6 k 7 q 8 v 9 out */
    net_begin(2.0 * 44.1, 9);
    net_in(1, 1.0f, 0.0f);
    net_rail(5, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C11]);
    net_res(2, 5, r[M_R12]);
    net_res(3, 4, r[M_R13]);
    net_cap(3, 4, r[M_C12]);
    net_res(3, 6, r[M_R14]);
    net_cap(6, 0, r[M_C13]);
    net_res(4, 7, r[M_R15]);
    net_short(7, 8, r[M_C14] + r[M_C15]);
    net_res(8, 9, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(9, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_opsat(2, 3, 4, 5, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[2], 0, 9, 3.2f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 7, 4, newton0, (const uint32_t[]){ 127, 127, 88, 127 },
                         (const uint32_t[]){ 0, 0, 15, 15, 15, 15, 15 },
                         (const uint32_t[]){ 1, 2, 7, 8, 16, 35, 64 }, 11u, 39u, 88u, 15u, 0, 2);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 1, newton1, (const uint32_t[]){ 7 },
                         (const uint32_t[]){ 1, 1, 1 },
                         (const uint32_t[]){ 1, 2, 4 }, 1u, 7u, 7u, 1u, 1, 0);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 1, newton2, (const uint32_t[]){ 7 },
                         (const uint32_t[]){ 0, 1, 1 },
                         (const uint32_t[]){ 1, 7, 5 }, 1u, 7u, 7u, 1u, 1, 1);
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
