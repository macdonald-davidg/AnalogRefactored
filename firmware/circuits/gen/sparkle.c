/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Sparkle: written by firmware/circuits/kit.py from specs/sparkle.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R117, M_R118, M_R119, M_R120, M_R121, M_R122, M_R123, M_R124, M_R125, M_RN, M_R126, M_R127, M_R128, M_R129, M_R130, M_R140, M_R142, M_C113, M_C114, M_C115, M_C116, M_C120, M_C121, M_C124, M_C108, M_PT, M_ND, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 20.0f, 20.0f, 10.0f, 10.0f, 270.0f, 2200.0f, 4.7f, 10.0f, 39.0f, 10.0f, 91.0f, 91.0f, 68.0f, 33.0f, 33.0f, 220.0f, 0.47f, 0.0022f, 0.0022f, 0.1f, 1.0f, 0.047f, 0.01f, 0.022f, 1.0f, 100.0f, 1.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 10
enum { P_TUNE, P_MIX, P_LEVEL, P_HARM, P_GIRTH, P_OVER, P_K_ND, P_K_C115, P_K_C113, P_K_C120 };
#define NET_N 16
#define NET_M 4
#define NET_P 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_TIGHT 1
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CJ }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[2]; int ver; } S;
static struct { float v, c, h; } X;                              /* the leveler's hold capacitor, its output capacitor, coupling */
static struct { float mix, girth, in, lv, up, dn, kc; } Y;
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
    popt(p[P_K_C115], 1.0f, 1000.0f, 0.001f, &r[M_C115]);
    popt(p[P_K_C113], 0.5f, 22.0f, 0.001f, &r[M_C113]);
    popt(p[P_K_C113], 0.5f, 22.0f, 0.001f, &r[M_C114]);
    popt(p[P_K_C120], 2.0f, 220.0f, 0.001f, &r[M_C120]);
    popt(p[P_K_C120], 2.0f, 220.0f, 0.001f, &r[M_C121]);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.0f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VL = 0.0f - 15.0f;

    /* 1: high-pass, diode, their sum | nodes 1 IN 2 a 3 p 4 o 5 m 6 k 7 j 8 n 9 h 10 g 11 q 12 r 13 s */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 13);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C113]);
    net_cap(2, 3, r[M_C114]);
    net_res(2, 4, pot((r[M_R117] + (r[M_PT] * k_alog((100.0f - p[P_TUNE]))))));
    net_res(3, 0, pot((r[M_R118] + (r[M_PT] * k_alog((100.0f - p[P_TUNE]))))));
    net_res(5, 0, r[M_R119]);
    net_res(5, 4, r[M_R120]);
    net_opamp(3, 5, 4);
    net_res(4, 6, r[M_R121]);
    net_cap(4, 6, r[M_C115]);
    net_rail(6, v_VL, r[M_R122]);
    net_dio(CJ, 7, 6, d_ND[0], d_ND[1]);
    net_res(8, 7, r[M_R123]);
    net_res(8, 9, r[M_R124]);
    net_opamp(0, 8, 9);
    net_cap(9, 10, r[M_C116]);
    net_res(10, 11, pot(((r[M_R125] * k_ifgt(p[P_HARM], 0.5f, 0.0001f, 1.0f)) + r[M_RN])));
    net_res(11, 0, r[M_RN]);
    net_res(4, 12, r[M_RN]);
    net_res(12, 13, r[M_RN]);
    net_opamp(11, 12, 13);
    net_finish(&S.s[0], 1, 13, 1.0f, full, 0);

    /* 2: low-pass for the leveler | nodes 1 IN 2 a 3 b 4 p */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 4);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R126]);
    net_cap(2, 3, r[M_C120]);
    net_res(2, 4, r[M_R127]);
    net_cap(4, 0, r[M_C121]);
    net_opamp(4, 3, 3);
    net_finish(&S.s[1], 0, 3, 1.0f, full, 0);
    const float fs = 44.1f * (1 << OS_LOG2);
    Y.mix = 0.909f * k_alog(p[P_MIX]);
    Y.lv = 0.02f * p[P_LEVEL];
    Y.girth = 0.909f * 5.17f * k_lin(p[P_GIRTH]);
    Y.in = k_alog(p[P_OVER]) * 0.01204f * 19.2f / r[M_R129] * r[M_R130];      /* the dividers in front of the LM13700, its transconductance a mA, its load */
    Y.up = 1.0f / (fs * r[M_R140] * (1.0f / 1.1f) * r[M_C108]);
    Y.dn = 1.0f / (fs * r[M_R142] * r[M_C108]);
    Y.kc = 1.0f / (0.5f + fs * r[M_R130] * r[M_C124]);
    if (full) {
        X.v = 22.0f;
        X.c = X.h = 0.0f;
    }
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 4, 1, newton0, (const uint32_t[]){ 7 }, \
                         (const uint32_t[]){ 0, 0, 1, 1 }, \
                         (const uint32_t[]){ 3, 3, 7, 8 }, 1u, 7u, 11u, 1u, 1, 0)
#define STEP1(in) net_fstep(&S.s[1], (in), 2, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0 }, \
                         (const uint32_t[]){ 3, 3 }, 0u, 3u, 3u, 0u, 1, 0)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.v >= 0.0f && X.v < 99.0f) || !(X.c > -999.0f && X.c < 999.0f)) {
        X.v = 22.0f;
        X.c = X.h = 0.0f;
    }
    for (int i = 0; i < n; i++) {
        float u = x[i], y = MA(-Y.mix, STEP0(u), u);
        X.c = MA(Y.kc, STEP1(u) * Y.in * cmax(X.v - 1.2f, 0.0f) - X.c, X.c);
        float a = __builtin_fabsf(X.c);
        X.v = clampf(MA(Y.up, 22.0f - X.v, X.v) - Y.dn * X.v * clampf((a - 1.0f) * 30.0f, 0.0f, 1.0f), 0.0f, 22.0f);
        x[i] = Y.lv * MA(-Y.girth, X.c, y);
    }
}
