/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Chorus: written by firmware/circuits/kit.py from specs/chorus.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R30, M_R31, M_R32, M_R33, M_R34, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C13, M_C14, M_C15, M_C16, M_C17, M_C19, M_C20, M_PR, M_PM, M_T0, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1.0f, 470.0f, 10.0f, 10.0f, 47.0f, 47.0f, 47.0f, 47.0f, 10.0f, 0.47f, 100.0f, 100.0f, 10.0f, 10.0f, 10.0f, 10.0f, 4.7f, 56.0f, 330.0f, 10.0f, 10.0f, 10.0f, 10.0f, 1000.0f, 47.0f, 47.0f, 33.0f, 10.0f, 1000.0f, 220.0f, 0.047f, 0.47f, 0.0068f, 0.0001f, 0.0001f, 0.0068f, 1.0f, 0.033f, 0.0033f, 0.0082f, 0.00047f, 0.033f, 0.0033f, 0.0082f, 0.00047f, 0.033f, 0.1f, 0.01f, 100.0f, 250.0f, 3.35f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 8
enum { P_RATE, P_DEPTH, P_MIX, P_K_T0, P_K_C3, P_K_C9, P_K_C19, P_SUPPLY };
#define NET_N 10
#define NET_M 5
#define NET_P 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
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
#define CTYPE { CJ }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[4]; int ver; } S;
#define BUF 4096
static struct { float s[1], t, lp; int up, w; } X;                   /* the triangle, smoothed, its direction; the delay line */
static struct { float dt, t0, dep, wet, sm; } Y;
static float line[BUF];
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 4, OS_LOG2 };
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
    popt(p[P_K_T0], 1.0f, 15.0f, 1.0f, &r[M_T0]);
    popt(p[P_K_C3], 0.5f, 47.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C3], 0.5f, 47.0f, 0.001f, &r[M_C6]);
    popt(p[P_K_C9], 0.5f, 22.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_C9], 0.5f, 22.0f, 0.001f, &r[M_C14]);
    popt(p[P_K_C19], 20.0f, 1000.0f, 0.001f, &r[M_C19]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: input and pre-emphasis | nodes 1 IN 2 g 3 e 4 a 5 m 6 b 7 o 8 VB */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_rail(8, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 0, r[M_R2]);
    net_opamp(2, 3, 3);
    net_cap(3, 4, r[M_C2]);
    net_res(4, 5, r[M_R5]);
    net_cap(4, 6, r[M_C3]);
    net_res(6, 5, r[M_R4]);
    net_res(5, 7, r[M_R7]);
    net_cap(5, 7, r[M_C4]);
    net_opsat(8, 5, 7, 8, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[0], 0, 7, 1.0f, full, 0);

    /* 2: filter in front of the delay chip | nodes 1 IN 2 a 3 b 4 c 5 f 6 d 7 VA */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, 0.0f);
    net_rail(7, va, 1e-6f);
    net_cap(1, 2, r[M_C8]);
    net_rail(2, v_VB, r[M_R13]);
    net_res(2, 3, r[M_R14]);
    net_cap(3, 0, r[M_C9]);
    net_res(3, 4, r[M_R15]);
    net_cap(4, 5, r[M_C10]);
    net_res(4, 6, r[M_R16]);
    net_cap(6, 0, r[M_C11]);
    net_bjta(1, 7, 6, 5, 2e-11f, 400.0f);
    net_res(5, 0, k_par(r[M_R17], (r[M_R18] + 100.0f)));
    net_finish(&S.s[1], 1, 5, 1.0f, full, 0);

    /* 3: filter behind it | nodes 1 IN 2 a 3 b 4 c 5 f 6 d 7 VA 8 wt */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_rail(7, va, 1e-6f);
    net_cap(1, 2, r[M_C13]);
    net_rail(2, v_VB, r[M_R20]);
    net_res(2, 3, r[M_R21]);
    net_cap(3, 0, r[M_C14]);
    net_res(3, 4, r[M_R22]);
    net_cap(4, 5, r[M_C15]);
    net_res(4, 6, r[M_R23]);
    net_cap(6, 0, r[M_C16]);
    net_bjta(1, 7, 6, 5, 2e-11f, 400.0f);
    net_res(5, 0, r[M_R24]);
    net_cap(5, 8, r[M_C17]);
    net_res(8, 0, pot(k_par(r[M_R25], (r[M_R26] + (r[M_PM] * k_alog((100.0f - p[P_MIX])))))));
    net_finish(&S.s[2], 1, 8, 1.0f, full, 0);

    /* 4: mixer; IN is dry + wet as currents into 47 k | nodes 1 IN 2 m 3 o 4 b 5 VB 6 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, v_VB);
    net_rail(5, v_VB, 1e-6f);
    net_res(1, 2, r[M_R8]);
    net_res(2, 3, r[M_R9]);
    net_cap(2, 3, r[M_C5]);
    net_cap(2, 4, r[M_C6]);
    net_res(4, 3, r[M_R10]);
    net_cap(3, 6, r[M_C7]);
    net_res(6, 0, r[M_R12]);
    net_opsat(5, 2, 3, 5, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[3], 0, 6, 1.0f, full, 0);
    /* triangle between -1 and 1: slope from the integrator, amplitude from the Schmitt trigger's resistors */
    float k = (r[M_R32] + r[M_PR] * k_lin(p[P_RATE])) / (r[M_R32] + r[M_PR]);
    Y.dt = p[P_RATE] > 0.0f ? k * (r[M_R30] / r[M_R31]) / (r[M_R33] * r[M_C19]) / (44.1f * (1 << OS_LOG2)) : 0.0f;
    Y.sm = 1.0f / (44.1f * (1 << OS_LOG2) * r[M_R34] * r[M_C20]);
    Y.t0 = r[M_T0] * 44.1f * (1 << OS_LOG2);
    Y.dep = 0.343f * k_lin(p[P_DEPTH]);
    Y.wet = r[M_R8] / (r[M_R26] + r[M_PM] * k_alog(100.0f - p[P_MIX]));
    if (full) {
        X.t = X.lp = 0.0f;
        X.up = 1;
        for (int i = 0; i < BUF; i++)
            line[i] = 0.0f;
    }
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 4, 1, newton0, (const uint32_t[]){ 15 }, \
                         (const uint32_t[]){ 0, 1, 1, 1 }, \
                         (const uint32_t[]){ 1, 3, 5, 15 }, 1u, 15u, 15u, 1u, 1, 1)
#define STEP1(in) net_fstep(&S.s[1], (in), 4, 1, newton1, (const uint32_t[]){ 15 }, \
                         (const uint32_t[]){ 1, 1, 1, 1 }, \
                         (const uint32_t[]){ 1, 2, 4, 8 }, 1u, 15u, 15u, 1u, 1, 0)
#define STEP2(in) net_fstep(&S.s[2], (in), 5, 1, newton1, (const uint32_t[]){ 31 }, \
                         (const uint32_t[]){ 1, 1, 1, 1, 1 }, \
                         (const uint32_t[]){ 1, 2, 4, 8, 16 }, 1u, 31u, 31u, 1u, 1, 0)
#define STEP3(in) net_fstep(&S.s[3], (in), 3, 1, newton0, (const uint32_t[]){ 3 }, \
                         (const uint32_t[]){ 1, 1, 1 }, \
                         (const uint32_t[]){ 1, 2, 7 }, 1u, 7u, 7u, 1u, 1, 1)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.lp > -2.0f && X.lp < 2.0f) || !(X.t > -2.0f && X.t < 2.0f))
        X.t = X.lp = 0.0f;
    for (int i = 0; i < n; i++) {
        X.t += X.up ? Y.dt : -Y.dt;
        if (X.t > 1.0f || X.t < -1.0f) {
            X.up = X.t < 0.0f;
            X.t = clampf(X.t, -1.0f, 1.0f);
        }
        if (Y.dt == 0.0f)
            X.t = 0.0f;
        X.lp = MA(Y.sm, X.t - X.lp, X.lp);
        float dry = STEP0(x[i]), a = STEP1(dry);
        a = 1.5f * ftanh(a * (1.0f / 1.5f));
        X.w = (X.w + 1) & (BUF - 1);
        line[X.w] = dsp_finite(a) ? a : 0.0f;
        float d = clampf(Y.t0 * (1.0f + Y.dep * X.lp), 2.0f, BUF - 4.0f);
        int m = (int)d;
        float f = d - (float)m, y0 = line[(X.w - m + 1) & (BUF - 1)], y1 = line[(X.w - m) & (BUF - 1)], y2 = line[(X.w - m - 1) & (BUF - 1)], y3 = line[(X.w - m - 2) & (BUF - 1)];
        float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        float wet = STEP2(MA(MA(MA(c3, f, c2), f, c1), f, y1));     /* cubic interpolation */
        x[i] = STEP3(MA(Y.wet, wet, dry));
    }
}
