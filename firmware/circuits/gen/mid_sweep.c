/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Mid Sweep: written by firmware/circuits/kit.py from specs/mid_sweep.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R59, M_R58, M_R52, M_R47, M_R43, M_R46, M_R53, M_R54, M_R44, M_R45, M_R42, M_R40, M_R41, M_R51, M_R33, M_R32, M_R31, M_R29, M_R34, M_R36, M_R37, M_R27, M_R25, M_R24, M_R30, M_R28, M_R26, M_R14, M_R15, M_R61, M_R12, M_R13, M_R38, M_R35, M_R50, M_R49, M_R39, M_R48, M_R62, M_R4, M_R1, M_R3, M_C42, M_C39, M_C33, M_C34, M_C35, M_C32, M_C31, M_C29, M_C30, M_C28, M_C27, M_C23, M_C21, M_C24, M_C25, M_C20, M_C17, M_C22, M_C18, M_C10, M_C44, M_C8, M_C9, M_C11, M_C26, M_C37, M_C38, M_C36, M_C43, M_C5, M_C4, M_C2, M_C1, M_PD, M_PH, M_PL, M_PM, M_PF, M_PV, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 1000.0f, 100.0f, 1000.0f, 100.0f, 2.2f, 47.0f, 10.0f, 220.0f, 10.0f, 10.0f, 100.0f, 1.0f, 1.0f, 2.2f, 10.0f, 4.7f, 100.0f, 1.0f, 47.0f, 10.0f, 0.47f, 470.0f, 10.0f, 3.3f, 22.0f, 22.0f, 22.0f, 22.0f, 2.2f, 2.2f, 100.0f, 47.0f, 47.0f, 0.33f, 0.33f, 1000.0f, 2.2f, 2.2f, 100.0f, 1.0f, 100.0f, 0.047f, 1.0f, 0.015f, 0.027f, 0.01f, 0.0001f, 0.047f, 0.033f, 10.0f, 4.7e-05f, 10.0f, 0.015f, 1.0f, 0.015f, 0.0015f, 0.22f, 0.047f, 4.7e-05f, 1e-05f, 1e-05f, 0.01f, 0.22f, 0.047f, 1.0f, 0.0001f, 1.0f, 0.1f, 0.022f, 0.0082f, 10.0f, 1.0f, 10.0f, 10.0f, 250.0f, 100.0f, 100.0f, 100.0f, 50.0f, 50.0f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 15
enum { P_VOL, P_LOW, P_HIGH, P_MID, P_MFREQ, P_DIST, P_K_ND, P_K_C33, P_K_R46, P_K_C34, P_K_C29, P_K_R30, P_K_C20, P_K_C24, P_SUPPLY };
#define NET_N 22
#define NET_M 8
#define NET_P 3
#define NET_S 5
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
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 3
#define CMASK { { 3, 0, 3 }, { 0, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CJ, CJ, CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton3
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[6]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 8, OS_LOG2 };
static void design(const float *p, int full);
static void run(float *x, int n);
#define PEDAL_LOW
static void run_low(float *x, int n);
#include "../../effects/sdk/pedal.h"

#pragma GCC push_options
#pragma GCC optimize("Os")
static void design(const float *p, int full)
{
    float r[M_N], va = 9.0f;
    int ver = 0;
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_C33], 1.0f, 470.0f, 0.001f, &r[M_C33]);
    popt(p[P_K_R46], 0.5f, 100.0f, 1.0f, &r[M_R46]);
    popt(p[P_K_C34], 1.0f, 470.0f, 0.001f, &r[M_C34]);
    popt(p[P_K_C29], 1.0f, 470.0f, 0.001f, &r[M_C29]);
    popt(p[P_K_R30], 0.1f, 22.0f, 1.0f, &r[M_R30]);
    popt(p[P_K_C20], 10.0f, 1000.0f, 0.001f, &r[M_C20]);
    popt(p[P_K_C24], 1.0f, 220.0f, 0.001f, &r[M_C24]);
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

    /* 1: mid hump before the clipping | nodes 1 IN 2 a 3 b 4 f 5 g 6 p 7 m 8 o 9 VB 10 x 11 e 12 h 13 VA 14 n 15 t */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 15);
    net_in(1, 1.0f, 0.0f);
    net_rail(9, v_VB, 1e-6f);
    net_rail(13, va, 1e-6f);
    net_res(1, 2, r[M_R59]);
    net_cap(2, 3, r[M_C42]);
    net_res(3, 9, r[M_R58]);
    net_opamp(3, 4, 4);
    net_cap(4, 5, r[M_C39]);
    net_res(5, 9, k_par(r[M_R52], r[M_R47]));
    net_cap(5, 6, r[M_C33]);
    net_res(6, 9, r[M_R43]);
    net_res(7, 8, r[M_R44]);
    net_cap(7, 8, r[M_C32]);
    net_cap(7, 10, r[M_C34]);
    net_res(10, 11, r[M_R46]);
    net_cap(10, 12, r[M_C35]);
    net_res(12, 9, r[M_R53]);
    net_res(11, 0, r[M_R54]);
    net_bjta(1, 13, 12, 11, 2e-11f, 300.0f);
    net_res(8, 14, r[M_R45]);
    net_res(14, 9, r[M_R42]);
    net_cap(14, 9, r[M_C31]);
    net_cap(14, 15, r[M_C29]);
    net_res(15, 9, r[M_R40]);
    net_opsat(6, 7, 8, 9, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[0], 1, 15, 1.0f, full, 0);

    /* 2: Dist stage | nodes 1 IN 2 m 3 o 4 VB 5 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_opsat(1, 2, 3, 4, k_max(0.5f * va - 1.2f, 0.5f));
    net_res(2, 5, r[M_R41]);
    net_cap(5, 0, r[M_C30]);
    net_res(2, 3, pot((r[M_R51] + (r[M_PD] * k_alog(p[P_DIST])))));
    net_cap(2, 3, r[M_C28]);
    net_finish(&S.s[1], 1, 3, 1.0f, full, 0);

    /* 3: diodes to ground | nodes 1 IN 2 a 3 d 4 s 5 y 6 n */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, v_VB);
    net_cap(1, 2, r[M_C27]);
    net_res(2, 3, r[M_R33]);
    net_dio(CA, 3, 0, d_ND[0], d_ND[1]);
    net_res(3, 4, r[M_R32]);
    net_res(4, 5, r[M_R31]);
    net_cap(5, 0, r[M_C23]);
    net_cap(4, 6, r[M_C21]);
    net_rail(6, v_VB, r[M_R29]);
    net_finish(&S.s[2], 1, 6, 1.0f, full, 0);

    /* 4: two resonant peaks | nodes 1 IN 2 m 3 o 4 VB 5 x 6 e 7 h 8 VA 9 x2 10 e2 11 h2 */
    net_begin(2.0 * 44.1, 11);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_rail(8, va, 1e-6f);
    net_res(2, 3, r[M_R30]);
    net_cap(2, 5, r[M_C24]);
    net_res(5, 6, r[M_R34]);
    net_cap(5, 7, r[M_C25]);
    net_res(7, 4, r[M_R36]);
    net_res(6, 0, r[M_R37]);
    net_bjta(1, 8, 7, 6, 2e-11f, 300.0f);
    net_cap(2, 9, r[M_C20]);
    net_res(9, 10, r[M_R27]);
    net_cap(9, 11, r[M_C17]);
    net_res(11, 4, r[M_R25]);
    net_res(10, 0, r[M_R24]);
    net_bjta(1, 8, 11, 10, 2e-11f, 300.0f);
    net_opsat(1, 2, 3, 4, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[3], 2, 3, 1.0f, full, 0);

    /* 5: High and Low | nodes 1 IN 2 i 3 j 4 VB 5 p 6 m 7 o 8 wh 9 y 10 wl 11 x 12 h 13 l */
    net_begin(2.0 * 44.1, 13);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_res(1, 2, r[M_R28]);
    net_res(2, 3, r[M_R26]);
    net_opamp(4, 2, 3);
    net_res(3, 5, r[M_R14]);
    net_res(6, 7, r[M_R15]);
    net_res(5, 8, pot((r[M_PH] * (1.0f - k_lin(p[P_HIGH])))));
    net_res(8, 6, pot((r[M_PH] * k_lin(p[P_HIGH]))));
    net_res(8, 9, r[M_R61]);
    net_cap(9, 0, r[M_C44]);
    net_res(5, 10, pot((r[M_PL] * (1.0f - k_lin(p[P_LOW])))));
    net_res(10, 6, pot((r[M_PL] * k_lin(p[P_LOW]))));
    net_cap(10, 11, r[M_C8]);
    net_cap(11, 12, r[M_C9]);
    net_res(12, 4, r[M_R13]);
    net_opamp(12, 13, 13);
    net_res(13, 11, r[M_R12]);
    net_opsat(5, 6, 7, 4, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[4], 0, 7, 1.0f, full, 0);

    /* 6: Middle and Mid Freq, Level | nodes 1 IN 2 q 3 m 4 o 5 p 6 VB 7 w 8 u 9 z 10 v 11 v1 12 y 13 y1 14 l 15 k 16 r 17 s 18 t 19 out */
    net_begin(2.0 * 44.1, 19);
    net_in(1, 1.0f, v_VB);
    net_rail(6, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C11]);
    net_res(2, 3, r[M_R38]);
    net_res(3, 4, r[M_R35]);
    net_cap(3, 4, r[M_C26]);
    net_res(5, 6, r[M_R39]);
    net_short(5, 7, r[M_C38]);
    net_res(2, 8, r[M_R50]);
    net_res(8, 9, pot((r[M_PM] * (1.0f - k_lin(p[P_MID])))));
    net_res(9, 10, pot((r[M_PM] * k_lin(p[P_MID]))));
    net_res(10, 11, r[M_R49]);
    net_short(11, 4, r[M_C37]);
    net_opamp(9, 12, 12);
    net_cap(12, 13, r[M_C36]);
    net_res(13, 7, pot((r[M_R48] + (r[M_PF] * k_alog((100.0f - p[P_MFREQ]))))));
    net_cap(7, 0, r[M_C43]);
    net_res(7, 0, pot((r[M_R62] + (r[M_PF] * k_alog((100.0f - p[P_MFREQ]))))));
    net_short(4, 14, r[M_C5]);
    net_res(14, 15, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(15, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_short(15, 16, ((r[M_C4] * r[M_C2]) / (r[M_C4] + r[M_C2])));
    net_res(16, 6, r[M_R4]);
    net_opamp(16, 17, 17);
    net_short(17, 18, r[M_C1]);
    net_res(18, 19, r[M_R1]);
    net_res(19, 0, r[M_R3]);
    net_opsat(5, 3, 4, 6, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[5], 0, 19, 2.9f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 8, 2, newton0, (const uint32_t[]){ 127, 127 },
                         (const uint32_t[]){ 0, 0, 0, 3, 3, 3, 3, 3 },
                         (const uint32_t[]){ 1, 7, 119, 127, 127, 127, 255, 255 }, 3u, 255u, 255u, 3u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 1, newton1, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 1, 3 }, 1u, 3u, 3u, 1u, 1, 0);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 1, newton1, (const uint32_t[]){ 7 },
                         (const uint32_t[]){ 1, 1, 1 },
                         (const uint32_t[]){ 7, 7, 7 }, 1u, 7u, 7u, 1u, 1, 0);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 3, newton2, (const uint32_t[]){ 3, 12, 15 },
                         (const uint32_t[]){ 5, 5, 6, 6 },
                         (const uint32_t[]){ 3, 3, 12, 12 }, 7u, 15u, 15u, 7u, 1, 1);
}

static __attribute__((noinline)) void run4(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 1, newton3, (const uint32_t[]){ 7 },
                         (const uint32_t[]){ 1, 1, 1 },
                         (const uint32_t[]){ 7, 7, 7 }, 1u, 7u, 7u, 1u, 1, 1);
}

static __attribute__((noinline)) void run5(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 1, newton3, (const uint32_t[]){ 15 },
                         (const uint32_t[]){ 1, 1, 1, 1 },
                         (const uint32_t[]){ 15, 15, 15, 15 }, 1u, 15u, 15u, 1u, 1, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
}

static void run_low(float *x, int n)
{
    run3(&S.s[3], x, n);
    run4(&S.s[4], x, n);
    run5(&S.s[5], x, n);
}
