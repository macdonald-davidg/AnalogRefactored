/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Six Bass: written by firmware/circuits/kit.py from specs/six_bass.py; do not edit. */

#define PW 0.002f
#define N_VER 2
enum { M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R19, M_R20, M_R21, M_R22, M_R23, M_R25, M_R26, M_R27, M_R28, M_R29, M_R30, M_R31, M_R32, M_R33, M_R34, M_R36, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C13, M_C14, M_C17, M_C18, M_C19, M_C20, M_C21, M_C23, M_C24, M_C25, M_C26, M_C27, M_C28, M_C29, M_C31, M_C32, M_C33, M_C34, M_CX, M_LV, M_RL, M_PA, M_PG, M_PV, M_PT, M_PB, M_PE, M_H, M_HG, M_IL, M_N };
static const float parts[N_VER][M_N] = {
    { /* Bass */ 22.0f, 100.0f, 470.0f, 680.0f, 22.0f, 1000.0f, 47.0f, 100.0f, 22.0f, 1000.0f, 2.2f, 8.2f, 2700.0f, 0.68f, 10.0f, 270.0f, 0.68f, 3.9f, 10.0f, 0.68f, 1000.0f, 4.7f, 2.2f, 0.68f, 100.0f, 8.2f, 1.0f, 0.1f, 0.1f, 0.00015f, 0.001f, 0.0068f, 1.0f, 0.1f, 0.00253f, 0.0056f, 1.0f, 0.01f, 1.0f, 1.0f, 1.0f, 0.00253f, 1.0f, 0.47f, 1.0f, 6.8f, 6.8f, 2.2f, 0.47f, 0.27f, 0.1f, 0.027f, 1.0f, 1000.0f, 1.5f, 0.4f, 500.0f, 500.0f, 50.0f, 25.0f, 25.0f, 50.0f, 400.0f, 130.0f, 0.003f },
    { /* Guitar */ 22.0f, 100.0f, 470.0f, 680.0f, 22.0f, 1000.0f, 47.0f, 100.0f, 22.0f, 1000.0f, 2.2f, 8.2f, 2700.0f, 0.68f, 10.0f, 270.0f, 0.68f, 3.9f, 10.0f, 0.68f, 1000.0f, 4.7f, 2.2f, 0.68f, 100.0f, 8.2f, 1.0f, 0.1f, 0.1f, 0.00015f, 0.001f, 0.0068f, 0.1f, 0.1f, 0.00253f, 0.0056f, 1.0f, 0.01f, 1.0f, 1.0f, 1.0f, 0.00253f, 1.0f, 0.47f, 1.0f, 2.2f, 2.2f, 0.18f, 0.1f, 0.047f, 0.012f, 0.0027f, 1.0f, 1000.0f, 1.5f, 0.4f, 500.0f, 500.0f, 50.0f, 25.0f, 25.0f, 50.0f, 400.0f, 130.0f, 0.003f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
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
#define NK 15
enum { P_VOL, P_BASS, P_TREB, P_EFF, P_VERSION, P_FREQ, P_FUZZ, P_DRIVE, P_GAIN, P_MODE, P_BRIGHT, P_K_LV, P_K_HG, P_K_C9, P_K_C24 };
#define NET_N 17
#define NET_M 8
#define NET_P 4
#define NET_S 1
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
#define CP 4
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 }, { 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[4]; int ver; } S;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 8, OS_LOG2 };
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
    popt(p[P_K_LV], 0.2f, 10.0f, 1.0f, &r[M_LV]);
    popt(p[P_K_HG], 30.0f, 400.0f, 1.0f, &r[M_HG]);
    popt(p[P_K_C9], 1.0f, 2200.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_C24], 10.0f, 2200.0f, 0.001f, &r[M_C24]);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VH = 24.0f;
    const float v_VC = 7.5f;

    /* 1: fuzz: two transistors, Attack between them, Fuzz Vol | nodes 1 IN 2 i 3 a 4 b2 5 k 6 c2 7 b3 8 c3 9 j 10 t 11 u 12 w 13 g 14 q 15 s 16 f */
    net_begin(2.0 * 44.1 * (1 << RT0), 16);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C3]);
    net_res(2, 3, r[M_R6]);
    net_res(3, 0, r[M_R7]);
    net_cap(3, 4, r[M_C4]);
    net_res(4, 5, r[M_R8]);
    net_cap(5, 0, r[M_C5]);
    net_res(5, 6, r[M_R9]);
    net_cap(4, 6, r[M_C6]);
    net_bjta(1, 6, 4, 0, 2e-11f, r[M_H]);
    net_rail(6, v_VC, r[M_R10]);
    net_cap(6, 7, r[M_C9]);
    net_res(7, 8, r[M_R11]);
    net_bjta(1, 8, 7, 0, 0.0055f, r[M_HG]);
    net_res(8, 9, r[M_R12]);
    net_cap(9, 0, r[M_C10]);
    net_rail(9, v_VC, r[M_R13]);
    net_cap(8, 10, (r[M_C11] + k_ifgt(p[P_MODE], 0.5f, r[M_C13], 0.0f)));
    net_res(10, 0, r[M_R14]);
    net_cap(6, 11, (r[M_C7] + k_ifgt(p[P_MODE], 0.5f, r[M_C8], 0.0f)));
    net_res(10, 12, pot(((r[M_PA] * (1.0f - k_lin(p[P_DRIVE]))) + 0.01f)));
    net_res(12, 11, pot(((r[M_PA] * k_lin(p[P_DRIVE])) + 0.01f)));
    net_res(12, 13, pot(((r[M_PG] * (1.0f - k_lin(p[P_GAIN]))) + 0.01f)));
    net_res(13, 0, pot(((r[M_PG] * k_lin(p[P_GAIN])) + 0.01f)));
    net_short(13, 14, r[M_C14]);
    net_res(14, 0, r[M_R15]);
    net_res(14, 15, pot(k_ifgt(p[P_FUZZ], 0.5f, 1.0f, 100000000.0f)));
    net_res(2, 15, pot(k_ifgt(p[P_FUZZ], 0.5f, 100000000.0f, 1.0f)));
    net_res(15, 0, 100000.0f);
    net_opamp(15, 16, 16);
    net_bjtc(1, 8, 7, 0, 0.0055f, (r[M_HG] + 1.0f) * 0.0055f / k_max(r[M_IL] - 0.0055f, 0.000275f));
    net_bjtc(1, 6, 4, 0, 2e-11f, 5.0f);
    net_finish(&S.s[0], 3, 16, 1.0f, full, 0);

    /* 2: Volume, first amplifier | nodes 1 IN 2 w 3 bb 4 z 5 c5 6 b5 7 e5 8 e6 */
    net_begin(2.0 * 44.1 * (1 << RT1), 8);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, pot(((r[M_PV] * (1.0f - k_lin(p[P_VOL]))) + 0.05f)));
    net_res(1, 3, pot(k_ifgt(p[P_BRIGHT], 0.5f, r[M_R19], 10000000.0f)));
    net_cap(3, 2, r[M_C17]);
    net_res(2, 4, pot(((r[M_PV] * k_lin(p[P_VOL])) + r[M_R20])));
    net_cap(4, 5, r[M_C19]);
    net_short(2, 6, r[M_C18]);
    net_res(6, 5, r[M_R21]);
    net_bjta(1, 5, 6, 7, 2e-11f, r[M_H]);
    net_res(7, 0, r[M_R22]);
    net_rail(5, v_VH, r[M_R23]);
    net_opamp(5, 8, 8);
    net_bjtc(1, 5, 6, 7, 2e-11f, 5.0f);
    net_finish(&S.s[1], 1, 8, 1.0f, full, 0);

    /* 3: second amplifier, Treble, Bass | nodes 1 IN 2 b7 3 c7 4 e7 5 tt 6 tw 7 tb 8 r 9 gb 10 v */
    net_begin(2.0 * 44.1 * (1 << RT2), 10);
    net_in(1, 1.0f, 12.0f);
    net_cap(1, 2, r[M_C20]);
    net_res(2, 3, r[M_R25]);
    net_bjta(1, 3, 2, 4, 2e-11f, r[M_H]);
    net_res(4, 0, r[M_R26]);
    net_rail(3, v_VH, r[M_R27]);
    net_cap(3, 5, r[M_C21]);
    net_res(5, 6, pot(((r[M_PT] * (1.0f - k_lin(p[P_TREB]))) + 0.01f)));
    net_res(6, 7, pot(((r[M_PT] * k_lin(p[P_TREB])) + 0.01f)));
    net_res(3, 8, r[M_R28]);
    net_cap(8, 7, r[M_C23]);
    net_res(7, 9, pot(((r[M_PB] * k_lin(p[P_BASS])) + 0.01f)));
    net_cap(8, 9, r[M_C24]);
    net_res(9, 0, r[M_R29]);
    net_short(6, 10, r[M_C25]);
    net_res(10, 0, 500.0f);
    net_bjtc(1, 3, 2, 4, 2e-11f, 5.0f);
    net_finish(&S.s[2], 1, 6, 1.0f, full, 0);

    /* 4: third amplifier with coil and Effect | nodes 1 IN 2 b8 3 c8 4 e8 5 x 6 v 7 y 8 l 9 m 10 o9 11 p 12 out */
    net_begin(2.0 * 44.1 * (1 << RT3), 12);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C25]);
    net_res(2, 3, r[M_R30]);
    net_bjta(1, 3, 2, 4, 2e-11f, r[M_H]);
    net_rail(3, v_VH, r[M_R31]);
    net_res(4, 0, r[M_R32]);
    net_cap(3, 5, r[M_C27]);
    net_res(5, 6, pot(((r[M_PE] * k_lin(p[P_EFF])) + 0.01f)));
    net_res(6, 7, pot(((r[M_PE] * (1.0f - k_lin(p[P_EFF]))) + r[M_R33])));
    net_short(7, 4, r[M_C26]);
    net_res(6, 0, r[M_R34]);
    net_res(6, 8, r[M_RL]);
    net_ind(8, 9, r[M_LV]);
    net_cap(9, 0, k_ifgt(p[P_FREQ], 4.5f, r[M_C33], k_ifgt(p[P_FREQ], 3.5f, r[M_C32], k_ifgt(p[P_FREQ], 2.5f, r[M_C31], k_ifgt(p[P_FREQ], 1.5f, r[M_C29], k_ifgt(p[P_FREQ], 0.5f, r[M_C28], r[M_CX]))))));
    net_opamp(3, 10, 10);
    net_cap(10, 11, r[M_C34]);
    net_res(11, 12, r[M_R36]);
    net_res(12, 0, pot(((r[M_PV] * k_lin(p[P_VOL])) + 0.001f)));
    net_bjtc(1, 3, 2, 4, 2e-11f, 5.0f);
    net_finish(&S.s[3], 1, 12, 1.8f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 8, 4, newton0, (const uint32_t[]){ 255, 255, 255, 255 },
                         (const uint32_t[]){ 15, 15, 15, 15, 15, 15, 15, 15 },
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32, 64, 128 }, 15u, 255u, 255u, 15u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 2, newton1, (const uint32_t[]){ 3, 3 },
                         (const uint32_t[]){ 3, 3 },
                         (const uint32_t[]){ 1, 2 }, 3u, 3u, 3u, 3u, 1, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 4, 2, newton1, (const uint32_t[]){ 15, 15 },
                         (const uint32_t[]){ 3, 3, 3, 3 },
                         (const uint32_t[]){ 1, 2, 4, 8 }, 3u, 15u, 15u, 3u, 1, 1);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 2, newton1, (const uint32_t[]){ 15, 15 },
                         (const uint32_t[]){ 3, 3, 3, 3, 3 },
                         (const uint32_t[]){ 15, 15, 15, 15, 31 }, 3u, 31u, 31u, 3u, 1, 1);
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
