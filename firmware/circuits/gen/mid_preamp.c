/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Mid Preamp: written by firmware/circuits/kit.py from specs/mid_preamp.py; do not edit. */

#define PW 0.002f
#define N_VER 3
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_PG, M_PX, M_PB, M_PT, M_PV, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1.0f, 470.0f, 10.0f, 10.0f, 10.0f, 4.7f, 1.0f, 10.0f, 1.0f, 18.0f, 0.22f, 1.0f, 1.0f, 47.0f, 10.0f, 47.0f, 4.7f, 4.7f, 33.0f, 10.0f, 470.0f, 10.0f, 0.47f, 100.0f, 0.022f, 1.0f, 4.7e-05f, 0.047f, 0.22f, 0.22f, 1.0f, 0.1f, 0.00015f, 0.033f, 0.033f, 0.0047f, 0.0047f, 1.0f, 0.1f, 1.0f, 1000.0f, 100.0f, 50.0f, 50.0f, 100.0f, 6.0f },
    { /* Fuller */ 1.0f, 470.0f, 10.0f, 10.0f, 10.0f, 4.7f, 1.0f, 10.0f, 1.0f, 18.0f, 0.22f, 1.0f, 1.0f, 47.0f, 10.0f, 47.0f, 4.7f, 4.7f, 33.0f, 10.0f, 470.0f, 10.0f, 0.47f, 100.0f, 0.022f, 1.0f, 4.7e-05f, 0.047f, 0.22f, 0.22f, 1.0f, 0.1f, 0.00015f, 0.033f, 0.033f, 0.0047f, 0.0047f, 1.0f, 0.1f, 1.0f, 1000.0f, 100.0f, 50.0f, 50.0f, 100.0f, 1.0f },
    { /* Bass */ 1.0f, 470.0f, 10.0f, 10.0f, 4.7f, 10.0f, 1.0f, 10.0f, 1.0f, 18.0f, 0.002f, 1.0f, 1.0f, 22.0f, 10.0f, 47.0f, 4.7f, 4.7f, 33.0f, 10.0f, 470.0f, 10.0f, 0.47f, 100.0f, 0.022f, 0.1f, 4.7e-05f, 10.0f, 0.0f, 1.0f, 1.0f, 10.0f, 0.00015f, 0.033f, 0.033f, 0.01f, 0.01f, 10.0f, 0.1f, 1.0f, 1000.0f, 100.0f, 50.0f, 50.0f, 100.0f, 6.0f },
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
#define RATE3 0
#endif
#define RT3 (RATE3 < OS_LOG2 ? RATE3 : OS_LOG2)
#define NK 14
enum { P_GAIN, P_TREBLE, P_BASS, P_VOL, P_BOOST, P_VERSION, P_K_ND, P_K_R6, P_K_C4, P_K_C3, P_K_C5, P_K_C13, P_K_C11, P_SUPPLY };
#define NET_N 17
#define NET_M 6
#define NET_P 3
#define NET_S 3
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_OPSOFF
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 3
#define CMASK { { 3, 3, 3 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CJ, CA, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[4]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 6, OS_LOG2 };
static void design(const float *p, int full);
static void run(float *x, int n);
#include "../../effects/sdk/pedal.h"

#pragma GCC push_options
#pragma GCC optimize("Os")
static void design(const float *p, int full)
{
    float r[M_N], va = 9.0f;
    int ver = pick(p[P_VERSION], N_VER);
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_R6], 0.5f, 47.0f, 1.0f, &r[M_R6]);
    popt(p[P_K_C4], 1.0f, 1000.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C3], 10.0f, 2000.0f, 1e-06f, &r[M_C3]);
    popt(p[P_K_C5], 10.0f, 1000.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_C5], 10.0f, 1000.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C13], 0.5f, 47.0f, 0.001f, &r[M_C13]);
    popt(p[P_K_C13], 0.5f, 47.0f, 0.001f, &r[M_C14]);
    popt(p[P_K_C11], 1.0f, 220.0f, 0.001f, &r[M_C11]);
    popt(p[P_K_C11], 1.0f, 220.0f, 0.001f, &r[M_C12]);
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

    /* 1: buffer, clipping stage, fixed tone stage | nodes 1 IN 2 a 3 b 4 VA 5 e 6 p 7 m 8 o 9 VB 10 g 11 p2 12 n 13 m2 14 h 15 o2 */
    net_begin(2.0 * 44.1 * (1 << RT0), 15);
    net_in(1, 1.0f, 0.0f);
    net_rail(4, va, 1e-6f);
    net_rail(9, v_VB, 1e-6f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 9, r[M_R2]);
    net_bjta(1, 4, 3, 5, 2e-11f, 400.0f);
    net_res(5, 0, r[M_R3]);
    net_cap(5, 6, r[M_C2]);
    net_res(6, 9, r[M_R4]);
    net_cap(7, 8, r[M_C3]);
    net_cap(7, 10, r[M_C4]);
    net_res(10, 9, r[M_R6]);
    net_res(7, 8, pot((r[M_R5] + (r[M_PG] * k_lin(p[P_GAIN])))));
    net_dio(CA, 7, 8, d_ND[0], d_ND[1]);
    net_res(8, 11, r[M_R7]);
    net_cap(11, 0, r[M_C5]);
    net_res(11, 9, r[M_R8]);
    net_res(11, 12, r[M_R9]);
    net_res(12, 13, r[M_R10]);
    net_cap(12, 14, r[M_C6]);
    net_res(14, 0, r[M_R11]);
    net_res(13, 15, r[M_R12]);
    net_opamp(11, 13, 15);
    net_opsat(6, 7, 8, 9, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[0], 2, 15, 1.0f, full, 0);

    /* 2: second gain stage | nodes 1 IN 2 a 3 b 4 c 5 m 6 VB 7 o */
    net_begin(2.0 * 44.1 * (1 << RT1), 7);
    net_in(1, 1.0f, v_VB);
    net_rail(6, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C8]);
    net_res(2, 3, pot((r[M_R13] + k_par(r[M_R14], ((r[M_PX] * (1.0f - k_lin(p[P_BOOST]))) + 0.001f)))));
    net_cap(3, 4, r[M_C9]);
    net_res(4, 5, r[M_R15]);
    net_cap(5, 7, r[M_C10]);
    net_res(5, 7, r[M_R16]);
    net_opsat(6, 5, 7, 6, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[1], 0, 7, 1.0f, full, 0);

    /* 3: tone control | nodes 1 IN 2 b1 3 bw 4 b2 5 o 6 m 7 t1 8 tw 9 t2 10 VB */
    net_begin(2.0 * 44.1 * (1 << RT2), 10);
    net_in(1, 1.0f, v_VB);
    net_rail(10, v_VB, 1e-6f);
    net_res(1, 2, r[M_R17]);
    net_cap(2, 3, r[M_C11]);
    net_res(2, 3, pot((r[M_PB] * (1.0f - k_lin(p[P_BASS])))));
    net_res(3, 4, pot((r[M_PB] * k_lin(p[P_BASS]))));
    net_cap(3, 4, r[M_C12]);
    net_res(4, 5, r[M_R18]);
    net_res(3, 6, r[M_R19]);
    net_cap(1, 7, r[M_C13]);
    net_res(7, 8, pot((r[M_PT] * (1.0f - k_lin(p[P_TREBLE])))));
    net_res(8, 9, pot((r[M_PT] * k_lin(p[P_TREBLE]))));
    net_cap(9, 5, r[M_C14]);
    net_res(8, 6, r[M_R20]);
    net_opsat(10, 6, 5, 10, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[2], 0, 5, 1.0f, full, 0);

    /* 4: volume, output buffer | nodes 1 IN 2 a 3 w 4 g 5 e 6 q 7 out */
    net_begin(2.0 * 44.1 * (1 << RT3), 7);
    net_in(1, 1.0f, v_VB);
    net_short(1, 2, r[M_C15]);
    net_res(2, 3, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_rail(3, v_VB, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_short(3, 4, r[M_C16]);
    net_rail(4, v_VB, r[M_R21]);
    net_opamp(4, 5, 5);
    net_res(5, 0, r[M_R22]);
    net_short(5, 6, r[M_C17]);
    net_res(6, 7, r[M_R23]);
    net_res(7, 0, r[M_R24]);
    net_finish(&S.s[3], 0, 7, 0.6f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 3, newton0, (const uint32_t[]){ 63, 62, 62 },
                         (const uint32_t[]){ 1, 1, 7, 5, 7, 7 },
                         (const uint32_t[]){ 1, 10, 62, 26, 62, 62 }, 1u, 1u, 62u, 7u, 0, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 1, newton1, (const uint32_t[]){ 7 },
                         (const uint32_t[]){ 1, 1, 1 },
                         (const uint32_t[]){ 3, 3, 7 }, 1u, 7u, 7u, 1u, 1, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 1, newton1, (const uint32_t[]){ 15 },
                         (const uint32_t[]){ 1, 1, 1, 1 },
                         (const uint32_t[]){ 15, 15, 15, 15 }, 1u, 15u, 15u, 1u, 1, 1);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 0, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0 }, 0u, 0u, 0u, 0u, 1, 0);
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
    rate(x, n, RT3, 0);
}
