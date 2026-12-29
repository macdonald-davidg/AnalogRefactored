/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Phase: written by firmware/circuits/kit.py from specs/phase.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R23, M_R24, M_R26, M_R27, M_R28, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_PS, M_PD, M_PV, M_JB, M_JV, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 470.0f, 10.0f, 10.0f, 22.0f, 10.0f, 10.0f, 22.0f, 10.0f, 10.0f, 22.0f, 10.0f, 10.0f, 22.0f, 18.0f, 22.0f, 150.0f, 150.0f, 220.0f, 56.0f, 100.0f, 510.0f, 3900.0f, 150.0f, 470.0f, 4.7f, 0.01f, 0.047f, 0.047f, 0.047f, 0.047f, 0.047f, 0.047f, 15.0f, 500.0f, 500.0f, 50.0f, 1.09f, -1.796f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 11
enum { P_SPEED, P_DEPTH, P_BIAS, P_VOL, P_REGEN, P_VIBE, P_K_C2, P_K_R15, P_K_R5, P_K_C8, P_SUPPLY };
#define NET_N 6
#define NET_M 1
#define NET_P 1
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
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CJ }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
static struct { float w[4], n, vg, o4, k; int up; } X;        /* the stages' capacitors, the timing capacitor, the gates, the last stage, the last Vov */
static struct { float c, g, b, vt, rg, in, dry, a, s, wn, wb, hi, f, mid; int run; } Y;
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
    popt(p[P_K_C2], 1.0f, 470.0f, 0.001f, &r[M_C2]);
    popt(p[P_K_C2], 1.0f, 470.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C2], 1.0f, 470.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C2], 1.0f, 470.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_R15], 12.0f, 100.0f, 1.0f, &r[M_R15]);
    popt(p[P_K_R15], 12.0f, 100.0f, 1.0f, &r[M_R16]);
    popt(p[P_K_R5], 5.0f, 100.0f, 1.0f, &r[M_R5]);
    popt(p[P_K_R5], 5.0f, 100.0f, 1.0f, &r[M_R8]);
    popt(p[P_K_R5], 5.0f, 100.0f, 1.0f, &r[M_R11]);
    popt(p[P_K_R5], 5.0f, 100.0f, 1.0f, &r[M_R14]);
    popt(p[P_K_C8], 1.0f, 100.0f, 1.0f, &r[M_C8]);
    popt(p[P_SUPPLY], 8.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = 5.1f;
    const float v_VN = (((5.1f * r[M_R27]) / (r[M_R26] + r[M_R27])) + (((0.5f * ((va - 0.8f) + 0.7f)) * r[M_R26]) / (r[M_R26] + r[M_R27])));
    const float v_VW = (5.1f * (0.631f + (0.0008f * (p[P_BIAS] - 50.0f))));
    const float v_VG = ((((((5.1f * r[M_R27]) / (r[M_R26] + r[M_R27])) + (((0.5f * ((va - 0.8f) + 0.7f)) * r[M_R26]) / (r[M_R26] + r[M_R27]))) / r[M_R24]) + ((5.1f * (0.631f + (0.0008f * (p[P_BIAS] - 50.0f)))) / (r[M_R23] + (r[M_PD] * k_lin(p[P_DEPTH]))))) / ((1.0f / r[M_R24]) + (1.0f / (r[M_R23] + (r[M_PD] * k_lin(p[P_DEPTH]))))));
    const float l_rg = k_ifgt(p[P_REGEN], 1.5f, r[M_R15], k_ifgt(p[P_REGEN], 0.5f, r[M_R16], 1000000.0f));
    const float l_wet = r[M_R17] + 0.0f;

    /* 1: input | nodes 1 IN 2 p */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 2);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 0, r[M_R1] + r[M_R2]);
    net_dio(CA, 2, 0, 1e-30f, 50.0f);
    net_finish(&S.s[0], 1, 2, 1.0f, full, 0);

    /* 2: mixer and output; IN is the sum of dry and wet | nodes 1 IN 2 b 3 c 4 VB 5 v 6 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_res(1, 2, 75.0f);
    net_res(2, 3, r[M_R19]);
    net_bjta(-1, 3, 2, 4, 2e-11f, 300.0f);
    net_res(3, 0, r[M_R20]);
    net_cap(3, 5, r[M_C6]);
    net_res(5, 6, pot((r[M_PV] * (1.0f - k_lin(p[P_VOL])))));
    net_res(6, 0, pot(((r[M_PV] * k_lin(p[P_VOL])) + r[M_R21])));
    net_finish(&S.s[1], 1, 6, 0.6f, full, 0);
    if (full) {
        for (int i = 0; i < 4; i++)
            X.w[i] = 0.0f;
        X.o4 = 0.0f;
        X.n = v_VN;
        X.vg = v_VG;
        X.k = v_VG - 5.1f - r[M_JV];
        X.up = 1;
    }
    Y.c = r[M_C2] * (2.0f * 44.1f * (1 << OS_LOG2));
    Y.g = 1.0f / r[M_R5];
    Y.b = r[M_JB];
    Y.vt = r[M_JV];
    Y.rg = r[M_R7] / l_rg;
    Y.in = r[M_R2] / (r[M_R1] + r[M_R2]);
    Y.dry = p[P_VIBE] > 0.5f ? 0.0f : 1.0f;
    float t = r[M_C8] * (r[M_R28] + r[M_PS] * k_alog(100.0f - p[P_SPEED])), rb = r[M_R23] + r[M_PD] * k_lin(p[P_DEPTH]), d = 1.0f / r[M_R24] + 1.0f / rb;
    Y.a = 1.0f - fexp2(-CLOG2E * (64.0f / 44.1f) / t);              /* one block's step towards the op-amp's output */
    Y.s = 1.0f - fexp2(-CLOG2E * (64.0f / 44.1f) * d / r[M_C7]);
    Y.wn = 1.0f / (r[M_R24] * d);
    Y.wb = v_VW / (rb * d);
    Y.hi = va - 0.8f;
    Y.f = r[M_R26] / (r[M_R26] + r[M_R27]);
    Y.mid = v_VN;
    Y.run = p[P_SPEED] > 0.0f;
    (void)l_wet;
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 1, 1, newton0, (const uint32_t[]){ 1 }, \
                         (const uint32_t[]){ 1 }, \
                         (const uint32_t[]){ 1 }, 1u, 1u, 1u, 1u, 1, 0)
#define STEP1(in) net_fstep(&S.s[1], (in), 1, 1, newton1, (const uint32_t[]){ 1 }, \
                         (const uint32_t[]){ 1 }, \
                         (const uint32_t[]){ 1 }, 1u, 1u, 1u, 1u, 1, 0)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (Y.run) {
        const float lo = 0.7f, top = X.up ? Y.hi : lo;
        X.n = MA(Y.a, top - X.n, X.n);
        float th = 5.1f * (1.0f - Y.f) + Y.f * top;
        if (X.up ? X.n >= th : X.n <= th)
            X.up = !X.up;
    } else {
        X.n = Y.mid;
    }
    X.vg = MA(Y.s, Y.wn * X.n + Y.wb - X.vg, X.vg);
    if (!(X.vg > -99.0f && X.vg < 99.0f) || !(X.n > -99.0f && X.n < 99.0f)) {
        X.vg = Y.wn * Y.mid + Y.wb;
        X.n = Y.mid;
    }
    float to = cmax(X.vg - 5.1f - Y.vt, 0.0f), k = X.k, dk = (to - k) / (float)n;
    X.k = to;
    for (int i = 0; i < n; i++) {
        k += dk;
        float in = STEP0(x[i]) * Y.in, v = in, b = Y.c + Y.g + 2.0f * Y.b * k, y = 0.0f;
#pragma GCC unroll 4
        for (int j = 0; j < 4; j++) {
            float c = Y.c * (v - X.w[j]), q = MA(b, b, -4.0f * Y.b * c);
            y = 2.0f * c / (b + fsqrt(cmax(q, 0.0f)));
            if (__builtin_expect(y > k, 0))                         /* beyond the JFET's bend: a constant current */
                y = (c - Y.b * k * k) / (Y.c + Y.g);
            X.w[j] = 2.0f * (v - y) - X.w[j];
            v = j == 1 ? MA(2.0f + Y.rg, y, -v) - Y.rg * X.o4 : 2.0f * y - v;
        }
        X.o4 = v = clampf(v, -3.0f, 3.0f);
        x[i] = STEP1(0.5f * (v + in * Y.dry));
    }
}
