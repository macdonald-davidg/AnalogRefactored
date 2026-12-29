/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Vibe: written by firmware/circuits/kit.py from specs/vibe.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R20, M_R21, M_R22, M_R26, M_R27, M_R28, M_R32, M_R33, M_R34, M_C1, M_C2, M_C3, M_C4, M_C5, M_C7, M_C10, M_C13, M_C16, M_PP, M_PV, M_H, M_LAG, M_RL, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1200.0f, 1200.0f, 100.0f, 47.0f, 6.8f, 4.7f, 3.3f, 1.2f, 75.0f, 75.0f, 47.0f, 220.0f, 4.7f, 4.7f, 4.7f, 4.7f, 4.7f, 4.7f, 4.7f, 4.7f, 4.7f, 4.7f, 1.0f, 1.0f, 10.0f, 0.00033f, 1.0f, 0.015f, 0.22f, 0.00047f, 0.0047f, 50.0f, 100.0f, 400.0f, 45.0f, 12.7f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 11
enum { P_SPEED, P_DEPTH, P_VOL, P_MODE, P_BIAS, P_K_C7, P_K_C10, P_K_C13, P_K_C16, P_K_LAG, P_K_RL };
#define NET_N 13
#define NET_M 6
#define NET_P 5
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 5
#define CMASK { { 3, 3, 3, 3, 3 }, { 3, 3, 2, 3, 3 }, { 3, 3, 3, 3, 3 }, { 3, 3, 2, 3, 3 }, { 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ }
#define CIDLE 2
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 2 } }
#define CTYPE { CA }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
static struct { float q[4], l[4], y[4], p[4], a[4], n[4], ph, lamp, ldr; } X;      /* the stages' capacitors, the splitters' ln(current), what the light sets at the end of the last block; oscillator, filament, photoresistor */
static struct { float g[4], t[4], k[4], h, up, dp, amp, off, a, rl, mix, wet, z, top; int run; } Y;
#define IQ 0.785f                                                   /* mA in a splitter at rest */
#define TT 0.0517f                                                  /* its two junctions in series: 2 VT */
static __attribute__((noinline)) void light(float b)                                          /* the light -> each stage's conductance y behind its photoresistor and what follows from it */
{
    static const float lit[4] = { 1.0f, 0.540f, 0.606f, 0.490f }, dark[4] = { 1.0f / 2790.0f, 1.0f / 2590.0f, 1.0f / 3320.0f, 1.0f / 4160.0f };
    float c = fexp2(0.9f * 1.7f * clog2(cmax(b, 0.004f))) / Y.rl;
    for (int j = 0; j < 4; j++) {
        float y = 1.0f / (Y.z + 1.0f / (c / lit[j] + dark[j])), p = 1.0f / (y + Y.g[j]), e = Y.h + (1.0f + Y.k[j]) * y * Y.g[j] * p;
        X.y[j] = y;
        X.p[j] = p;
        X.a[j] = 1.0f / (e * TT);                                   /* e: what the splitter before drives */
        X.n[j] = CLN2 * clog2(X.a[j] * IQ);
    }
}
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 6, OS_LOG2 };
static void design(const float *p, int full);
static void run(float *x, int n);
#define PEDAL_LOW
static void run_low(float *x, int n);
#include "../../effects/sdk/pedal.h"

#pragma GCC push_options
#pragma GCC optimize("Os")
static void design(const float *p, int full)
{
    float r[M_N], va = 9.0f;
    int ver = 0;
    for (int i = 0; i < M_N; i++)
        r[i] = parts[ver][i];
    popt(p[P_K_C7], 1.0f, 220.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_C10], 5.0f, 2200.0f, 0.001f, &r[M_C10]);
    popt(p[P_K_C13], 50.0f, 10000.0f, 1e-06f, &r[M_C13]);
    popt(p[P_K_C16], 0.5f, 100.0f, 0.001f, &r[M_C16]);
    popt(p[P_K_LAG], 5.0f, 200.0f, 1.0f, &r[M_LAG]);
    popt(p[P_K_RL], 1.0f, 50.0f, 1.0f, &r[M_RL]);
    va -= 0.0f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VH = 15.0f;
    const float l_bh = (0.25f + (0.005f * p[P_BIAS]));
    const float l_rh = (r[M_RL] * k_pw153((1.0f / l_bh)));
    const float l_r1 = k_par(l_rh, 2790.0f);

    /* 1: preamplifier, the last transistor without its saturation, which made the solver work ten times as long; out: its emitter output | nodes 1 IN 2 b 3 c 4 e 5 k5 6 c2 7 e2 8 kb 9 c3 10 e3 11 z0 12 z1 13 z2 */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 13);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_bjta(1, 3, 2, 4, 2e-11f, r[M_H]);
    net_res(3, 5, r[M_R5]);
    net_rail(5, v_VH, r[M_R6]);
    net_cap(5, 0, r[M_C3]);
    net_bjta(1, 6, 3, 7, 2e-11f, r[M_H]);
    net_rail(6, v_VH, r[M_R7]);
    net_cap(6, 0, r[M_C4]);
    net_res(7, 0, r[M_R8]);
    net_res(7, 8, 0.001f);
    net_cap(8, 0, r[M_C2]);
    net_res(2, 8, r[M_R4]);
    net_bjta(1, 9, 6, 10, 2e-11f, r[M_H]);
    net_rail(9, v_VH, r[M_R9]);
    net_res(10, 4, r[M_R10]);
    net_res(4, 0, r[M_R11]);
    net_cap(10, 11, 1.0f);
    net_res(11, 12, r[M_R12] + r[M_R13]);
    net_res(12, 0, 5.0f);
    net_res(11, 13, pot(l_r1 + r[M_R16]));
    net_cap(13, 9, r[M_C7]);
    net_bjtc(1, 3, 2, 4, 2e-11f, 5.0f);
    net_bjtc(1, 6, 3, 7, 2e-11f, 5.0f);
    net_finish(&S.s[0], 3, 10, 1.0f, full, 0);

    /* 2: output pot | nodes 1 IN 2 a 3 w */
    net_begin(2.0 * 44.1, 3);
    net_in(1, 1.0f, 0.0f);
    net_dio(CA, 1, 0, 1e-30f, 50.0f);
    net_cap(1, 2, 1.0f);
    net_res(2, 3, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_res(3, 0, pot((r[M_PV] * k_lin(p[P_VOL]))));
    net_finish(&S.s[1], 1, 3, 0.7f, full, 0);
    static const uint8_t cn[4] = { M_C7, M_C10, M_C13, M_C16 };
    const float fs2 = 2.0f * 44.1f * (1 << OS_LOG2);
    for (int i = 0; i < 4; i++) {
        Y.t[i] = 1.0f / (fs2 * r[cn[i]]);
        Y.g[i] = 1.0f / Y.t[i];                                     /* the current from the emitter to the capacitor also passes the transistor: the collector does not feel it */
    }
    Y.k[0] = r[M_R9] * (1.0f / (r[M_R10] + r[M_R11]) + 0.5f / (r[M_R12] + 50.0f));
    Y.k[1] = Y.k[2] = Y.k[3] = 1.147f;                              /* the splitter also feeds its bias network: 4.7 k / (100 k || 47 k) */
    Y.h = 1.147f / 4.7f;
    Y.top = 7.5f;                                                   /* from emitter to collector at rest */
    Y.dp = 0.00145125f * 0.35f * fexp2(0.0444f * p[P_SPEED]);        /* turns per block of 64: 0.35 to 7.6 Hz */
    Y.run = p[P_SPEED] > 0.0f;
    Y.off = 0.25f + 0.005f * p[P_BIAS];
    Y.amp = 0.55f * k_lin(p[P_DEPTH]);
    Y.a = 1.45125f / r[M_LAG];
    Y.rl = r[M_RL];
    const float rm = 1.0f / (r[M_R12] + 25.0f), rw = 1.0f / (r[M_R13] + 25.0f), load = 1.0f / r[M_PV];
    Y.mix = rm / (rm + rw + load);                                  /* chorus: the middle of the mixing pot */
    Y.wet = rw / (rm + rw + load);
    const float thru = (1.0f / r[M_R14]) / (1.0f / r[M_R14] + 1.0f / r[M_R15] + load);
    Y.z = r[M_R16];
    if (p[P_MODE] > 0.5f) {
        Y.mix = 0.0f;
        Y.wet = thru;
    }
    if (full) {
        for (int i = 0; i < 4; i++)
            X.q[i] = X.l[i] = 0.0f;
        X.ph = 0.0f;
        X.lamp = X.ldr = Y.off;
        light(Y.off);
    }
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 6, 5, newton0, (const uint32_t[]){ 57, 11, 52, 11, 6 }, \
                         (const uint32_t[]){ 27, 27, 22, 27, 13, 13 }, \
                         (const uint32_t[]){ 1, 2, 4, 8, 16, 32 }, 11u, 9u, 48u, 13u, 0, 2)
#define STEP1(in) net_fstep(&S.s[1], (in), 1, 1, newton1, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 1u, 1u, 1u, 0u, 1, 0)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    float s, c, u = Y.off;
    if (Y.run) {
        X.ph += Y.dp;
        X.ph -= (float)(int)X.ph;
        dsp_sincos(DSP_PI * (X.ph < 0.5f ? 2.0f * X.ph : 2.0f - 2.0f * X.ph), &s, &c);
        u += Y.amp * c;
        X.lamp += Y.a * (cmax(u, 0.0f) - X.lamp);                   /* the filament */
        X.ldr += (X.lamp > X.ldr ? 0.12f : 0.035f) * (X.lamp - X.ldr);     /* about 12 ms towards the light, 40 ms back */
    } else {
        X.lamp = X.ldr = u;
    }
    if (!(X.ldr >= 0.0f && X.ldr < 9.0f) || !(X.ph >= 0.0f && X.ph <= 1.0f)) {
        X.lamp = X.ldr = Y.off;
        X.ph = 0.0f;
    }
    float at[4][4], by[4][4];
    const float w1 = 1.0f / (float)n;
    for (int j = 0; j < 4; j++)
        at[j][0] = X.y[j], at[j][1] = X.p[j], at[j][2] = X.a[j], at[j][3] = X.n[j];
    light(X.ldr);
    for (int j = 0; j < 4; j++)
        by[j][0] = (X.y[j] - at[j][0]) * w1, by[j][1] = (X.p[j] - at[j][1]) * w1, by[j][2] = (X.a[j] - at[j][2]) * w1, by[j][3] = (X.n[j] - at[j][3]) * w1;
    for (int i = 0; i < n; i++) {
        float d = STEP0(clampf(x[i], -4.0f, 4.0f)), v = d;
#pragma GCC unroll 4
        for (int j = 0; j < 4; j++) {
            float *m = at[j], y = m[0] += by[j][0], p = m[1] += by[j][1], g = Y.g[j];
            m[2] += by[j][2];
            m[3] += by[j][3];
            if (j) {                                                /* the splitter before: v + TT ln(I / IQ) = its base, I = IQ + e v + b; w = I / (e TT), one step from the last sample's logarithm */
                float b = y * g * p * X.q[j], x_ = v * (1.0f / TT) + (IQ + b) * m[2], w = cmax(x_ - X.l[j], 0.02f);
                w = cmax(w * (1.0f + x_ + m[3] - CLN2 * clog2(w)) / (w + 1.0f), 1e-3f);
                X.l[j] = x_ - w;
                v -= TT * X.l[j];
            }
            float c = cmin(Y.k[j] * v, Y.top - v), o = (v * y - g * (c + X.q[j])) * p;      /* c: the collector, upside down; it cannot go below the emitter */
            X.q[j] += 2.0f * Y.t[j] * (o - v) * y;                  /* the current into the capacitor comes from the emitter through the photoresistor and passes the transistor: the collector does not feel it */
            v = o;
        }
        x[i] = (Y.mix * d + Y.wet * 0.997f * v);
    }
}

static void run_low(float *x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = STEP1(x[i]);
}
