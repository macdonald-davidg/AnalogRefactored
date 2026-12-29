/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Twin Filter: written by firmware/circuits/kit.py from specs/twin_filter.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_RI, M_RF, M_RP, M_RB, M_RS, M_RG, M_RD, M_RH, M_RX, M_RY, M_RO, M_RL, M_CI, M_CS, M_CH, M_CX, M_CL, M_CT, M_CO, M_PS, M_PT, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 470.0f, 470.0f, 47.0f, 22.0f, 4.7f, 220.0f, 0.1f, 330.0f, 100.0f, 47.0f, 2.7f, 47.0f, 0.047f, 0.47f, 4.7f, 0.047f, 0.022f, 0.0047f, 1.0f, 10.0f, 10.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 12
enum { P_SENS, P_FUZZ, P_LOW, P_HIGH, P_BLEND, P_VOL, P_K_CL, P_K_CT, P_K_RF, P_K_CH, P_K_CI, P_SUPPLY };
#define NET_N 3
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
typedef struct { float v1, v2, i1, i2, g; } peak_t;
static struct { peak_t a, b; float c, env, x, q; } X;
static struct { float ga, gb, gi, gf, gp, gs, gd, up, dis, va, lim, low, high, lowb, highb, rb, xk, xg, dry, wet; int fuzz; } Y;
static void rest(peak_t *f)
{
    f->v1 = f->v2 = 0.0f;
    f->i1 = f->i2 = 0.0f;
    f->g = Y.gp;
}
/* one filter: input resistor and RF at the op-amp's input, a capacitor from there and one from the output to the node the transistor pulls down */
static float peak(peak_t *restrict f, float in, float g, float gx)
{
    float j1 = -g * f->v1 - f->i1, j2 = -g * f->v2 - f->i2;         /* trapezoid: i = g v + j; v1 = node (less the input's voltage, 0 while the op-amp works), v2 = node - output */
    /* node: i1 + i2 + gx v = 0; input: in gi + out gf + i1 = 0 */
    float d = 1.0f / (2.0f * g + gx), k = g * d, v0 = -(j1 + j2) * d;          /* node = k out + v0 */
    float o = -(in * Y.gi + g * v0 + j1) / (Y.gf + g * k);
    if (__builtin_expect(o > Y.lim || o < -Y.lim, 0)) {             /* the op-amp at its end: its input is held no longer and moves to u. Left at 0, the capacitors' memories swung from sample to sample for ever, at 22 kHz (seen on the pedal, 2026-12-26) */
        o = clampf(o, -Y.lim, Y.lim);
        float t = 1.0f / (Y.gi + Y.gf + g), b = (in * Y.gi + o * Y.gf + j1) * t, w = g * t;          /* u = b + w v */
        float v = (g * (b + o) - j1 - j2) / (2.0f * g + gx - g * w), u = MA(w, v, b);
        f->v1 = v - u;
        f->i1 = MA(g, v - u, j1);
        f->v2 = v - o;
        f->i2 = MA(g, v - o, j2);
        return o;
    }
    float v = MA(k, o, v0);
    f->v1 = v;
    f->i1 = MA(g, v, j1);
    f->v2 = v - o;
    f->i2 = MA(g, v - o, j2);
    return o;
}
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
    popt(p[P_K_CL], 1.0f, 220.0f, 0.001f, &r[M_CL]);
    popt(p[P_K_CT], 0.5f, 100.0f, 0.001f, &r[M_CT]);
    popt(p[P_K_RF], 47.0f, 2000.0f, 1.0f, &r[M_RF]);
    popt(p[P_K_CH], 0.5f, 47.0f, 1.0f, &r[M_CH]);
    popt(p[P_K_CI], 1.0f, 470.0f, 0.001f, &r[M_CI]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;

    /* 1: input | nodes 1 IN 2 b */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 2);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_CI]);
    net_res(2, 0, k_par(220.0f, (0.5f * r[M_RI])));
    net_finish(&S.s[0], 0, 2, 1.0f, full, 0);

    /* 2: output | nodes 1 IN 2 a 3 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 3);
    net_in(1, 1.0f, 0.0f);
    net_dio(CA, 1, 0, 1e-30f, 50.0f);
    net_res(1, 2, 0.5f * r[M_RO]);
    net_cap(2, 3, r[M_CO]);
    net_res(3, 0, r[M_RL]);
    net_finish(&S.s[1], 1, 3, 10.0f, full, 0);
    const float dt = 1.0f / (44.1f * (1 << OS_LOG2));
    Y.ga = 2.0f * r[M_CL] / dt;
    Y.gb = 2.0f * r[M_CT] / dt;
    Y.gi = 1.0f / r[M_RI];
    Y.gf = 1.0f / r[M_RF];
    Y.gp = 1.0f / r[M_RP];
    float sn = k_lin(p[P_SENS]), rs = r[M_RS] + r[M_PS] * sn * (1.0f - sn);
    Y.gs = sn * r[M_RG] / rs;
    Y.gd = dt / (rs * r[M_CS]);
    Y.up = 1.0f - fexp2(-CLOG2E * dt / ((r[M_RD] + 0.03f) * r[M_CH]));
    Y.dis = 1.0f - fexp2(-CLOG2E * dt / (k_par(r[M_RH], 2000.0f) * r[M_CH]));
    Y.va = va;
    Y.lim = 0.5f * va - 1.0f;
    float a = k_lin(p[P_LOW]), b = k_lin(p[P_HIGH]);
    Y.lowb = 1.0f / (r[M_RB] + r[M_PT] * a * (1.0f - a));
    Y.highb = 1.0f / (r[M_RB] + r[M_PT] * b * (1.0f - b));
    Y.low = a * Y.lowb;
    Y.high = b * Y.highb;
    Y.rb = 229.0f;                                                  /* conductance of the transistor for 1 mA into its base, 1/kOhm */
    Y.xk = r[M_RY] / (r[M_RX] + r[M_RY]);
    Y.xg = dt / ((r[M_RX] + r[M_RY]) * r[M_CX]);
    Y.fuzz = p[P_FUZZ] > 0.5f;
    float q = k_alog(p[P_VOL]);
    Y.wet = k_lin(p[P_BLEND]) * q;
    Y.dry = (1.0f - k_lin(p[P_BLEND])) * q;
    if (full) {
        rest(&X.a);
        rest(&X.b);
        X.c = X.env = X.x = 0.0f;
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
    float s = X.a.v1 + X.a.v2 + X.a.i1 + X.a.i2 + X.b.v1 + X.b.v2 + X.b.i1 + X.b.i2;
    if (!(X.env >= 0.0f && X.env < 99.0f) || !(X.c > -99.0f && X.c < 99.0f) || !(X.x > -99.0f && X.x < 99.0f) || !(s > -1e5f && s < 1e5f) || !(X.a.g > 0.0f && X.b.g > 0.0f)) {
        rest(&X.a);
        rest(&X.b);
        X.c = X.env = X.x = 0.0f;
    }
    float e = cmax(X.env - 0.6f, 0.0f);                             /* Q1 */
    float ia = cmax(e * Y.low - 0.5f * Y.lowb, 0.0f), ib = cmax(e * Y.high - 0.5f * Y.highb, 0.0f);
    float ta = Y.gp + Y.rb * ia, tb = Y.gp + Y.rb * ib;
    float ga = X.a.g, gb = X.b.g, da = (ta - ga) / (float)n, db = (tb - gb) / (float)n;
    for (int j = 0; j < n; j++) {
        ga += da, gb += db;
        float in = STEP0(x[j]), u = in - X.c;
        X.c = MA(Y.gd, u, X.c);
        float d = clampf(-Y.gs * u, 0.1f, Y.va - 1.2f), pk = d - 0.6f;          /* the detector: one half wave, down to ground */
        X.env = pk > X.env ? MA(Y.up, pk - X.env, X.env) : MA(-Y.dis, X.env, X.env);
        float h = d - X.x;
        X.x = MA(Y.xg, h, X.x);
        float f = Y.fuzz ? h * Y.xk : in;
        x[j] = STEP1(Y.dry * in + Y.wet * 0.5f * (peak(&X.a, f, Y.ga, ga) + peak(&X.b, f, Y.gb, gb)));
    }
    X.a.g = ta;
    X.b.g = tb;
}
