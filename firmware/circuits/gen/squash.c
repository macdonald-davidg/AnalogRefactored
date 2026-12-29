/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Squash: written by firmware/circuits/kit.py from specs/squash.py; do not edit. */

#define PW 0.002f
#define N_VER 2
enum { M_R1, M_R2, M_R3, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R21, M_R25, M_C2, M_C5, M_C8, M_C9, M_CT, M_C13, M_C14, M_C15, M_C16, M_PS, M_PL, M_H, M_N };
static const float parts[N_VER][M_N] = {
    { /* Bright */ 10.0f, 470.0f, 470.0f, 10.0f, 1000.0f, 1.0f, 1.0f, 220.0f, 220.0f, 1000.0f, 15.0f, 150.0f, 27.0f, 10.0f, 10.0f, 1000.0f, 10.0f, 140.0f, 1000.0f, 10.0f, 0.01f, 1.0f, 0.01f, 1.0f, 0.001f, 0.01f, 10.0f, 0.01f, 0.05f, 500.0f, 50.0f, 400.0f },
    { /* Smooth */ 10.0f, 470.0f, 470.0f, 10.0f, 1000.0f, 1.0f, 1.0f, 220.0f, 220.0f, 1000.0f, 15.0f, 150.0f, 27.0f, 10.0f, 10.0f, 1000.0f, 10.0f, 140.0f, 1000.0f, 10.0f, 0.01f, 1.0f, 0.01f, 1.0f, 0.00051f, 0.01f, 10.0f, 0.01f, 0.1f, 500.0f, 50.0f, 400.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 13
enum { P_VOL, P_SUS, P_VERSION, P_K_R19, P_K_CT, P_K_C14, P_K_R13, P_K_C2, P_K_C13, P_SUPPLY, P_TONE, P_REL, P_DRY };
#define NET_N 12
#define NET_M 4
#define NET_P 2
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[4]; int ver; } S;
static struct { float o, g, a, v, i, c9, rr, rs, lo, hi, va, kc, lp; } X;                /* amplifier output and its capacitor; hold capacitor, bias current */
static struct { float lo, hi, k, wet, dry; } Y;
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 4, OS_LOG2 };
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
    popt(p[P_K_R19], 5.0f, 500.0f, 1.0f, &r[M_R19]);
    popt(p[P_K_CT], 50.0f, 10000.0f, 1e-06f, &r[M_CT]);
    popt(p[P_K_C14], 0.5f, 100.0f, 1.0f, &r[M_C14]);
    popt(p[P_K_R13], 20.0f, 470.0f, 1.0f, &r[M_R13]);
    popt(p[P_K_C2], 1.0f, 220.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_C13], 1.0f, 100.0f, 0.001f, &r[M_C13]);
    popt(p[P_K_C13], 1.0f, 100.0f, 0.001f, &r[M_C15]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_V3 = ((va * 27.0f) / 83.0f);
    const float l_ri = (r[M_R14] + (r[M_PS] * k_alog((100.0f - p[P_SUS]))));

    /* 1: input buffer and both amplifier inputs; out: their difference | nodes 1 IN 2 i 3 e 4 a 5 h 6 b 7 k 8 p 9 m 10 d */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C2]);
    net_rail(2, v_V3, r[M_R2] + r[M_R3]);
    net_res(2, 0, r[M_H] * 10.0f);
    net_opamp(2, 3, 3);
    net_cap(3, 4, r[M_C5]);
    net_res(4, 0, r[M_R6]);
    net_res(4, 5, r[M_R7]);
    net_res(5, 6, r[M_R8]);
    net_rail(5, va, r[M_R9] + r[M_R10]);
    net_res(6, 0, r[M_R11]);
    net_res(6, 7, r[M_R12]);
    net_cap(6, 7, r[M_C8]);
    net_cap(7, 0, r[M_C9]);
    net_res(6, 8, 1000000.0f);
    net_res(8, 0, 1000000.0f);
    net_res(4, 9, 1000000.0f);
    net_res(9, 10, 1000000.0f);
    net_opamp(8, 9, 10);
    net_finish(&S.s[0], 0, 10, 1.0f, full, 0);

    /* 2: detector on the emitter side; out: its collector current | nodes 1 IN 2 b 3 c */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 3);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C13]);
    net_res(2, 0, r[M_R17]);
    net_dio(CJ, 0, 2, 2.52e-06f, 1.752f);
    net_bjta(1, 3, 2, 0, 2e-11f, r[M_H]);
    net_rail(3, va, 0.001f);
    net_finish(&S.s[1], 2, 3, 1.0f, full, 0);

    /* 3: detector on the collector side | nodes 1 IN 2 x 3 b 4 c */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 4);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R15]);
    net_cap(2, 3, r[M_C13]);
    net_res(3, 0, r[M_R17]);
    net_dio(CJ, 0, 3, 2.52e-06f, 1.752f);
    net_bjta(1, 4, 3, 0, 2e-11f, r[M_H]);
    net_rail(4, va, 0.001f);
    net_finish(&S.s[2], 2, 4, 1.0f, full, 0);

    /* 4: output | nodes 1 IN 2 o 3 v 4 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 4);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C16]);
    net_res(2, 3, r[M_R25]);
    net_res(3, 4, pot((r[M_PL] * (1.0f - k_alog(p[P_VOL])))));
    net_res(4, 0, pot((r[M_PL] * k_alog(p[P_VOL]))));
    net_finish(&S.s[3], 0, 4, 6.0f, full, 0);
    X.va = va;
    X.a = 2.0f * 44.1f * (1 << OS_LOG2) * r[M_CT];                    /* the load's capacitor: conductance and state */
    X.g = 1.0f / (X.a + 1.0f / r[M_R13] + 1.0f / (8.5f * r[M_H]));  /* the phase splitter's base loads it */
    X.c9 = 1.0f / (44.1f * (1 << OS_LOG2) * r[M_C14]);
    X.rr = cexp2(clampf(p[P_REL], -100.0f, 100.0f) * -0.02f) / (r[M_R18] + r[M_R19]);  /* Release: what refills the hold capacitor, a quarter to four times as slowly */
    X.rs = 1.0f / l_ri;
    float ve = va * (27.0f / 83.0f) - 0.62f;
    X.lo = -ve;
    X.kc = r[M_R15] * (1.0f / r[M_R16] + 1.0f / (r[M_R25] + r[M_PL]));  /* the output network makes the collector side's signal larger */
    X.hi = (va - 2.0f * ve - 0.1f) / (1.0f + X.kc);
    Y.hi = cexp2(clampf(p[P_TONE], -50.0f, 50.0f) * 0.025f);
    Y.lo = 1.0f / Y.hi;                                             /* Tone: a tilt around 900 Hz, 7.5 dB either way */
    Y.k = 5.65f / (44.1f * (1 << OS_LOG2));
    float m = k_lin(p[P_DRY]);
    Y.wet = m < 0.5f ? 1.0f : 2.0f - 2.0f * m;
    Y.dry = m < 0.5f ? -2.0f * m : -1.0f;                          /* the pedal turns the wave over */
    if (full) {
        X.lp = 0.0f;
        X.o = 0.0f;
        X.v = va - 0.03f;
        X.i = 0.5f * va * X.rs;
    }
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 4, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0, 0, 0 }, \
                         (const uint32_t[]){ 1, 15, 15, 15 }, 0u, 15u, 15u, 0u, 1, 0)
#define STEP1(in) net_fstep(&S.s[1], (in), 1, 2, newton0, (const uint32_t[]){ 1, 1 }, \
                         (const uint32_t[]){ 3 }, \
                         (const uint32_t[]){ 1 }, 3u, 1u, 0u, 2u, 0, 0)
#define STEP2(in) net_fstep(&S.s[2], (in), 1, 2, newton0, (const uint32_t[]){ 1, 1 }, \
                         (const uint32_t[]){ 3 }, \
                         (const uint32_t[]){ 1 }, 3u, 1u, 0u, 2u, 0, 0)
#define STEP3(in) net_fstep(&S.s[3], (in), 1, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 0u, 1u, 1u, 0u, 1, 0)
static void run(float *x, int n)
{
    float st = X.o;
    net_left = NET_WORK; net_extra = NET_EXTRA;
    for (int i = 0; i < n; i++) {
        float d = STEP0(x[i]), t = ftanh(d * (0.5f / CVT)) * X.i;
        float o = (t + st) * X.g;                                   /* into R13 and the capacitors */
        st = 2.0f * X.a * o - st;
        float e = clampf(0.985f * o, X.lo, X.hi);
        float c = -1000.0f * (STEP1(e) + STEP2(-X.kc * e));                /* what both detectors draw, mA */
        c = cmax(c, 0.0f) * clampf(X.v * 10.0f, 0.0f, 1.0f);
        X.v = clampf(X.v + X.c9 * ((X.va - X.v) * X.rr - c - X.i * (1.0f / 400.0f)), 0.0f, X.va);
        X.i = cmax(X.v - 1.155f - 0.0358f * clog2(cmax(X.i * 10.0f, 1e-6f)), 0.0f) * X.rs;
        X.i = cmax(X.i, 1e-6f);
        float y = STEP3(e);
        X.lp = MA(Y.k, y - X.lp, X.lp);
        x[i] = MA(Y.wet, MA(Y.hi, y - X.lp, Y.lo * X.lp), Y.dry * x[i]);
    }
    X.o = st;
    if (!(X.o < 1e4f && X.o > -1e4f) || !(X.v >= 0.0f) || !(X.i >= 0.0f)) {
        X.o = 0.0f;
        X.v = X.i = 0.0f;
        x[0] = 1e30f;                                               /* not a number got in: the frame starts everything again */
    }
}
