/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Range Wah: written by firmware/circuits/kit.py from specs/range_wah.py; do not edit. */
#pragma GCC optimize("Os")                                           /* a small slot */
#define PW 0.002f
#define N_VER 2
enum { M_R5, M_C2, M_R6, M_R7, M_R8, M_R9, M_R10, M_R16, M_C11, M_L1, M_RL, M_QP, M_PW1, M_C1, M_C8, M_R11, M_R18, M_R19, M_CA, M_CB, M_CC, M_CD, M_CE, M_CG, M_VS, M_H, M_N };
static const float parts[N_VER][M_N] = {
    { /* 9 V */ 68.0f, 0.01f, 22.0f, 0.39f, 470.0f, 33.0f, 1.5f, 82.0f, 4.7f, 0.5f, 0.1f, 0.82f, 100.0f, 0.22f, 0.22f, 470.0f, 1.0f, 10.0f, 0.033f, 0.022f, 0.015f, 0.01f, 0.0068f, 0.0047f, 9.0f, 800.0f },
    { /* 18 V */ 68.0f, 0.01f, 22.0f, 0.39f, 1000.0f, 33.0f, 1.5f, 82.0f, 4.7f, 0.5f, 0.1f, 0.82f, 100.0f, 0.22f, 0.22f, 470.0f, 1.0f, 10.0f, 0.033f, 0.022f, 0.015f, 0.01f, 0.0068f, 0.0047f, 18.0f, 800.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 0
#endif
#define NK 12
enum { P_POS, P_VERSION, P_RNG, P_Q, P_BOOST, P_VOL, P_K_R9, P_K_L1, P_K_R5, P_K_R10, P_K_R7, P_K_C2 };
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
    int ver = pick(p[P_VERSION], N_VER);
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_R9], 5.0f, 470.0f, 1.0f, &r[M_R9]);
    popt(p[P_K_L1], 100.0f, 2000.0f, 0.001f, &r[M_L1]);
    popt(p[P_K_R5], 5.0f, 220.0f, 1.0f, &r[M_R5]);
    popt(p[P_K_R10], 100.0f, 10000.0f, 0.001f, &r[M_R10]);
    popt(p[P_K_R7], 50.0f, 2000.0f, 0.001f, &r[M_R7]);
    popt(p[P_K_C2], 1.0f, 220.0f, 0.001f, &r[M_C2]);
    va -= 0.0f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VQ = r[M_VS];
    int same = !full;
    for (int i = 0; i < NK; i++)
        if (i != P_POS) {
            same &= dsp_bits(p[i]) == dsp_bits(S.was[i]);
            S.was[i] = p[i];
        }
    if (!same) {
    const float l_cs = k_ifgt(p[P_RNG], 4.5f, r[M_CG], k_ifgt(p[P_RNG], 3.5f, r[M_CE], k_ifgt(p[P_RNG], 2.5f, r[M_CD], k_ifgt(p[P_RNG], 1.5f, r[M_CC], k_ifgt(p[P_RNG], 0.5f, r[M_CB], r[M_CA])))));

    /* 1: wah | nodes 1 IN 2 a 3 b 4 t 5 c 6 f 7 m 8 l 9 x 10 w 11 y 12 VQ 13 g 14 v */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 14);
    net_in(1, 1.0f, 0.0f);
    net_rail(12, v_VQ, 1e-6f);
    net_res(1, 2, r[M_R5]);
    net_cap(2, 3, r[M_C2]);
    net_res(3, 4, r[M_R10]);
    net_bjta(1, 5, 3, 6, 2e-11f, r[M_H]);
    net_res(12, 5, r[M_R6]);
    net_res(6, 0, r[M_R7]);
    net_res(5, 7, r[M_R8]);
    net_res(7, 0, r[M_R16]);
    net_cap(7, 0, r[M_C11]);
    net_ind(7, 8, r[M_L1]);
    net_res(8, 4, pot((r[M_RL] + (r[M_QP] * (1.0f - k_lin(p[P_Q]))))));
    net_res(7, 4, r[M_R9]);
    net_cap(5, 9, r[M_C8]);
    net_res(9, 10, 50.0f);
    net_res(10, 0, 50.0f);
    net_cap(10, 11, r[M_C1]);
    net_res(5, 11, r[M_R11]);
    net_bjta(1, 12, 11, 13, 2e-11f, r[M_H]);
    net_res(13, 0, r[M_R19]);
    net_cap(13, 4, l_cs);
    net_cap(5, 14, r[M_C8]);
    net_res(14, 0, 1000.0f);
    net_cap(9, 10, 0.0f);
    net_cap(10, 0, 0.0f);
    net_finish(&S.s[0], newton0, 14, 1.0f * (((1.0f + (4.0f * k_lin(p[P_BOOST]))) * k_lin(p[P_VOL]))), full, 0);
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
