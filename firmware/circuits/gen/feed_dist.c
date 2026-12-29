/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Feed Dist: written by firmware/circuits/kit.py from specs/feed_dist.py; do not edit. */

#define PW 0.002f
#define N_VER 1
enum { M_R3, M_R4, M_R6, M_R7, M_R10, M_R14, M_C2, M_C3, M_C7, M_R16, M_R15, M_R17, M_R18, M_C6, M_PD, M_C10, M_R22, M_C11, M_R21, M_C12, M_C13, M_R23, M_R24, M_PT, M_C8, M_R20, M_R26, M_C9, M_R19, M_PL, M_ND, M_H, M_N };
static const float parts[N_VER][M_N] = {
    { /* Standard */ 10.0f, 150.0f, 100.0f, 470.0f, 10.0f, 0.022f, 4.7e-05f, 0.047f, 0.1f, 68.0f, 100.0f, 4.7f, 1.0f, 1.0f, 250.0f, 0.47f, 2.2f, 0.01f, 6.8f, 0.1f, 0.022f, 2.2f, 6.8f, 20.0f, 1.0f, 470.0f, 10.0f, 10.0f, 10.0f, 20.0f, 1.0f, 300.0f },
};
#define HB_N 4
static const float hb_coef[8] __attribute__((unused)) = { 0.0406334609f, 0.150505129f, 0.300757056f, 0.460774505f, 0.609524315f, 0.738503841f, 0.84922381f, 0.949742784f };
#define HB_N2 2
static const float hb_coef2[4] __attribute__((unused)) = { 0.0636761356f, 0.236978866f, 0.486229081f, 0.802361914f };
static const float dio[][2] = { { 2.52e-06f, 1.752f }, { 0.0002f, 1.3f }, { 1.2e-15f, 2.0f }, { 0.001f, 1.05f }, { 1e-30f, 50.0f }, { 2.52e-06f, 3.504f }, { 3.31936509e-07f, 2.35f } };
#ifndef OS_LOG2
#define OS_LOG2 1
#endif
#define NK 14
enum { P_TONE, P_VOL, P_DIST, P_OVER, P_PRESS, P_SWELL, P_VIB, P_K_ND, P_K_C3, P_K_R17, P_K_C11, P_K_C12, P_K_C13, P_SUPPLY };
#define NET_N 7
#define NET_M 4
#define NET_P 2
#ifndef NET_WORK
#define NET_WORK 200
#endif
#define NET_MODAL
#define NET_CUR
#define NET_RESCUE
#define CSLOW 8
#define CMAXIT 20
#define COFFMAX 1
#define NET_CALL INL
#include "../../effects/sdk/kit.h"
#define CK newton0
#define CP 2
#define CMASK { { 3, 3 }, { 3, 3 } }
#define CTYPE { CJ, CJ }
#define CIDLE 1
#include "../../effects/sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CMASK { { 3 } }
#define CTYPE { CA }
#include "../../effects/sdk/net_cur.h"
static struct { net_t s[4]; int ver; } S;
static struct { float hp, lp[2], s2, xl, pp, pn, was, vc, ph, env, c1, c2, k1, k2, S, z[2], ho, osc, e1, e2, lfo; } T;
static struct { int up, pd, vco, f, age, tick; } U;
static struct { float swell, vib, ra, rb, a1, a2, b0; int press; } V;
#define TMS (1000.0f / 44100.0f)
__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), s[0].x), 3, OS_LOG2 };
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
    popt(p[P_K_C3], 1.0f, 1000.0f, 0.001f, &r[M_C3]);
    popt(p[P_K_R17], 0.5f, 47.0f, 1.0f, &r[M_R17]);
    popt(p[P_K_C11], 1.0f, 220.0f, 0.001f, &r[M_C11]);
    popt(p[P_K_C12], 1.0f, 470.0f, 0.001f, &r[M_C12]);
    popt(p[P_K_C13], 1.0f, 220.0f, 0.001f, &r[M_C13]);
    popt(p[P_SUPPLY], 5.0f, 18.0f, 1.0f, &va);
    int n_ND = pick(p[P_K_ND], 8);
    const float *d_ND = dio[(n_ND ? n_ND : (int)r[M_ND]) - 1];
    va -= 0.25f;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const float v_VB = va / 2.0f;

    /* 1: mixer and transistor booster | nodes 1 IN 2 a 3 b 4 c 5 e 6 p 7 m */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, 0.0f);
    net_res(1, 2, r[M_R3]);
    net_res(2, 0, r[M_R4]);
    net_cap(2, 3, r[M_C3]);
    net_res(3, 0, r[M_R6]);
    net_bjta(1, 4, 3, 5, 2e-11f, r[M_H]);
    net_res(4, 3, r[M_R7]);
    net_cap(4, 3, r[M_C2]);
    net_res(5, 0, r[M_R14]);
    net_rail(4, va, r[M_R10]);
    net_cap(4, 6, r[M_C7]);
    net_res(6, 7, r[M_R16]);
    net_rail(7, v_VB, r[M_R15]);
    net_bjtc(1, 4, 3, 5, 2e-11f, 5.0f);
    net_finish(&S.s[0], 1, 7, 1.0f, full, 0);

    /* 2: op-amp stage | nodes 1 IN 2 w 3 o 4 VB 5 j 6 k */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, v_VB);
    net_rail(4, v_VB, 1e-6f);
    net_opsat(1, 2, 3, 4, k_max(0.5f * va - 1.2f, 0.5f));
    net_res(3, 5, pot(((r[M_PD] * k_alog(p[P_DIST])) + 0.001f)));
    net_res(5, 2, r[M_R18]);
    net_res(2, 6, r[M_R17]);
    net_cap(6, 0, r[M_C6]);
    net_finish(&S.s[1], 1, 3, 1.0f, full, 0);

    /* 3: diodes, tone | nodes 1 IN 2 a0 3 d 4 s 5 h 6 t 7 w */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 7);
    net_in(1, 1.0f, v_VB);
    net_cap(1, 2, r[M_C10]);
    net_res(2, 3, r[M_R22]);
    net_dio(CA, 3, 0, d_ND[0], d_ND[1]);
    net_cap(3, 0, r[M_C11]);
    net_res(3, 4, r[M_R21]);
    net_cap(4, 0, r[M_C12]);
    net_cap(3, 5, r[M_C13]);
    net_res(5, 6, r[M_R23]);
    net_res(6, 0, r[M_R24]);
    net_res(4, 7, pot(((r[M_PT] * (1.0f - k_lin(p[P_TONE]))) + 0.01f)));
    net_res(7, 6, pot(((r[M_PT] * k_lin(p[P_TONE])) + 0.01f)));
    net_res(7, 0, 390.0f);
    net_finish(&S.s[2], 1, 7, 1.0f, full, 0);

    /* 4: follower, level | nodes 1 IN 2 b 3 e 4 f 5 g 6 v */
    net_begin(2.0 * 44.1 * (1 << OS_LOG2), 6);
    net_in(1, 1.0f, 0.0f);
    net_cap(1, 2, r[M_C8]);
    net_rail(2, v_VB, r[M_R20]);
    net_opamp(2, 3, 3);
    net_res(3, 0, r[M_R26]);
    net_cap(3, 4, r[M_C9]);
    net_res(4, 5, r[M_R19]);
    net_res(5, 6, pot(((r[M_PL] * (1.0f - k_lin(p[P_VOL]))) + 0.001f)));
    net_res(6, 0, pot(((r[M_PL] * k_lin(p[P_VOL])) + 0.001f)));
    net_finish(&S.s[3], 0, 6, 2.0f, full, 0);
    V.press = pick(p[P_PRESS], 3);
    V.swell = TMS / (4700.0f * fexp2(0.06f * (50.0f - p[P_SWELL])));
    V.vib = p[P_VIB] < 1.0f ? 0.0f : 0.0033f * fexp2(0.06f * (p[P_VIB] - 50.0f));
    V.ra = 0.05f + 10.0f * (1.0f - k_lin(p[P_OVER]));        /* the pot of 10k, its wiper to ground */
    V.rb = 0.05f + 10.0f * k_lin(p[P_OVER]);
    if (full) {
        T.hp = T.lp[0] = T.lp[1] = T.s2 = T.xl = T.pp = T.pn = T.was = T.vc = T.ph = T.env = T.c1 = T.c2 = T.k1 = T.k2 = T.S = T.z[0] = T.z[1] = T.ho = T.osc = T.e1 = T.e2 = T.lfo = 0.0f;
        U.up = U.pd = U.vco = U.f = U.age = U.tick = 0;
    }
}
#pragma GCC pop_options

#define STEP0(in) net_fstep(&S.s[0], (in), 3, 2, newton0, (const uint32_t[]){ 7, 7 }, \
                         (const uint32_t[]){ 3, 3, 3 }, \
                         (const uint32_t[]){ 1, 2, 4 }, 3u, 7u, 7u, 3u, 1, 1)
#define STEP1(in) net_fstep(&S.s[1], (in), 1, 1, newton1, (const uint32_t[]){ 1 }, \
                         (const uint32_t[]){ 1 }, \
                         (const uint32_t[]){ 1 }, 1u, 1u, 1u, 1u, 1, 0)
#define STEP2(in) net_fstep(&S.s[2], (in), 4, 1, newton1, (const uint32_t[]){ 15 }, \
                         (const uint32_t[]){ 1, 1, 1, 1 }, \
                         (const uint32_t[]){ 1, 2, 4, 8 }, 1u, 15u, 15u, 1u, 1, 0)
#define STEP3(in) net_fstep(&S.s[3], (in), 2, 0, 0, (const uint32_t[]){ 0 }, \
                         (const uint32_t[]){ 0, 0 }, \
                         (const uint32_t[]){ 1, 3 }, 0u, 3u, 3u, 0u, 1, 0)
/* one sample of the tone: the note in, the tone at R4 out */
static float feed(float x)
{
    T.hp += 0.000227f * (x - T.hp);
    float a = clampf(11.0f * (x - T.hp), -4.2f, 4.2f), h, was = T.was, at = 2.0f;
    T.e1 += (a < 0.0f ? -a : a) > T.e1 ? 0.01f * ((a < 0.0f ? -a : a) - T.e1) : -0.0005f * T.e1;
    T.e2 += 0.00012f * (T.e1 - T.e2);
    U.age = T.e1 < 0.03f || T.e1 > MA(1.6f, T.e2, 0.05f) ? 0 : U.age < 1000000 ? U.age + 1 : U.age;
    T.s2 += 0.0979f * (a - T.s2);                                   /* 22k, 10n */
    /* 330k, 330k, 2.2n, 220p: 693 Hz, sharpness 1.58 */
    h = (T.s2 - 0.68238f * T.lp[0] - T.lp[1]) * 0.96538f;
    float b = MA(0.049386f, h, T.lp[0]), l = MA(0.049386f, b, T.lp[1]);
    T.lp[0] = MA(0.049386f, h, b), T.lp[1] = MA(0.049386f, b, l);
    T.xl += 0.0222f * (l - T.xl);
    float r = MA(0.673f, l - T.xl, T.xl);                           /* what the two holders get */
    T.pp += (r > T.pp ? 0.0224f : 0.00206f) * (r - T.pp), T.pn += (r < T.pn ? 0.0224f : 0.00206f) * (r - T.pn);
    T.was = l;
    if (!U.up && l > T.pp + 0.004f)
        at = clampf((l - T.pp) / (l - was + 1e-9f), 0.0f, 1.0f), at = 1.0f - at;
    int on = V.press == 1 || (V.press == 2 && U.age > 22050), down = U.up && l < T.pn - 0.004f;
    U.tick = on ? (U.tick < 100000 ? U.tick + 1 : U.tick) : 0;
    const int cut = U.tick > 4410;                                  /* the loop is open, the tone is let through */
    /* the loop */
    T.lfo += 6.0f * 6.56f / 44100.0f;
    T.lfo -= T.lfo > 6.0f ? 6.0f : 0.0f;
    float w6 = T.lfo * (1.0f / 3.0f) - 1.0f, sn = 4.0f * w6 * (1.0f - (w6 < 0.0f ? -w6 : w6));
    float t = 0.0f, h1 = 0.0f, h2 = 0.0f;
    for (int e = 0; e < 3; e++) {
        float vn = !cut && U.pd > 0 ? MA(0.0909f, 5.0f - T.vc, T.vc) : !cut && U.pd < 0 ? MA(-0.0909f, T.vc, T.vc) : T.vc, f = MA(V.vib, sn, vn - 1.5f) * (2.0f * 493.7f / 44100.0f), w = 1.0f - t;
        f = clampf(f, 0.0f, 0.5f);
        int k = 0;
        if (at - t < w)
            w = at - t < 0.0f ? 0.0f : at - t, k = 1;
        if (f > 1e-7f && (1.0f - T.ph) < w * f)
            w = (1.0f - T.ph) / f, k = 2;
        t += w, T.ph += f * w, h1 += U.f ? w : 0.0f, h2 += U.vco ? w : 0.0f;
        if (!cut && U.pd)
            T.vc += w * (TMS / 113.7f) * ((U.pd > 0 ? 5.0f : 0.0f) - T.vc);
        if (!k)
            break;
        if (k == 1) {
            U.up = 1, at = 2.0f;
            U.pd += U.pd < 1;
        } else {
            T.ph = 0.0f, U.vco = !U.vco;
            if (U.vco) {
                U.f = !U.f;
                if (U.f)
                    U.pd -= U.pd > -1;
            }
        }
    }
    if (down)
        U.up = 0;
    /* the envelope and the two squares: 10k up to it and 10k on, 10k down; 47n and 22n; 1u; the pot; 10k each into 22n */
    T.env += on ? V.swell * (9.0f - T.env) : -0.00227f * T.env;
    float E = T.env > 0.6f ? T.env - 0.6f : 0.0f, i1, i2;
    if (E == 0.0f && T.S < 1e-6f && T.S > -1e-6f && T.osc < 1e-6f && T.osc > -1e-6f)
        return T.osc = 0.0f;
    const float ga = 1.0f / V.ra + 0.1f, gb = 1.0f / V.rb + 0.1f, q1 = TMS / 0.047f, q2 = TMS / 0.022f;
    float s1 = MA(0.05f, h1, 0.1f * (1.0f - h1)), s2 = MA(0.05f, h2, 0.1f * (1.0f - h2));
    T.c1 = (T.c1 + q1 * (0.05f * h1 * E + ga * T.k1 + 0.1f * T.S)) / (1.0f + q1 * (s1 + ga));
    T.c2 = (T.c2 + q2 * (0.05f * h2 * E + gb * T.k2 + 0.1f * T.S)) / (1.0f + q2 * (s2 + gb));
    i1 = ga * (T.c1 - T.k1) - 0.1f * T.S, i2 = gb * (T.c2 - T.k2) - 0.1f * T.S;
    T.k1 += TMS * i1, T.k2 += TMS * i2;
    T.S = MA(q2, 0.1f * (T.c1 - T.k1 + T.c2 - T.k2), T.S) / (1.0f + 0.3f * q2);
    /* 10k, 10k, 82n to the follower, 1n: 1758 Hz, sharpness 4.53 */
    float in = cut ? T.S : 0.0f;
    h = (in - 0.34655f * T.z[0] - T.z[1]) * 0.95772f;
    b = MA(0.12589f, h, T.z[0]), l = MA(0.12589f, b, T.z[1]);
    T.z[0] = MA(0.12589f, h, b), T.z[1] = MA(0.12589f, b, l);
    T.ho += 0.00646f * (l - T.ho);
    return l - T.ho;
}
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    const int m = 1 << OS_LOG2;
    float *a = &T.hp;
    for (unsigned i = 0; i < sizeof(T) / 4; i++)
        if (!(a[i] > -1e3f && a[i] < 1e3f)) {
            for (unsigned k = 0; k < sizeof(T) / 4; k++)
                a[k] = 0.0f;
            break;
        }
    for (int i = 0; i < n; i += m) {
        float s = 0.0f, o = T.osc, d;
        for (int k = 0; k < m; k++)
            s += x[i + k];
        s = feed(s * (1.0f / (float)m));                             /* it listens all the time, or it would not know the pitch when Press comes */
        T.osc = s, d = (s - o) * (1.0f / (float)m);
        for (int k = 0; k < m; k++) {
            o += d;
            x[i + k] = STEP3(STEP2(STEP1(STEP0(MA(1.0f / 15.0f, o, x[i + k])))));
        }
    }
}
