/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Filter Dist. Our own code.
 *
 * Circuit and part values: fld_parts.h is generated from it.
 *
 * Knobs (DSP index order): Distortion, Filter (clockwise = darker), Volume 0..100; then the mods. A mod knob at 0 leaves the part as the
 * version has it, any other position is the part's value:
 *   Diode +, Diode -     1 silicon, 2 germanium, 3 red LED, 4 Schottky, 5 none; different ones clip asymmetrically
 *   Op-amp               1 LM308, 2 OP07, 3 741, 4 TL071
 *   Comp pF   C4         the LM308's compensation: speed is proportional to 1/C (the other op-amps have none)
 *   R5 ohm, C6 uF        the 47 ohm leg that boosts the upper mids; large R5 = the Ruetz mod
 *   R4 ohm               the 560 ohm leg: gain below 1 kHz
 *   FB pF     C3         across the Distortion pot: larger is smoother
 *   R6 ohm               series resistor into the diodes; C8 nF the Filter's capacitor
 *   Supply V  5..18, 0 = 9 V
 *
 * Model, per oversampled step, trapezoidal rule, signals relative to the 4.5 V bias:
 *   op-amp   vo' = slew * tanh((v+ - v-) / vl), output limited to the swing. This holds both the gain-bandwidth, which
 *            cuts the treble at high gain, and the slewing. v- is linear in vo, so it is one scalar equation.
 *   diodes   one scalar equation for the diode voltage; the Filter network behind it is linear and solved exactly.
 *   JFET     square law with its source resistor and load: a quadratic, solved in closed form.
 * proc compares the live knobs every block. Units: V, mA, kOhm, uF, ms. */
#include <stddef.h>
#include "../sdk/drive.h"
#include "filter_dist_parts.h"

#ifndef FLD_OS_LOG2
#define FLD_OS_LOG2 2
#endif
#define OS (1 << FLD_OS_LOG2)
#define NP 15
#define NMAX 64
#define MAXIT 8

enum { P_DIST, P_FILT, P_VOL, P_VER, P_DP, P_DN, P_AMP, P_COMP, P_R5, P_C6, P_R4, P_C3, P_R6, P_C8, P_VCC };
enum { S_LP, S_3, S_5, S_6, S_7, S_8, S_9, S_10, NS };        /* capacitor states: i = g v - s */

static struct {
    float p[NP];
    float s[NS], g[NS];              /* states and 2C/T */
    float lpx, hpx, hpy, sl, vo, d;  /* filter memories, slew term k tanh, op-amp output, diode voltage */
    float hp_a, hp_z, lp_b, lp_a, buf;
    /* op-amp */
    float gf, g5, i5, g6, i6, a, ig, k, ivl, kk, ikk, rail;
    /* diodes and filter */
    float gs, i7, gfl, m, xs, g9s, i9, gd, igd, dkp, dlp, dkn, dln, isd, vmp, vmn;
    int nd;                          /* diodes fitted */
    /* JFET */
    float r9, b, vp, gj, gc, i10, vs0, i2b, rl, vol;
    float up[FLD_OS_LOG2][2 * HB_N + 2], dn[FLD_OS_LOG2][2 * HB_N + 2];
    float x[NMAX * OS];
} S;

__attribute__((used)) const uint16_t fld_layout[4] = { sizeof(S), offsetof(__typeof__(S), s), NS, OS };

INL int popt(float v, float lo, float hi, float scale, float *out)       /* a mod knob; 0 keeps the part */
{
    if (!(v > 0.0f))
        return 0;
    *out = clampf(v, lo, hi) * scale;
    return 1;
}

static int pick(float v, int hi, float dflt)
{
    int k = (int)(clampf(v, 0.0f, (float)hi) + 0.5f);
    return (k ? k : (int)dflt) - 1;
}

/* y with b y^2 + g y = c */
INL float jfet(float b, float g, float i2b, float c)
{
    return c > 0.0f ? (fsqrt(MA(4.0f * b, c, g * g)) - g) * i2b : 0.0f;
}

static void design(const float *p, int full)
{
    const float g2 = 2.0f * FS_KHZ * (float)OS;                     /* 2 / T, per ms */
    int ver = (int)(clampf(p[P_VER], 0.0f, (float)(N_VER - 1)) + 0.5f);
    float r[M_N], comp = 30.0f, vcc = 9.0f;
    for (int i = 0; i < M_N; i++)
        r[i] = fld_parts[ver][i];
    popt(p[P_COMP], 3.0f, 1000.0f, 1.0f, &comp);
    popt(p[P_R5], 10.0f, 10000.0f, 1e-3f, &r[M_R5]);
    popt(p[P_C6], 0.05f, 100.0f, 1.0f, &r[M_C6]);
    popt(p[P_R4], 10.0f, 10000.0f, 1e-3f, &r[M_R4]);
    popt(p[P_C3], 5.0f, 5000.0f, 1e-6f, &r[M_C3]);
    popt(p[P_R6], 470.0f, 20000.0f, 1e-3f, &r[M_R6]);
    popt(p[P_C8], 0.1f, 200.0f, 1e-3f, &r[M_C8]);
    popt(p[P_VCC], 5.0f, 18.0f, 1.0f, &vcc);

    float g[NS] = { g2 * r[M_C2] * r[M_R2], g2 * r[M_C3], g2 * r[M_C5], g2 * r[M_C6], g2 * r[M_C7], g2 * r[M_C8],
                    g2 * r[M_C9], g2 * r[M_C10] };
    for (int i = 0; i < NS; i++) {                                  /* a part change keeps the capacitor voltages */
        S.s[i] = full || !(S.g[i] > 0.0f) ? 0.0f : S.s[i] * (g[i] / S.g[i]);
        S.g[i] = g[i];
    }
    /* C1 and R1 at the base rate, C2 loading C1 through the small R2. With an input JFET (source follower into 1k) C1 is
     * on its gate and sees no C2. */
    float c1 = r[M_C1] + (r[M_BUF] > 0.0f ? 0.0f : r[M_C2]), c = 2.0f * FS_KHZ * c1 * r[M_R1];
    S.hp_a = c / (1.0f + c) * r[M_C1] / c1;
    S.hp_z = (c - 1.0f) / (c + 1.0f);
    float ib = 1.0f / (2.0f * r[M_IDSS] / (r[M_VP] * r[M_VP]));
    S.b = r[M_IDSS] / (r[M_VP] * r[M_VP]);
    S.i2b = ib;
    S.vp = r[M_VP];
    S.buf = 1.0f;
    if (r[M_BUF] > 0.0f) {
        float y = jfet(S.b, 1.0f, ib, S.vp), gm = 2.0f * S.b * y;
        S.buf = gm / (gm + 1.01f);
    }
    S.lp_b = 1.0f / (1.0f + g[S_LP]);
    S.lp_a = (g[S_LP] - 1.0f) * S.lp_b;

    int am = pick(p[P_AMP], 4, r[M_AMP]);
    float slew = fld_amps[am][0] * (am == 0 ? 30.0f / comp : 1.0f);
    S.k = slew / g2;
    S.ivl = 1.0f / fld_amps[am][1];
    S.rail = clampf(0.5f * vcc - fld_amps[am][2], 0.2f, 9.0f);
    float rf = r[M_PDIST] * taper_log(p[P_DIST]);
    S.gf = 1.0f / (rf + 0.001f) + g[S_3];
    S.i5 = 1.0f / g[S_5];
    S.i6 = 1.0f / g[S_6];
    S.g5 = 1.0f / (r[M_R4] + S.i5);
    S.g6 = 1.0f / (r[M_R5] + S.i6);
    S.ig = 1.0f / (S.gf + S.g5 + S.g6);
    S.a = S.gf * S.ig;
    S.kk = S.a * S.k * S.ivl;
    S.ikk = 1.0f / (1.0f + S.kk);

    S.i7 = 1.0f / g[S_7];
    S.gs = 1.0f / (r[M_R6] + S.i7);
    S.gfl = 1.0f / (r[M_PFILT] * taper_log(p[P_FILT]) + r[M_R8]);
    S.r9 = r[M_R9];
    S.i9 = 1.0f / g[S_9];
    S.g9s = 1.0f / (S.i9 + S.r9);
    S.xs = 1.0f / (S.gfl + g[S_8] + S.g9s);
    S.m = S.gfl * S.xs;
    S.gd = S.gs + S.gfl * (1.0f - S.m);
    S.igd = 1.0f / S.gd;
    int dp = pick(p[P_DP], 5, r[M_DP]), dn = pick(p[P_DN], 5, r[M_DN]);
    S.nd = (dp != 4) + (dn != 4);
    S.dkp = fld_diodes[dp][0];
    S.dlp = fld_diodes[dp][1];
    S.dkn = fld_diodes[dn][0];
    S.dln = fld_diodes[dn][1];
    S.isd = fld_diodes[dp][2] - fld_diodes[dn][2];
    /* the largest voltage each diode can reach: twice the current the op-amp can push into it */
    float li = 2.0f * S.rail * S.gs, l2 = 0.0f;
    for (; li < 1.0f; li *= 2.0f) l2 -= 1.0f;
    for (; li > 2.0f; li *= 0.5f) l2 += 1.0f;
    l2 += 1.0f;
    S.vmp = clampf((l2 - S.dlp) / S.dkp, 0.0f, 20.0f);
    S.vmn = clampf((l2 - S.dln) / S.dkn, 0.0f, 20.0f);
    S.d = clampf(S.d, -S.vmn, S.vmp);

    float gs = 1.0f / r[M_R10], y0 = jfet(S.b, gs, ib, gs * S.vp);
    S.vs0 = S.vp - y0;
    S.rl = 1.0f / (0.01f + (r[M_RL] > 0.0f ? 1.0f / r[M_RL] : 0.0f));
    S.i10 = 1.0f / g[S_10];
    S.gc = 1.0f / (S.i10 + S.rl);
    S.gj = gs + S.gc;
}

static void set_volume(const float *p) { S.vol = taper_log(p[P_VOL]) * FLD_OUT; }

static void restart(const float *params)
{
    for (int i = 0; i < NP; i++)
        S.p[i] = params[i];
    design(params, 1);
    set_volume(params);
    for (int l = 0; l < FLD_OS_LOG2; l++)
        for (int i = 0; i < 2 * HB_N + 2; i++)
            S.up[l][i] = S.dn[l][i] = 0.0f;
    S.lpx = S.hpx = S.hpy = S.sl = S.vo = S.d = 0.0f;
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    restart(params);
}

/* R2 C2, then the op-amp with its feedback network. In: C1's output; out: the op-amp's output. */
static __attribute__((noinline)) void run_opamp(float *x, int n)
{
    const float lb = S.lp_b, la = S.lp_a, g5 = S.g5, i5 = S.i5, g6 = S.g6, i6 = S.i6, a = S.a, ig = S.ig;
    const float k = S.k, ivl = S.ivl, kk = S.kk, ikk = S.ikk, rail = S.rail, g3 = 2.0f * S.g[S_3];
    float vp = S.s[S_LP], xl = S.lpx, s3 = S.s[S_3], s5 = S.s[S_5], s6 = S.s[S_6], vo = S.vo, sl = S.sl;
    for (int i = 0; i < n; i++) {
        vp = MA(lb, x[i] + xl, la * vp);
        xl = x[i];
        float e5 = s5 * i5, e6 = s6 * i6;
        float b = ig * MA(g5, e5, MA(g6, e6, -s3));            /* v- = a vo + b */
        float h = vo + sl;
        /* u + kk tanh u = c, u = (v+ - v-) / vl: started below the root, Newton climbs to it without overshoot */
        float c = (vp - b - a * h) * ivl, q = c < 0.0f ? -c : c, u = q * ikk;
        if (q - kk > u)
            u = q - kk;
        float th;
        int it = 0;
        for (;;) {
            th = ftanh(u);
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
        float vm = MA(a, vo, b);
        s3 = MA(g3, vo - vm, -s3);
        s5 = MA(2.0f * g5, vm - e5, s5);
        s6 = MA(2.0f * g6, vm - e6, s6);
        x[i] = vo;
    }
    S.s[S_LP] = vp;
    S.lpx = xl;
    S.s[S_3] = s3;
    S.s[S_5] = s5;
    S.s[S_6] = s6;
    S.vo = vo;
    S.sl = sl;
}

/* R6, C7, the diodes, the Filter. Out: the output JFET's gate. */
static inline __attribute__((always_inline)) void clip_loop(float *x, int n, const int nd)
{
    const float gs = S.gs, i7 = S.i7, gfl = S.gfl, m = S.m, xs = S.xs, g9s = S.g9s, i9 = S.i9, r9 = S.r9, igd = S.igd;
    const float g8 = 2.0f * S.g[S_8], gd = S.gd, vmp = S.vmp, vmn = -S.vmn;
    const float dkp = S.dkp, dlp = S.dlp, dkn = -S.dkn, dln = S.dln, isd = S.isd;
    const float qkp = dkp * 0.693147180559945f, qkn = dkn * 0.693147180559945f;
    float s7 = S.s[S_7], s8 = S.s[S_8], s9 = S.s[S_9], d = S.d;
    for (int i = 0; i < n; i++) {
        float e7 = s7 * i7, e9 = s9 * i9;
        float x0 = xs * MA(g9s, e9, s8);                       /* the Filter's node: m d + x0 */
        float v7 = x[i] - e7;
        float c = MA(gs, v7, gfl * x0), dl = c * igd;          /* dl: without diodes, always beyond the solution */
        if (nd) {
            if (dl > 0.0f ? d > dl : d < dl)
                d = dl;
            for (int it = 0; it < MAXIT; it++) {
                float ap = MA(d, dkp, dlp), an = MA(d, dkn, dln);
                if (nd == 1) {                                 /* one diode lifted: d can go far */
                    ap = ap < -120.0f ? -120.0f : ap;
                    an = an < -120.0f ? -120.0f : an;
                }
                float ep = fexp2(ap), en = fexp2(an);
                float f = c - MA(gd, d, ep - en - isd);
                float dd = f / MA(ep, qkp, MA(-en, qkn, gd));
                float o = d;
                d = clampf(d + dd, vmn, vmp);
                dd = d - o;
                if (dd < 0.003f && dd > -0.003f)
                    break;
            }
        } else {
            d = dl;
        }
        s7 = MA(2.0f * gs, v7 - d, s7);
        float y = MA(m, d, x0);
        s8 = MA(g8, y, -s8);
        float i9c = g9s * (y - e9);
        s9 = MA(2.0f, i9c, s9);
        x[i] = i9c * r9;
    }
    S.s[S_7] = s7;
    S.s[S_8] = s8;
    S.s[S_9] = s9;
    S.d = d;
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

/* The output JFET, C10 and the Volume pot's resistance. */
static __attribute__((noinline)) void run_jfet(float *x, int n)
{
    const float b4 = 4.0f * S.b, g = S.gj, gg = g * g, i2b = S.i2b, gc = S.gc, i10 = S.i10, rl = S.rl;
    const float vp = S.vp, vs0 = S.vs0, c0 = g * vp - gc * vs0, dv = vp - vs0;
    float s10 = S.s[S_10];
    for (int i = 0; i < n; i++) {
        float e = s10 * i10, c = MA(g, x[i], MA(-gc, e, c0)), y = 0.0f, v;
        if (c > 0.0f) {
            y = (fsqrt(MA(b4, c, gg)) - g) * i2b;
            v = x[i] + (dv - y);                               /* the source, relative to DC */
        } else {
            v = gc * (e + vs0) / g - vs0;               /* cut off: the load discharges C10 */
        }
        float ic = gc * (v - e);
        s10 = MA(2.0f, ic, s10);
        x[i] = ic * rl;
    }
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
        if (i != P_VOL)
            part |= dsp_bits(params[i]) != dsp_bits(S.p[i]);
    if (part)
        design(params, 0);
    float vol = S.vol;
    set_volume(params);
    float dvol = (S.vol - vol) / (float)n;
    for (int i = 0; i < NP; i++)
        S.p[i] = params[i];
    float *x = S.x, hx = S.hpx, hy = S.hpy;
    const float ha = S.hp_a, hz = S.hp_z, bg = S.buf;
    int m = n > NMAX ? NMAX : n;
    for (int i = 0; i < m; i++) {
        float v = clampf(buf[2 * i], -8.0f, 8.0f) * bg;
        hy = MA(ha, v - hx, hz * hy);
        hx = v;
        x[i] = hy;
    }
    S.hpx = hx;
    S.hpy = hy;
    up2(S.up[0], hb_coef, HB_N, x, m);
#if FLD_OS_LOG2 > 1
    up2(S.up[1], hb_coef2, HB_N2, x, 2 * m);
#endif
#if FLD_OS_LOG2 > 2
    up2(S.up[2], hb_coef2, HB_N2, x, 4 * m);
#endif
    run_opamp(x, m * OS);
    run_clip(x, m * OS);
    run_jfet(x, m * OS);
#if FLD_OS_LOG2 > 2
    down2(S.dn[2], hb_coef2, HB_N2, x, 4 * m);
#endif
#if FLD_OS_LOG2 > 1
    down2(S.dn[1], hb_coef2, HB_N2, x, 2 * m);
#endif
    down2(S.dn[0], hb_coef, HB_N, x, m);
    int bad = 0;
    for (int i = 0; i < m; i++) {
        vol += dvol;
        float o = x[i] * vol;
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
