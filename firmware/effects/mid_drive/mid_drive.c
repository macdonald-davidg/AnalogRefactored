/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Mid Drive. Our own code.
 *
 * Circuit and part values: ts_parts.h is generated from it.
 *
 * Knobs (DSP index order): Drive, Tone, Level 0..100; then the mods.
 *   Diode +, Diode -     1 silicon, 2 germanium, 3 red LED, 4 Schottky, 5 none, 6 two silicon in series
 *   Op-amp               1 JRC4558, 2 MC1458, 3 TL072, 4 NE5532
 *   Gain ohm  R6         4.7k: smaller = more gain, also less bass into the clipper
 *   Bass nF   C3         47: larger = more bass into the clipper
 *   Min k     R7         51: where the Tone knob works; no effect on the OD-1, which has no Tone
 *   Supply V  6..18, 0 = 9 V
 *
 * Model, per oversampled step, trapezoidal rule:
 *   emitter followers (input and output) with the exponential transistor law, their load and coupling capacitor: one
 *            scalar equation each.
 *   clipper  vo' = slew * tanh((v+ - v-) / vl) for the op-amp and the diodes in its feedback loop: two equations in
 *            d = vo - v- and u = (v+ - v-) / vl, solved together; output limited to the swing.
 *   tone     linear, solved exactly, with the second op-amp ideal; its output is limited to the swing.
 * proc compares the live knobs every block. Units: V, mA, kOhm, uF, ms. */
#include <stddef.h>
#include "../sdk/drive.h"
#include "mid_drive_parts.h"

#ifndef TS_OS_LOG2
#define TS_OS_LOG2 2
#endif
#define OS (1 << TS_OS_LOG2)
#define NP 15
#define NMAX 64
#define MAXIT 10
#define LN2 0.693147180559945f

enum { P_DRIVE, P_TONE, P_LEVEL, P_VER, P_DP, P_DN, P_AMP, P_R6, P_C3, P_R7, P_PD, P_C4, P_C5, P_C9, P_VCC };
enum { S_2, S_3, S_4, S_5, S_9, S_6, S_8, S_10, S_11, NS };   /* capacitor states: i = g v - s */

struct follower { float i0, g, gl, ic, gv, igv, vt2, ro, zmax, z; };

static struct {
    float p[NP];
    float s[NS], g[NS];              /* states and 2C/T */
    float hpx, hpy, hp_a, hp_z;
    struct follower q1, q2;
    /* clipper */
    float gf, g3s, i3, k, vl, rail, dkp, dlp, dkn, dln, isd, vmp, vmn, d, u, vo, sl;
    int nd;
    /* tone */
    float g7, i9, gleg, fp, fm, xs, zf;
    /* level */
    float i8, g8s, i10, g10s, r12, pv, rs1, irw, ir12, lev, sign;
    float up[TS_OS_LOG2][2 * HB_N + 2], dn[TS_OS_LOG2][2 * HB_N + 2];
    float x[NMAX * OS];
} S;

__attribute__((used)) const uint16_t ts_layout[4] = { sizeof(S), offsetof(__typeof__(S), s), NS, OS };

INL void popt(float v, float lo, float hi, float scale, float *out)      /* a mod knob; 0 keeps the part */
{
    if (v > 0.0f)
        *out = clampf(v, lo, hi) * scale;
}

static int pick(float v, int hi, float dflt)
{
    int k = (int)(clampf(v, 0.0f, (float)hi) + 0.5f);
    return (k ? k : (int)dflt) - 1;
}

static float log2_up(float x)                    /* an upper bound of log2(x), at most 1 too large */
{
    float l = 1.0f;
    for (; x < 1.0f; x *= 2.0f) l -= 1.0f;
    for (; x > 2.0f; x *= 0.5f) l += 1.0f;
    return l;
}

/* Emitter follower: 10k to ground, load rs + C (g = 2C/T) + ro; rb: the base's bias resistor. */
static void follower_design(struct follower *q, float vcc, float rb, float rs, float g, float ro)
{
    q->i0 = (0.5f * vcc - Q_VBE) / (R_E + rb * (1.0f / Q_BETA));
    q->ic = 1.0f / g;
    q->gl = 1.0f / (rs + ro + q->ic);
    q->g = 1.0f / R_E + q->gl;
    q->vt2 = Q_VT * LN2;
    q->gv = q->g * q->vt2;
    q->igv = 1.0f / q->g;
    q->ro = ro;
    q->zmax = log2_up(1.0f + 40.0f * q->g / q->i0);
    q->z = clampf(q->z, -40.0f, q->zmax);
}

static float tone_taper(float k)                 /* S-shaped pot, 0..1 */
{
    float x = clampf(k, 0.0f, 100.0f) * 0.02f, y = x > 1.0f ? 2.0f - x : x;
    y = (dsp_exp2(5.0f * y) - 1.0f) * (0.5f / 31.0f);
    return x > 1.0f ? 1.0f - y : y;
}

static void design(const float *p, int full)
{
    const float g2 = 2.0f * FS_KHZ * (float)OS;                     /* 2 / T, per ms */
    int ver = (int)(clampf(p[P_VER], 0.0f, (float)(N_VER - 1)) + 0.5f);
    float r[M_N], vcc = 9.0f;
    for (int i = 0; i < M_N; i++)
        r[i] = ts_parts[ver][i];
    popt(p[P_R6], 100.0f, 50000.0f, 1e-3f, &r[M_R6]);
    popt(p[P_C3], 1.0f, 50000.0f, 1e-3f, &r[M_C3]);
    popt(p[P_R7], 1.0f, 1000.0f, 1.0f, &r[M_R7]);
    popt(p[P_PD], 10.0f, 5000.0f, 1.0f, &r[M_PD]);
    popt(p[P_C4], 1.0f, 5000.0f, 1e-6f, &r[M_C4]);
    popt(p[P_C5], 1.0f, 2000.0f, 1e-3f, &r[M_C5]);
    if (r[M_C9] > 0.0f)
        popt(p[P_C9], 1.0f, 2000.0f, 1e-3f, &r[M_C9]);
    popt(p[P_VCC], 6.0f, 18.0f, 1.0f, &vcc);

    float g[NS] = { g2 * r[M_C2], g2 * r[M_C3], g2 * r[M_C4], g2 * r[M_C5], g2 * r[M_C9], g2 * r[M_C6], g2 * r[M_C8],
                    g2 * r[M_C10], g2 * r[M_C11] };
#ifdef SLIM                                                          /* only the clipping stage runs at 4x, everything around it at 2x */
    for (int i = 0; i < NS; i++)
        g[i] *= i == S_3 || i == S_4 ? 1.0f : 0.5f;
#endif
    for (int i = 0; i < NS; i++) {                                  /* a part change keeps the capacitor voltages */
        S.s[i] = full || !(S.g[i] > 0.0f) ? 0.0f : S.s[i] * (g[i] / S.g[i]);
        S.g[i] = g[i];
    }
    /* the transistors' own input resistance: gain * AC load */
    float ro2 = 1.0f / (1.0f / r[M_R13] + 1.0f / R_AMP);
    float rb1 = 1.0f / (1.0f / r[M_R2] + (1.0f / R_E + 1.0f / r[M_R5]) * (1.0f / Q_BETA));
    float rb2 = 1.0f / (1.0f / r[M_R12] + (1.0f / R_E + 1.0f / (r[M_R15] + ro2)) * (1.0f / Q_BETA));
    float c = 2.0f * FS_KHZ * r[M_C1] * (rb1 + r[M_R1]);            /* C1 at the base rate */
    S.hp_a = c / (1.0f + c) * rb1 / (rb1 + r[M_R1]);
    S.hp_z = (c - 1.0f) / (c + 1.0f);
    follower_design(&S.q1, vcc, r[M_R2], 0.0f, g[S_2], r[M_R5]);
    follower_design(&S.q2, vcc, r[M_R12], r[M_R15], g[S_11], ro2);

    int am = pick(p[P_AMP], 4, r[M_AMP]);
    S.k = ts_amps[am][0] / g2;
    S.vl = ts_amps[am][1];
    S.rail = clampf(0.5f * vcc - ts_amps[am][2], 0.2f, 9.0f);
    float t = r[M_LIN] > 0.0f ? clampf(p[P_DRIVE], 0.0f, 100.0f) * 0.01f : taper_log(p[P_DRIVE]);
    S.gf = 1.0f / (r[M_PD] * t + r[M_R7]) + g[S_4];
    S.i3 = 1.0f / g[S_3];
    S.g3s = 1.0f / (r[M_R6] + S.i3);
    int dp = pick(p[P_DP], 6, r[M_DP]), dn = pick(p[P_DN], 6, r[M_DN]);
    S.nd = (dp != 4) + (dn != 4);
    S.dkp = ts_diodes[dp][0];
    S.dlp = ts_diodes[dp][1];
    S.dkn = ts_diodes[dn][0];
    S.dln = ts_diodes[dn][1];
    S.isd = ts_diodes[dp][2] - ts_diodes[dn][2];
    float l2 = log2_up(40.0f * (S.g3s + g[S_4]));                   /* more current than can ever flow */
    S.vmp = clampf((l2 - S.dlp) / S.dkp, 0.0f, 20.0f);
    S.vmn = clampf((l2 - S.dln) / S.dkn, 0.0f, 20.0f);
    S.d = clampf(S.d, -S.vmn, S.vmp);

    /* tone: node a = both inputs of the second op-amp; the pot's halves share the leg's current */
    float tt = tone_taper(p[P_TONE]);
    S.g7 = 1.0f / r[M_R8];
    S.gleg = 0.0f;
    S.i9 = 0.0f;
    if (r[M_C9] > 0.0f) {
        S.i9 = 1.0f / g[S_9];
        S.gleg = 1.0f / (20.0f * tt * (1.0f - tt) + r[M_R11] + S.i9);
    }
    S.fp = (1.0f - tt) * S.gleg;
    S.fm = tt * S.gleg;
    S.xs = 1.0f / (S.g7 + g[S_5] + (r[M_R16] > 0.0f ? 1.0f / r[M_R16] : 0.0f) + S.fp);
    S.zf = 1.0f / (1.0f / r[M_R17] + g[S_6]);

    S.i8 = 1.0f / g[S_8];
    S.g8s = 1.0f / (r[M_R18] + r[M_PV] + S.i8);
    S.r12 = rb2;
    S.i10 = 1.0f / g[S_10];
    S.g10s = 1.0f / (rb2 + S.i10);
    S.ir12 = 1.0f / rb2;
    S.irw = 1.0f / r[M_RW];
    S.pv = r[M_PV];
    S.rs1 = r[M_R18];
    S.sign = r[M_INV] > 0.0f ? -1.0f : 1.0f;
}

/* Level pot: volts at the wiper per mA through the pot, with the load behind it. */
static void set_level(const float *p)
{
    float a = taper_log(p[P_LEVEL]), lo = a * S.pv, hi = (1.0f - a) * S.pv + S.rs1, rs = lo * hi / (lo + hi);
    S.lev = S.sign * lo / (1.0f + rs * (S.irw + S.ir12));
}

static void restart(const float *params)
{
    for (int i = 0; i < NP; i++)
        S.p[i] = params[i];
    design(params, 1);
    set_level(params);
    for (int l = 0; l < TS_OS_LOG2; l++)
        for (int i = 0; i < 2 * HB_N + 2; i++)
            S.up[l][i] = S.dn[l][i] = 0.0f;
    S.hpx = S.hpy = S.d = S.u = S.vo = S.sl = S.q1.z = S.q2.z = 0.0f;
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    restart(params);
}

/* i0 (2^z - 1) + g vt2 z = g x - gl e, z = log2 of the emitter current over its rest value. Out: the voltage on ro. */
static __attribute__((noinline)) void run_follower(struct follower *q, float *state, float *x, int n)
{
    const float i0 = q->i0, g = q->g, gl = q->gl, ic = q->ic, gv = q->gv, igv = q->igv, vt2 = q->vt2, ro = q->ro;
    const float zmax = q->zmax, qi = i0 * LN2;
    const float ir = i0 * 0.999927827f;                         /* fexp2(0): exactly at rest without a signal */
    float s = *state, z = q->z;
    for (int i = 0; i < n; i++) {
        float e = s * ic, hist = gl * e, c = MA(g, x[i], ir - hist);
        for (int it = 0; it < MAXIT; it++) {
            float ep = fexp2(z), dz = (c - MA(gv, z, i0 * ep)) / MA(qi, ep, gv), o = z;
            z = clampf(z + dz, -40.0f, zmax);
            dz = z - o;
            if (dz < 0.05f && dz > -0.05f)
                break;
        }
        float v = MA(-vt2, z, x[i]);
        if (__builtin_expect(z < -20.0f, 0))                    /* cut off: only the resistors are left */
            v = (hist - ir) * igv;
        float il = gl * (v - e);
        s = MA(2.0f, il, s);
        x[i] = il * ro;
    }
    *state = s;
    q->z = z;
}

/* The op-amp with the diodes in its feedback loop. In: the + input; out: the op-amp's output. */
static inline __attribute__((always_inline)) void clip_loop(float *x, int n, const int nd)
{
    const float gf = S.gf, g3s = S.g3s, i3 = S.i3, k = S.k, vl = S.vl, rail = S.rail;
    const float gu = g3s * vl, g4 = 2.0f * S.g[S_4], vmp = S.vmp, vmn = -S.vmn;
    const float dkp = S.dkp, dlp = S.dlp, dkn = -S.dkn, dln = S.dln, isd = S.isd;
    const float qkp = dkp * LN2, qkn = dkn * LN2, gr = gf + g3s;
    float s3 = S.s[S_3], s4 = S.s[S_4], d = S.d, u = S.u, vo = S.vo, sl = S.sl;
#define DIODES(cur, slope)                                                                                             \
    float ap = MA(d, dkp, dlp), an = MA(d, dkn, dln);                                                                  \
    if (nd < 2) {                                                                                                      \
        ap = ap < -120.0f ? -120.0f : ap;                                                                              \
        an = an < -120.0f ? -120.0f : an;                                                                              \
    }                                                                                                                  \
    float ep = nd ? fexp2(ap) : 0.0f, en = nd ? fexp2(an) : 0.0f, cur = ep - en - isd;                                 \
    float slope = MA(ep, qkp, -en * qkn);
    for (int i = 0; i < n; i++) {
        float vp = x[i], e3 = s3 * i3, h = vo + sl, hv = h - vp;
        float c = MA(g3s, vp - e3, s4), th, dth;
        u = clampf(u, -0.5f, 0.5f);                             /* from the steep side, so that it cannot overshoot */
        for (int it = 0;;) {
            DIODES(id, gd)
            if (u < 0.15f && u > -0.15f)                        /* nearly always: the loop holds the inputs together */
                th = u * MA(u * u, MA(u * u, 2.0f / 15.0f, -1.0f / 3.0f), 1.0f);
            else
                th = ftanh(u);
            dth = 1.0f - th * th;
            float d1 = MA(k, dth, vl), j1 = gf + gd;
            float r1 = c - MA(gf, d, id) - gu * u, r2 = MA(vl, u, MA(k, th, hv)) - d;
            float du = (r1 - j1 * r2) / MA(j1, d1, gu), o = d;
            u += du;
            d = clampf(o + MA(d1, du, r2), vmn, vmp);
            float dd = d - o;
            if ((dd < 0.004f && dd > -0.004f && du < 0.03f && du > -0.03f) || ++it == MAXIT) {
                th = clampf(MA(dth, du, th), -1.0f, 1.0f);
                break;
            }
        }
        sl = k * th;
        vo = h + sl;
        if (__builtin_expect(!(vo < rail && vo > -rail), 0)) {  /* output at its swing: the diodes alone */
            vo = vo > 0.0f ? rail : -rail;
            sl = 0.0f;
            float cr = MA(g3s, vo - e3, s4);
            for (int it = 0; it < MAXIT; it++) {
                DIODES(id, gd)
                float o = d;
                d = clampf(o + (cr - MA(gr, o, id)) / (gr + gd), vmn, vmp);
                float dd = d - o;
                if (dd < 0.002f && dd > -0.002f)
                    break;
            }
        }
        s3 = MA(2.0f * g3s, vo - d - e3, s3);
        s4 = MA(g4, d, -s4);
        x[i] = vo;
    }
    S.s[S_3] = s3;
    S.s[S_4] = s4;
    S.d = d;
    S.u = u;
    S.vo = vo;
    S.sl = sl;
}

static __attribute__((noinline)) void run_clip(float *x, int n)
{
    if (S.nd == 2)
        clip_loop(x, n, 2);
    else if (S.nd == 1)
        clip_loop(x, n, 1);
    else
        clip_loop(x, n, 0);
}

/* R8 C5, the tone stage, the Level pot. Out: the output transistor's base. */
static __attribute__((noinline)) void run_tone(float *x, int n, float lev)
{
    const float g7 = S.g7, fp = S.fp, fm = S.fm, gleg = S.gleg, i9 = S.i9, xs = S.xs, zf = S.zf, rail = S.rail;
    const float g5 = 2.0f * S.g[S_5], g6 = 2.0f * S.g[S_6], g8s = S.g8s, i8 = S.i8, g10s = S.g10s, i10 = S.i10;
    const float r12 = S.r12, dl = (S.lev - lev) / (float)n;
    float s5 = S.s[S_5], s9 = S.s[S_9], s6 = S.s[S_6], s8 = S.s[S_8], s10 = S.s[S_10];
    for (int i = 0; i < n; i++) {
        float e9 = s9 * i9, a = xs * MA(g7, x[i], MA(fp, e9, s5)), v9 = a - e9;
        s5 = MA(g5, a, -s5);
        s9 = MA(2.0f * gleg, v9, s9);
        float vf = zf * MA(fm, v9, s6);
        s6 = MA(g6, vf, -s6);
        float v2 = clampf(a + vf, -rail, rail);
        float ip = g8s * MA(-i8, s8, v2);
        s8 = MA(2.0f, ip, s8);
        lev += dl;
        float ib = g10s * MA(lev, ip, -i10 * s10);
        s10 = MA(2.0f, ib, s10);
        x[i] = ib * r12;
    }
    S.s[S_5] = s5;
    S.s[S_9] = s9;
    S.s[S_6] = s6;
    S.s[S_8] = s8;
    S.s[S_10] = s10;
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key,
          const uint8_t *restrict enable)
{
    (void)key;
    if (*enable == 0)
        return;
    int part = 0;
    for (int i = 0; i < NP; i++)
        if (i != P_LEVEL)
            part |= dsp_bits(params[i]) != dsp_bits(S.p[i]);
    if (part)
        design(params, 0);
    float lev = S.lev;
    set_level(params);
    for (int i = 0; i < NP; i++)
        S.p[i] = params[i];
    float *x = S.x, hx = S.hpx, hy = S.hpy;
    const float ha = S.hp_a, hz = S.hp_z;
    int m = n > NMAX ? NMAX : n;
    for (int i = 0; i < m; i++) {
        float v = clampf(buf[2 * i], -8.0f, 8.0f);
        hy = MA(ha, v - hx, hz * hy);
        hx = v;
        x[i] = hy;
    }
    S.hpx = hx;
    S.hpy = hy;
    up2(S.up[0], hb_coef, HB_N, x, m);
#ifdef SLIM
    run_follower(&S.q1, &S.s[S_2], x, m * 2);
    up2(S.up[1], hb_coef2, HB_N2, x, 2 * m);
    run_clip(x, m * 4);
    down2(S.dn[1], hb_coef2, HB_N2, x, 2 * m);
    run_tone(x, m * 2, lev);
    run_follower(&S.q2, &S.s[S_11], x, m * 2);
#else
#if TS_OS_LOG2 > 1
    up2(S.up[1], hb_coef2, HB_N2, x, 2 * m);
#endif
#if TS_OS_LOG2 > 2
    up2(S.up[2], hb_coef2, HB_N2, x, 4 * m);
#endif
    run_follower(&S.q1, &S.s[S_2], x, m * OS);
    run_clip(x, m * OS);
    run_tone(x, m * OS, lev);
    run_follower(&S.q2, &S.s[S_11], x, m * OS);
#if TS_OS_LOG2 > 2
    down2(S.dn[2], hb_coef2, HB_N2, x, 4 * m);
#endif
#if TS_OS_LOG2 > 1
    down2(S.dn[1], hb_coef2, HB_N2, x, 2 * m);
#endif
#endif
    down2(S.dn[0], hb_coef, HB_N, x, m);
    int bad = 0;
    for (int i = 0; i < m; i++) {
        float o = x[i] * TS_OUT;
        bad |= !(o < 1e4f && o > -1e4f);
        o = clampf(o, -8.0f, 8.0f);              /* safety: 18 dB over full scale */
        buf[2 * i] = o;
        buf[2 * i + 1] = o;
    }
    if (bad) {
        restart(params);
        for (uint32_t i = 0; i < 2u * n; i++)
            buf[i] = 0.0f;
    }
}
