/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Direct: written by firmware/circuits/kit.py from specs/direct.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R27, M_R28, M_R29, M_R30, M_R31, M_R32, M_R33, M_R34, M_R35, M_R36, M_R37, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_C18, M_C19, M_C20, M_C21, M_C22, M_C23, M_C24, M_C25, M_C26, M_C27, M_C28, M_PD, M_PV, M_PL, M_PH, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1000.0f, 10.0f, 1000.0f, 22.0f, 100.0f, 2.2f, 22.0f, 100.0f, 3.3f, 22.0f, 22.0f, 330.0f, 1.0f, 10.0f, 1.0f, 330.0f, 10.0f, 22.0f, 22.0f, 10.0f, 22.0f, 33.0f, 33.0f, 10.0f, 22.0f, 22.0f, 22.0f, 6.2f, 100.0f, 330.0f, 10.0f, 10.0f, 3.3f, 10.0f, 1.0f, 10.0f, 100.0f, 0.022f, 0.047f, 0.01f, 0.0022f, 0.022f, 0.022f, 0.022f, 0.022f, 0.022f, 0.00022f, 2.2f, 0.00022f, 0.047f, 0.01f, 0.00056f, 0.0022f, 0.001f, 0.01f, 0.022f, 0.0047f, 0.0047f, 0.01f, 0.1f, 0.01f, 0.022f, 0.022f, 0.01f, 2.2f, 100.0f, 100.0f, 100.0f, 100.0f },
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
#define RATE0 0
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
#define RATE4 1
#endif
#define RT4 (RATE4 < OS_LOG2 ? RATE4 : OS_LOG2)
#define NK 13
enum { P_DRIVE, P_LOW, P_HIGH, P_VOL, P_AMP, P_MOD, P_MIC, P_SPK, P_K_C17, P_K_C19, P_K_C10, P_K_R13, P_K_C1 };
#define NET_N 21
#define NET_M 9
#define NET_P 1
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
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[5]; int ver; } S;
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
    popt(p[P_K_C17], 0.1f, 10.0f, 0.001f, &r[M_C17]);
    popt(p[P_K_C19], 1.0f, 220.0f, 0.001f, &r[M_C19]);
    popt(p[P_K_C10], 10.0f, 5000.0f, 1e-06f, &r[M_C10]);
    popt(p[P_K_C10], 10.0f, 5000.0f, 1e-06f, &r[M_C12]);
    popt(p[P_K_R13], 0.1f, 22.0f, 1.0f, &r[M_R13]);
    popt(p[P_K_R13], 0.1f, 22.0f, 1.0f, &r[M_R15]);
    popt(p[P_K_C1], 1.0f, 220.0f, 0.001f, &r[M_C1]);
    va -= 0.0f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;
    const float l_f = k_ifgt(p[P_SPK], 0.5f, 1.0f, 0.02f);

    /* 1: input, the three amplifiers' first filters, Drive | nodes 1 IN 2 a 3 p 4 m 5 g 6 o 7 MID 8 t 9 q 10 u 11 y 12 z 13 w */
    net_begin(2.0 * 44.1 * (1 << RT0), 13);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 3, r[M_R2]);
    net_rail(3, v_VB, r[M_R3]);
    net_res(4, 5, r[M_R4]);
    net_cap(5, 0, r[M_C2]);
    net_res(4, 6, r[M_R5]);
    net_cap(6, 8, (r[M_C3] * k_ifgt(p[P_AMP], 1.5f, 1.0f, 1e-05f)));
    net_cap(6, 8, (r[M_C4] * k_ifgt(p[P_AMP], 1.5f, 1e-05f, k_ifgt(p[P_AMP], 0.5f, 1.0f, 1e-05f))));
    net_opamp(3, 9, 9);
    net_cap(9, 10, r[M_C5]);
    net_rail(10, v_VB, r[M_R6]);
    net_cap(10, 11, r[M_C6]);
    net_rail(11, v_VB, r[M_R7]);
    net_cap(11, 12, r[M_C7]);
    net_res(9, 12, r[M_R8]);
    net_cap(12, 8, (r[M_C8] * k_ifgt(p[P_AMP], 0.5f, 1e-05f, 1.0f)));
    net_res(8, 13, pot((r[M_PD] * (1.0f - k_lin(p[P_DRIVE])))));
    net_rail(13, v_VB, pot(((r[M_PD] * k_lin(p[P_DRIVE])) + r[M_R9])));
    net_rail(7, v_VB, 1e-6f);
    net_opsat(3, 4, 6, 7, ((va / 2.0f) - 0.05f));
    net_finish(&S.s[0], 0, 13, 1.0f, full, 0);

    /* 2: first gain stage | nodes 1 IN 2 h 3 m 4 o 5 MID */
    net_begin(2.0 * 44.1 * (1 << RT1), 5);
    net_in(1, 1.0f, v_VB);
    net_rail(2, v_VB, pot(k_par(r[M_R10], k_ifgt(p[P_AMP], 1.5f, 100000.0f, r[M_R11]))));
    net_cap(2, 3, r[M_C9]);
    net_res(3, 4, r[M_R12]);
    net_cap(3, 4, r[M_C10]);
    net_rail(5, v_VB, 1e-6f);
    net_opsat(1, 3, 4, 5, ((va / 2.0f) - 0.05f));
    net_finish(&S.s[1], 0, 4, 1.0f, full, 0);

    /* 3: second gain stage | nodes 1 IN 2 h 3 k 4 m 5 o 6 MID */
    net_begin(2.0 * 44.1 * (1 << RT2), 6);
    net_in(1, 1.0f, v_VB);
    net_rail(2, v_VB, pot(k_ifgt(p[P_MOD], 0.5f, k_par(r[M_R14], r[M_R13]), r[M_R14])));
    net_cap(2, 3, r[M_C11]);
    net_res(3, 4, r[M_R15]);
    net_res(4, 5, r[M_R16]);
    net_cap(4, 5, r[M_C12]);
    net_rail(6, v_VB, 1e-6f);
    net_opsat(1, 4, 5, 6, ((va / 2.0f) - 0.05f));
    net_finish(&S.s[2], 1, 5, 1.0f, full, 0);

    /* 4: speaker filter, microphone, Level | nodes 1 IN 2 a 3 b 4 c 5 f 6 d 7 h 8 q 9 i 10 s 11 v 12 x 13 y 14 z 15 m 16 o 17 VB 18 MID */
    net_begin(2.0 * 44.1 * (1 << RT3), 18);
    net_in(1, 1.0f, v_VB);
    net_rail(17, v_VB, 1e-6f);
    net_res(1, 2, r[M_R17]);
    net_res(2, 17, r[M_R18]);
    net_res(2, 3, r[M_R19]);
    net_res(3, 4, r[M_R20]);
    net_cap(4, 17, r[M_C13]);
    net_cap(3, 5, r[M_C14] * l_f);
    net_res(3, 6, r[M_R21]);
    net_cap(6, 17, r[M_C15] * l_f);
    net_opamp(6, 5, 5);
    net_res(5, 7, r[M_R22]);
    net_cap(7, 8, r[M_C16] * l_f);
    net_res(7, 9, r[M_R23]);
    net_cap(9, 17, r[M_C17] * l_f);
    net_opamp(9, 8, 8);
    net_res(8, 10, pot(k_ifgt(p[P_MOD], 1.5f, 100000.0f, k_ifgt(p[P_MOD], 0.5f, r[M_R24], 0.01f))));
    net_cap(8, 10, (r[M_C18] * k_ifgt(p[P_MOD], 1.5f, 1.0f, 1e-05f)));
    net_res(10, 17, r[M_R25]);
    net_res(10, 11, r[M_R26]);
    net_res(11, 17, pot(k_ifgt(p[P_MIC], 0.5f, 1000000.0f, r[M_R27])));
    net_cap(11, 12, (r[M_C19] * k_ifgt(p[P_MIC], 0.5f, 1.0f, 1e-05f)));
    net_res(12, 17, r[M_R28]);
    net_cap(12, 10, (r[M_C20] + k_ifgt(p[P_MIC], 1.5f, 0.0f, k_ifgt(p[P_MIC], 0.5f, r[M_C21], 0.0f))));
    net_res(11, 13, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_res(13, 17, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_cap(13, 14, r[M_C22]);
    net_res(14, 15, r[M_R29]);
    net_res(15, 16, r[M_R30]);
    net_rail(18, v_VB, 1e-6f);
    net_opsat(17, 15, 16, 18, ((va / 2.0f) - 0.05f));
    net_finish(&S.s[3], 0, 16, 1.0f, full, 0);

    /* 5: Low, High, output | nodes 1 IN 2 n 3 h3 4 hw 5 h1 6 o 7 m 8 l3 9 lw 10 l1 11 VB 12 MID 13 b 14 out */
    net_begin(2.0 * 44.1 * (1 << RT4), 14);
    net_in(1, 1.0f, v_VB);
    net_rail(11, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C23]);
    net_cap(2, 3, r[M_C24]);
    net_res(3, 4, pot((r[M_PH] * (1.0f - k_lin(p[P_HIGH])))));
    net_res(4, 5, pot((r[M_PH] * k_lin(p[P_HIGH]))));
    net_cap(5, 6, r[M_C27]);
    net_res(4, 7, r[M_R33]);
    net_res(2, 8, r[M_R31]);
    net_res(8, 9, pot((r[M_PL] * (1.0f - k_lin(p[P_LOW])))));
    net_res(9, 10, pot((r[M_PL] * k_lin(p[P_LOW]))));
    net_cap(8, 9, r[M_C25]);
    net_cap(9, 10, r[M_C26]);
    net_res(10, 6, r[M_R32]);
    net_res(9, 7, r[M_R34]);
    net_short(6, 13, r[M_C28]);
    net_res(13, 0, r[M_R37] + 10.0f);
    net_opamp(13, 14, 14);
    net_rail(12, v_VB, 1e-6f);
    net_opsat(11, 7, 6, 12, ((va / 2.0f) - 0.05f));
    net_finish(&S.s[4], 0, 14, 0.5f, full, 0);
}
#pragma GCC pop_options

static __attribute__((noinline)) void run0(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 8, 1, newton0, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 0, 1, 1, 1, 1, 1, 1, 1 },
                         (const uint32_t[]){ 1, 3, 7, 11, 19, 35, 67, 131 }, 1u, 255u, 255u, 1u, 1, 1);
}

static __attribute__((noinline)) void run1(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 1, newton0, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 1, 3 }, 1u, 3u, 3u, 1u, 1, 1);
}

static __attribute__((noinline)) void run2(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 2, 1, newton1, (const uint32_t[]){ 3 },
                         (const uint32_t[]){ 1, 1 },
                         (const uint32_t[]){ 1, 3 }, 1u, 3u, 3u, 1u, 1, 0);
}

static __attribute__((noinline)) void run3(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 9, 1, newton0, (const uint32_t[]){ 511 },
                         (const uint32_t[]){ 0, 0, 0, 0, 0, 1, 1, 1, 1 },
                         (const uint32_t[]){ 511, 511, 511, 511, 511, 511, 511, 511, 511 }, 1u, 511u, 511u, 1u, 1, 1);
}

static __attribute__((noinline)) void run4(net_t *restrict c, float *restrict x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = net_fstep(c, x[i], 5, 1, newton0, (const uint32_t[]){ 31 },
                         (const uint32_t[]){ 1, 1, 1, 1, 1 },
                         (const uint32_t[]){ 31, 31, 31, 31, 31 }, 1u, 31u, 31u, 1u, 1, 1);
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
    rate(x, n, RT4, 0);
}
