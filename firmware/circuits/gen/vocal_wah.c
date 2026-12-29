/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Vocal Wah: written by firmware/circuits/kit.py from specs/vocal_wah.py; do not edit. */
#pragma GCC optimize("Os")                                           /* a small slot */
#define PW 0.002f
#define N_VER 3
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_C1, M_C2, M_C3, M_C4, M_C5, M_L1, M_RL, M_PX, M_H, M_N };
static const float parts[N_VER][M_N] = {
    { /* Bright */ 68.0f, 1.5f, 22.0f, 0.51f, 470.0f, 470.0f, 33.0f, 100.0f, 1.0f, 10.0f, 0.01f, 0.01f, 4.7f, 0.22f, 0.22f, 0.5f, 0.1f, 100.0f, 800.0f },
    { /* Vocal */ 68.0f, 1.5f, 22.0f, 0.47f, 470.0f, 470.0f, 100.0f, 100.0f, 1.0f, 10.0f, 0.01f, 0.01f, 4.0f, 0.22f, 0.22f, 0.5f, 0.1f, 100.0f, 350.0f },
    { /* Bass */ 68.0f, 1.5f, 22.0f, 0.51f, 470.0f, 470.0f, 33.0f, 100.0f, 1.0f, 10.0f, 0.01f, 0.047f, 4.7f, 0.22f, 0.22f, 0.5f, 0.1f, 100.0f, 800.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 0
#endif
#define NK 12
enum { P_POS, P_VOL, P_VERSION, P_K_R7, P_K_C2, P_K_L1, P_K_R1, P_K_R2, P_K_R4, P_K_C1, P_K_H, P_SUPPLY };
#define NET_N 14
#define NET_M 8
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
    popt(p[P_K_R7], 5.0f, 470.0f, 1.0f, &r[M_R7]);
    popt(p[P_K_C2], 1.0f, 220.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_L1], 100.0f, 2000.0f, 0.001f, &r[M_L1]);
    popt(p[P_K_R1], 5.0f, 220.0f, 1.0f, &r[M_R1]);
    popt(p[P_K_R2], 100.0f, 10000.0f, 0.001f, &r[M_R2]);
    popt(p[P_K_R4], 50.0f, 2000.0f, 0.001f, &r[M_R4]);
    popt(p[P_K_C1], 1.0f, 220.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_H], 100.0f, 1000.0f, 1.0f, &r[M_H]);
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

    /* 1: filter | nodes 1 IN 2 a 3 b 4 t 5 c 6 f 7 m 8 l 9 v 10 x 11 y 12 c3 13 g 14 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 14);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 4, r[M_R2]);
    net_bjta(1, 5, 3, 6, 2e-11f, r[M_H]);
    net_rail(5, va, r[M_R3]);
    net_res(6, 0, r[M_R4]);
    net_res(5, 7, r[M_R6]);
    net_res(7, 0, r[M_R8]);
    net_cap(7, 0, r[M_C3]);
    net_ind(7, 8, r[M_L1]);
    net_res(8, 4, r[M_RL]);
    net_res(7, 4, r[M_R7]);
    net_cap(5, 9, r[M_C5]);
    net_res(9, 10, 50.0f);
    net_res(10, 0, 50.0f);
    net_cap(10, 11, r[M_C4]);
    net_res(11, 5, r[M_R5]);
    net_bjta(1, 12, 11, 13, 2e-11f, r[M_H]);
    net_rail(12, va, r[M_R9]);
    net_res(13, 0, r[M_R10]);
    net_cap(13, 4, r[M_C2]);
    net_res(9, 14, pot((100.0f * (1.0f - k_lin(p[P_VOL])))));
    net_res(14, 0, pot(((100.0f * k_lin(p[P_VOL])) + 10.0f)));
    net_cap(9, 10, 0.0f);
    net_cap(10, 0, 0.0f);
    net_finish(&S.s[0], newton0, 14, 1.0f, full, 0);
    S.s[0].tg = 0.02f;
    }
    net_turn(&S.s[0], 1.0f / pot((r[M_PX] * (1.0f - k_alog((100.0f - p[P_POS]))))), 1.0f / pot((r[M_PX] * k_alog((100.0f - p[P_POS])))), !same);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 2, newton0, (const uint32_t[]){ 63, 63 },
                         (const uint32_t[]){ 3, 3, 3, 3, 3, 3 },
                         (const uint32_t[]){ 63, 63, 63, 63, 63, 63 }, 3u, 63u, 63u, 3u, 1);
}

static void run(float *x, int n)
{
    net_left = NET_WORK;
    run0(&S.s[0], x, n);
}
