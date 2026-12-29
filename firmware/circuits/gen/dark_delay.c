/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Dark Delay: written by firmware/circuits/kit.py from specs/dark_delay.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R10, M_R11, M_R12, M_R13, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R27, M_R28, M_R29, M_R30, M_R31, M_R32, M_R33, M_C2, M_C3, M_C4, M_C5, M_C12, M_C13, M_C14, M_C19, M_C20, M_C21, M_C22, M_C23, M_C28, M_C29, M_C30, M_C31, M_C32, M_PF, M_PV, M_TMIN, M_TMAX, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 470.0f, 10.0f, 10.0f, 47.0f, 47.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 10.0f, 22.0f, 47.0f, 47.0f, 10.0f, 47.0f, 0.47f, 100.0f, 0.047f, 1.0f, 0.0068f, 0.0001f, 0.0068f, 0.082f, 0.00033f, 0.0022f, 0.033f, 0.001f, 0.039f, 0.00033f, 0.1f, 1.0f, 0.0001f, 0.0068f, 1.0f, 50.0f, 50.0f, 20.0f, 301.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 8
enum { P_TIME, P_ECHO, P_FB, P_K_C12, P_K_C4, P_K_C28, P_K_TMAX, P_SUPPLY };
#define NET_N 10
#define NET_M 5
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
static struct { net_t s[6]; int ver; } S;
#define BUF 16384                                                   /* at 44.1 kHz, 16 bit: the line itself only carries what the filters let through */
static struct { float s[1], fb, d, h; int w; } X;
static struct { float to, wet, fb; } Y;
static int16_t line[BUF];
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
    popt(p[P_K_C12], 0.5f, 47.0f, 0.001f, &r[M_C12]);
    popt(p[P_K_C12], 0.5f, 47.0f, 0.001f, &r[M_C19]);
    popt(p[P_K_C4], 0.5f, 47.0f, 0.001f, &r[M_C4]);
    popt(p[P_K_C4], 0.5f, 47.0f, 0.001f, &r[M_C31]);
    popt(p[P_K_C28], 5.0f, 1000.0f, 0.001f, &r[M_C28]);
    popt(p[P_K_TMAX], 50.0f, 360.0f, 1.0f, &r[M_TMAX]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;
    const float l_ms = (r[M_TMIN] * k_powb((r[M_TMAX] / r[M_TMIN]), (0.01f * p[P_TIME])));

    /* 1: input and pre-emphasis | nodes 1 IN 2 g 3 e 4 a 5 m 6 b 7 o 8 VB */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_rail(8, v_VB, 1e-6f);
    net_cap(1, 2, r[M_C2]);
    net_res(2, 0, r[M_R2]);
    net_opamp(2, 3, 3);
    net_cap(3, 4, r[M_C3]);
    net_res(4, 5, r[M_R5]);
    net_cap(4, 6, r[M_C4]);
    net_res(6, 5, r[M_R4]);
    net_res(5, 7, r[M_R6]);
    net_cap(5, 7, r[M_C5]);
    net_opsat(8, 5, 7, 8, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[0], 0, 7, 1.0f, full, 0);

    /* 2: filter in front of the delay chip | nodes 1 IN 2 a 3 b 4 f 5 c */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R10]);
    net_cap(2, 0, r[M_C12]);
    net_res(2, 3, r[M_R11]);
    net_cap(3, 4, r[M_C13]);
    net_res(3, 5, r[M_R12]);
    net_cap(5, 0, r[M_C14]);
    net_opamp(5, 4, 4);
    net_finish(&S.s[1], 0, 4, 1.0f, full, 0);

    /* 3: filters behind it | nodes 1 IN 2 a 3 b 4 f 5 c 6 d 7 g 8 h */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R20]);
    net_cap(2, 0, r[M_C19]);
    net_res(2, 3, r[M_R21]);
    net_cap(3, 4, r[M_C20]);
    net_res(3, 5, r[M_R22]);
    net_cap(5, 0, r[M_C21]);
    net_opamp(5, 4, 4);
    net_res(4, 6, r[M_R24]);
    net_cap(6, 7, r[M_C22]);
    net_res(6, 8, r[M_R25]);
    net_cap(8, 0, r[M_C23]);
    net_opamp(8, 7, 7);
    net_finish(&S.s[2], 0, 7, 1.0f, full, 0);

    /* 4: feedback coupling | nodes 1 IN 2 y */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 2);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C28]);
    net_res(2, 0, r[M_R27] + 20.0f);
    net_finish(&S.s[3], 0, 2, 1.0f, full, 0);

    /* 5: coupling to the mixer | nodes 1 IN 2 x 3 y */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 3);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, pot((((r[M_PV] * k_lin(p[P_ECHO])) * (1.0f - k_lin(p[P_ECHO]))) + 0.001f)));
    net_cap(2, 3, r[M_C29]);
    net_res(3, 0, r[M_R28]);
    net_finish(&S.s[4], 0, 3, 1.0f, full, 0);

    /* 6: mixer | nodes 1 IN 2 m 3 o 4 b 5 VB 6 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, v_VB);
    net_rail(5, v_VB, 1e-6f);
    net_res(1, 2, r[M_R29]);
    net_res(2, 3, r[M_R31]);
    net_cap(2, 3, r[M_C30]);
    net_cap(2, 4, r[M_C31]);
    net_res(4, 3, r[M_R30]);
    net_cap(3, 6, r[M_C32]);
    net_res(6, 0, r[M_R33]);
    net_opsat(5, 2, 3, 5, k_max(0.5f * va - 1.2f, 0.5f));
    net_finish(&S.s[5], 0, 6, 1.0f, full, 0);
    Y.to = clampf(l_ms * 44.1f, 8.0f, BUF - 8.0f);
    Y.wet = k_lin(p[P_ECHO]) * r[M_R29] / r[M_R28];
    Y.fb = 1.05f * k_alog(p[P_FB]);
    if (full) {
        X.fb = X.h = 0.0f;
        X.d = Y.to;
        for (int i = 0; i < BUF; i++)
            line[i] = 0;
    }
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 4, 1, newton0, (const uint32_t[]){ 15 }, \
                         (const uint32_t[]){ 0, 1, 1, 1 }, \
                         (const uint32_t[]){ 1, 3, 5, 15 }, 1u, 15u, 15u, 1u, 1, 1)
#define STEP1(in) net_fstep(&S.s[1], (in), 3, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0, 0 }, \
                         (const uint32_t[]){ 7, 7, 7 }, 0u, 7u, 7u, 0u, 1, 0)
#define STEP2(in) net_fstep(&S.s[2], (in), 5, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0, 0, 0, 0 }, \
                         (const uint32_t[]){ 7, 7, 7, 31, 31 }, 0u, 31u, 31u, 0u, 1, 0)
#define STEP3(in) net_fstep(&S.s[3], (in), 1, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 0u, 1u, 1u, 0u, 1, 0)
#define STEP4(in) net_fstep(&S.s[4], (in), 1, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 0u, 1u, 1u, 0u, 1, 0)
#define STEP5(in) net_fstep(&S.s[5], (in), 3, 1, newton0, (const uint32_t[]){ 3 }, \
                         (const uint32_t[]){ 1, 1, 1 }, \
                         (const uint32_t[]){ 1, 2, 7 }, 1u, 7u, 7u, 1u, 1, 1)
INL float at(int i) { return (float)line[i & (BUF - 1)] * (4.0f / 32768.0f); }

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.fb > -99.0f && X.fb < 99.0f) || !(X.d > 0.0f && X.d < BUF) || !(X.h > -99.0f && X.h < 99.0f)) {
        X.fb = X.h = 0.0f;
        X.d = Y.to;
    }
    float d = X.d, dd = (Y.to - d) * (0.05f / 64.0f);               /* the clock glides when Delay is turned: the echoes bend */
    for (int i = 0; i < n; i += 2) {
        float dry[2], a = 0.0f;
        d += dd;
        int m = (int)d;
        float f = d - (float)m, y0 = at(X.w - m + 2), y1 = at(X.w - m + 1), y2 = at(X.w - m), y3 = at(X.w - m - 1);
        float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2), q = MA(MA(MA(c3, f, c2), f, c1), f, y1);
        for (int j = 0; j < 2; j++) {
            dry[j] = STEP0(x[i + j]);
            float wet = STEP2(j ? q : 0.5f * (q + X.h));            /* the held output of the chip, one step smoother */
            X.fb = STEP3(wet);
            a = STEP1(MA(-Y.fb, X.fb, dry[j]));
            x[i + j] = STEP5(MA(Y.wet, STEP4(wet), dry[j]));
        }
        X.h = q;
        X.w = (X.w + 1) & (BUF - 1);
        a = 2.0f * ftanh(a * 0.5f);
        line[X.w] = (int16_t)(clampf(a, -3.9f, 3.9f) * (32768.0f / 4.0f));
    }
    X.d = d;
}
