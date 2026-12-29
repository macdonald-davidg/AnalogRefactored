/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Glass Pre: written by firmware/circuits/kit.py from specs/glass_pre.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R3, M_R4, M_R5, M_R6, M_R7, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_C1, M_C2, M_C4, M_C5, M_C6, M_C8, M_C9, M_C10, M_PG, M_PT, M_PV, M_JB, M_JV, M_RO, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1000.0f, 10.0f, 1000.0f, 10.0f, 10.0f, 10.0f, 10.0f, 1000.0f, 10.0f, 10.0f, 10.0f, 22.0f, 10.0f, 0.01f, 0.068f, 1.0f, 0.0022f, 0.068f, 1.0f, 0.022f, 0.0022f, 500.0f, 100.0f, 100.0f, 1.304f, -0.637f, 500.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 11
enum { P_VOL, P_TONE, P_GAIN, P_K_C1, P_K_R3, P_K_R9, P_K_C5, P_K_C9, P_K_C10, P_K_C2, P_SUPPLY };
#define NET_N 12
#define NET_M 4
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
#define COFFMAX 1
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CF, CF, CF, CF }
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
    popt(p[P_K_R3], 0.5f, 47.0f, 1.0f, &r[M_R3]);
    popt(p[P_K_R9], 0.5f, 47.0f, 1.0f, &r[M_R9]);
    popt(p[P_K_C5], 0.1f, 47.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_C9], 1.0f, 220.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_C10], 0.1f, 100.0f, 0.001f, &r[M_C10]);
    popt(p[P_K_C2], 1.0f, 1000.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_C2], 1.0f, 1000.0f, 0.001f, &r[M_C6]);
    popt(p[P_SUPPLY], 6.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: first pair, Gain | nodes 1 IN 2 g 3 o 4 s 5 VA 6 k 7 h 8 x 9 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, 0.0f);
    net_rail(5, va, 1e-6f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 0, r[M_R1]);
    net_fet(1, 3, 2, 4, r[M_JB], r[M_JV]);
    net_res(4, 0, r[M_R3]);
    net_res(3, 4, r[M_RO]);
    net_fet(1, 5, 6, 3, r[M_JB], r[M_JV]);
    net_res(5, 3, r[M_RO]);
    net_res(6, 7, r[M_R4]);
    net_res(5, 7, r[M_R5]);
    net_res(7, 0, r[M_R6]);
    net_cap(3, 6, r[M_C2]);
    net_short(3, 8, r[M_C4]);
    net_res(8, 9, pot((r[M_PG] * (1.0f - k_alog(p[P_GAIN])))));
    net_cap(8, 9, r[M_C5]);
    net_res(9, 0, pot(((r[M_PG] * k_alog(p[P_GAIN])) + r[M_R7])));
    net_finish(&S.s[0], 4, 9, 1.0f, full, 0);

    /* 2: second pair, tone, volume | nodes 1 IN 2 o 3 s 4 VA 5 k 6 h 7 x 8 t 9 b 10 w 11 u 12 v */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 12);
    net_in(1, 1.0f, 0.0f);
    net_rail(4, va, 1e-6f);
    net_fet(1, 2, 1, 3, r[M_JB], r[M_JV]);
    net_res(3, 0, r[M_R9]);
    net_res(2, 3, r[M_RO]);
    net_fet(1, 4, 5, 2, r[M_JB], r[M_JV]);
    net_res(4, 2, r[M_RO]);
    net_res(5, 6, r[M_R10]);
    net_res(4, 6, r[M_R11]);
    net_res(6, 0, r[M_R12]);
    net_cap(2, 5, r[M_C6]);
    net_cap(2, 7, r[M_C8]);
    net_cap(7, 8, r[M_C9]);
    net_res(8, 0, r[M_R14]);
    net_res(7, 9, r[M_R13]);
    net_cap(9, 0, r[M_C10]);
    net_res(8, 10, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(10, 9, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_res(10, 11, r[M_R15]);
    net_res(11, 12, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_res(12, 0, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_finish(&S.s[1], 4, 12, 1.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 4, newton0, (const uint32_t[]){ 7, 7, 6, 6 },
                         (const uint32_t[]){ 0, 15, 15 },
                         (const uint32_t[]){ 1, 2, 4 }, 3u, 1u, 6u, 15u, 0, 0);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 4, newton0, (const uint32_t[]){ 15, 15, 15, 15 },
                         (const uint32_t[]){ 15, 15, 15, 15 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 3u, 0u, 15u, 15u, 0, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
