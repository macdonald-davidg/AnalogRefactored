/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Touch Amp. Our own code.
 *
 * Circuit and part values: bb_parts.h is generated from it.
 *
 * Knobs (DSP index order): Drive, Tone, Volume 0..100; then the mods. A mod knob at 0 leaves the part
 * as the version has it, any other position is the part's value:
 *   brighter; 0 as built
 *   Soft D +, Soft D -   feedback diodes: 1 silicon, 2 germanium, 3 red LED, 4 Schottky, 5 none, 6 two silicon in series,
 *                        7 two MA856 in series
 *   Hard D               a pair to ground after the second op-amp, same numbers (stock: none)
 *   Min k     RMIN       in series with the Drive pot's feedback side: moves the whole Drive range up
 *   Clip ohm  R6         in series with the soft diodes, 6800: smaller is louder
 *   Supply V  6..18, 0 = 9 V
 *
 * Model, per oversampled step, trapezoidal rule, signals relative to the bias:
 *   first op-amp    non-inverting, vo' = slew * tanh((v+ - v-) / vl), limited to its swing: one scalar equation (as first.c).
 *   second op-amp   inverting, with R6 and the diodes in the loop: two unknowns, diode voltage d and u = -v- / vl.
 *   hard diodes     one scalar equation, everything behind them being linear.
 *   JFET            square law in both regions, I = b (max(vgs + VP, 0)^2 - max(vgd + VP, 0)^2), its source and drain
 *                   networks linear: a quadratic in I, solved in closed form.
 * The Drive pot's wiper is the first op-amp's output: one side is its feedback resistor, the other feeds the second one.
 * proc compares the live knobs every block. Units: V, mA, kOhm, uF, ms. */
#include <stddef.h>
#include "../sdk/drive.h"
#include "touch_amp_parts.h"

#ifndef BB_OS_LOG2
#define BB_OS_LOG2 2
#endif
#define OS (1 << BB_OS_LOG2)
#define NP 15
#define NMAX 64
#define MAXIT 8
#define LN2 0.693147180559945f
#define JB (IDSS / (VP * VP))

enum { P_DRIVE, P_TONE, P_VOL, P_VER, P_PRES, P_DP, P_DN, P_DH, P_MIN, P_R6, P_CF, P_C4, P_CT, P_RX6, P_VCC };
enum { S_2, S_3, S_4, S_5, S_F, S_6, S_7, S_O, S_S, S_D, NS };      /* capacitors: i = g v - s. O: output or gate coupling */

static struct {
    float p[NP];
    float s[NS], g[NS];                                             /* states and 2C/T */
    float hpx, hpy, hp_a, hp_z, rin;
    /* first op-amp */
    float g3, ka, ga, gf, gl, ig, a, k, ivl, vl, kk, ikk, rail, sl1, o1;
    /* second op-amp */
    float gs, i5, gf2, r6, dkp, dlp, dkn, dln, isd, vmp, vmn, d, u, sl2, o2;
    int nd;
    /* hard diodes and the tone network */
    float g7, gh, ga2, gb, i6, kw, gp, i7, g8, ky, gc, ic, hk, hl, vmh, h;
    int nh;
    /* output */
    float gate, rs, gsb, ics, rd, gx, icd, idc, aq, vd0, lev;
    int jf;
    float up[BB_OS_LOG2][2 * HB_N + 2], dn[BB_OS_LOG2][2 * HB_N + 2];
    float x[NMAX * OS];
#ifdef SLIM
    float k2;                                                       /* the second op-amp's slew per sample */
#define CLIP_K S.k2
#else
#define CLIP_K S.k
#endif
} S;

__attribute__((used)) const uint16_t bb_layout[4] = { sizeof(S), offsetof(__typeof__(S), s), NS, OS };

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

INL float pot(float r) { return r > RWIP ? r : RWIP; }

/* The JFET's drain current: source at vsh + rs I, drain at vdh - rd I; a0 = vg - vsh + VP, b0 = vg - vdh + VP, a0 >= b0;
 * aq = b (rs^2 - rd^2). */
INL float jfet(float a0, float b0, float rs, float rd, float aq)
{
    if (!(a0 > 0.0f))
        return 0.0f;                                                /* cut off */
    float q = MA(2.0f * JB * rs, a0, 1.0f), c = JB * a0 * a0;       /* saturated: b rs^2 I^2 - q I + c = 0 */
    float i = 2.0f * c / (q + fsqrt(MA(2.0f, q, -1.0f)));           /* q^2 - 4 b rs^2 c = 2 q - 1 */
    if (MA(rd, i, b0) > 0.0f) {                                     /* the drain has come down to the triode region */
        q = MA(2.0f * JB, MA(a0, rs, b0 * rd), 1.0f);
        c = JB * (a0 - b0) * (a0 + b0);
        float dq = MA(q, q, -4.0f * aq * c);
        i = 2.0f * c / (q + (dq > 0.0f ? fsqrt(dq) : 0.0f));
    }
    return i;
}

static void design(const float *p, int full)
{
    const float g2 = 2.0f * FS_KHZ * (float)OS;                     /* 2 / T, per ms */
    int ver = (int)(clampf(p[P_VER], 0.0f, (float)(N_VER - 1)) + 0.5f);
    float r[M_N], vcc = 9.0f;
    for (int i = 0; i < M_N; i++)
        r[i] = bb_parts[ver][i];
    popt(p[P_MIN], 1.0f, 2000.0f, 1.0f, &r[M_RMIN]);
    popt(p[P_R6], 10.0f, 200000.0f, 1e-3f, &r[M_R6]);
    popt(p[P_CF], 1.0f, 20000.0f, 1e-6f, &r[M_CF]);
    popt(p[P_C4], 0.5f, 5000.0f, 1e-3f, &r[M_C4]);
    popt(p[P_CT], 0.1f, 500.0f, 1e-3f, &r[M_C6]);
    if (p[P_CT] > 0.0f)
        r[M_C7] = r[M_C6];
    popt(p[P_RX6], 50.0f, 200000.0f, 1e-3f, &r[M_RX6]);
    popt(p[P_VCC], 6.0f, 18.0f, 1.0f, &vcc);
    S.jf = r[M_JF] > 0.0f;
#ifdef SLIM
    const int hard = pick(p[P_DH], 7, r[M_DH]) != 4;
#endif

    float g[NS] = { r[M_C2], r[M_C3], r[M_C4], r[M_C5], r[M_CF], r[M_C6], r[M_C7], S.jf ? CX2 : r[M_CO], CX3, CX4 };
    for (int i = 0; i < NS; i++) {                                  /* a part change keeps the capacitor voltages */
        g[i] *= g2;
#ifdef SLIM                                                          /* the first op-amp and what follows the last diodes run at 2x, the rest at 4x */
        g[i] *= i == S_5 || i == S_F || (hard && (i == S_6 || i == S_7 || i == S_O)) ? 1.0f : 0.5f;
#endif
        S.s[i] = full || !(S.g[i] > 0.0f) ? 0.0f : S.s[i] * (g[i] / S.g[i]);
        S.g[i] = g[i];
    }
    float c = 2.0f * FS_KHZ * r[M_C1] * R1;                         /* C1 at the base rate */
    S.hp_a = c / (1.0f + c);
    S.hp_z = (c - 1.0f) / (c + 1.0f);
    S.rin = 0.5f * vcc - 1.5f;

    /* first op-amp: v- -> R2, and R3 with C3, -> A -> C4 */
    float t = clampf(p[P_DRIVE], 0.0f, 100.0f) * 0.01f;
    int am = pick(0.0f, 2, r[M_AMP]);
#ifdef SLIM
    S.k = S.k2 = bb_amps[am][0] / g2;
    S.k *= 2.0f;
#else
    S.k = bb_amps[am][0] / g2;
#endif
    S.vl = bb_amps[am][1];
    S.ivl = 1.0f / S.vl;
    S.rail = clampf(0.5f * vcc - bb_amps[am][2], 0.2f, 9.0f);
    S.g3 = 1.0f / (r[M_R3] + 1.0f / g[S_3]);
    S.ga = 1.0f / r[M_R2] + S.g3;
    S.ka = 1.0f / (S.ga + g[S_4]);
    S.gl = S.ga * g[S_4] * S.ka;
    S.gf = 1.0f / (pot(PG * t) + r[M_RMIN]) + g[S_2];
    S.ig = 1.0f / (S.gf + S.gl);
    S.a = S.gf * S.ig;
    S.kk = S.a * S.k * S.ivl;
    S.ikk = 1.0f / (1.0f + S.kk);

    /* second op-amp */
    float rb = pot(PG * (1.0f - t));
    if (r[M_RP] > 0.0f)
        rb = rb * r[M_RP] / (rb + r[M_RP]);
    S.i5 = 1.0f / g[S_5];
    S.gs = 1.0f / (rb + r[M_R4] + S.i5);
    S.gf2 = 1.0f / r[M_R5] + g[S_F];
    S.r6 = r[M_R6];
    int dp = pick(p[P_DP], 7, r[M_DS]), dn = pick(p[P_DN], 7, r[M_DS]), dh = pick(p[P_DH], 7, r[M_DH]);
    S.nd = (dp != 4) + (dn != 4);
    S.dkp = bb_diodes[dp][0];
    S.dlp = bb_diodes[dp][1];
    S.dkn = bb_diodes[dn][0];
    S.dln = bb_diodes[dn][1];
    S.isd = bb_diodes[dp][2] - bb_diodes[dn][2];
    float l2 = log2_up(40.0f * (S.gs + g[S_F]));                    /* more current than can ever flow */
    S.vmp = clampf((l2 - S.dlp) / S.dkp, 0.0f, 20.0f);
    S.vmn = clampf((l2 - S.dln) / S.dkn, 0.0f, 20.0f);
    S.d = clampf(S.d, -S.vmn, S.vmp);

    /* output: the Volume pot is behind the JFET, or loads the tone network itself */
    float al = taper_log(p[P_VOL]), lo = al * PV, hi = PV - lo, rin = hi + lo * RAMP / (lo + RAMP), gy;
    S.ic = 1.0f / g[S_O];
    if (S.jf) {
        S.gc = 1.0f / (RX2 + RX3 + S.ic);
        S.gate = RX3;
        gy = 1.0f / RX1 + S.gc;
        S.lev = lo * RAMP / (lo + RAMP) * BB_OUT;
        S.ics = 1.0f / g[S_S];
        S.gsb = 1.0f / (r[M_RX6] + S.ics);
        S.rs = 1.0f / (1.0f / RX5 + S.gsb);
        S.icd = 1.0f / g[S_D];
        S.gx = 1.0f / (rin + S.icd);
        S.rd = 1.0f / (1.0f / RX4 + S.gx);
        S.idc = vcc / RX4;
        S.aq = JB * (S.rs - S.rd) * (S.rs + S.rd);
        float i0 = jfet(VP, VP - vcc, RX5, RX4, JB * (RX5 - RX4) * (RX5 + RX4)), vs = i0 * RX5, vd = vcc - i0 * RX4;
        if (full || dsp_bits(vd) != dsp_bits(S.vd0)) {              /* new supply or first use: start at rest */
            S.s[S_S] = g[S_S] * vs;
            S.s[S_D] = g[S_D] * vd;
            S.vd0 = vd;
        }
    } else {
        float rl = r[M_RO] * RAMP / (r[M_RO] + RAMP);
        S.gc = 1.0f / (lo * hi / PV + rl + S.ic);                   /* CO behind the wiper; its load on the network is small */
        gy = 1.0f / (hi + lo * rl / (lo + rl));
        S.lev = al;
        S.gate = rl * BB_OUT;
        S.vd0 = 0.0f;
    }

    /* R7, hard diodes, Tone pot with C6, R8, C7 */
    float tt = clampf(p[P_TONE], 0.0f, 100.0f) * 0.01f, rp = clampf(p[P_PRES], 0.0f, 100.0f) * 0.5f, rest;
    S.g7 = 1.0f / r[M_R7];
    S.ga2 = 1.0f / pot(PT * (1.0f - tt));
    S.i6 = 1.0f / g[S_6];
    S.gb = 1.0f / (pot(PT * tt) + S.i6);
    S.i7 = 1.0f / g[S_7];
    S.gp = 1.0f / (rp + S.i7);
    S.g8 = 1.0f / r[M_R8];
    gy += S.gp;
    S.ky = 1.0f / (S.g8 + gy);
    rest = S.gb + S.g8 * gy * S.ky;
    S.kw = 1.0f / (S.ga2 + rest);
    S.gh = S.g7 + S.ga2 * rest * S.kw;
    S.nh = dh != 4;
    S.hk = bb_diodes[dh][0];
    S.hl = bb_diodes[dh][1];
    S.vmh = clampf((log2_up(40.0f * S.g7) - S.hl) / S.hk, 0.0f, 20.0f);
}

static void restart(const float *params)
{
    for (int i = 0; i < NP; i++)
        S.p[i] = params[i];
    design(params, 1);
    for (int l = 0; l < BB_OS_LOG2; l++)
        for (int i = 0; i < 2 * HB_N + 2; i++)
            S.up[l][i] = S.dn[l][i] = 0.0f;
    S.hpx = S.hpy = S.sl1 = S.o1 = S.sl2 = S.o2 = S.d = S.u = S.h = 0.0f;
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    restart(params);
}

INL float flog2(float x)                         /* log2, x > 0, within 0.01 */
{
    uint32_t b = dsp_bits(x);
    float m = dsp_float((b & 0x7FFFFFu) | 0x3F800000u);
    return (float)((int32_t)(b >> 23) - 128) + MA(MA(-0.34484843f, m, 2.02466578f), m, -0.67487759f);
}

/* A Newton step dd from o that is large for an exponential. The equation is al d + be i(d) = const, e its error at o. In the
 * diode's log current the step neither overshoots far from below nor creeps from above. ep, en: the diodes' currents at o. */
static __attribute__((noinline)) float log_step(float o, float dd, float e, float al, float be, float ep, float en, float dkp, float dkn)
{
    int pos = o + dd > 0.0f, out = pos ? dd > 0.0f : dd < 0.0f;
    if (!out)
        pos = o > 0.0f;                                         /* leaving conduction: the diode that is on */
    float i = pos ? ep : en, k = pos ? dkp : -dkn;              /* k > 0 */
    float it = i + (pos ? e : -e) / be;                         /* the current the rest of the circuit asks for */
    if (!(it > 1e-12f) || !(i > 1e-30f))
        return dd;
    float st = flog2(it / i) / (k * (1.0f + al / (be * it * k * LN2)));
    if (!pos)
        st = -st;
    if (out)                                                    /* from below both steps go too far: the smaller one */
        return (st < 0.0f ? -st : st) < (dd < 0.0f ? -dd : dd) ? st : dd;
    return st;
}

INL float tanh_small(float u)                    /* nearly always small: the loop holds the op-amp's inputs together */
{
    if (u < 0.15f && u > -0.15f)
        return u * MA(u * u, MA(u * u, 2.0f / 15.0f, -1.0f / 3.0f), 1.0f);
    return ftanh(u);
}

static __attribute__((noinline)) void run_gain(float *x, int n)
{
    const float rin = S.rin, g3 = S.g3, i3 = 1.0f / S.g[S_3], g4 = S.g[S_4], ka = S.ka, ga = S.ga, ig = S.ig, a = S.a;
    const float g2x = 2.0f * S.g[S_2], k = S.k, ivl = S.ivl, kk = S.kk, ikk = S.ikk, rail = S.rail;
    float s2 = S.s[S_2], s3 = S.s[S_3], s4 = S.s[S_4], sl = S.sl1, vo = S.o1;
    for (int i = 0; i < n; i++) {
        float vp = clampf(x[i], -rin, rin), j3 = g3 * i3 * s3;
        float jl = ka * MA(g4, j3, ga * s4), b = ig * (jl - s2), h = vo + sl;
        /* u + kk tanh u = c, u = (v+ - v-) / vl: started below the root, Newton climbs to it without overshoot */
        float c = (vp - b - a * h) * ivl, q = c < 0.0f ? -c : c, u = q * ikk, th;
        if (q - kk > u)
            u = q - kk;
        for (int it = 0;;) {
            th = tanh_small(u);
            float du = (q - u - kk * th) / MA(kk, 1.0f - th * th, 1.0f);
            u += du;
            if (du < 2e-3f || ++it == 6) {
                th = MA(1.0f - th * th, du, th);
                break;
            }
        }
        sl = c < 0.0f ? -(k * th) : k * th;
        vo = h + sl;
        if (__builtin_expect(vo > rail, 0))
            vo = rail, sl = 0.0f;
        else if (__builtin_expect(vo < -rail, 0))
            vo = -rail, sl = 0.0f;
        float m = MA(a, vo, b), va = ka * MA(ga, m, s4 - j3), i3c = MA(g3, m - va, -j3);
        s2 = MA(g2x, vo - m, -s2);
        s3 = MA(2.0f, i3c, s3);
        s4 = MA(2.0f * g4, va, -s4);
        x[i] = vo;
    }
    S.s[S_2] = s2;
    S.s[S_3] = s3;
    S.s[S_4] = s4;
    S.sl1 = sl;
    S.o1 = vo;
}

/* In: the first op-amp's output; out: the second one's. The voltage across the feedback network is vf = d + r6 id(d). */
static inline __attribute__((always_inline)) void clip_loop(float *x, int n, const int nd)
{
    const float gs = S.gs, i5 = S.i5, gf = S.gf2, r6 = nd ? S.r6 : 0.0f, k = CLIP_K, vl = S.vl, rail = S.rail, vmp = S.vmp, vmn = -S.vmn;
    const float gu = gs * vl, gc = 2.0f * S.g[S_F], gr = gf + gs;
    const float dkp = S.dkp, dlp = S.dlp, dkn = -S.dkn, dln = S.dln, isd = S.isd, qkp = dkp * LN2, qkn = dkn * LN2;
    const float nvt = nd ? 1.0f / (dkp > -dkn ? dkp : -dkn) : 1.0f, big = 0.7f * nvt, tol = 0.13f * nvt; /* of the sharper diode */
    float s5 = S.s[S_5], sf = S.s[S_F], d = S.d, u = S.u, vo = S.o2, sl = S.sl2;
#define DIODES(cur, slope)                                                                                             \
    float ap = MA(d, dkp, dlp), an = MA(d, dkn, dln);                                                                  \
    if (nd < 2) {                                                                                                      \
        ap = ap < -120.0f ? -120.0f : ap;                                                                              \
        an = an < -120.0f ? -120.0f : an;                                                                              \
    }                                                                                                                  \
    float ep = nd ? fexp2(ap) : 0.0f, en = nd ? fexp2(an) : 0.0f, cur = ep - en - isd;                                 \
    float slope = nd ? MA(ep, qkp, -en * qkn) : 0.0f;
    for (int i = 0; i < n; i++) {
        float v5 = MA(-i5, s5, x[i]), h = vo + sl, c = MA(-gs, v5, sf), th, dth, vf, id;
        u = clampf(u, -0.5f, 0.5f);
        for (int it = 0;;) {
            DIODES(ic, gd)
            th = tanh_small(u);
            dth = 1.0f - th * th;
            float w = MA(r6, gd, 1.0f), v = MA(r6, ic, d), d1 = MA(k, dth, vl), j1 = MA(gf, w, gd);
            float r1 = c - MA(gf, v, ic) - gu * u, r2 = MA(vl, u, MA(k, th, h)) - v;
            float du = MA(r1, w, -j1 * r2) / MA(j1, d1, gu * w), o = d, st = MA(d1, du, r2);
            u += du;
            if (nd) {
                st /= w;
                if (__builtin_expect(st > big || st < -big, 0)) {
                    float al = MA(d1, gf, gu);
                    st = log_step(o, st, MA(d1, r1, gu * r2), al, MA(al, r6, d1), ep, en, dkp, dkn);
                }
                d = clampf(o + st, vmn, vmp);
            } else {
                d = o + st;
            }
            float dd = d - o;
            if ((dd < tol && dd > -tol && du < 0.03f && du > -0.03f) || ++it == MAXIT) {
                th = clampf(MA(dth, du, th), -1.0f, 1.0f);
                vf = MA(w, dd, v);
                break;
            }
        }
        sl = k * th;
        vo = h + sl;
        if (__builtin_expect(!(vo < rail && vo > -rail), 0)) {      /* output at its swing: the diodes alone */
            vo = vo > 0.0f ? rail : -rail;
            sl = 0.0f;
            float cr = MA(-gs, v5 - vo, sf);
            for (int it = 0;;) {
                DIODES(ic, gd)
                float w = MA(r6, gd, 1.0f), v = MA(r6, ic, d), o = d;
                float e = cr - MA(gr, v, ic), st = e / MA(gr, w, gd);
                if (nd && (st > big || st < -big))
                    st = log_step(o, st, e, gr, MA(gr, r6, 1.0f), ep, en, dkp, dkn);
                d = nd ? clampf(o + st, vmn, vmp) : o + st;
                float dd = d - o;
                if ((dd < tol && dd > -tol) || ++it == MAXIT) {
                    vf = MA(w, dd, v);
                    break;
                }
            }
            id = gs * (v5 - vo + vf);
        } else {
            id = gs * MA(vl, u, v5);
        }
        s5 = MA(2.0f, id, s5);
        sf = MA(gc, vf, -sf);
        x[i] = vo;
    }
    S.s[S_5] = s5;
    S.s[S_F] = sf;
    S.d = d;
    S.u = u;
    S.o2 = vo;
    S.sl2 = sl;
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

/* R7, the hard diodes, the Tone and Presence network. Out: current into the output branch (gate, or the Volume pot's wiper). */
static __attribute__((noinline)) void run_tone(float *x, int n, float lev)
{
    const float g7 = S.g7, gh = S.gh, igh = 1.0f / gh, ga = S.ga2, gb = S.gb, i6 = S.i6, kw = S.kw, gp = S.gp, i7 = S.i7, g8 = S.g8;
    const float ky = S.ky, hk = S.hk, hl = S.hl, vmh = S.vmh, qk = hk * LN2, gc = S.gc, ic = S.ic, gate = S.gate;
    const int nh = S.nh, jf = S.jf;
    const float dl = jf ? 0.0f : (S.lev - lev) / (float)n;
    float s6 = S.s[S_6], s7 = S.s[S_7], so = S.s[S_O], h = S.h, lv = jf ? 1.0f : lev;
    for (int i = 0; i < n; i++) {
        float j6 = gb * i6 * s6, j7 = gp * i7 * s7, eo = ic * so, jy = jf ? MA(gc, eo, j7) : j7;
        float jw = MA(g8 * ky, jy, j6), c = MA(g7, x[i], ga * kw * jw), hl0 = c * igh;
        if (nh) {
            if (hl0 > 0.0f ? h > hl0 : h < hl0)
                h = hl0;
            for (int it = 0; it < MAXIT; it++) {
                float ep = fexp2(MA(h, hk, hl)), en = fexp2(MA(-h, hk, hl)), o = h;
                h = clampf(o + (c - MA(gh, o, ep - en)) / MA(ep + en, qk, gh), -vmh, vmh);
                float dd = h - o;
                if (dd < 0.002f && dd > -0.002f)
                    break;
            }
        } else {
            h = hl0;
        }
        float w = kw * MA(ga, h, jw), y = ky * MA(g8, w, jy);
        s6 = MA(2.0f, MA(gb, w, -j6), s6);
        s7 = MA(2.0f, MA(gp, y, -j7), s7);
        lv += dl;
        float io = gc * MA(lv, y, -eo);
        so = MA(2.0f, io, so);
        x[i] = io * gate;
    }
    S.s[S_6] = s6;
    S.s[S_7] = s7;
    S.s[S_O] = so;
    S.h = h;
}

/* The JFET stage and the Volume pot. */
static __attribute__((noinline)) void run_jfet(float *x, int n, float lev)
{
    const float rs = S.rs, gsb = S.gsb, ics = S.ics, rd = S.rd, gx = S.gx, icd = S.icd, idc = S.idc, aq = S.aq;
    const float dl = (S.lev - lev) / (float)n;
    float ss = S.s[S_S], sd = S.s[S_D];
    for (int i = 0; i < n; i++) {
        float es = ics * ss, ed = icd * sd, vsh = rs * gsb * es, vdh = rd * MA(gx, ed, idc), v = x[i] + VP;
        float id = jfet(v - vsh, v - vdh, rs, rd, aq);
        float is = gsb * (MA(rs, id, vsh) - es), ix = gx * (MA(-rd, id, vdh) - ed);
        ss = MA(2.0f, is, ss);
        sd = MA(2.0f, ix, sd);
        lev += dl;
        x[i] = ix * lev;
    }
    S.s[S_S] = ss;
    S.s[S_D] = sd;
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key,
          const uint8_t *restrict enable)
{
    (void)key;
    if (*enable == 0)
        return;
    float lev = S.lev;
    int part = 0, jf = S.jf;
    for (int i = 0; i < NP; i++) {
        part |= dsp_bits(params[i]) != dsp_bits(S.p[i]);
        S.p[i] = params[i];
    }
    if (part) {
        design(params, 0);
        if (S.jf != jf)
            restart(params), lev = S.lev;                           /* another output stage: from rest */
    }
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
    run_gain(x, m * 2);
    up2(S.up[1], hb_coef2, HB_N2, x, 2 * m);
    run_clip(x, m * 4);
    if (S.nh)
        run_tone(x, m * 4, lev);
    down2(S.dn[1], hb_coef2, HB_N2, x, 2 * m);
    if (!S.nh)
        run_tone(x, m * 2, lev);
    if (S.jf)
        run_jfet(x, m * 2, lev);
#else
#if BB_OS_LOG2 > 1
    up2(S.up[1], hb_coef2, HB_N2, x, 2 * m);
#endif
#if BB_OS_LOG2 > 2
    up2(S.up[2], hb_coef2, HB_N2, x, 4 * m);
#endif
    run_gain(x, m * OS);
    run_clip(x, m * OS);
    run_tone(x, m * OS, lev);
    if (S.jf)
        run_jfet(x, m * OS, lev);
#if BB_OS_LOG2 > 2
    down2(S.dn[2], hb_coef2, HB_N2, x, 4 * m);
#endif
#if BB_OS_LOG2 > 1
    down2(S.dn[1], hb_coef2, HB_N2, x, 2 * m);
#endif
#endif
    down2(S.dn[0], hb_coef, HB_N, x, m);
    int bad = 0;
    for (int i = 0; i < m; i++) {
        float o = x[i];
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
