/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Bass Octave: written by firmware/circuits/kit.py from specs/bass_octave.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R1, M_R2, M_R3, M_R4, M_R5, M_R6, M_R7, M_R8, M_R9, M_R10, M_R11, M_R12, M_R13, M_R14, M_R15, M_R17, M_R18, M_R19, M_R20, M_R21, M_R22, M_R23, M_R24, M_R25, M_R26, M_R27, M_R28, M_R29, M_R30, M_R31, M_C1, M_C2, M_C3, M_C4, M_C5, M_C6, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C13, M_C14, M_C15, M_PS, M_PB, M_PR, M_PV, M_ND, M_H, M_HD, M_LM, M_RW, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 1500.0f, 150.0f, 150.0f, 12.0f, 0.39f, 470.0f, 10.0f, 0.47f, 10.0f, 10.0f, 4.7f, 1500.0f, 12.0f, 2.2f, 0.15f, 2.2f, 220.0f, 220.0f, 82.0f, 2.2f, 22.0f, 3.3f, 47.0f, 6.8f, 47.0f, 6.8f, 150.0f, 1.0f, 1500.0f, 47.0f, 0.1f, 1.0f, 0.1f, 1.0f, 0.1f, 1.0f, 0.047f, 1.0f, 1.0f, 0.1f, 0.01f, 0.01f, 0.0047f, 0.0047f, 0.047f, 10.0f, 10.0f, 10.0f, 100.0f, 1.0f, 400.0f, 100.0f, 1.3f, 0.275f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 15
enum { P_VOL, P_BASS, P_BRASS, P_SENS, P_HARM, P_VOICE, P_K_ND, P_K_C1, P_K_C7, P_K_LM, P_K_C11, P_K_C13, P_K_C12, P_K_H, P_SUPPLY };
#define NET_N 16
#define NET_M 5
#define NET_P 6
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_TAP
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define NET_TIGHT 1
#define NET_CALL static
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 6
#define CMASK { { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 }, { 3, 3, 3, 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ, CJ, CJ, CJ }
#define CIDLE 3
#define CMID 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 3
#define CMASK { { 3, 3, 3 }, { 3, 3, 3 }, { 3, 3, 3 } }
#define CTYPE { CJ, CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton2
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[3]; int ver; } S;
static struct { float uc, v, c, w, hc, hl, v1, c1, w1; int cold, off; } X;
static struct { float dry, wet, ci, gc, gl, g, is, l, zs, zo, gs, ue, rw, wk, ro, i0, gv, bs, bo; } Y;
static float drive(float e, float bz)             /* e: the voltage before a resistance, bz: that resistance in 1/(2 is l) -> the current through it; X.v, w, c follow */
{
    /* all in nVt. w: the voltage across the sides less u, which the current they share leaves on the windings; v: across half the transformer
       b sinh w + w + u = a, u + q sinh u = p sinh w, e^-v cosh w - e^v cosh u = G v + h */
    float a = __builtin_fabsf(e) * Y.l, h = (X.hl - X.hc) * Y.wk * Y.i0, i = 0.0f, v = X.v + clampf(X.v - X.v1, -1.0f, 1.0f), u = X.c + clampf(X.c - X.c1, -1.0f, 1.0f), w = X.w + clampf(X.w - X.w1, -1.0f, 1.0f);      /* start where the last two point */
    for (int k = 0; k < 24; k++) {
        float en = cexp2(-v * CLOG2E), x = cexp2(w * CLOG2E), o = cexp2(u * CLOG2E), m = en * x, d = 1.0f / (m * o), y = d * en * o;      /* one division for three reciprocals */
        float ep = d * x * o, z = 0.5f * (x - y), c = 0.5f * (x + y), b = bz * en, p = Y.ro * en, q = Y.ro * ep;
        y = d * m;
        float t = 0.5f * (o - y), g = 0.5f * (o + y), pc = p * c, bz_ = b * z, pz = p * z, qt = q * t;
        m = MA(b, c, 1.0f);
        o = MA(q, g, 1.0f);
        d = 1.0f / MA(m, o, pc);
        float r = a - bz_ - w - u, s = pz - u - qt, dw = MA(o, r, -s) * d, du = MA(m, s, pc * r) * d;
        s = -qt - pz;
        float wv = MA(o, bz_, -s) * d, uv = MA(m, s, pc * bz_) * d;      /* how w and u follow v */
        float dv = (en * MA(z, dw, c) - ep * MA(t, du, g) - Y.gv * v - h) / (en * (c - z * wv) + ep * MA(t, uv, g) + Y.gv);
        dv = clampf(dv, -2.5f, 2.5f);
        dw = clampf(MA(wv, dv, dw), -2.5f, 2.5f);
        du = clampf(MA(uv, dv, du), -2.5f, 2.5f);
        i = 2.0f * Y.is * en * (z + c * dw - z * dv);               /* through the splitter */
        v += dv;
        w += dw;
        u += du;
        if (__builtin_fabsf(dv) < 0.15f && __builtin_fabsf(dw) < 0.15f && __builtin_fabsf(du) < 0.15f)
            break;
    }
    X.v = v;
    X.c = u;
    X.w = w;
    return e > 0.0f ? i : -i;
}
static float bridge(float u0)
{
    if (X.cold) {
        X.uc = u0;
        X.cold = X.off = 0;
    }
    float o = X.v, w = X.w, c = X.c, i = 0.0f;
    for (int k = 0; k < 2; k++) {                                   /* the splitter's transistor on or off, first as it was on the last sample */
        i = X.off ? drive(Y.ue - X.uc, Y.bo) : drive(u0 - X.uc, Y.bs);
        /* more than it carries: it is off, both its resistors feed the diodes. Off, but the resistors would leave it something to carry: it is on */
        int off = i > (Y.ue - u0) * Y.gs;
        if (off == X.off || k)
            break;
        X.off = off;
        X.v = o;
        X.w = w;
        X.c = c;
    }
    X.v1 = o;
    X.w1 = w;
    X.c1 = c;
    X.uc += i * Y.ci;
    float t = X.v / Y.l;
    t -= Y.rw * (Y.g * t + (X.hl - X.hc) * Y.wk);        /* behind the windings' resistance */
    X.hc = Y.gc * t;
    X.hl += 2.0f * Y.gl * t;
    return 2.0f * t;
}
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 5, OS_LOG2 };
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
    popt(p[P_K_C1], 1.0f, 1000.0f, 0.001f, &r[M_C1]);
    popt(p[P_K_C7], 0.5f, 220.0f, 0.001f, &r[M_C7]);
    popt(p[P_K_LM], 0.05f, 10.0f, 1.0f, &r[M_LM]);
    popt(p[P_K_C11], 0.5f, 220.0f, 0.001f, &r[M_C11]);
    popt(p[P_K_C13], 0.5f, 100.0f, 0.001f, &r[M_C13]);
    popt(p[P_K_C13], 0.5f, 100.0f, 0.001f, &r[M_C14]);
    popt(p[P_K_C12], 0.5f, 220.0f, 0.001f, &r[M_C12]);
    popt(p[P_K_H], 50.0f, 900.0f, 1.0f, &r[M_H]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.0f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VC = va * 0.865f;
    const float l_gb = (1.0f / (r[M_R9] + ((r[M_PB] * k_lin(p[P_BASS])) * (1.0f - k_lin(p[P_BASS])))));
    const float l_gk = (1.0f / (r[M_R10] + k_par(((r[M_PR] * k_lin(p[P_BRASS])) + 0.001f), ((r[M_PR] * (1.0f - k_lin(p[P_BRASS]))) + k_ifgt(p[P_HARM], 0.5f, k_par(r[M_R28], r[M_R20]), r[M_R28])))));

    /* 1: input transistor (its emitter, d: the clean bass), Sensitivity, gain, phase splitter | nodes 1 IN 2 b 3 c 4 e 5 d 6 t 7 g 8 b4 9 c4 10 e4 11 c5 12 e5 13 p 14 n 15 s */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 15);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 0, r[M_R1]);
    net_cap(1, 2, r[M_C1]);
    net_res(2, 0, r[M_R2]);
    net_res(3, 2, r[M_R3]);
    net_rail(3, v_VC, r[M_R4]);
    net_res(4, 0, r[M_R5]);
    net_bjta(1, 3, 2, 4, 2e-11f, r[M_H]);
    net_cap(4, 5, r[M_C2]);
    net_res(5, 0, r[M_PB]);
    net_cap(3, 6, r[M_C3]);
    net_res(6, 7, pot((r[M_PS] * (1.0f - k_lin(p[P_SENS])))));
    net_res(7, 0, pot((r[M_PS] * k_lin(p[P_SENS]))));
    net_cap(7, 8, r[M_C5]);
    net_res(9, 8, r[M_R12]);
    net_rail(9, va, r[M_R13]);
    net_res(10, 0, r[M_R15]);
    net_bjta(1, 9, 8, 10, 2e-11f, r[M_H]);
    net_cap(9, 0, r[M_C7]);
    net_rail(11, va, r[M_R14]);
    net_res(12, 0, r[M_R17]);
    net_bjta(1, 11, 9, 12, 2e-11f, r[M_H]);
    net_res(11, 13, 4700.0f);
    net_res(13, 0, 4700.0f);
    net_res(12, 14, 4700.0f);
    net_res(14, 15, 4700.0f);
    net_opamp(13, 14, 15);
    net_bjtc(1, 11, 9, 12, 2e-11f, 5.0f);
    net_bjtc(1, 3, 2, 4, 2e-11f, 5.0f);
    net_bjtc(1, 9, 8, 10, 2e-11f, 5.0f);
    net_tap = 5;
    net_finish(&S.s[0], 3, 15, 1.0f, full, 0);

    /* 2: follower, two-voice filter | nodes 1 IN 2 b6 3 r 4 md 5 u 6 x7 7 nn 8 c7 9 q7 10 e7 11 J 12 kk */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 12);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C10]);
    net_rail(2, va, r[M_R18]);
    net_res(2, 0, r[M_R19]);
    net_opamp(2, 3, 3);
    net_res(3, 4, pot(k_ifgt(p[P_VOICE], 0.5f, r[M_R22], r[M_R23])));
    net_cap(5, 4, r[M_C13]);
    net_cap(4, 6, r[M_C14]);
    net_res(5, 7, pot(k_ifgt(p[P_VOICE], 0.5f, r[M_R24], r[M_R25])));
    net_res(7, 6, pot(k_ifgt(p[P_VOICE], 0.5f, r[M_R26], r[M_R27])));
    net_cap(7, 3, r[M_C12]);
    net_res(8, 6, r[M_R30]);
    net_rail(8, va, r[M_R31]);
    net_cap(8, 5, r[M_C15]);
    net_bjta(1, 8, 6, 9, 2e-11f, r[M_HD]);
    net_bjta(1, 8, 9, 10, 2e-11f, r[M_HD]);
    net_res(9, 10, 20000.0f);
    net_res(10, 0, r[M_R29]);
    net_res(5, 11, r[M_R28]);
    net_res(2, 11, pot(k_ifgt(p[P_HARM], 0.5f, r[M_R20], 100000000.0f)));
    net_res(11, 12, pot(((r[M_PR] * (1.0f - k_lin(p[P_BRASS]))) + 0.001f)));
    net_res(12, 0, pot(((r[M_PR] * k_lin(p[P_BRASS])) + 0.001f)));
    net_bjtc(1, 8, 6, 9, 2e-11f, 5.0f);
    net_tap = 0;
    net_finish(&S.s[1], 2, 11, 1.0f, full, 0);

    /* 3: mixer, output | nodes 1 IN 2 j 3 b2 4 c2 5 e2 6 e3 7 o 8 out */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 8);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, pot((1.0f / (l_gb + l_gk))));
    net_cap(2, 3, r[M_C4]);
    net_res(4, 3, r[M_R6]);
    net_rail(4, v_VC, r[M_R7]);
    net_res(5, 0, r[M_R8]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_opamp(4, 6, 6);
    net_cap(6, 7, r[M_C6]);
    net_res(7, 8, pot((r[M_PV] * (1.0f - k_alog(p[P_VOL])))));
    net_res(8, 0, pot((r[M_PV] * k_alog(p[P_VOL]))));
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_tap = 0;
    net_finish(&S.s[2], 1, 8, 4.0f, full, 0);
    const float dt = 1.0f / (44.1f * (1 << OS_LOG2));
    float gt = 1.0f / (l_gb + l_gk);
    Y.dry = k_lin(p[P_BASS]) * l_gb * gt;
    Y.wet = k_lin(p[P_BRASS]) * l_gk * gt;
    Y.is = d_ND[0];
    Y.l = 1.0f / (d_ND[1] * CVT);
    Y.ci = dt * (r[M_C8] + r[M_C9]) / (r[M_C8] * r[M_C9]);
    Y.zs = 0.026f + r[M_R13] / r[M_H] + Y.ci;                            /* the emitter's own resistance */
    Y.zo = r[M_R14] + r[M_R17] + Y.ci;
    Y.gs = 1.0f / (r[M_R14] + r[M_R17]);
    Y.ue = (cmax(va - (va - 0.62f) * r[M_R13] / (r[M_R13] + r[M_R15] + r[M_R12] / r[M_H]), 0.7f) - 0.635f) / r[M_R17] * (r[M_R14] + r[M_R17]);      /* STEP0 counts from rest: from there to the splitter's cut-off */
    Y.ro = r[M_RW] * Y.is * Y.l;
    Y.gc = 4.0f * r[M_C11] / dt;                                    /* both halves: four times the capacitor */
    Y.gl = 0.5f * dt / r[M_LM];
    float rl = p[P_HARM] > 0.5f ? 42.0f : 90.0f;
    Y.g = Y.gc + Y.gl + 4.0f / rl;
    Y.rw = 0.5f * r[M_RW];
    Y.wk = 1.0f / (1.0f + Y.g * Y.rw);
    Y.g *= Y.wk;
    Y.i0 = 0.5f / Y.is;
    Y.gv = Y.g / Y.l * Y.i0;
    Y.bs = Y.zs * 2.0f * Y.is * Y.l;
    Y.bo = Y.zo * 2.0f * Y.is * Y.l;
    if (full) {
        X.v = X.c = X.w = X.v1 = X.c1 = X.w1 = X.hc = X.hl = 0.0f;
        X.cold = 1;
    }
}
#pragma GCC pop_options

#define STEP0(in, tap) net_ftap(&S.s[0], (in), (tap), 2u, 17u, 0, 5, 6, newton0, (const uint32_t[]){ 31, 29, 29, 29, 29, 29 }, \
                         (const uint32_t[]){ 63, 17, 63, 63, 63 }, \
                         (const uint32_t[]){ 1, 2, 4, 8, 16 }, 63u, 29u, 0u, 12u, 0, 3)
#define STEP1(in) net_fstep(&S.s[1], (in), 5, 3, newton1, (const uint32_t[]){ 31, 0, 31 }, \
                         (const uint32_t[]){ 7, 7, 7, 7, 7 }, \
                         (const uint32_t[]){ 31, 31, 31, 31, 31 }, 5u, 31u, 31u, 7u, 1, 1)
#define STEP2(in) net_fstep(&S.s[2], (in), 2, 2, newton2, (const uint32_t[]){ 1, 1 }, \
                         (const uint32_t[]){ 3, 3 }, \
                         (const uint32_t[]){ 1, 3 }, 3u, 3u, 3u, 3u, 1, 1)
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.uc > -99.0f && X.uc < 99.0f) || !(X.v > -99.0f && X.v < 99.0f) || !(X.w > -99.0f && X.w < 99.0f) || !(X.c > -99.0f && X.c < 99.0f) || !(X.hc > -1e6f && X.hc < 1e6f) || !(X.hl > -1e6f && X.hl < 1e6f)) {
        X.v = X.c = X.w = X.v1 = X.c1 = X.w1 = X.hc = X.hl = 0.0f;
        X.cold = 1;
    }
    for (int i = 0; i < n; i++) {
        float d, w = bridge(STEP0(x[i], &d));
        w = STEP1(w);
        x[i] = STEP2(Y.dry * d + Y.wet * w);
    }
}
