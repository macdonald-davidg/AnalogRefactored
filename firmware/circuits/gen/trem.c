/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Trem: written by firmware/circuits/kit.py from specs/trem.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R10, M_R12, M_R14, M_R15, M_C1, M_C2, M_C3, M_C5, M_C7, M_PR, M_PV, M_PY, M_RL, M_TOFF, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1.0f, 1000.0f, 1.0f, 47.0f, 47.0f, 1.0f, 220.0f, 2.7f, 1.0f, 1.0f, 0.047f, 1.0f, 2.2f, 1.0f, 10.0f, 100.0f, 50.0f, 500.0f, 5.0f, 25.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 10
enum { P_RATE, P_DEPTH, P_VOL, P_SYM, P_SPACE, P_SMOOTH, P_K_C7, P_K_RL, P_K_TOFF, P_SUPPLY };
#define NET_N 10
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
static struct { float v, s, led, r, w; int up; } X;                  /* timing capacitor, smoothed, light, resistance, the coupling capacitor */
static struct { float au, ad, hi, lo, as, dep, va, rl, off, rf, tc, il, lim, gs, is; int run; } Y;
static float ldr(float i) { return Y.rl * fexp2(-0.8f * clog2(cmax(i, 0.002f) * 0.1f)); }
static float led_i(float v) { return cmax((v + (Y.va - v) * Y.dep - 1.75f) * Y.gs - Y.is, 0.005f); }        /* behind R15, with R14 beside it */
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 2, OS_LOG2 };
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
    popt(p[P_K_C7], 0.5f, 100.0f, 1.0f, &r[M_C7]);
    popt(p[P_K_RL], 200.0f, 10000.0f, 0.001f, &r[M_RL]);
    popt(p[P_K_TOFF], 5.0f, 200.0f, 1.0f, &r[M_TOFF]);
    popt(p[P_SUPPLY], 7.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float l_il = k_max((((((0.45f * va) - 1.75f) + (((0.55f * va) * (1.0f - k_lin(p[P_DEPTH]))) * 0.5f)) / (r[M_R15] + 0.3f)) - (1.75f / r[M_R14])), 0.005f);
    const float l_rh = (r[M_RL] * k_powm((l_il / 10.0f)));

    /* 1: buffer, first op-amp | nodes 1 IN 2 a 3 b 4 e 5 c 6 m 7 o 8 MID */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R1]);
    net_cap(2, 3, r[M_C1]);
    net_res(3, 0, r[M_R2]);
    net_opamp(3, 4, 4);
    net_cap(4, 5, r[M_C2]);
    net_res(5, 6, r[M_R4]);
    net_res(6, 7, r[M_R5]);
    net_rail(8, 0.0f, 1e-6f);
    net_opsat(0, 6, 7, 8, ((va / 2.0f) - 1.5f));
    net_finish(&S.s[0], 0, 7, 1.0f, full, 0);

    /* 2: output | nodes 1 IN 2 w */
    net_begin(2.0 * 44.1, 2);
    net_in(1, 1.0f, 0.0f);
    net_dio(CA, 1, 0, 1e-30f, 50.0f);
    net_cap(1, 2, r[M_C5]);
    net_res(2, 0, 1000.0f);
    net_finish(&S.s[1], 1, 2, 5.0f, full, 0);
    const float tb = 64.0f / 44.1f, y = k_lin(p[P_SYM]), rr = r[M_PR] * k_alog(100.0f - p[P_RATE]);
    /* each half charges through Rate beside its part of Symmetry */
    float ru = r[M_R12] + 1.0f / (1.0f / (rr + 0.01f) + 1.0f / (r[M_PY] * (1.0f - y) + 1.0f)), rd = r[M_R12] + 1.0f / (1.0f / (rr + 0.01f) + 1.0f / (r[M_PY] * y + 1.0f));
    Y.au = 1.0f - fexp2(-CLOG2E * tb / (ru * r[M_C7]));
    Y.ad = 1.0f - fexp2(-CLOG2E * tb / (rd * r[M_C7]));
    float mid = va * (0.25f + 0.4f * k_lin(p[P_SPACE])), h = 0.17f * va;
    Y.hi = mid + h;
    Y.lo = mid - h;
    Y.as = 1.0f - fexp2(-CLOG2E * tb / (0.5f + 0.5f * clampf(p[P_SMOOTH], 0.0f, 100.0f)));
    Y.dep = 0.5f * (1.0f - k_lin(p[P_DEPTH]));
    Y.va = va;
    Y.gs = 1.0f / (r[M_R15] + 0.3f);
    Y.is = 1.75f / r[M_R14];
    Y.rl = r[M_RL];
    Y.off = 1.0f - fexp2(-CLOG2E * tb / r[M_TOFF]);
    Y.rf = r[M_R6] + r[M_PV] * k_alog(p[P_VOL]);
    Y.tc = 1.0f / (2.0f * 44.1f * (1 << OS_LOG2) * r[M_C3]);
    Y.run = p[P_RATE] > 0.0f;
    Y.il = l_il;
    Y.lim = 0.5f * va - 1.5f;
    if (full) {
        X.v = X.s = mid;
        X.led = l_il;
        X.r = l_rh;
        X.w = 0.0f;
        X.up = 1;
    }
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 2, 1, newton0, (const uint32_t[]){ 3 }, \
                         (const uint32_t[]){ 0, 1 }, \
                         (const uint32_t[]){ 1, 3 }, 1u, 3u, 3u, 1u, 1, 1)
#define STEP1(in) net_fstep(&S.s[1], (in), 1, 1, newton1, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 1u, 1u, 1u, 0u, 1, 0)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (Y.run) {
        X.v += X.up ? Y.au * (Y.va - 0.8f - X.v) : Y.ad * (0.7f - X.v);
        if (X.up ? X.v >= Y.hi : X.v <= Y.lo)
            X.up = !X.up;
        X.s += Y.as * (X.v - X.s);
        float i = led_i(X.s);
        X.led += (i > X.led ? 0.38f : Y.off) * (i - X.led);
    } else {
        X.led = Y.il;
    }
    if (!(X.led >= 0.0f && X.led < 99.0f) || !(X.v > -99.0f && X.v < 99.0f) || !(X.s > -99.0f && X.s < 99.0f)) {
        X.v = X.s = 0.5f * Y.va;
        X.led = Y.il;
    }
    float to = ldr(X.led), k = X.r, dk = (to - k) / (float)n;
    X.r = to;
    for (int j = 0; j < n; j++) {
        k += dk;
        float i = (STEP0(x[j]) - X.w) / (k + Y.tc);                 /* through the capacitor and the photoresistor */
        X.w = MA(2.0f * Y.tc, i, X.w);
        x[j] = clampf(-Y.rf * i, -Y.lim, Y.lim);
    }
}

static void run_low(float *x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = STEP1(x[i]);
}
