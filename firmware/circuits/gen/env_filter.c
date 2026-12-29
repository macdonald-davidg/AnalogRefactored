/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Env Filter: written by firmware/circuits/kit.py from specs/env_filter.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R15, M_R16, M_R17, M_R22, M_C1, M_C2, M_C4, M_C5, M_C6, M_C10, M_C11, M_C12, M_PG, M_PQ, M_PB, M_PV, M_RL, M_TOFF, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 3.3f, 120.0f, 4.7f, 12.0f, 390.0f, 22.0f, 22.0f, 220.0f, 220.0f, 0.56f, 22.0f, 12.0f, 1000.0f, 0.33f, 47.0f, 0.68f, 1.0f, 1e-05f, 0.0022f, 0.001f, 0.0018f, 1.0f, 2.2f, 4.7f, 1000.0f, 250.0f, 5.0f, 100.0f, 5.0f, 25.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 12
enum { P_GAIN, P_PEAK, P_VOL, P_MODE, P_RANGE, P_SWEEP, P_BIAS, P_K_C12, P_K_RL, P_K_TOFF, P_K_R5, P_SUPPLY };
#define NET_N 6
#define NET_M 2
#define NET_P 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
#define NET_OPSOFF
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 2 } }
#define CTYPE { CA }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
static struct { float s1, s2, c, env, led, r; } X;
static struct { float a, b, tc, rl, off, ga, dis, va, gi, gd, ih, lim, r9; int mode, sweep; } Y;
static float ldr(float i) { float q = Y.rl * fexp2(-0.8f * clog2(cmax(i, 0.002f) * 0.1f)); return q * Y.r9 / (q + Y.r9); }
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 2, OS_LOG2 };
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
    popt(p[P_K_C12], 0.5f, 47.0f, 1.0f, &r[M_C12]);
    popt(p[P_K_RL], 200.0f, 10000.0f, 0.001f, &r[M_RL]);
    popt(p[P_K_TOFF], 5.0f, 200.0f, 1.0f, &r[M_TOFF]);
    popt(p[P_K_R5], 2.0f, 100.0f, 1.0f, &r[M_R5]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float l_cc = (r[M_C6] + k_ifgt(p[P_RANGE], 1.5f, 0.0f, k_ifgt(p[P_RANGE], 0.5f, r[M_C5], r[M_C4])));
    const float l_ih = (0.02f * k_powb(300.0f, k_lin(p[P_BIAS])));
    const float l_ro = k_par((r[M_RL] * k_powm((l_ih / 10.0f))), r[M_R9]);
    const float l_rq = (r[M_R5] + k_par(((r[M_PQ] * k_alog(p[P_PEAK])) + 0.001f), r[M_R6]));

    /* 1: input amplifier | nodes 1 IN 2 a 3 m 4 o 5 MID */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, pot((r[M_R1] + (r[M_PG] * k_alog((100.0f - p[P_GAIN]))))));
    net_cap(2, 3, r[M_C1]);
    net_res(3, 4, r[M_R2]);
    net_cap(3, 4, r[M_C2]);
    net_rail(5, 0.0f, 1e-6f);
    net_opsat(0, 3, 4, 5, va - 1.5f);
    net_finish(&S.s[0], 0, 4, 1.0f, full, 0);

    /* 2: output | nodes 1 IN 2 a 3 b 4 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 4);
    net_in(1, 1.0f, 0.0f);
    net_dio(CA, 1, 0, 1e-30f, 50.0f);
    net_res(1, 2, r[M_R11]);
    net_cap(2, 3, r[M_C10]);
    net_res(3, 4, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(4, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_finish(&S.s[1], 1, 4, 4.0f, full, 0);
    const float dt = 1.0f / (44.1f * (1 << OS_LOG2));
    float gx = 1.0f / r[M_R4], gq = 1.0f / l_rq;
    Y.a = 2.0f * gx / (gx + gq);
    Y.b = 2.0f * gq / (gx + gq);
    Y.tc = 0.5f * dt / l_cc;
    Y.rl = r[M_RL];
    Y.r9 = r[M_R9];
    Y.off = 1.0f - fexp2(-CLOG2E * (64.0f / 44.1f) / r[M_TOFF]);
    float ri = p[P_SWEEP] > 0.5f ? k_par(r[M_R12], r[M_R13]) : r[M_R12];
    Y.ga = r[M_R15] / ri;                                           /* the rectifier's gain; C11 before it */
    Y.gd = dt / (ri * r[M_C11]);
    Y.dis = 1.0f / (r[M_R17] * r[M_C12] * 88.2f);
    Y.gi = 1.0f / (r[M_R22] + r[M_PB] * k_lin(p[P_BIAS]) + 0.001f);
    Y.va = va;
    Y.lim = va - 1.5f;
    Y.ih = l_ih;
    (void)l_ro;
    Y.mode = pick(p[P_MODE], 3);
    Y.sweep = pick(p[P_SWEEP], 3);
    if (full) {
        X.s1 = X.s2 = X.c = X.env = 0.0f;
        X.led = Y.sweep == 2 ? Y.ih : 0.005f;
        X.r = ldr(X.led);
    }
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 2, 1, newton0, (const uint32_t[]){ 3 }, \
                         (const uint32_t[]){ 1, 1 }, \
                         (const uint32_t[]){ 1, 3 }, 1u, 3u, 3u, 1u, 1, 1)
#define STEP1(in) net_fstep(&S.s[1], (in), 1, 1, newton1, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 1u, 1u, 1u, 0u, 1, 0)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.env >= -1.0f && X.env < 99.0f) || !(X.led >= 0.0f && X.led < 99.0f) || !(X.s1 > -999.0f && X.s1 < 999.0f) || !(X.s2 > -999.0f && X.s2 < 999.0f) || !(X.c > -99.0f && X.c < 99.0f)) {
        X.s1 = X.s2 = X.c = X.env = 0.0f;
        X.led = Y.ih;
    }
    float i = Y.sweep == 2 ? Y.ih : Y.sweep ? (0.8f * Y.va - X.env) * Y.gi : X.env * Y.gi;
    i = clampf(i, 0.005f, 20.0f);
    X.led = Y.sweep == 2 ? i : X.led + (i > X.led ? 0.38f : Y.off) * (i - X.led);
    float to = ldr(X.led), r = X.r, dr = (to - r) / (float)n;
    X.r = to;
    for (int j = 0; j < n; j++) {
        r += dr;
        float in = STEP0(x[j]), g = Y.tc / r;
        float h = (Y.a * in + (Y.b + g) * X.s1 - X.s2) / (1.0f + g * (Y.b + g));
        h = clampf(h, -Y.lim, Y.lim);
        float b = clampf(MA(-g, h, X.s1), -Y.lim, Y.lim), l = clampf(MA(-g, b, X.s2), -Y.lim, Y.lim);
        X.s1 = MA(-g, h, b);
        X.s2 = MA(-g, b, l);
        float e = in - X.c;                                         /* the detector: positive peaks of the inverted signal, through one diode */
        X.c = MA(Y.gd, e, X.c);
        float pk = clampf(-Y.ga * e, 0.0f, Y.lim) - 0.6f;
        X.env = pk > X.env ? X.env + 0.0073f * (pk - X.env) : X.env - Y.dis * (X.env + Y.va);      /* 330 ohm into the capacitor; 47 k to the negative supply */
        X.env = cmax(X.env, 0.0f);
        x[j] = STEP1(Y.mode == 0 ? l : Y.mode == 1 ? b : h);
    }
}
