/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Belt Pre: written by firmware/circuits/kit.py from specs/belt_pre.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_PV, M_PB, M_PT, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 3300.0f, 10.0f, 470.0f, 15.0f, 470.0f, 8.2f, 8.2f, 33.0f, 10.0f, 0.47f, 100.0f, 22.0f, 6.8f, 15.0f, 0.01f, 0.47f, 0.047f, 10.0f, 10.0f, 0.033f, 0.033f, 0.0056f, 0.0056f, 10.0f, 1000.0f, 50.0f, 50.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 10
enum { P_VOL, P_BASS, P_TREBLE, P_CUT, P_K_C1, P_K_R5, P_K_C3, P_K_C6, P_K_C8, P_SUPPLY };
#define NET_N 14
#define NET_M 4
#define NET_P 1
#define NET_S 2
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
#define NET_OPSOFF
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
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
    popt(p[P_K_R5], 1.0f, 100.0f, 1.0f, &r[M_R5]);
    popt(p[P_K_C3], 1.0f, 470.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C6], 1.0f, 470.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C6], 1.0f, 470.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_C8], 0.5f, 100.0f, 0.001f, &r[M_C8]);
    popt(p[P_K_C8], 0.5f, 100.0f, 0.001f, &r[M_C9]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = ((va * (r[M_R14] + r[M_R15])) / ((r[M_R13] + r[M_R14]) + r[M_R15]));

    /* 1: input, gain op-amp | nodes 1 IN 2 a 3 g 4 f 5 y 6 x 7 m 8 VB 9 o 10 z */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, 0.0f);
    net_rail(8, v_VB, 1e-6f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 8, r[M_R2]);
    net_opamp(3, 4, 4);
    net_cap(4, 5, r[M_C2]);
    net_res(5, 6, pot(k_ifgt(p[P_CUT], 0.5f, r[M_R4], 0.002f)));
    net_cap(4, 6, r[M_C3]);
    net_res(6, 7, r[M_R5]);
    net_res(7, 9, r[M_R6]);
    net_short(9, 10, r[M_C4]);
    net_res(10, 7, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_opsat(8, 7, 9, 8, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[0], 0, 9, 1.0f, full, 0);

    /* 2: Baxandall tone stage | nodes 1 IN 2 j 3 b1 4 w 5 b2 6 o 7 m 8 t 9 t1 10 t2 11 VB 12 q 13 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 13);
    net_in(1, 1.0f, v_VB);
    net_rail(11, v_VB, 1e-6f);
    net_short(1, 2, r[M_C5]);
    net_res(2, 3, r[M_R7]);
    net_cap(3, 4, r[M_C6]);
    net_cap(4, 5, r[M_C7]);
    net_res(3, 4, pot((r[M_PB] * (1.0f - k_lin(p[P_BASS])))));
    net_res(4, 5, pot((r[M_PB] * k_lin(p[P_BASS]))));
    net_res(5, 6, r[M_R8]);
    net_res(4, 7, r[M_R9]);
    net_res(7, 8, r[M_R10]);
    net_cap(2, 9, r[M_C8]);
    net_res(9, 8, pot((r[M_PT] * (1.0f - k_lin(p[P_TREBLE])))));
    net_res(8, 10, pot((r[M_PT] * k_lin(p[P_TREBLE]))));
    net_cap(10, 6, r[M_C9]);
    net_res(6, 12, r[M_R11]);
    net_short(12, 13, r[M_C10]);
    net_res(13, 0, r[M_R12]);
    net_opsat(11, 7, 6, 11, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[1], 0, 13, 0.7f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 1, newton0, (const uint32_t[]){ 7 },
                         (const uint32_t[]){ 0, 1, 1 },
                         (const uint32_t[]){ 1, 3, 5 }, 1u, 7u, 7u, 1u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 1, newton0, (const uint32_t[]){ 15 },
                         (const uint32_t[]){ 1, 1, 1, 1 },
                         (const uint32_t[]){ 15, 15, 15, 15 }, 1u, 15u, 15u, 1u, 1, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
