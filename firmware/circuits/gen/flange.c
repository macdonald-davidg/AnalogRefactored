/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Flange: written by firmware/circuits/kit.py from specs/flange.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R15, M_R16, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R27, M_R28, M_R29, M_R30, M_R31, M_R46, M_R47, M_R48, M_R51, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C15, M_C16, M_C17, M_C18, M_C19, M_C20, M_C21, M_C22, M_C23, M_C24, M_CL, M_PS, M_PR, M_RT, M_FL, M_FH, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1.0f, 470.0f, 10.0f, 10.0f, 47.0f, 47.0f, 47.0f, 10.0f, 47.0f, 0.47f, 82.0f, 220.0f, 47.0f, 4.7f, 10.0f, 10.0f, 10.0f, 100.0f, 56.0f, 330.0f, 10.0f, 10.0f, 10.0f, 10.0f, 47.0f, 22.0f, 47.0f, 27.0f, 39.0f, 180.0f, 1.5f, 220.0f, 100.0f, 0.047f, 1.0f, 0.0068f, 0.0001f, 0.0068f, 0.0001f, 1.0f, 0.00022f, 0.047f, 0.012f, 0.00015f, 0.033f, 0.033f, 0.0039f, 0.0082f, 0.00033f, 0.22f, 0.001f, 0.00015f, 0.22f, 0.047f, 0.047f, 16.5f, 250.0f, 50.0f, 30.0f, 40.0f, 500.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 11
enum { P_MAN, P_DEPTH, P_SPEED, P_RES, P_K_R30, P_K_RT, P_K_C3, P_K_CL, P_K_FL, P_K_FH, P_SUPPLY };
#define NET_N 12
#define NET_M 7
#define NET_P 1
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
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
#define CTYPE { CA }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[8]; int ver; } S;
#define BUF 4096
static struct { float s[1], t, u; int up, w; } X;
static struct { float dt, dep, man, lf, wet, k; } Y;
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
    popt(p[P_K_R30], 10.0f, 220.0f, 1.0f, &r[M_R30]);
    popt(p[P_K_RT], 0.1f, 200.0f, 1.0f, &r[M_RT]);
    popt(p[P_K_C3], 0.5f, 47.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_C3], 0.5f, 47.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_CL], 1.0f, 100.0f, 1.0f, &r[M_CL]);
    popt(p[P_K_FL], 15.0f, 400.0f, 1.0f, &r[M_FL]);
    popt(p[P_K_FH], 50.0f, 1200.0f, 1.0f, &r[M_FH]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;
    const float l_rr = ((r[M_R31] + r[M_RT]) + 0.001f);
    const float l_rp = (r[M_PR] * (1.0f - k_alog((100.0f - p[P_RES]))));
    const float l_dl = (512.0f / (r[M_FL] * k_powb((r[M_FH] / r[M_FL]), (((p[P_MAN] * 0.01f) * (1.0f - k_lin(p[P_DEPTH]))) + (0.5f * k_lin(p[P_DEPTH]))))));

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

    /* 2: feed of the limiter; out: minus its current times 47 k | nodes 1 IN 2 a 3 b 4 m 5 o */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R12]);
    net_res(1, 3, r[M_R13]);
    net_cap(3, 2, r[M_C8]);
    net_cap(2, 4, r[M_C9]);
    net_opamp(0, 4, 5);
    net_res(4, 5, r[M_R15]);
    net_finish(&S.s[1], 0, 5, 1.0f, full, 0);

    /* 3: feedback into the limiter, the same way | nodes 1 IN 2 wt 3 q 4 w2 5 k 6 m 7 o */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C22]);
    net_res(2, 0, r[M_R30]);
    net_cap(2, 3, r[M_C23]);
    net_res(3, 4, pot((r[M_PR] * k_alog((100.0f - p[P_RES])))));
    net_res(4, 0, pot(l_rp));
    net_res(4, 5, l_rr);
    net_cap(5, 6, r[M_C24]);
    net_opamp(0, 6, 7);
    net_res(6, 7, r[M_R15]);
    net_finish(&S.s[2], 0, 7, 1.0f, full, 0);

    /* 4: limiter; IN: the two currents, already times -47 k, so it follows | nodes 1 IN 2 m 3 o 4 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 4);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R15]);
    net_opamp(0, 2, 3);
    net_res(2, 3, r[M_R15]);
    net_res(2, 4, r[M_R16]);
    net_dio(CA, 4, 3, 2.52e-06f, 1.752f);
    net_finish(&S.s[3], 1, 3, 1.0f, full, 0);

    /* 5: filter in front of the delay chip | nodes 1 IN 2 a 3 f 4 b 5 z */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R17]);
    net_cap(2, 3, r[M_C10]);
    net_res(2, 4, r[M_R18]);
    net_cap(4, 0, r[M_C11]);
    net_opamp(4, 3, 3);
    net_cap(3, 5, r[M_C12]);
    net_res(5, 0, r[M_R20]);
    net_finish(&S.s[4], 0, 5, 1.0f, full, 0);

    /* 6: filters behind it | nodes 1 IN 2 a 3 b 4 c 5 f 6 d 7 x 8 n 9 m 10 o */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 10);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C15]);
    net_res(2, 0, r[M_R22]);
    net_res(2, 3, r[M_R23]);
    net_cap(3, 0, r[M_C16]);
    net_res(3, 4, r[M_R24]);
    net_cap(4, 5, r[M_C17]);
    net_res(4, 6, r[M_R25]);
    net_cap(6, 0, r[M_C18]);
    net_opamp(6, 5, 5);
    net_cap(5, 7, r[M_C19]);
    net_res(7, 8, r[M_R27]);
    net_cap(8, 0, r[M_C20]);
    net_res(8, 9, r[M_R28]);
    net_res(8, 10, r[M_R29]);
    net_opamp(0, 9, 10);
    net_cap(9, 10, r[M_C21]);
    net_finish(&S.s[5], 0, 10, 1.0f, full, 0);

    /* 7: coupling to the mixer | nodes 1 IN 2 wt 3 q 4 w2 5 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C22]);
    net_res(2, 0, r[M_R30]);
    net_cap(2, 3, r[M_C23]);
    net_res(3, 4, pot((r[M_PR] * k_alog((100.0f - p[P_RES])))));
    net_res(4, 0, pot(l_rp));
    net_res(4, 5, l_rr);
    net_cap(5, 0, r[M_C24]);
    net_finish(&S.s[6], 0, 2, 1.0f, full, 0);

    /* 8: mixer | nodes 1 IN 2 m 3 o 4 b 5 VB 6 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, v_VB);
    net_rail(5, v_VB, 1e-6f);
    net_res(1, 2, r[M_R8]);
    net_res(2, 3, r[M_R10]);
    net_cap(2, 3, r[M_C6]);
    net_cap(2, 4, r[M_C5]);
    net_res(4, 3, r[M_R9]);
    net_cap(3, 6, r[M_C7]);
    net_res(6, 0, r[M_R51]);
    net_opsat(5, 2, 3, 5, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[7], 0, 6, 1.0f, full, 0);
    float a = r[M_R46] / r[M_R48];                                  /* the triangle's height over the comparator's; slope 1 / (R C) */
    Y.dt = p[P_SPEED] > 0.0f ? 1.0f / (a * (r[M_R47] + r[M_PS] * k_alog(100.0f - p[P_SPEED])) * r[M_CL] * 88.2f) : 0.0f;
    Y.dep = k_lin(p[P_DEPTH]);
    Y.man = k_lin(p[P_MAN]) * (1.0f - Y.dep);
    Y.lf = clog2(r[M_FH] / r[M_FL]);
    Y.k = 512.0f * 88.2f / r[M_FL];
    Y.wet = r[M_R8] / r[M_R30];
    if (full) {
        X.t = 0.0f;
        X.up = 1;
        X.u = l_dl * 88.2f;
        for (int i = 0; i < BUF; i++)
            line[i] = 0.0f;
    }
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 4, 1, newton0, (const uint32_t[]){ 15 }, \
                         (const uint32_t[]){ 0, 1, 1, 1 }, \
                         (const uint32_t[]){ 1, 3, 5, 15 }, 1u, 15u, 15u, 1u, 1, 1)
#define STEP1(in) net_fstep(&S.s[1], (in), 2, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0 }, \
                         (const uint32_t[]){ 1, 2 }, 0u, 3u, 3u, 0u, 1, 0)
#define STEP2(in) net_fstep(&S.s[2], (in), 3, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0, 0 }, \
                         (const uint32_t[]){ 1, 2, 4 }, 0u, 7u, 7u, 0u, 1, 0)
#define STEP3(in) net_fstep(&S.s[3], (in), 0, 1, newton1, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, 1u, 0u, 0u, 1u, 1, 0)
#define STEP4(in) net_fstep(&S.s[4], (in), 3, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0, 0 }, \
                         (const uint32_t[]){ 3, 3, 7 }, 0u, 7u, 7u, 0u, 1, 0)
#define STEP5(in) net_fstep(&S.s[5], (in), 7, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0, 0, 0, 0, 0, 0 }, \
                         (const uint32_t[]){ 15, 15, 15, 15, 127, 127, 127 }, 0u, 127u, 127u, 0u, 1, 0)
#define STEP6(in) net_fstep(&S.s[6], (in), 3, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0, 0 }, \
                         (const uint32_t[]){ 1, 2, 4 }, 0u, 7u, 7u, 0u, 1, 0)
#define STEP7(in) net_fstep(&S.s[7], (in), 3, 1, newton0, (const uint32_t[]){ 3 }, \
                         (const uint32_t[]){ 1, 1, 1 }, \
                         (const uint32_t[]){ 1, 2, 7 }, 1u, 7u, 7u, 1u, 1, 1)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.t > -2.0f && X.t < 2.0f) || !(X.u > 0.0f && X.u < BUF)) {
        X.t = 0.0f;
        X.u = 100.0f;
    }
    X.t += X.up ? Y.dt * (float)n : -Y.dt * (float)n;
    if (X.t > 1.0f || X.t < -1.0f) {
        X.up = X.t < 0.0f;
        X.t = clampf(X.t, -1.0f, 1.0f);
    }
    if (Y.dt == 0.0f)
        X.t = 0.0f;
    float to = clampf(Y.k * fexp2(-Y.lf * (Y.man + Y.dep * (0.5f + 0.5f * X.t))), 3.0f, BUF - 4.0f), d = X.u, dd = (to - d) / (float)n;
    X.u = to;
    for (int i = 0; i < n; i++) {
        d += dd;
        int m = (int)d;
        float f = d - (float)m, y0 = line[(X.w - m + 2) & (BUF - 1)], y1 = line[(X.w - m + 1) & (BUF - 1)], y2 = line[(X.w - m) & (BUF - 1)], y3 = line[(X.w - m - 1) & (BUF - 1)];
        float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        float dry = STEP0(x[i]), b = STEP5(MA(MA(MA(c3, f, c2), f, c1), f, y1)), lim = -STEP3(STEP1(dry) + STEP2(b)), a = STEP4(lim);
        a = ftanh(a);
        X.w = (X.w + 1) & (BUF - 1);
        line[X.w] = dsp_finite(a) ? a : 0.0f;
        x[i] = STEP7(MA(Y.wet, STEP6(b), dry));
    }
}
