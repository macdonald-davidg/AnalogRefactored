/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Bark Brit: written by firmware/circuits/kit.py from specs/bark_brit.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_RD1, M_RD2, M_RD3, M_PG, M_PT, M_PB, M_PM, M_PV, M_JB, M_JV, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 68.0f, 1000.0f, 2.7f, 470.0f, 470.0f, 10.0f, 470.0f, 470.0f, 0.82f, 33.0f, 12.0f, 12.0f, 0.68f, 0.022f, 0.001f, 0.00047f, 0.022f, 0.00047f, 0.022f, 0.022f, 0.0027f, 0.0027f, 30.4f, 80.0f, 15.4f, 1000.0f, 220.0f, 1000.0f, 22.0f, 100.0f, 0.94f, -0.8f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 14
enum { P_VOL, P_BASS, P_MID, P_TREBLE, P_DRIVE, P_K_C1, P_K_C3, P_K_C4, P_K_C2, P_K_R6, P_K_R10, P_K_C9, P_K_JV, P_SUPPLY };
#define NET_N 17
#define NET_M 6
#define NET_P 3
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_TIGHT 1
#define COFFMAX 1
#define NET_CALL INL
#ifndef CTOL
#define CTOL 0.15f
#endif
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
    popt(p[P_K_C1], 10.0f, 47000.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C3], 50.0f, 5000.0f, 1e-06f, &r[M_C3]);
    popt(p[P_K_C4], 50.0f, 5000.0f, 1e-06f, &r[M_C4]);
    popt(p[P_K_C2], 0.5f, 220.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_C2], 0.5f, 220.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_R6], 1.0f, 22.0f, 1.0f, &r[M_R6]);
    popt(p[P_K_R10], 10.0f, 100.0f, 1.0f, &r[M_R10]);
    popt(p[P_K_C9], 0.1f, 22.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_C9], 0.1f, 22.0f, 0.001f, &r[M_C10]);
    popt(p[P_K_JV], 0.3f, 2.0f, -1.0f, &r[M_JV]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    va -= 0.0f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: first JFET, Gain | nodes 1 IN 2 g 3 d 4 s 5 t 6 w 7 g2 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R1]);
    net_res(2, 0, r[M_R2]);
    net_fet(1, 3, 2, 4, r[M_JB], r[M_JV]);
    net_rail(3, va, r[M_RD1]);
    net_res(4, 0, r[M_R3]);
    net_cap(4, 0, r[M_C1]);
    net_cap(3, 5, r[M_C2]);
    net_res(5, 6, pot(((r[M_PG] * (1.0f - k_alog(p[P_DRIVE]))) + 0.01f)));
    net_res(6, 0, pot(((r[M_PG] * k_alog(p[P_DRIVE])) + 0.01f)));
    net_cap(5, 6, r[M_C3]);
    net_res(6, 7, r[M_R4]);
    net_cap(6, 7, r[M_C4]);
    net_res(7, 0, r[M_R5]);
    net_finish(&S.s[0], 2, 6, 1.0f, full, 0);

    /* 2: cold clipper | nodes 1 IN 2 g 3 d 4 s 5 h */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R4]);
    net_cap(1, 2, r[M_C4]);
    net_res(2, 0, r[M_R5]);
    net_fet(1, 3, 2, 4, r[M_JB], r[M_JV]);
    net_dio(CJ, 2, 4, 2.52e-06f, 1.752f);
    net_rail(3, va, r[M_RD2]);
    net_res(4, 0, r[M_R6]);
    net_cap(3, 5, r[M_C5]);
    net_res(5, 0, r[M_R7] + r[M_R8]);
    net_finish(&S.s[1], 3, 3, 1.0f, full, 0);

    /* 3: third JFET, tone controls, output filter, Master | nodes 1 IN 2 p 3 g 4 d 5 s 6 e 7 t 8 w 9 b 10 x 11 m 12 o 13 a 14 c 15 u */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 15);
    net_in(1, 1.0f, va / 2.0f);
    net_cap(1, 2, r[M_C5]);
    net_res(2, 3, r[M_R7]);
    net_res(3, 0, r[M_R8]);
    net_fet(1, 4, 3, 5, r[M_JB], r[M_JV]);
    net_dio(CJ, 3, 5, 2.52e-06f, 1.752f);
    net_rail(4, va, r[M_RD3]);
    net_res(5, 0, r[M_R9]);
    net_opamp(4, 6, 6);
    net_cap(6, 7, r[M_C6]);
    net_res(7, 8, pot(((r[M_PT] * (1.0f - k_lin(p[P_TREBLE]))) + 0.01f)));
    net_res(8, 9, pot(((r[M_PT] * k_lin(p[P_TREBLE])) + 0.01f)));
    net_res(6, 10, r[M_R10]);
    net_cap(10, 9, r[M_C7]);
    net_cap(10, 11, r[M_C8]);
    net_res(9, 11, pot(((r[M_PB] * k_alog(p[P_BASS])) + 0.01f)));
    net_res(11, 0, pot(((r[M_PM] * k_lin(p[P_MID])) + 0.01f)));
    net_opamp(8, 12, 12);
    net_res(12, 13, r[M_R11]);
    net_cap(13, 0, r[M_C9]);
    net_res(13, 14, r[M_R12]);
    net_cap(14, 0, r[M_C10]);
    net_res(14, 15, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(15, 0, pot(((r[M_PV] * k_alog(p[P_VOL])) + 0.001f)));
    net_finish(&S.s[2], 3, 15, 0.5f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 2, newton0, (const uint32_t[]){ 1, 14 },
                         (const uint32_t[]){ 3, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 3u, 0u, 14u, 3u, 0, 0);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 3, newton1, (const uint32_t[]){ 1, 3, 1 },
                         (const uint32_t[]){ 4, 3 },
                         (const uint32_t[]){ 1, 2 }, 7u, 1u, 2u, 3u, 0, 0);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 3, newton1, (const uint32_t[]){ 1, 1, 1 },
                         (const uint32_t[]){ 4, 3, 3, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8, 30, 46 }, 7u, 1u, 62u, 3u, 0, 0);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
}
