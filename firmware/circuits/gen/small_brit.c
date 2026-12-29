/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Small Brit: written by firmware/circuits/kit.py from specs/small_brit.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_RI, M_RG, M_RSA, M_RSB, M_RSU, M_RSC, M_RGB, M_RGC, M_RSB2, M_RSC2, M_RF, M_CI, M_CSA, M_CT, M_CJ, M_CK, M_CSC, M_CO, M_CF1, M_CF2, M_CB, M_RD1, M_RD2, M_RD3, M_PG, M_PT, M_PV, M_JB, M_JV, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1000.0f, 22.0f, 1.5f, 1.8f, 3.9f, 1.2f, 1000.0f, 680.0f, 47.0f, 68.0f, 10.0f, 0.022f, 22.0f, 0.0015f, 0.015f, 0.022f, 10.0f, 0.047f, 0.0022f, 0.0022f, 4.7e-05f, 15.0f, 18.0f, 13.0f, 1000.0f, 500.0f, 100.0f, 0.94f, -0.8f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 12
enum { P_VOL, P_TONE, P_DRIVE, P_K_CSA, P_K_CB, P_K_CJ, P_K_CT, P_K_CF1, P_K_RD1, P_K_RD3, P_K_JV, P_SUPPLY };
#define NET_N 9
#define NET_M 5
#define NET_P 3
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
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CF, CF }
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 3
#define CMASK { { 3, 3, 3 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CF, CF, CJ }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[3]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 5, OS_LOG2 };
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
    popt(p[P_K_CSA], 0.1f, 100.0f, 1.0f, &r[M_CSA]);
    popt(p[P_K_CSA], 0.1f, 100.0f, 1.0f, &r[M_CSC]);
    popt(p[P_K_CB], 10.0f, 2000.0f, 1e-06f, &r[M_CB]);
    popt(p[P_K_CJ], 0.5f, 220.0f, 0.001f, &r[M_CJ]);
    popt(p[P_K_CJ], 0.5f, 220.0f, 0.001f, &r[M_CK]);
    popt(p[P_K_CT], 0.1f, 22.0f, 0.001f, &r[M_CT]);
    popt(p[P_K_CF1], 0.1f, 22.0f, 0.001f, &r[M_CF1]);
    popt(p[P_K_CF1], 0.1f, 22.0f, 0.001f, &r[M_CF2]);
    popt(p[P_K_RD1], 2.0f, 50.0f, 1.0f, &r[M_RD1]);
    popt(p[P_K_RD3], 2.0f, 50.0f, 1.0f, &r[M_RD3]);
    popt(p[P_K_JV], 0.3f, 2.0f, -1.0f, &r[M_JV]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    va -= 0.0f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: first JFET, Volume and Tone | nodes 1 IN 2 a 3 g 4 d 5 s 6 t 7 w 8 c */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_CI]);
    net_res(2, 0, r[M_RI]);
    net_res(2, 3, r[M_RG]);
    net_fet(1, 4, 3, 5, r[M_JB], r[M_JV]);
    net_rail(4, va, r[M_RD1]);
    net_res(5, 0, r[M_RSA]);
    net_cap(5, 0, r[M_CSA]);
    net_cap(4, 6, r[M_CJ]);
    net_res(6, 7, pot(((r[M_PG] * (1.0f - k_alog(p[P_DRIVE]))) + 0.01f)));
    net_res(7, 0, pot(((r[M_PG] * k_alog(p[P_DRIVE])) + 0.01f)));
    net_cap(6, 7, r[M_CB]);
    net_cap(7, 8, r[M_CT]);
    net_res(8, 0, pot(((r[M_PT] * k_alog(p[P_TONE])) + 4.7f)));
    net_res(7, 0, r[M_RSB2] + r[M_RGB]);
    net_finish(&S.s[0], 2, 7, 1.0f, full, 0);

    /* 2: second JFET | nodes 1 IN 2 g 3 d 4 s 5 y 6 h */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_RSB2]);
    net_res(2, 0, r[M_RGB]);
    net_fet(1, 3, 2, 4, r[M_JB], r[M_JV]);
    net_dio(CJ, 2, 4, 2.52e-06f, 1.752f);
    net_rail(3, va, r[M_RD2]);
    net_res(4, 5, r[M_RSB]);
    net_res(5, 0, r[M_RSU]);
    net_cap(5, 0, r[M_CSC]);
    net_cap(3, 6, r[M_CK]);
    net_res(6, 0, r[M_RGC]);
    net_finish(&S.s[1], 3, 3, 1.0f, full, 0);

    /* 3: third JFET in the place of the output valves, speaker, Master | nodes 1 IN 2 p 3 g 4 d 5 s 6 o 7 a 8 b 9 u */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, va * 0.5f);
    net_cap(1, 2, r[M_CK]);
    net_res(2, 0, r[M_RGC]);
    net_res(2, 3, r[M_RSC2]);
    net_fet(1, 4, 3, 5, r[M_JB], r[M_JV]);
    net_dio(CJ, 3, 5, 2.52e-06f, 1.752f);
    net_rail(4, va, r[M_RD3]);
    net_res(5, 0, r[M_RSC]);
    net_cap(5, 0, r[M_CSC]);
    net_cap(4, 6, r[M_CO]);
    net_res(6, 7, r[M_RF]);
    net_cap(7, 0, r[M_CF1]);
    net_res(7, 8, r[M_RF]);
    net_cap(8, 0, r[M_CF2]);
    net_res(8, 9, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(9, 0, pot(((r[M_PV] * k_alog(p[P_VOL])) + 0.001f)));
    net_finish(&S.s[2], 3, 9, 0.45f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 2, newton0, (const uint32_t[]){ 3, 29 },
                         (const uint32_t[]){ 0, 3, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16 }, 3u, 1u, 28u, 3u, 0, 0);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 3, newton1, (const uint32_t[]){ 1, 2, 1 },
                         (const uint32_t[]){ 7, 3 },
                         (const uint32_t[]){ 1, 2 }, 7u, 0u, 2u, 3u, 0, 0);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 3, newton1, (const uint32_t[]){ 3, 29, 3 },
                         (const uint32_t[]){ 4, 7, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16 }, 7u, 1u, 28u, 3u, 0, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
}
