/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Studio Pre: written by firmware/circuits/kit.py from specs/studio_pre.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_PT, M_PB, M_PL, M_H, M_VH, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 4.7f, 6800.0f, 100.0f, 220.0f, 0.47f, 4.7f, 8.2f, 0.22f, 10.0f, 100.0f, 1000.0f, 0.047f, 0.0001f, 1.0f, 4.7f, 0.0047f, 0.047f, 0.022f, 0.22f, 50.0f, 50.0f, 50.0f, 500.0f, 32.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 10
enum { P_VOL, P_BASS, P_TREBLE, P_K_C1, P_K_R4, P_K_C8, P_K_C6, P_K_C2, P_K_VH, P_K_H };
#define NET_N 18
#define NET_M 8
#define NET_P 3
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_TIGHT 1
#define NET_OPSOFF
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 3
#define CMASK { { 3, 3, 3 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CJ, CJ, CA }
#define CIDLE 2
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[1]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 8, OS_LOG2 };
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
    popt(p[P_K_R4], 47.0f, 1000.0f, 1.0f, &r[M_R4]);
    popt(p[P_K_C8], 10.0f, 2200.0f, 0.001f, &r[M_C8]);
    popt(p[P_K_C6], 1.0f, 470.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C2], 10.0f, 5000.0f, 1e-06f, &r[M_C2]);
    popt(p[P_K_VH], 9.0f, 40.0f, 1.0f, &r[M_VH]);
    popt(p[P_K_H], 50.0f, 900.0f, 1.0f, &r[M_H]);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = ((r[M_VH] * r[M_R11]) / ((r[M_R9] + r[M_R10]) + r[M_R11]));
    const float v_VS = r[M_VH];

    /* 1: transistor and op-amp, tone controls, Level | nodes 1 IN 2 a 3 b 4 c 5 VB 6 o 7 MID 8 e 9 j 10 q 11 t1 12 t2 13 t3 14 b1 15 b2 16 l 17 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 17);
    net_in(1, 1.0f, 0.0f);
    net_rail(5, v_VB, 1e-6f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_res(5, 3, r[M_R2]);
    net_rail(4, v_VS, r[M_R3]);
    net_cap(4, 6, r[M_C2]);
    net_res(8, 6, r[M_R4]);
    net_cap(8, 9, r[M_C3]);
    net_cap(6, 10, r[M_C4]);
    net_cap(10, 11, r[M_C5]);
    net_res(11, 9, pot((r[M_PT] * (1.0f - k_alog((100.0f - p[P_TREBLE]))))));
    net_res(9, 12, pot((r[M_PT] * k_alog((100.0f - p[P_TREBLE])))));
    net_res(12, 13, r[M_R5]);
    net_cap(13, 0, r[M_C6]);
    net_res(10, 14, r[M_R6]);
    net_cap(14, 15, r[M_C7]);
    net_res(14, 15, pot((r[M_PB] * (1.0f - k_alog((100.0f - p[P_BASS]))))));
    net_res(15, 0, pot((r[M_PB] * k_alog((100.0f - p[P_BASS])))));
    net_cap(15, 0, r[M_C8]);
    net_res(15, 9, r[M_R7]);
    net_res(10, 16, r[M_R8]);
    net_res(16, 17, pot((r[M_PL] * (1.0f - k_alog(p[P_VOL])))));
    net_res(17, 0, pot((r[M_PL] * k_alog(p[P_VOL]))));
    net_bjta(1, 4, 3, 8, 2e-11f, r[M_H]);
    net_bjtc(1, 4, 3, 8, 2e-11f, 5.0f);
    net_rail(7, r[M_VH] / 2.0f, 1e-6f);
    net_opsat(5, 4, 6, 7, ((r[M_VH] / 2.0f) - 1.5f));
    net_finish(&S.s[0], 1, 17, 1.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 8, 3, newton0, (const uint32_t[]){ 255, 1, 2 },
                         (const uint32_t[]){ 3, 7, 7, 7, 7, 7, 7, 7 },
                         (const uint32_t[]){ 1, 2, 254, 254, 254, 254, 254, 254 }, 3u, 1u, 254u, 7u, 0, 2);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
}
