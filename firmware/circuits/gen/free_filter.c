/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Free Filter: written by firmware/circuits/kit.py from specs/free_filter.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R3, M_R5, M_R7, M_R8, M_R9, M_R10, M_R11, M_R13, M_R14, M_R15, M_R17, M_R18, M_R19, M_C3, M_C5, M_C6, M_C7, M_C8, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_C16, M_C17, M_PS, M_PC, M_PA, M_PD, M_PI, M_RL, M_TOFF, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 100.0f, 4.7f, 1800.0f, 0.1f, 1.5f, 0.33f, 0.33f, 10.0f, 10.0f, 1.5f, 10.0f, 220.0f, 120.0f, 10.0f, 0.022f, 0.47f, 10.0f, 10.0f, 0.0022f, 0.0033f, 0.0068f, 0.015f, 0.0022f, 0.0033f, 0.0068f, 0.015f, 10.0f, 100.0f, 5.0f, 100.0f, 1.0f, 25.0f, 25.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 15
enum { P_SENS, P_COLOR, P_INTEN, P_ATT, P_DEC, P_BLEND, P_MODE, P_RANGE, P_SWEEP, P_TRIG, P_VOL, P_K_RL, P_K_TOFF, P_K_C7, P_SUPPLY };
#define NET_N 4
#define NET_M 1
#define NET_P 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 1
#define CMASK { { 2 } }
#define CTYPE { CA }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
static struct { float s1, s2, c, env, led, r; } X;
static struct { float ga, gb, qk, gs, gd, up, dis, va, gi, off, rl, r18, r19, ih, lim, dry, wet; int mode, sweep; } Y;
static float ldr(float i) { return cmin(Y.rl * fexp2(-0.8f * clog2(cmax(i, 0.0001f))), 2000.0f); }
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 1, OS_LOG2 };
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
    popt(p[P_K_RL], 2.0f, 200.0f, 1.0f, &r[M_RL]);
    popt(p[P_K_TOFF], 5.0f, 200.0f, 1.0f, &r[M_TOFF]);
    popt(p[P_K_C7], 0.5f, 100.0f, 1.0f, &r[M_C7]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float l_ca = (r[M_C10] + k_ifgt(p[P_RANGE], 2.5f, 0.0f, k_ifgt(p[P_RANGE], 1.5f, r[M_C11], k_ifgt(p[P_RANGE], 0.5f, r[M_C12], r[M_C13]))));
    const float l_cb = (r[M_C14] + k_ifgt(p[P_RANGE], 2.5f, 0.0f, k_ifgt(p[P_RANGE], 1.5f, r[M_C15], k_ifgt(p[P_RANGE], 0.5f, r[M_C16], r[M_C17]))));
    const float l_ih = (0.05f * k_powb(200.0f, k_lin(p[P_INTEN])));
    const float l_ld = (r[M_RL] * k_powm(l_ih));
    const float l_ra = k_par(k_min(l_ld, 2000.0f), r[M_R18]);
    const float l_rb = k_par(k_min(l_ld, 2000.0f), r[M_R19]);
    const float l_q3 = ((3.0f * r[M_R15]) / (r[M_R15] + (r[M_PC] * (1.0f - k_lin(p[P_COLOR])))));

    /* 1: input | nodes 1 IN 2 b 3 o */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 3);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C8]);
    net_res(2, 0, r[M_R13]);
    net_opamp(2, 3, 3);
    net_finish(&S.s[0], 0, 3, 1.0f, full, 0);

    /* 2: output | nodes 1 IN 2 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 2);
    net_in(1, 1.0f, 0.0f);
    net_dio(CA, 1, 0, 1e-30f, 50.0f);
    net_cap(1, 2, r[M_C3]);
    net_res(2, 0, r[M_R3]);
    net_finish(&S.s[1], 1, 2, 10.0f, full, 0);
    const float dt = 1.0f / (44.1f * (1 << OS_LOG2));
    Y.ga = 0.5f * dt / l_ca;
    Y.gb = 0.5f * dt / l_cb;
    Y.qk = l_q3;
    Y.rl = r[M_RL];
    Y.r18 = r[M_R18];
    Y.r19 = r[M_R19];
    Y.off = 1.0f - fexp2(-CLOG2E * (64.0f / 44.1f) / r[M_TOFF]);
    float sn = k_lin(p[P_SENS]), r5 = r[M_R5] + r[M_PS] * sn * (1.0f - sn);
    Y.gs = sn * r[M_R7] / r5;                                       /* the detector amplifier, then how fast its coupling capacitor follows */
    Y.gd = dt / (r5 * (p[P_TRIG] > 0.5f ? r[M_C5] : r[M_C6]));
    Y.up = 1.0f - fexp2(-CLOG2E * dt / ((r[M_R8] + r[M_PA] * k_lin(p[P_ATT]) + 0.03f) * r[M_C7]));
    Y.dis = 1.0f - fexp2(-CLOG2E * dt / ((r[M_R9] + r[M_PD] * k_alog(p[P_DEC])) * r[M_C7]));
    Y.gi = 1.0f / (r[M_R10] + r[M_PI] * (1.0f - k_lin(p[P_INTEN])) + 0.5f * r[M_R11]);      /* two LEDs side by side, each behind its resistor */
    Y.va = va;
    Y.lim = 0.5f * va - 1.2f;
    Y.ih = l_ih;
    float b = k_lin(p[P_BLEND]);
    Y.dry = (1.0f - b) * k_alog(p[P_VOL]);
    Y.wet = b * k_alog(p[P_VOL]);
    Y.mode = pick(p[P_MODE], 3);
    Y.sweep = pick(p[P_SWEEP], 3);
    (void)l_ra;
    (void)l_rb;
    if (full) {
        X.s1 = X.s2 = X.c = X.env = 0.0f;
        X.led = Y.sweep == 2 ? Y.ih : 0.0001f;
        X.r = ldr(X.led);
    }
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 1, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 0u, 1u, 1u, 0u, 1, 0)
#define STEP1(in) net_fstep(&S.s[1], (in), 1, 1, newton0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 1u, 1u, 1u, 0u, 1, 0)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.env >= -1.0f && X.env < 99.0f) || !(X.led >= 0.0f && X.led < 99.0f) || !(X.s1 > -999.0f && X.s1 < 999.0f) || !(X.s2 > -999.0f && X.s2 < 999.0f) || !(X.c > -99.0f && X.c < 99.0f)) {
        X.s1 = X.s2 = X.c = X.env = 0.0f;
        X.led = Y.ih;
    }
    float i = Y.sweep == 2 ? Y.ih : Y.sweep ? 0.5f * (Y.va - 1.9f - X.env) * Y.gi : 0.5f * (X.env - 1.9f) * Y.gi;
    i = clampf(i, 0.0001f, 20.0f);
    X.led = Y.sweep == 2 ? i : X.led + (i > X.led ? 0.38f : Y.off) * (i - X.led);
    float to = ldr(X.led), r = X.r, dr = (to - r) / (float)n;
    X.r = to;
    for (int j = 0; j < n; j++) {
        r += dr;
        float in = STEP0(x[j]), a = Y.ga * (r + Y.r18) / (r * Y.r18), b = Y.gb * (r + Y.r19) / (r * Y.r19);
        /* h = -in - l + q b;  b, l: inverting integrators */
        float h = ((Y.qk + b) * X.s1 - in - X.s2) / (1.0f + a * (Y.qk + b));
        h = clampf(h, -Y.lim, Y.lim);
        float bp = clampf(MA(-a, h, X.s1), -Y.lim, Y.lim), l = clampf(MA(-b, bp, X.s2), -Y.lim, Y.lim);
        X.s1 = MA(-a, h, bp);
        X.s2 = MA(-b, bp, l);
        float e = in - X.c;                                         /* the detector: rests just below the LEDs' light, one diode, the capacitor of the hold */
        X.c = MA(Y.gd, e, X.c);
        float pk = clampf(1.8f - Y.gs * e, 0.0f, Y.va - 1.5f) - 0.1f;
        X.env = pk > X.env ? MA(Y.up, pk - X.env, X.env) : MA(-Y.dis, X.env, X.env);
        x[j] = STEP1(Y.dry * in + Y.wet * (Y.mode == 0 ? l : Y.mode == 1 ? bp : h));
    }
}
