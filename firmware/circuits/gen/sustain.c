/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Sustain: written by firmware/circuits/kit.py from specs/sustain.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R3, M_R9, M_R10, M_R11, M_R6, M_R5, M_R4, M_R36, M_R2V, M_R3V, M_R4V, M_R1V, M_R12, M_R14, M_R17, M_R18, M_C2, M_C4, M_C5, M_C13, M_C1V, M_C7, M_C9, M_C8, M_PA, M_PT, M_PS, M_PV, M_H, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 1000.0f, 10.0f, 1.0f, 15.0f, 10.0f, 10.0f, 10.0f, 10.0f, 22.0f, 22.0f, 4.7f, 4.7f, 47.0f, 1000.0f, 47.0f, 1000.0f, 0.022f, 1.0f, 0.0018f, 0.047f, 0.027f, 0.01f, 0.01f, 4.7f, 250.0f, 20.0f, 20.0f, 50.0f, 300.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 10
enum { P_VOL, P_TONE, P_ATT, P_SUS, P_BLEND, P_K_C8, P_K_C7, P_K_C5, P_K_C1V, P_K_C2 };
#define NET_N 10
#define NET_M 2
#define NET_P 2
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
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[5]; int ver; } S;
static struct { float v, y; } X;                                 /* the hold capacitor, the last output */
static struct { float c, up, top, wet, dry; } Y;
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
    popt(p[P_K_C8], 0.5f, 47.0f, 1.0f, &r[M_C8]);
    popt(p[P_K_C7], 1.0f, 100.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_C7], 1.0f, 100.0f, 0.001f, &r[M_C9]);
    popt(p[P_K_C5], 0.1f, 22.0f, 0.001f, &r[M_C5]);
    popt(p[P_K_C1V], 1.0f, 220.0f, 0.001f, &r[M_C1V]);
    popt(p[P_K_C2], 1.0f, 220.0f, 0.001f, &r[M_C2]);
    va -= 0.0f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VS = k_min(((va * (r[M_R3V] + (r[M_PS] * k_lin(p[P_SUS])))) / ((r[M_R3V] + r[M_PS]) + r[M_R4V])), (va - 1.5f));

    /* 1: input | nodes 1 IN 2 a 3 e 4 b 5 v */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 5);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C2]);
    net_res(2, 0, r[M_R3] + r[M_R1]);
    net_opamp(2, 3, 3);
    net_cap(3, 4, r[M_C4]);
    net_res(4, 0, r[M_R9]);
    net_opamp(4, 5, 5);
    net_finish(&S.s[0], 0, 5, 1.0f, full, 0);

    /* 2: behind the amplifier chip | nodes 1 IN 2 m 3 y */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 3);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R9]);
    net_res(2, 3, r[M_R6]);
    net_cap(2, 3, r[M_C5]);
    net_opamp(0, 2, 3);
    net_finish(&S.s[1], 0, 3, 1.0f, full, 0);

    /* 3: detector, one half of the wave; out: its collector current | nodes 1 IN 2 x 3 b 4 c */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 4);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R12]);
    net_cap(2, 3, r[M_C7]);
    net_res(3, 0, r[M_R14]);
    net_dio(CJ, 0, 3, 2.52e-06f, 1.752f);
    net_bjta(1, 4, 3, 0, 2e-11f, r[M_H]);
    net_rail(4, va, 0.001f);
    net_finish(&S.s[2], 2, 4, 1.0f, full, 0);

    /* 4: detector, the other half | nodes 1 IN 2 x 3 b 4 c */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 4);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R17]);
    net_cap(2, 3, r[M_C9]);
    net_res(3, 0, r[M_R18]);
    net_dio(CJ, 0, 3, 2.52e-06f, 1.752f);
    net_bjta(1, 4, 3, 0, 2e-11f, r[M_H]);
    net_rail(4, va, 0.001f);
    net_finish(&S.s[3], 2, 4, 1.0f, full, 0);

    /* 5: Tone, Level | nodes 1 IN 2 p 3 w 4 m 5 k 6 o 7 h 8 z 9 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 9);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R5]);
    net_res(2, 3, pot((r[M_PT] * (1.0f - k_lin(p[P_TONE])))));
    net_res(3, 4, pot((r[M_PT] * k_lin(p[P_TONE]))));
    net_res(3, 5, r[M_R1V]);
    net_cap(5, 0, r[M_C1V]);
    net_res(4, 6, r[M_R4]);
    net_opamp(2, 4, 6);
    net_cap(6, 7, r[M_C13]);
    net_res(7, 8, r[M_R36]);
    net_res(8, 9, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(9, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_finish(&S.s[4], 0, 9, 1.0f, full, 0);
    float ra = r[M_R2V] + r[M_PA] * (1.0f - k_alog(100.0f - p[P_ATT]));
    Y.top = v_VS + 0.0453f * CLN2 * clog2((va - v_VS - 0.4f) / (ra * 2.52e-6f));      /* the diode D6 holds the capacitor there */
    Y.c = 1.0f / (44.1f * (1 << OS_LOG2) * r[M_C8]);
    Y.up = Y.c / ra;
    float m = k_lin(p[P_BLEND]);
    Y.wet = m < 0.5f ? 2.0f * m : 1.0f;
    Y.dry = m < 0.5f ? 1.0f : 2.0f - 2.0f * m;
    if (full) {
        X.v = Y.top;
        X.y = 0.0f;
    }
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 2, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0 }, \
                         (const uint32_t[]){ 1, 3 }, 0u, 3u, 3u, 0u, 1, 0)
#define STEP1(in) net_fstep(&S.s[1], (in), 1, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 1 }, 0u, 1u, 1u, 0u, 1, 0)
#define STEP2(in) net_fstep(&S.s[2], (in), 1, 2, newton0, (const uint32_t[]){ 1, 1 }, \
                         (const uint32_t[]){ 3 }, \
                         (const uint32_t[]){ 1 }, 3u, 1u, 0u, 2u, 0, 0)
#define STEP3(in) net_fstep(&S.s[3], (in), 1, 2, newton0, (const uint32_t[]){ 1, 1 }, \
                         (const uint32_t[]){ 3 }, \
                         (const uint32_t[]){ 1 }, 3u, 1u, 0u, 2u, 0, 0)
#define STEP4(in) net_fstep(&S.s[4], (in), 2, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0 }, \
                         (const uint32_t[]){ 1, 3 }, 0u, 3u, 3u, 0u, 1, 0)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.v >= 0.0f && X.v < 99.0f) || !(X.y > -99.0f && X.y < 99.0f)) {
        X.v = X.y = 0.0f;
        x[0] = 1e30f;                                               /* not a number got in: the frame starts everything again */
    }
    for (int i = 0; i < n; i++) {
        float g = cexp2((X.v + 0.2f - 4.5f) * (62.5f / (5.9f * 6.0206f)));      /* 15 k and 1 k lead a sixteenth of it to the chip */
        float y = clampf(-STEP1(g * STEP0(x[i])), -3.8f, 3.8f);
        float c = -1000.0f * (STEP2(y) + STEP3(-y));                /* what both transistors draw, mA */
        c = cmax(c, 0.0f) * clampf(X.v * 10.0f, 0.0f, 1.0f);
        X.v = clampf(X.v + Y.up * (9.0f - X.v) - Y.c * c, 0.0f, Y.top);
        x[i] = MA(Y.wet, STEP4(y), Y.dry * x[i]);
    }
}
