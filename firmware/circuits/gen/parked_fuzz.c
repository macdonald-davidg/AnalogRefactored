/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Parked Fuzz: written by firmware/circuits/kit.py from specs/parked_fuzz.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_C1, M_C3, M_C4, M_C5, M_PD, M_PE, M_PV, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 220.0f, 220.0f, 10.0f, 330.0f, 0.27f, 10.0f, 100.0f, 10.0f, 220.0f, 47.0f, 0.1f, 0.047f, 0.022f, 0.022f, 1.0f, 100.0f, 10.0f, 50.0f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 10
enum { P_VOL, P_WAH, P_DIST, P_K_ND, P_K_C1, P_K_C3, P_K_R6, P_K_R9, P_K_R8, P_SUPPLY };
#define NET_N 12
#define NET_M 3
#define NET_P 3
#define NET_S 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_TIGHT 1
#define COFFMAX 1
#define NET_OPSOFF
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CA, CA }
#define CIDLE 2
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 3
#define CMASK { { 3, 3, 0 }, { 3, 3, 0 }, { 3, 3, 3 } }
#define CTYPE { CA, CA, CA }
#define CIDLE 2
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 3, OS_LOG2 };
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
    popt(p[P_K_C3], 1.0f, 220.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C3], 1.0f, 220.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_R6], 20.0f, 1000.0f, 1.0f, &r[M_R6]);
    popt(p[P_K_R9], 10.0f, 2000.0f, 1.0f, &r[M_R9]);
    popt(p[P_K_R8], 0.5f, 100.0f, 1.0f, &r[M_R8]);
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

    /* 1: buffer, resonant filter | nodes 1 IN 2 a 3 b 4 y 5 VB 6 x 7 m 8 o */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_rail(5, v_VB, 1e-6f);
    net_res(1, 2, r[M_R1]);
    net_res(2, 0, r[M_R2]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 5, r[M_R3]);
    net_res(4, 6, r[M_R5]);
    net_res(6, 5, pot((r[M_R7] + (r[M_PE] * k_lin((100.0f - p[P_WAH]))))));
    net_cap(6, 7, r[M_C3]);
    net_cap(6, 8, r[M_C4]);
    net_res(7, 8, r[M_R6]);
    net_opsat(3, 4, 4, 5, k_max(0.5f * va - 1.2f, 0.5f));
    net_opsat(5, 7, 8, 5, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[0], 0, 8, 1.0f, full, 0);

    /* 2: Distortion, op-amp with diodes, Output | nodes 1 IN 2 w 3 m 4 VB 5 o 6 v 7 p 8 q 9 r 10 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_res(1, 2, r[M_R8]);
    net_res(2, 4, pot((r[M_PD] * k_lin(p[P_DIST]))));
    net_res(2, 3, pot((r[M_PD] * (1.0f - k_lin(p[P_DIST])))));
    net_res(3, 5, r[M_R9]);
    net_dio(CA, 3, 5, d_ND[0], d_ND[1]);
    net_res(5, 6, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(6, 4, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_res(6, 7, r[M_R10]);
    net_res(7, 4, r[M_R11]);
    net_short(8, 9, r[M_C5]);
    net_res(9, 0, r[M_R12]);
    net_res(9, 10, r[M_R13]);
    net_res(10, 0, 1000.0f);
    net_opsat(4, 3, 5, 4, k_max(0.5f * va - 1.2f, 0.5f));
    net_opsat(7, 8, 8, 4, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[1], 1, 10, 2.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 2, newton0, (const uint32_t[]){ 7, 7 },
                         (const uint32_t[]){ 0, 3, 3 },
                         (const uint32_t[]){ 3, 7, 7 }, 3u, 7u, 7u, 3u, 1, 2);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 0, 3, newton1, (const uint32_t[]){ 0, 0, 0 },
                         (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0 }, 7u, 0u, 0u, 7u, 1, 2);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
