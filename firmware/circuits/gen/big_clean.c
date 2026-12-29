/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Big Clean: written by firmware/circuits/kit.py from specs/big_clean.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_PV, M_JB, M_JV, M_VH, M_RS, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1000.0f, 0.68f, 4.7f, 1000.0f, 0.68f, 4.7f, 0.00022f, 0.22f, 10.0f, 0.22f, 10.0f, 0.22f, 0.015f, 0.001f, 250.0f, 2.0f, -1.4f, 17.0f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 10
enum { P_VOL, P_BOOST, P_K_C2, P_K_C4, P_K_R3, P_K_R2, P_K_C7, P_K_JV, P_K_RS, P_K_VH };
#define NET_N 7
#define NET_M 4
#define NET_P 2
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
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CF, CF }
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
    popt(p[P_K_C2], 1.0f, 470.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_C4], 0.5f, 470.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_R3], 1.0f, 22.0f, 1.0f, &r[M_R3]);
    popt(p[P_K_R3], 1.0f, 22.0f, 1.0f, &r[M_R6]);
    popt(p[P_K_R2], 100.0f, 5000.0f, 0.001f, &r[M_R2]);
    popt(p[P_K_R2], 100.0f, 5000.0f, 0.001f, &r[M_R5]);
    popt(p[P_K_C7], 0.5f, 100.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_JV], 0.5f, 4.0f, -1.0f, &r[M_JV]);
    popt(p[P_K_RS], 0.1f, 50.0f, 1.0f, &r[M_RS]);
    popt(p[P_K_VH], 8.0f, 24.0f, 1.0f, &r[M_VH]);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VS = r[M_VH];

    /* 1: first JFET | nodes 1 IN 2 i 3 g 4 d 5 s 6 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_RS]);
    net_cap(2, 0, r[M_C1]);
    net_cap(2, 3, r[M_C2]);
    net_res(3, 0, r[M_R1]);
    net_fet(1, 4, 3, 5, r[M_JB], r[M_JV]);
    net_rail(4, v_VS, r[M_R3]);
    net_res(5, 0, r[M_R2]);
    net_cap(5, 6, r[M_C3]);
    net_res(6, 0, pot(k_ifgt(p[P_BOOST], 0.5f, 0.001f, 10000.0f)));
    net_finish(&S.s[0], 2, 4, 1.0f, full, 0);

    /* 2: second JFET, Volume | nodes 1 IN 2 g 3 d 4 s 5 k 6 v 7 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, r[M_VH] * 0.6f);
    net_cap(1, 2, r[M_C4]);
    net_res(2, 0, r[M_R4]);
    net_fet(1, 3, 2, 4, r[M_JB], r[M_JV]);
    net_rail(3, v_VS, r[M_R6]);
    net_res(4, 0, r[M_R5]);
    net_cap(4, 5, r[M_C5]);
    net_res(5, 0, pot(k_ifgt(p[P_BOOST], 0.5f, 0.001f, 10000.0f)));
    net_cap(3, 6, r[M_C6]);
    net_cap(6, 0, (r[M_C8] + k_ifgt(p[P_BOOST], 0.5f, r[M_C7], 0.0f)));
    net_res(6, 7, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(7, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_finish(&S.s[1], 2, 7, 0.5f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 2, newton0, (const uint32_t[]){ 7, 3 },
                         (const uint32_t[]){ 0, 0, 3 },
                         (const uint32_t[]){ 1, 2, 4 }, 3u, 3u, 0u, 3u, 0, 0);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 2, newton0, (const uint32_t[]){ 3, 13 },
                         (const uint32_t[]){ 0, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 3u, 1u, 12u, 3u, 0, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
