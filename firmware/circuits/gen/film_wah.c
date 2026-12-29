/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Film Wah: written by firmware/circuits/kit.py from specs/film_wah.py; do not edit. */
#pragma GCC optimize("Os")                                           /* a small slot */
#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_RC, M_C1, M_C2, M_C3, M_C4, M_C5, M_L1, M_RL, M_PW1, M_H, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 33.0f, 1.5f, 0.47f, 15.0f, 330.0f, 15.0f, 100.0f, 330.0f, 10.0f, 1.0f, 0.033f, 10.0f, 0.22f, 0.039f, 0.22f, 0.82f, 0.15f, 100.0f, 400.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 0
#endif
#define NK 11
enum { P_POS, P_MODE, P_VOL, P_K_R6, P_K_C4, P_K_L1, P_K_R1, P_K_R2, P_K_R3, P_K_C1, P_SUPPLY };
#define NET_N 14
#define NET_M 9
#define NET_P 2
#ifndef NET_WORK
#define NET_WORK 300
#endif
#define NET_RESCUE
#define NET_PLAIN
#define CSLOW 30
#define CMAXIT 30
#define NET_TURN
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#include "../../effects/sdk/net_fast.h"
static struct { net_t s[1]; int ver; float was[NK]; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 7, OS_LOG2 };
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
    popt(p[P_K_R6], 5.0f, 470.0f, 1.0f, &r[M_R6]);
    popt(p[P_K_C4], 1.0f, 100.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_L1], 100.0f, 2000.0f, 0.001f, &r[M_L1]);
    popt(p[P_K_R1], 5.0f, 220.0f, 1.0f, &r[M_R1]);
    popt(p[P_K_R2], 100.0f, 10000.0f, 0.001f, &r[M_R2]);
    popt(p[P_K_R3], 50.0f, 2000.0f, 0.001f, &r[M_R3]);
    popt(p[P_K_C1], 1.0f, 470.0f, 0.001f, &r[M_C1]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    int same = !full;
    for (int i = 0; i < NK; i++)
        if (i != P_POS) {
            same &= dsp_bits(p[i]) == dsp_bits(S.was[i]);
            S.was[i] = p[i];
        }
    if (!same) {

    /* 1: wah | nodes 1 IN 2 a 3 b 4 t 5 c 6 f 7 m 8 l 9 x 10 w 11 y 12 c3 13 g 14 v */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 14);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 4, r[M_R2]);
    net_bjta(1, 5, 3, 6, 2e-11f, r[M_H]);
    net_rail(5, va, r[M_R4]);
    net_res(6, 0, r[M_R3]);
    net_res(5, 7, r[M_R5]);
    net_res(7, 0, r[M_R7]);
    net_cap(7, 0, r[M_C2]);
    net_ind(7, 8, r[M_L1]);
    net_res(8, 4, r[M_RL]);
    net_res(7, 4, pot(k_ifgt(p[P_MODE], 0.5f, 0.1f, r[M_R6])));
    net_cap(5, 9, r[M_C5]);
    net_res(9, 10, 50.0f);
    net_res(10, 0, 50.0f);
    net_cap(10, 11, r[M_C3]);
    net_res(5, 11, r[M_R8]);
    net_bjta(1, 12, 11, 13, 2e-11f, r[M_H]);
    net_rail(12, va, r[M_RC]);
    net_res(13, 0, r[M_R9]);
    net_cap(13, 4, k_ifgt(p[P_MODE], 0.5f, 1e-06f, r[M_C4]));
    net_cap(5, 14, r[M_C5]);
    net_res(14, 0, 1000.0f);
    net_cap(9, 10, 0.0f);
    net_cap(10, 0, 0.0f);
    net_finish(&S.s[0], newton0, 14, 1.8f * ((k_lin(p[P_VOL]) * k_ifgt(p[P_MODE], 0.5f, k_lin(p[P_POS]), 1.0f))), full, 0);
    S.s[0].tg = 0.02f;
    }
    net_turn(&S.s[0], 1.0f / pot((r[M_PW1] * (1.0f - k_alog((100.0f - p[P_POS]))))), 1.0f / pot((r[M_PW1] * k_alog((100.0f - p[P_POS])))), !same);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 7, 2, newton0, (const uint32_t[]){ 127, 127 },
                         (const uint32_t[]){ 3, 3, 3, 3, 3, 3, 3 },
                         (const uint32_t[]){ 127, 127, 127, 127, 127, 127, 127 }, 3u, 127u, 127u, 3u, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK;
    run0(&S.s[0], x, n);
}
