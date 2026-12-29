/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Console: written by firmware/circuits/kit.py from specs/console.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R17, M_R18, M_R19, M_RG, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C17, M_CO, M_R62, M_C22, M_C15, M_R68, M_R12K, M_C10N, M_RP1, M_RP2, M_RP3, M_R8K, M_R2K, M_R37, M_RLD, M_PF, M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R44, M_RV1, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_CK, M_RL, M_LP, M_RW, M_H, M_H3, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 68.0f, 33.0f, 47.0f, 5.1f, 0.47f, 1.5f, 2.2f, 0.39f, 1.8f, 0.091f, 10.0f, 0.0001f, 0.0015f, 0.00068f, 22.0f, 125.0f, 400.0f, 22.0f, 0.62f, 0.022f, 0.015f, 6.8f, 12.0f, 0.01f, 10.0f, 50.0f, 10.0f, 8.2f, 2.7f, 1.2f, 4.4f, 10.0f, 2.2f, 56.0f, 68.0f, 1.2f, 3.3f, 18.0f, 0.047f, 1.5f, 4.7f, 1.0f, 0.00022f, 0.0047f, 8.0f, 0.00033f, 80.0f, 22.0f, 0.213f, 0.38f, 0.03f, 450.0f, 60.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 11
enum { P_VOL, P_GAIN, P_MIC, P_HIGH, P_MID, P_MF, P_LOW, P_LF, P_HP, P_FADER, P_K_C22 };
#define NET_N 14
#define NET_M 6
#define NET_P 5
#define NET_S 2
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
#define CP 5
#define CMASK { { 3, 0, 3, 3, 0 }, { 3, 3, 2, 3, 3 }, { 3, 3, 3, 3, 3 }, { 3, 3, 2, 3, 3 }, { 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ }
#define CIDLE 2
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 5
#define CMASK { { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 }, { 0, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ }
#define CIDLE 2
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[5]; int ver; } S;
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
    popt(p[P_K_C22], 1.0f, 220.0f, 0.001f, &r[M_C22]);
    popt(p[P_K_C22], 1.0f, 220.0f, 0.001f, &r[M_C15]);
    va -= 0.0f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VH = 24.0f;
    const float l_cl = k_ifgt(p[P_LF], 2.5f, 0.015f, k_ifgt(p[P_LF], 1.5f, 0.047f, k_ifgt(p[P_LF], 0.5f, 0.1f, 0.2f)));
    const float l_lm = k_ifgt(p[P_MF], 2.5f, 0.2f, k_ifgt(p[P_MF], 1.5f, 0.45f, k_ifgt(p[P_MF], 0.5f, 1.0f, 2.0f)));
    const float l_cm = k_ifgt(p[P_MF], 4.5f, 0.00242f, k_ifgt(p[P_MF], 3.5f, 0.0047f, k_ifgt(p[P_MF], 2.5f, 0.0122f, k_ifgt(p[P_MF], 1.5f, 0.022f, k_ifgt(p[P_MF], 0.5f, 0.047f, 0.1f)))));
    const float l_ch = k_ifgt(p[P_HP], 3.5f, 0.122f, k_ifgt(p[P_HP], 2.5f, 0.22f, k_ifgt(p[P_HP], 1.5f, 0.47f, k_ifgt(p[P_HP], 0.5f, 1.0f, 100.0f))));
    const float l_lh = k_ifgt(p[P_HP], 3.5f, 1.3f, k_ifgt(p[P_HP], 2.5f, 3.0f, k_ifgt(p[P_HP], 1.5f, 7.0f, k_ifgt(p[P_HP], 0.5f, 10.0f, 100.0f))));

    /* 1: gain | nodes 1 IN 2 b1 3 t 4 d 5 c1 6 e1 7 c2 8 e2 9 VH 10 e3 11 g 12 eo */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 12);
    net_in(1, k_ifgt(p[P_MIC], 0.5f, 10.0f, 1.0f), 0.0f);
    net_rail(9, v_VH, 1e-6f);
    net_cap(1, 2, r[M_C8]);
    net_res(2, 3, r[M_R10]);
    net_res(9, 4, r[M_R11]);
    net_short(4, 0, r[M_C12]);
    net_res(4, 5, r[M_R12]);
    net_cap(5, 0, r[M_C11]);
    net_bjta(1, 5, 2, 6, 2e-11f, r[M_H]);
    net_res(9, 7, r[M_R13]);
    net_res(8, 3, r[M_R14]);
    net_res(3, 0, r[M_R15]);
    net_cap(3, 0, r[M_C13]);
    net_bjta(1, 7, 5, 8, 2e-11f, r[M_H]);
    net_bjta(1, 9, 7, 10, 2e-11f, r[M_H]);
    net_res(10, 6, r[M_R17]);
    net_res(6, 0, r[M_R18]);
    net_cap(6, 11, r[M_C17]);
    net_cap(10, 12, r[M_CO]);
    net_res(12, 0, 51.0f);
    net_res(11, 0, pot(k_par(r[M_R19], (r[M_RG] + (3.0f * k_alog((100.0f - p[P_GAIN])))))));
    net_bjtc(1, 5, 2, 6, 2e-11f, 5.0f);
    net_bjtc(1, 7, 5, 8, 2e-11f, 5.0f);
    net_finish(&S.s[0], 3, 12, 1.0f, full, 0);

    /* 2: High and Low | nodes 1 IN 2 p1 3 p2 4 j 5 n2 6 n1 7 o 8 m 9 la 10 w 11 lv 12 k 13 MID */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 13);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R62]);
    net_cap(2, 3, r[M_C22]);
    net_res(3, 4, pot((r[M_RP1] * (1.0f - k_lin(p[P_HIGH])))));
    net_res(4, 5, pot((r[M_RP1] * k_lin(p[P_HIGH]))));
    net_cap(5, 6, r[M_C22]);
    net_res(6, 7, r[M_R62]);
    net_cap(4, 8, r[M_C15]);
    net_res(1, 9, r[M_R68]);
    net_res(9, 10, pot((r[M_RP2] * (1.0f - k_lin(p[P_LOW])))));
    net_res(10, 11, pot((r[M_RP2] * k_lin(p[P_LOW]))));
    net_res(11, 7, r[M_R68]);
    net_cap(9, 12, l_cl);
    net_cap(12, 11, l_cl);
    net_cap(12, 10, r[M_C10N]);
    net_res(12, 0, r[M_R12K]);
    net_res(10, 8, r[M_R12K]);
    net_rail(13, 0.0f, 1e-6f);
    net_opsat(0, 8, 7, 13, 9.0f);
    net_finish(&S.s[1], 0, 7, 1.0f, full, 0);

    /* 3: Mid | nodes 1 IN 2 t3 3 o5 4 m5 5 y5 6 z5 7 q5 8 w5 9 MID */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R68]);
    net_res(2, 3, r[M_R68]);
    net_res(2, 4, r[M_R8K]);
    net_res(4, 5, r[M_R2K]);
    net_ind(5, 6, l_lm);
    net_res(6, 7, 0.1f);
    net_cap(7, 8, l_cm);
    net_res(1, 8, pot((r[M_RP3] * (1.0f - k_lin(p[P_MID])))));
    net_res(8, 3, pot((r[M_RP3] * k_lin(p[P_MID]))));
    net_rail(9, 0.0f, 1e-6f);
    net_opsat(0, 4, 3, 9, 9.0f);
    net_finish(&S.s[2], 0, 3, 1.0f, full, 0);

    /* 4: high-pass filter, Fader | nodes 1 IN 2 h1 3 h2 4 h3 5 f */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R37]);
    net_cap(2, 3, l_ch);
    net_ind(3, 0, l_lh);
    net_cap(3, 4, l_ch);
    net_res(4, 5, pot((r[M_PF] * (1.0f - k_alog(p[P_FADER])))));
    net_res(5, 0, pot((r[M_PF] * k_alog(p[P_FADER]))));
    net_res(4, 0, ((r[M_RLD] * 10.0f) / (10.0f - r[M_RLD])));
    net_res(5, 0, 56.0f);
    net_finish(&S.s[3], 0, 5, 1.0f, full, 0);

    /* 5: output stage and transformer, Level | nodes 1 IN 2 i1 3 b6 4 v6 5 d6 6 c6 7 e6 8 k6 9 f6 10 B 11 x6 12 vh 13 s6 14 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 14);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 4, r[M_R2]);
    net_res(5, 4, r[M_RV1] * 0.7f);
    net_res(4, 0, r[M_RV1] * 0.3f);
    net_rail(6, v_VH, r[M_R3]);
    net_bjta(1, 6, 3, 7, 2e-11f, r[M_H]);
    net_res(7, 0, r[M_R4]);
    net_short(7, 8, r[M_CK]);
    net_res(8, 0, r[M_R44]);
    net_res(7, 9, r[M_R5]);
    net_short(9, 10, r[M_C4]);
    net_bjta(1, 10, 6, 11, 2e-11f, r[M_H]);
    net_res(11, 0, r[M_R6]);
    net_bjta(1, 10, 11, 5, 2e-11f, r[M_H3]);
    net_res(5, 0, r[M_R7]);
    net_cap(5, 0, r[M_C6]);
    net_rail(12, v_VH, r[M_RW]);
    net_ind(12, 10, r[M_LP]);
    net_rail(10, v_VH, r[M_RL]);
    net_cap(10, 13, 2.0f);
    net_res(13, 14, pot((r[M_PF] * (1.0f - k_alog(p[P_VOL])))));
    net_res(14, 0, pot((r[M_PF] * k_alog(p[P_VOL]))));
    net_bjtc(1, 6, 3, 7, 2e-11f, 5.0f);
    net_bjtc(1, 10, 6, 11, 2e-11f, 5.0f);
    net_finish(&S.s[4], 3, 14, 2.0f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 5, newton0, (const uint32_t[]){ 29, 7, 24, 7, 2 },
                         (const uint32_t[]){ 9, 27, 18, 13, 13 },
                         (const uint32_t[]){ 5, 2, 5, 24, 24 }, 11u, 5u, 24u, 13u, 0, 2);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 6, 1, newton1, (const uint32_t[]){ 63 },
                         (const uint32_t[]){ 1, 1, 1, 1, 1, 1 },
                         (const uint32_t[]){ 63, 63, 63, 63, 63, 63 }, 1u, 63u, 63u, 1u, 1, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 1, newton1, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 3, 3 }, 1u, 3u, 3u, 1u, 1, 1);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 3, 0, 0, (const uint32_t[]){ 0 },
                         (const uint32_t[]){ 0, 0, 0 },
                         (const uint32_t[]){ 7, 7, 7 }, 0u, 7u, 7u, 0u, 1, 0);
}

static __attribute__((noinline)) void run4(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 5, newton2, (const uint32_t[]){ 15, 0, 3, 3, 12 },
                         (const uint32_t[]){ 9, 12, 31, 31 },
                         (const uint32_t[]){ 3, 3, 12, 12 }, 13u, 3u, 12u, 31u, 0, 2);
}

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    run0(&S.s[0], x, n);
    run1(&S.s[1], x, n);
    run2(&S.s[2], x, n);
    run3(&S.s[3], x, n);
    run4(&S.s[4], x, n);
}
