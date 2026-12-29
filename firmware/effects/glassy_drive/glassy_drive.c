/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Glassy Drive. Our own code.
 *
 * Circuit and part values: blues_parts.h is generated from it. Solver: ../sdk/net.h.
 * Knobs (DSP index order): Drive, Tone, Level 0..100; Bass 0..100 (0 = as built: the bass boost's resistor);
 * then part values, 0 = as the version has it: Diodes (1 silicon, 2 germanium, 3 red LED, 4 Schottky, 5 none, 6 two silicon in series),
 * In nF (C2), Low 1 nF (C3), Gain 1 (R7, ohm), Gain 2 (R18, ohm), Mid nF (C9, into the second stage), Cut pF (C10), Tone nF (C15 and C16),
 * Treble nF (C18), Supply V.
 *
 * Five circuits in a row, cut where the next one hardly loads the one before (the first stage gets a stand-in for what it feeds):
 *   a   discrete op-amp 1: JFET pair (always in saturation), PNP; feedback with the Drive pot
 *   m   fixed tone stack with the diodes, up to the second pair's gate
 *   b   discrete op-amp 2, with a stand-in for the tone control
 *   t   tone control and volume pot, linear;  z  bass boost (op-amp with a simulated inductor), linear; its op-amp's limits are a plain clamp
 * The input buffer and its two coupling capacitors are one-pole high-passes.
 * Node voltages count from the supply VA: "ground" there is node 0's neighbour at -VA. Units: V, mA, kOhm, uF, ms. */
#include "glassy_drive_parts.h"
#define BLUES_OUT 1.0f
#define OS_LOG2 1                                                   /* the frame's rate, 2x; A4, B4: run the first two circuits, the third one at 4x (1: less aliasing, 45 % CPU instead of 33) */
#ifndef A4
#define A4 0
#endif
#ifndef B4
#define B4 0
#endif
#define NK 15
enum { P_DRV, P_TONE, P_VOL, P_VER, P_BASS, P_DIO, P_C2, P_C3, P_R7, P_R18, P_C9, P_C10, P_CT, P_C18, P_VCC };

#define NET_N 10
#define NET_M 6
#define NET_P 4
#ifdef FAST                                                          /* the newer solver (net_cur.h); without it the module is the one in images r4-R to r5-D, byte for byte */
#pragma GCC optimize("no-schedule-insns")
#define NET_CUR
#define NET_MODAL
#define NET_RESCUE
#define CSLOW 8
#define NET_CALL INL
#include "../sdk/kit.h"
#define CK newton4
#define CP 4
#define CTYPE { CF, CF, CJ, CJ }
#define CMASK { { 3, 3, 3, 3 }, { 3, 3, 2, 2 }, { 0, 3, 3, 3 }, { 0, 3, 3, 3 } }
#define CIDLE 1
#include "../sdk/net_cur.h"
#define CK newton1
#define CP 1
#define CTYPE { CA }
#define CMASK { { 3 } }
#include "../sdk/net_cur.h"
#define PORTS4 3
#define PORTS1 1
#define ROWS(...) (const uint32_t[]){ __VA_ARGS__ }                 /* which matrix entries are not always zero, found with random knobs */
#define STEP_A(x) net_fstep(&S.a, x, 4, 4, newton4, ROWS(15, 0, 15, 15), ROWS(14, 14, 14, 14), ROWS(1, 2, 4, 8), 2, 0, 15, 14, 0, 1)
#define STEP_M(x) net_fstep(&S.m, x, 6, 1, newton1, ROWS(63), ROWS(1, 1, 1, 1, 1, 1), ROWS(1, 2, 4, 8, 16, 32), 1, 63, 63, 1, 1, 0)
#define STEP_B(x) net_fstep(&S.b, x, 6, 4, newton4, ROWS(63, 0, 63, 63), ROWS(14, 14, 14, 14, 14, 14), ROWS(1, 2, 4, 8, 16, 32), 2, 0, 63, 14, 0, 1)
#define STEP_T(x) net_fstep(&S.t, x, 5, 0, 0, ROWS(0), ROWS(0, 0, 0, 0, 0), ROWS(31, 31, 31, 31, 31), 0, 31, 31, 0, 1, 0)
#define STEP_Z(x) net_fstep(&S.z, x, 4, 0, 0, ROWS(0), ROWS(0, 0, 0, 0), ROWS(7, 6, 6, 15), 0, 15, 7, 0, 1, 0)
#else
#define PORTS4 newton4
#define PORTS1 newton1
#define STEP_A(x) net_step(&S.a, x, 4, 4, newton4)
#define STEP_M(x) net_step(&S.m, x, 6, 1, newton1)
#define STEP_B(x) net_step(&S.b, x, 6, 4, newton4)
#define STEP_T(x) net_step(&S.t, x, 5, 0, 0)
#define STEP_Z(x) net_step(&S.z, x, 4, 0, 0)
#include "../sdk/net.h"
#define CK newton4
#define CP 4
#define CTYPE { CF, CF, CJ, CJ }                                   /* the pair: feedback side first, input side; the PNP */
#define CZERO { { 0, 0, 0, 0 }, { 0, 0, 1, 1 }, { 1, 0, 0, 0 }, { 1, 0, 0, 0 } }
#define CIDLE
#include "../sdk/net_newton.h"
#define CK newton1
#define CP 1
#define CTYPE { CA }
#include "../sdk/net_newton.h"
#endif

static struct { net_t a, m, b, t, z; float h1[3], h2[3], lim, up[2 * HB_N2 + 2], dn[2 * HB_N2 + 2], y[256]; int ver; } S;
__attribute__((used)) const uint16_t blues_layout[4] = { sizeof(S), offsetof(__typeof__(S), b.x), 6, OS_LOG2 + B4 };

static void design(const float *p, int full);
static void run(float *x, int n);
#include "../sdk/pedal.h"

static const float dio[7][2] = { { 0, 1 }, { D_IS, D_N }, { 2.0e-4f, 1.30f }, { 1.2e-15f, 2.0f }, { 1.0e-3f, 1.05f }, { 1e-30f, 1.0f }, { D_IS, 2.0f * D_N } };

static void highpass(float *h, float gr)                            /* gr: 2 C R / T */
{
    h[0] = gr / (1.0f + gr);
    h[1] = 2.0f / gr;
}

INL float hp(float *h, float x)
{
    float y = h[0] * (x - h[2]);
    h[2] = MA(h[1], y, h[2]);
    return y;
}

/* The rest voltages of a discrete op-amp, within some mV: feedback holds its output at half the supply. */
static void guess(float *v, float va)
{
    float o = 0.5f * va, eb = CVT * CLN2 * (clog2(o * (1.0f / 2.2f)) - (float)clog2d((double)SI_IS)), i1 = eb * (1.0f / 2.2f) - o * (1.0f / 2.2f / BP);
    float i2 = (o + 0.35f) * (1.0f / 4.7f) - i1;
    v[1] = VTO + fsqrt(cmax(i1, 0.01f) * (1.0f / BETA));
    v[0] = VTO + fsqrt(cmax(i2, 0.01f) * (1.0f / BETA));
    v[2] = eb;
    v[3] = eb - o;
}

static void design(const float *p, int full)
{
    int ver = pick(p[P_VER], N_VER), d = pick(p[P_DIO], 7);
    float r[M_N], va = 9.0f;
    for (int i = 0; i < M_N; i++)
        r[i] = blues_parts[ver][i];
    popt(p[P_C2], 0.1f, 10000.0f, 1e-3f, &r[M_C2]);
    popt(p[P_C3], 0.1f, 10000.0f, 1e-3f, &r[M_C3]);
    popt(p[P_R7], 100.0f, 100000.0f, 1e-3f, &r[M_R7]);
    popt(p[P_R18], 100.0f, 10000.0f, 1e-3f, &r[M_R18]);
    popt(p[P_C9], 0.1f, 10000.0f, 1e-3f, &r[M_C9]);
    popt(p[P_C10], 1.0f, 1000.0f, 1e-6f, &r[M_C10]);
    popt(p[P_CT], 0.1f, 1000.0f, 1e-3f, &r[M_C15]);
    popt(p[P_CT], 0.1f, 1000.0f, 1e-3f, &r[M_C16]);
    popt(p[P_C18], 0.1f, 1000.0f, 1e-3f, &r[M_C18]);
    popt(p[P_VCC], 5.0f, 18.0f, 1.0f, &va);
    va -= VDROP;
    if (d == 0)
        d = r[M_ND] > 0.0f ? 6 : 5;
    if (ver != S.ver) {                                             /* start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    const double g0 = 2.0 * 88.2, ga = A4 ? 2.0 * g0 : g0, gb = B4 ? 2.0 * g0 : g0;     /* 2 / T */
    const float drv = r[M_PD] * taper_log(p[P_DRV]);
    highpass(S.h1, 0.047f * 176.4f * 1010.0f);
    highpass(S.h2, r[M_C2] * 176.4f * 220.0f);
    if (full)
        S.h1[2] = S.h2[2] = 0.0f;
    S.lim = 0.5f * va - 1.2f;

    float v[4];
    guess(v, va);
    enum { G2 = 1, SS, B, O, G3, F, X, Y };
    net_begin(ga, 7);
    net_in(G2, 0.97f, -0.5f * va);
    net_jsat(0, G3, SS, BETA, VTO);
    net_jsat(B, G2, SS, BETA, VTO);
    net_rail(SS, -va, 4.7f);
    net_res(B, 0, 2.2f);
    net_bjt(-1, O, B, 0, SI_IS, BP, SI_BR);
    net_rail(O, -va, 2.2f);
    net_cap(B, O, r[M_C5]);
    net_cap(G3, O, r[M_C4]);
    net_res(G3, O, r[M_R8] + drv);
    net_cap(G3, F, r[M_C3]);
    net_rail(F, -va, r[M_R7]);
    net_cap(O, X, r[M_C12] > 0.0f ? r[M_C12] : r[M_C8]);       /* what the tone stack takes */
    net_rail(X, -va, r[M_R12] + r[M_R7B] + r[M_R14]);
    net_finish(&S.a, PORTS4, O, 1.0f, full, v);

    enum { I = 1, MX, MZ, MY, M6, MG };
    net_begin(ga, 6);
    net_in(I, 1.0f, 0.0f);
    net_res(I, MX, r[M_R12]);
    net_cap(I, MX, r[M_C12]);
    net_cap(MX, MZ, r[M_C8]);
    net_res(MX, MZ, r[M_R8B]);
    net_cap(MX, MY, r[M_C7]);
    net_res(MX, MY, r[M_R7B]);
    net_res(MY, MZ, r[M_R13]);
    net_cap(MY, MZ, r[M_C13B]);
    net_res(MZ, 0, r[M_R14]);
    net_cap(I, M6, r[M_C6]);
    net_res(M6, MY, r[M_R11]);
    net_dio(CA, MY, 0, dio[d][0], dio[d][1]);
    net_cap(MY, MG, r[M_C9]);
    net_res(MG, 0, r[M_R15]);
    net_finish(&S.m, PORTS1, MG, 1.0f, full, 0);

    net_begin(gb, 8);
    net_in(G2, 1.0f, -0.5f * va);
    net_jsat(0, G3, SS, BETA, VTO);
    net_jsat(B, G2, SS, BETA, VTO);
    net_rail(SS, -va, 4.7f);
    net_res(B, 0, 2.2f);
    net_bjt(-1, O, B, 0, SI_IS, BP, SI_BR);
    net_rail(O, -va, 2.2f);
    net_cap(B, O, r[M_CM2]);
    net_cap(G3, O, r[M_C10]);
    net_res(G3, O, r[M_R19] + drv);
    net_cap(G3, F, r[M_C11]);
    net_rail(F, -va, r[M_R18]);
    net_res(O, X, r[M_R22]);                                        /* what the tone control takes: it decides where this stage clips */
    net_cap(O, X, r[M_C13]);
    net_cap(X, 0, r[M_C14]);
    net_cap(X, Y, r[M_C15] * r[M_C16] / (r[M_C15] + r[M_C16]));
    net_rail(Y, -va, 9.5f);
    net_finish(&S.b, PORTS4, O, 1.0f, full, v);

    enum { ZI = 1, T0, T1, T3, TW, VW, IP };
    const float tone = clampf(p[P_TONE], 0.0f, 100.0f) * 0.01f, vol = taper_log(p[P_VOL]);
    net_begin(g0, 7);
    net_in(ZI, 1.0f, 0.0f);
    net_res(ZI, T1, r[M_R22]);
    net_cap(ZI, T1, r[M_C13]);
    net_cap(T1, 0, r[M_C14]);
    net_cap(T1, T3, r[M_C15]);
    net_res(T3, TW, pot(10.0f * (1.0f - tone)));
    net_res(TW, T0, pot(10.0f * tone));
    net_cap(T0, 0, r[M_C16]);
    net_res(TW, VW, pot(100.0f * (1.0f - vol)));
    net_res(VW, 0, pot(100.0f * vol));
    net_cap(VW, IP, 0.047f);
    net_res(IP, 0, 470.0f);
    net_finish(&S.t, 0, IP, 1.0f, full, 0);

    const float re = 0.02585f * 10.0f / (0.5f * va - 0.6f);         /* emitter resistance of the simulated inductor's transistor */
    enum { IM = 2, ZO, K, B8, E1, E8, B9 };
    net_begin(g0, 8);
    net_in(ZI, 1.0f, 0.0f);
    net_opamp(ZI, IM, ZO);
    net_cap(IM, ZO, r[M_C18]);
    net_res(IM, ZO, r[M_R24] + 0.25f * clampf(p[P_BASS], 0.0f, 100.0f));
    net_cap(IM, K, 0.056f);
    net_cap(K, B8, 0.056f);
    net_res(B8, 0, 470.0f);
    net_opamp(B8, E1, E1);
    net_res(E1, E8, re);
    net_res(B8, E8, BN * re);
    net_res(K, E8, 1.2f);
    net_res(E8, 0, 10.0f);
    net_cap(ZO, B9, 1.0f);
    net_res(B9, 0, 97.0f);
    net_finish(&S.z, 0, ZO, 0.99f, full, 0);
    if (full)
        for (int i = 0; i < 2 * HB_N2 + 2; i++)
            S.dn[i] = S.up[i] = 0.0f;
}

static __attribute__((noinline)) void run_first(float *x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = STEP_M(STEP_A(x[i]));
}

static __attribute__((noinline)) void run_second(float *x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = STEP_B(x[i]);
}

static void run(float *x, int n)
{
#ifdef FAST
    net_left = 300; net_extra = NET_EXTRA;
#endif
    float *y = S.y;
    for (int i = 0; i < n; i++)
        x[i] = hp(S.h2, hp(S.h1, x[i]));
    if (!A4)
        run_first(x, n);
    for (int i = 0; i < n; i++)
        y[i] = x[i];
    if (A4 || B4)
        up2(S.up, hb_coef2, HB_N2, y, n);
    if (A4)
        run_first(y, 2 * n);
    run_second(y, A4 || B4 ? 2 * n : n);
    if (A4 || B4)
        down2(S.dn, hb_coef2, HB_N2, y, n);
    for (int i = 0; i < n; i++)
        x[i] = BLUES_OUT * clampf(STEP_Z(STEP_T(y[i])), -S.lim, S.lim);
}
