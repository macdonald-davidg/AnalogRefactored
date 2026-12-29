/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Clean Boost: written by firmware/circuits/kit.py from specs/clean_boost.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R2, M_R3, M_R4, M_R6, M_R9, M_R10, M_C1, M_C2, M_C3, M_C5, M_PG, M_RS, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10000.0f, 1.0f, 56.0f, 2.7f, 0.47f, 10.0f, 0.1f, 4.7e-05f, 4.7f, 15.0f, 500.0f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 8
enum { P_GAIN, P_K_R4, P_K_R6, P_K_C1, P_K_C3, P_K_C2, P_K_RS, P_SUPPLY };
#define NET_N 11
#define NET_M 3
#define NET_P 1
#define NET_S 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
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
static struct { net_t s[1]; int ver; } S;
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
    popt(p[P_K_R4], 5.0f, 500.0f, 1.0f, &r[M_R4]);
    popt(p[P_K_R6], 0.3f, 47.0f, 1.0f, &r[M_R6]);
    popt(p[P_K_C1], 0.1f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C3], 0.01f, 47.0f, 1.0f, &r[M_C3]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C2]);
    popt(p[P_K_RS], 0.1f, 50.0f, 1.0f, &r[M_RS]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: op-amp | nodes 1 IN 2 i 3 p0 4 p 5 m 6 o 7 VB 8 k 9 q 10 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, 0.0f);
    net_rail(7, v_VB, 1e-6f);
    net_res(1, 2, r[M_RS]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 7, r[M_R2]);
    net_res(3, 4, r[M_R3]);
    net_res(5, 6, r[M_R4]);
    net_cap(5, 6, r[M_C2]);
    net_res(5, 8, pot((r[M_R6] + (r[M_PG] * k_alog((100.0f - p[P_GAIN]))))));
    net_cap(8, 0, r[M_C3]);
    net_short(6, 9, r[M_C5]);
    net_res(9, 10, r[M_R9]);
    net_res(10, 0, r[M_R10]);
    net_opsat(4, 5, 6, 7, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[0], 0, 10, 1.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 1, newton0, (const uint32_t[]){ 7 },
                         (const uint32_t[]){ 0, 1, 1 },
                         (const uint32_t[]){ 1, 7, 5 }, 1u, 7u, 7u, 1u, 1, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
}
