/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Modern Brit: written by firmware/circuits/kit.py from specs/modern_brit.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_PG, M_PTI, M_PTR, M_PP, M_PT, M_PB, M_PV, M_PM, M_NA, M_NB, M_NC, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 330.0f, 10.0f, 22.0f, 39.0f, 4.7f, 10.0f, 22.0f, 22.0f, 22.0f, 220.0f, 22.0f, 27.0f, 10.0f, 2.2f, 33.0f, 33.0f, 2.2f, 470.0f, 2.2f, 2.2f, 22.0f, 100.0f, 2.2f, 0.022f, 4.7e-05f, 0.01f, 0.001f, 4.7e-05f, 0.1f, 0.047f, 0.00012f, 0.00022f, 0.01f, 0.0047f, 0.022f, 0.22f, 0.0022f, 0.01f, 0.22f, 1000.0f, 100.0f, 100.0f, 10.0f, 100.0f, 100.0f, 50.0f, 100.0f, 3.0f, 6.0f, 3.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define PEDAL_RATES
#ifndef RATE0
#define RATE0 1
#endif
#define RT0 (RATE0 < OS_LOG2 ? RATE0 : OS_LOG2)
#ifndef RATE1
#define RATE1 1
#endif
#define RT1 (RATE1 < OS_LOG2 ? RATE1 : OS_LOG2)
#ifndef RATE2
#define RATE2 1
#endif
#define RT2 (RATE2 < OS_LOG2 ? RATE2 : OS_LOG2)
#ifndef RATE3
#define RATE3 1
#endif
#define RT3 (RATE3 < OS_LOG2 ? RATE3 : OS_LOG2)
#ifndef RATE4
#define RATE4 0
#endif
#define RT4 (RATE4 < OS_LOG2 ? RATE4 : OS_LOG2)
#ifndef RATE5
#define RATE5 0
#endif
#define RT5 (RATE5 < OS_LOG2 ? RATE5 : OS_LOG2)
#define NK 15
enum { P_VOL, P_TIGHT, P_GAIN, P_BASS, P_MID, P_TREBLE, P_PRES, P_TRIM, P_K_NA, P_K_NB, P_K_NC, P_K_C3, P_K_C4, P_K_C6, P_SUPPLY };
#define NET_N 12
#define NET_M 4
#define NET_P 2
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
#define NET_OPSOFF
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CA, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[6]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 1, OS_LOG2 };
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
    popt(p[P_K_C3], 0.5f, 220.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C4], 0.1f, 22.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C6], 1.0f, 1000.0f, 0.001f, &r[M_C6]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    int n_NA = pick(p[P_K_NA], 8);
    const float *d_NA = dio[(n_NA ? n_NA : (int)r[M_NA]) - 1];
    int n_NB = pick(p[P_K_NB], 8);
    const float *d_NB = dio[(n_NB ? n_NB : (int)r[M_NB]) - 1];
    int n_NC = pick(p[P_K_NC], 8);
    const float *d_NC = dio[(n_NC ? n_NC : (int)r[M_NC]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va * 0.5238f;

    /* 1: input stage | nodes 1 IN 2 a 3 p 4 m 5 o 6 MID */
    net_begin(2.0 * 44.1 * (1 << RT0), 6);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_rail(2, v_VB, r[M_R1]);
    net_res(2, 3, r[M_R2]);
    net_rail(4, v_VB, r[M_R3]);
    net_res(4, 5, r[M_R4]);
    net_rail(6, va / 2.0f, 1e-6f);
    net_opsat(3, 4, 5, 6, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[0], 0, 5, 1.0f, full, 0);

    /* 2: Tight, Gain stage with LEDs | nodes 1 IN 2 n 3 p 4 m 5 o 6 MID 7 k 8 j */
    net_begin(2.0 * 44.1 * (1 << RT1), 8);
    net_in(1, 1.0f, v_VB);
    net_cap(1, 2, r[M_C3]);
    net_rail(2, v_VB, pot((r[M_R5] + (r[M_PTI] * k_alog((100.0f - p[P_TIGHT]))))));
    net_res(2, 3, r[M_R6]);
    net_cap(3, 0, r[M_C4]);
    net_res(4, 7, r[M_R8]);
    net_cap(7, 0, r[M_C6]);
    net_cap(4, 5, r[M_C5]);
    net_res(4, 8, r[M_R7]);
    net_dio(CA, 8, 5, d_NA[0], d_NA[1]);
    net_res(8, 5, pot((r[M_PG] * k_alog(p[P_GAIN]))));
    net_rail(6, va / 2.0f, 1e-6f);
    net_opsat(3, 4, 5, 6, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[1], 1, 5, 1.0f, full, 0);

    /* 3: second clipping stage | nodes 1 IN 2 a 3 m 4 VB 5 o 6 MID 7 j */
    net_begin(2.0 * 44.1 * (1 << RT2), 7);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C7]);
    net_res(2, 3, r[M_R9]);
    net_res(3, 5, r[M_R10]);
    net_res(3, 7, r[M_R11]);
    net_cap(7, 5, r[M_C8]);
    net_dio(CA, 7, 5, d_NB[0], d_NB[1]);
    net_rail(6, va / 2.0f, 1e-6f);
    net_opsat(4, 3, 5, 6, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[2], 1, 5, 1.0f, full, 0);

    /* 4: trimmer stage, Presence, hard clipping, Treble | nodes 1 IN 2 m 3 VB 4 o 5 MID 6 j 7 x 8 w 9 y */
    net_begin(2.0 * 44.1 * (1 << RT3), 9);
    net_in(1, 1.0f, v_VB);
    net_rail(3, v_VB, 1e-6f);
    net_res(1, 2, r[M_R12]);
    net_res(2, 6, r[M_R13]);
    net_cap(6, 4, r[M_C9]);
    net_res(6, 4, pot((r[M_PTR] * k_lin(p[P_TRIM]))));
    net_res(4, 7, pot((r[M_R14] + (r[M_PP] * k_alog((100.0f - p[P_PRES]))))));
    net_cap(7, 0, r[M_C10]);
    net_dio(CA, 7, 3, d_NC[0], d_NC[1]);
    net_res(7, 8, pot((r[M_PT] * (1.0f - k_lin(p[P_TREBLE])))));
    net_res(8, 9, pot((r[M_PT] * k_lin(p[P_TREBLE]))));
    net_cap(9, 0, r[M_C11]);
    net_rail(5, va / 2.0f, 1e-6f);
    net_opsat(3, 2, 4, 5, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[3], 1, 8, 1.0f, full, 0);

    /* 5: Bass | nodes 1 IN 2 m 3 o 4 MID 5 t 6 u */
    net_begin(2.0 * 44.1 * (1 << RT4), 6);
    net_in(1, 1.0f, v_VB);
    net_cap(2, 3, r[M_C12]);
    net_res(2, 5, r[M_R15]);
    net_res(5, 3, r[M_R16]);
    net_cap(5, 6, r[M_C13]);
    net_res(6, 0, pot((r[M_PB] * k_alog((100.0f - p[P_BASS])))));
    net_rail(4, va / 2.0f, 1e-6f);
    net_opsat(1, 2, 3, 4, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[4], 0, 3, 1.0f, full, 0);

    /* 6: Volume, Mid, output | nodes 1 IN 2 a 3 w 4 p 5 m 6 o 7 MID 8 k 9 h 10 z 11 out */
    net_begin(2.0 * 44.1 * (1 << RT5), 11);
    net_in(1, 1.0f, v_VB);
    net_res(1, 2, r[M_R17]);
    net_res(2, 3, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_rail(3, v_VB, pot(k_par((r[M_PV] * k_alog(p[P_VOL])), r[M_R18])));
    net_res(3, 4, r[M_R19]);
    net_cap(5, 6, r[M_C14]);
    net_res(5, 8, r[M_R20]);
    net_res(6, 8, pot((r[M_PM] * k_rlog(p[P_MID]))));
    net_res(8, 9, pot(((r[M_PM] * (1.0f - k_rlog(p[P_MID]))) + r[M_R21])));
    net_cap(9, 0, r[M_C15]);
    net_short(6, 10, r[M_C16]);
    net_res(10, 11, r[M_R23]);
    net_res(10, 0, r[M_R22]);
    net_rail(7, va / 2.0f, 1e-6f);
    net_opsat(4, 5, 6, 7, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[5], 0, 11, 0.5f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 1, 1, newton0, (const uint32_t[]){ 1 },
                         (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 1 }, 1u, 1u, 1u, 1u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 2, newton1, (const uint32_t[]){ 15, 15 },
                         (const uint32_t[]){ 0, 0, 2, 3 },
                         (const uint32_t[]){ 1, 2, 7, 15 }, 3u, 15u, 15u, 3u, 1, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 2, newton1, (const uint32_t[]){ 3, 3 },
                         (const uint32_t[]){ 2, 3 },
                         (const uint32_t[]){ 1, 3 }, 3u, 3u, 3u, 3u, 1, 1);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 2, newton1, (const uint32_t[]){ 7, 1 },
                         (const uint32_t[]){ 3, 3, 3 },
                         (const uint32_t[]){ 1, 3, 5 }, 3u, 7u, 7u, 3u, 1, 1);
}

static __attribute__((noinline)) void run4(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 1, newton0, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 3, 3 }, 1u, 3u, 3u, 1u, 1, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    rate(x, n, 0, RT0);
    run0(&S.s[0], x, n << RT0);
    rate(x, n, RT0, RT1);
    run1(&S.s[1], x, n << RT1);
    rate(x, n, RT1, RT2);
    run2(&S.s[2], x, n << RT2);
    rate(x, n, RT2, RT3);
    run3(&S.s[3], x, n << RT3);
    rate(x, n, RT3, RT4);
    run4(&S.s[4], x, n << RT4);
    rate(x, n, RT4, RT5);
    run4(&S.s[5], x, n << RT5);
    rate(x, n, RT5, 0);
}
