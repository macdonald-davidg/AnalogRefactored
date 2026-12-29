/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Vibrato: written by firmware/circuits/kit.py from specs/vibrato.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R2, M_R3, M_R4, M_R8, M_R7, M_R9, M_R10, M_R11, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R26, M_R27, M_R28, M_R29, M_R37, M_R45, M_R47, M_R48, M_R53, M_R54, M_R56, M_R58, M_R42, M_R43, M_R55, M_R41, M_C1, M_C2, M_C3, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_C18, M_C19, M_C21, M_C24, M_C26, M_PR, M_PD, M_PT, M_T0, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 10.0f, 1000.0f, 1.0f, 100.0f, 10.0f, 47.0f, 47.0f, 47.0f, 47.0f, 15.0f, 15.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 330.0f, 10.0f, 10.0f, 10.0f, 56.0f, 470.0f, 100.0f, 1000.0f, 1000.0f, 1000.0f, 4.7f, 15.0f, 15.0f, 330.0f, 1.0f, 33.0f, 100.0f, 0.022f, 0.0068f, 1.0f, 1.0f, 3.3e-05f, 0.0068f, 0.1f, 3.3e-05f, 0.01f, 4.7e-05f, 0.00015f, 0.0039f, 4.7e-05f, 0.00022f, 0.0047f, 0.0027f, 0.047f, 0.047f, 0.047f, 6.8f, 250.0f, 50.0f, 250.0f, 4.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 9
enum { P_RATE, P_DEPTH, P_RISE, P_MIX, P_K_T0, P_K_C2, P_K_C17, P_K_C24, P_SUPPLY };
#define NET_N 13
#define NET_M 6
#define NET_P 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_TIGHT 1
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
#define PEDAL_WAKE
static int asleep;
#define BUF 2048
static struct { float ph, lp, env, d; int w; } X;
static struct { float hz, up, u, a, t0, wet, dry; } Y;
static float line[BUF];
INL float sine(float x)                                             /* x in turns, 0..1 */
{
    float s, c;
    dsp_sincos(DSP_PI * (x < 0.5f ? 2.0f * x : 2.0f * x - 2.0f), &s, &c);
    return s;
}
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
    popt(p[P_K_C2], 0.5f, 47.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_C2], 0.5f, 47.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_C17], 0.5f, 22.0f, 0.001f, &r[M_C17]);
    popt(p[P_K_C17], 0.5f, 22.0f, 0.001f, &r[M_C14]);
    popt(p[P_K_C24], 5.0f, 470.0f, 0.001f, &r[M_C24]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: input and pre-emphasis | nodes 1 IN 2 h 3 g 4 e 5 a 6 m 7 b 8 o 9 VB */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, 0.0f);
    net_rail(9, v_VB, 1e-6f);
    net_res(1, 2, r[M_R2]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 0, r[M_R4]);
    net_opamp(3, 4, 4);
    net_cap(4, 5, r[M_C3]);
    net_res(5, 6, r[M_R14]);
    net_cap(5, 7, r[M_C2]);
    net_res(7, 6, k_par(r[M_R15], r[M_R16]));
    net_res(6, 8, r[M_R13]);
    net_cap(6, 8, r[M_C9]);
    net_opsat(9, 6, 8, 9, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[0], 0, 8, 1.0f, full, 0);

    /* 2: filter in front of the delay chip | nodes 1 IN 2 a 3 f 4 b 5 VA */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, v_VB);
    net_rail(5, va, 1e-6f);
    net_res(1, 2, r[M_R17]);
    net_cap(2, 3, r[M_C10]);
    net_res(2, 4, r[M_R18]);
    net_cap(4, 0, r[M_C12]);
    net_bjta(1, 5, 4, 3, 2e-11f, 400.0f);
    net_res(3, 0, r[M_R22]);
    net_finish(&S.s[1], 1, 3, 1.0f, full, 0);

    /* 3: first filter behind it | nodes 1 IN 2 i 3 a 4 b 5 f 6 c 7 VA 8 x */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_rail(7, va, 1e-6f);
    net_cap(1, 2, r[M_C19]);
    net_rail(2, v_VB, r[M_R24]);
    net_res(2, 3, r[M_R28]);
    net_cap(3, 0, r[M_C18]);
    net_res(3, 4, r[M_R27]);
    net_cap(4, 5, r[M_C17]);
    net_res(4, 6, r[M_R26]);
    net_cap(6, 0, r[M_C16]);
    net_bjta(1, 7, 6, 5, 2e-11f, 400.0f);
    net_res(5, 0, r[M_R23]);
    net_res(5, 8, r[M_R21]);
    net_cap(8, 5, r[M_C14]);
    net_finish(&S.s[2], 1, 5, 1.0f, full, 0);

    /* 4: second filter, de-emphasis, output | nodes 1 IN 2 a 3 f 4 b 5 k 6 m 7 o 8 n 9 VB 10 z 11 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 11);
    net_in(1, 1.0f, v_VB);
    net_rail(9, v_VB, 1e-6f);
    net_res(1, 2, r[M_R21]);
    net_cap(2, 3, r[M_C14]);
    net_res(2, 4, r[M_R20]);
    net_cap(4, 0, r[M_C15] + r[M_C13]);
    net_opamp(4, 3, 3);
    net_cap(3, 5, r[M_C8]);
    net_res(5, 6, r[M_R11]);
    net_res(6, 7, r[M_R10]);
    net_cap(6, 7, r[M_C6]);
    net_cap(6, 8, r[M_C7]);
    net_res(8, 7, r[M_R9]);
    net_res(7, 10, r[M_R8]);
    net_cap(10, 11, r[M_C5]);
    net_res(11, 0, r[M_R7]);
    net_opsat(9, 6, 7, 9, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[3], 0, 11, 1.0f, full, 0);
    /* the oscillator: 1 / (2 pi C sqrt(R Rf)), Rf the T of three resistors; its strength: a square wave of .66 V times Rf / 2 R53 */
    float rf = r[M_R47] + r[M_R48] + r[M_R47] * r[M_R48] / r[M_R45], ri = r[M_R54] + r[M_PR] * k_alog(100.0f - p[P_RATE]), f = 1.0f / (6.2831853f * r[M_C24] * fsqrt(ri * rf)) * 1000.0f;
    float v = 0.42f * 0.5f * rf / r[M_R53] * r[M_PD] / (r[M_PD] + r[M_R56]) * k_lin(p[P_DEPTH]) * r[M_R43] / r[M_R42];
    v *= 6.9f / r[M_R55] * 19.2f * r[M_R41];                        /* the OTA with its bias current at the end of the rise */
    float w = f * (0.001f * 6.2831853f) * r[M_R37] * r[M_C21];
    Y.u = clampf(v * 0.82f / 6.0f / fsqrt(1.0f + w * w), 0.0f, 0.29f);      /* behind the filter, at the clock: share of the voltage its capacitor charges from */
    Y.hz = f * (1.0f / 44100.0f);
    Y.up = 1.0f / (44.1f * r[M_C26] * (r[M_R58] + r[M_PT] * k_alog(p[P_RISE])));
    Y.t0 = r[M_T0] * 44.1f * (1 << OS_LOG2);
    float m = k_lin(p[P_MIX]);
    Y.wet = m < 0.5f ? 2.0f * m : 1.0f;
    Y.dry = m < 0.5f ? 1.0f : 2.0f - 2.0f * m;
    if (full) {
        X.ph = X.env = 0.0f;
        X.d = Y.t0;
        for (int i = 0; i < BUF; i++)
            line[i] = 0.0f;
    }
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 4, 1, newton0, (const uint32_t[]){ 15 }, \
                         (const uint32_t[]){ 0, 1, 1, 1 }, \
                         (const uint32_t[]){ 1, 3, 5, 15 }, 1u, 15u, 15u, 1u, 1, 1)
#define STEP1(in) net_fstep(&S.s[1], (in), 2, 1, newton1, (const uint32_t[]){ 3 }, \
                         (const uint32_t[]){ 1, 1 }, \
                         (const uint32_t[]){ 1, 2 }, 1u, 3u, 3u, 1u, 1, 0)
#define STEP2(in) net_fstep(&S.s[2], (in), 5, 1, newton1, (const uint32_t[]){ 15 }, \
                         (const uint32_t[]){ 1, 1, 1, 1, 0 }, \
                         (const uint32_t[]){ 1, 2, 4, 8, 16 }, 1u, 15u, 15u, 1u, 1, 0)
#define STEP3(in) net_fstep(&S.s[3], (in), 6, 1, newton0, (const uint32_t[]){ 31 }, \
                         (const uint32_t[]){ 0, 0, 1, 1, 1, 1 }, \
                         (const uint32_t[]){ 3, 3, 7, 15, 23, 63 }, 1u, 63u, 63u, 1u, 1, 1)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (asleep) {                                                   /* switched on: the wobble starts anew */
        asleep = 0;
        X.env = 0.0f;
    }
    if (!(X.ph >= 0.0f && X.ph < 2.0f) || !(X.env >= 0.0f && X.env < 2.0f) || !(X.d > 0.0f && X.d < BUF)) {
        X.ph = X.env = 0.0f;
        X.d = Y.t0;
    }
    int turns_ = n >> OS_LOG2;
    X.ph += Y.hz * (float)turns_;
    X.ph -= (float)(int)X.ph;
    X.env += (1.15f - X.env) * (1.0f - fexp2(-1.4427f * Y.up * (float)turns_));     /* the capacitor; the OTA wakes up at 1.2 V of its 8 and has its full current at the end */
    float e = clampf(X.env * (1.0f / 1.0f) - 0.15f, 0.0f, 1.0f);
    float to = clampf(Y.t0 * (1.0f + CLN2 * clog2(1.0f - Y.u * e * sine(X.ph)) * (1.0f / 0.358f)), 8.0f, BUF - 8.0f), d = X.d, dd = (to - d) / (float)n;
    X.d = to;
    for (int i = 0; i < n; i++) {
        float a = STEP1(STEP0(x[i]));
        a = 1.5f * ftanh(a * (1.0f / 1.5f));
        X.w = (X.w + 1) & (BUF - 1);
        line[X.w] = dsp_finite(a) ? a : 0.0f;
        d += dd;
        int m = (int)d;
        float f = d - (float)m, y0 = line[(X.w - m + 1) & (BUF - 1)], y1 = line[(X.w - m) & (BUF - 1)], y2 = line[(X.w - m - 1) & (BUF - 1)], y3 = line[(X.w - m - 2) & (BUF - 1)];
        float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        float wet = STEP3(STEP2(MA(MA(MA(c3, f, c2), f, c1), f, y1)));     /* cubic interpolation */
        x[i] = MA(Y.wet, wet, Y.dry * x[i]);
    }
}
