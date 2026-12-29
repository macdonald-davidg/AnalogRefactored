/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Warm Boost: written by firmware/circuits/kit.py from specs/warm_boost.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_C1, M_C2, M_C3, M_C4, M_C6, M_C7, M_C9, M_PG, M_PV, M_JB, M_JV, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 33.0f, 1000.0f, 4.7f, 8.2f, 1.0f, 15.0f, 1000.0f, 10.0f, 0.1f, 0.047f, 0.022f, 1.0f, 10.0f, 1.0f, 0.0033f, 1.0f, 10.0f, 50.0f, 1.125f, -1.372f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 11
enum { P_GAIN, P_VOL, P_BASS, P_BRIGHT, P_K_R1, P_K_R3, P_K_R4, P_K_C2, P_K_C7, P_K_JV, P_SUPPLY };
#define NET_N 8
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
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CF, CF }
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CJ }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 4, OS_LOG2 };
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
    popt(p[P_K_R1], 0.1f, 220.0f, 1.0f, &r[M_R1]);
    popt(p[P_K_R3], 1.0f, 22.0f, 1.0f, &r[M_R3]);
    popt(p[P_K_R4], 1.0f, 47.0f, 1.0f, &r[M_R4]);
    popt(p[P_K_C2], 1.0f, 1000.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_C7], 0.1f, 47.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_JV], 0.5f, 4.0f, -1.0f, &r[M_JV]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: JFET stage | nodes 1 IN 2 a 3 g 4 d 5 s 6 k 7 x 8 b */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 3, r[M_R1]);
    net_res(3, 0, r[M_R2]);
    net_fet(1, 4, 3, 5, r[M_JB], r[M_JV]);
    net_rail(4, va, r[M_R4]);
    net_res(5, 0, r[M_R3]);
    net_cap(5, 6, (r[M_C2] + k_ifgt(p[P_BASS], 1.5f, r[M_C4], k_ifgt(p[P_BASS], 0.5f, r[M_C3], 0.0f))));
    net_res(6, 0, pot((r[M_PG] * k_alog((100.0f - p[P_GAIN])))));
    net_cap(4, 7, r[M_C6]);
    net_res(7, 8, pot((r[M_R5] + k_ifgt(p[P_BRIGHT], 0.5f, 0.0f, r[M_R6]))));
    net_rail(8, v_VB, r[M_R7]);
    net_cap(8, 0, r[M_C7]);
    net_finish(&S.s[0], 2, 8, 1.0f, full, 0);

    /* 2: follower, volume | nodes 1 IN 2 VA 3 e 4 a 5 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, v_VB - 0.4f);
    net_rail(2, va, 1e-6f);
    net_bjta(1, 2, 1, 3, 2e-11f, 400.0f);
    net_res(3, 0, r[M_R8]);
    net_cap(3, 4, r[M_C9]);
    net_res(4, 5, pot((r[M_R9] + (r[M_PV] * (1.0f - k_alog(p[P_VOL]))))));
    net_res(5, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_finish(&S.s[1], 1, 5, 1.6f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 2, newton0, (const uint32_t[]){ 3, 13 },
                         (const uint32_t[]){ 0, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 3u, 1u, 12u, 3u, 0, 0);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 1, 1, newton1, (const uint32_t[]){ 1 },
                         (const uint32_t[]){ 1 },
                         (const uint32_t[]){ 1 }, 1u, 0u, 1u, 1u, 0, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
}
