/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Blend Drive. Our own code.
 *
 * Circuit and part values: bld_parts.h is generated from it.
 *
 * Knobs (DSP index order): Gain, Treble, Output 0..100;
 * then the mods. A mod knob at 0 leaves the part as the version has it, any other position is the part's value:
 *   Diode +, Diode -     1 silicon, 2 germanium, 3 red LED, 4 Schottky, 5 none, 6 two silicon in series
 *   Op-amp               the gain stage's: 1 TL072, 2 JRC4558, 3 NE5532, 4 MC1458
 *   Clean                0 = linked to Gain by the double pot, as built; 1..100 sets the clean path by itself
 *   Clip ohm  R13        into the diodes, 1000: larger is softer
 *   Gain ohm  R10        2000: smaller = more gain at the top of the Gain knob
 *   Smooth pF C8         390: across the gain stage
 *   Top pF    C13        820: across the summing stage, the treble limit of the whole pedal
 *   Treble nF C14        3.9: larger moves the Treble knob's range down
 *   Input nF  C1         100
 *   Supply V  6..18, 0 = 9 V
 *
 * Signal paths, summed at the third op-amp's input (a virtual ground):
 *   gain     C3, R6 C5, the first gang of Gain, op-amp with its feedback network, C9 R13, diodes to ground, C10, R16
 *   bass     R7 C16 R19: a fixed low-passed clean path
 *   clean    R5 C4 / R8 / C6 R9, the second gang of Gain, R17 / C12 R18; also tied to the diodes through C11 R15
 * Model, per oversampled step, trapezoidal rule, signals relative to the bias:
 *   op-amp   vo' = slew * tanh((v+ - v-) / vl), output limited to the swing.
 *   diodes   one scalar equation; the clean network, a chain of three nodes behind C10, is eliminated exactly.
 *   summing and tone stages  linear, solved exactly, op-amps ideal, outputs limited to the doubled supply.
 * proc compares the live knobs every block. Units: V, mA, kOhm, uF, ms. */
#include <stddef.h>
#include "../sdk/drive.h"
#include "blend_drive_parts.h"

#ifndef BLD_OS_LOG2
#define BLD_OS_LOG2 2
#endif
#define OS (1 << BLD_OS_LOG2)
#define NP 15
#define NMAX 64
#define MAXIT 8

enum { P_GAIN, P_TREB, P_OUT, P_VER, P_DP, P_DN, P_AMP, P_CLEAN, P_R13, P_R10, P_C8, P_C13, P_C14, P_C1, P_VCC };
enum { S_3, S_5, S_16, S_7, S_8, S_9, S_10, S_11, S_12, S_4, S_6, S_13, S_14, S_15, NS };  /* capacitors: i = g v - s */

static struct {
    float p[NP];
    float s[NS], g[NS];              /* states and 2C/T */
    float hpx, hpy, hp_a, hp_z, rin;
    /* input network of the gain stage */
    float g56, ka, da, k16, g7, x3, i19;
    /* gain op-amp */
    float gf, gl, igp, ig, a, k, ivl, kk, ikk, rail, sl, vo;
    /* diodes */
    float gs, i9, gd, igd, dkp, dlp, dkn, dln, isd, vmp, vmn, d;
    int nd;
    /* clean network */
    float g4, g6s, i6, kt, gbk, kw, g11s, i11, g12s, i12, g17, kx, g10k, g16;
    /* summing and tone stages */
    float zs, ka2, ks14, kwa, kwb, kws, lo, hi, g15s, i15, lev, gsrc, zsat, g22, g24, kmj, kmw;
    float up[BLD_OS_LOG2][2 * HB_N + 2], dn[BLD_OS_LOG2][2 * HB_N + 2];
    float x[NMAX * OS], mix[NMAX * OS], cl[NMAX * OS];
} S;

__attribute__((used)) const uint16_t bld_layout[4] = { sizeof(S), offsetof(__typeof__(S), s), NS, OS };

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

INL float pot(float r) { return 1.0f / (r > RWIP ? r : RWIP); }

static void design(const float *p, int full)
{
    const float g2 = 2.0f * FS_KHZ * (float)OS;                     /* 2 / T, per ms */
    int ver = (int)(clampf(p[P_VER], 0.0f, (float)(N_VER - 1)) + 0.5f);
    float r[M_N], vcc = 9.0f;
    for (int i = 0; i < M_N; i++)
        r[i] = bld_parts[ver][i];
    popt(p[P_R13], 47.0f, 100000.0f, 1e-3f, &r[M_R13]);
    popt(p[P_R10], 10.0f, 100000.0f, 1e-3f, &r[M_R10]);
    popt(p[P_C8], 5.0f, 10000.0f, 1e-6f, &r[M_C8]);
    popt(p[P_C13], 5.0f, 10000.0f, 1e-6f, &r[M_C13]);
    popt(p[P_C14], 0.1f, 200.0f, 1e-3f, &r[M_C14]);
    popt(p[P_C1], 1.0f, 2000.0f, 1e-3f, &r[M_C1]);
    popt(p[P_VCC], 6.0f, 18.0f, 1.0f, &vcc);

    static const uint8_t cap[NS] = { M_C3, M_C5, M_C16, M_C7, M_C8, M_C9, M_C10, M_C11, M_C12, M_C4, M_C6, M_C13, M_C14, M_C15 };
    for (int i = 0; i < NS; i++) {                                  /* a part change keeps the capacitor voltages */
        float g = g2 * r[cap[i]];
        S.s[i] = full || !(S.g[i] > 0.0f) ? 0.0f : S.s[i] * (g / S.g[i]);
        S.g[i] = g;
    }
    const float *g = S.g;
    float c = 2.0f * FS_KHZ * r[M_C1] * (r[M_R1] + r[M_R2]);        /* C1 at the base rate */
    S.hp_a = c / (1.0f + c) * r[M_R2] / (r[M_R1] + r[M_R2]);
    S.hp_z = (c - 1.0f) / (c + 1.0f);
    S.rin = 0.5f * vcc - 1.5f;

    float gain = clampf(p[P_GAIN], 0.0f, 100.0f) * 0.01f, cl = 1.0f - gain;
    if (p[P_CLEAN] > 0.0f)
        cl = clampf(p[P_CLEAN], 0.0f, 100.0f) * 0.01f;
    /* C3 -> n3; n3 -> R6 C5 -> v+ -> pot; n3 -> R7 -> C16, R19 */
    float ga = pot(PG * gain);
    S.g56 = 1.0f / r[M_R6] + g[S_5];
    S.ka = 1.0f / (S.g56 + ga);
    S.da = ga * S.ka;
    S.g7 = 1.0f / r[M_R7];
    S.i19 = 1.0f / r[M_R19];
    S.k16 = 1.0f / (S.g7 + g[S_16] + S.i19);
    S.x3 = 1.0f / (g[S_3] + S.g56 * S.da + S.g7 * (g[S_16] + S.i19) * S.k16);

    int am = pick(p[P_AMP], 4, r[M_AMP]);
    S.k = bld_amps[am][0] / g2;
    S.ivl = 1.0f / bld_amps[am][1];
    S.rail = clampf(0.5f * vcc - bld_amps[am][2], 0.2f, 9.0f);
    S.gf = 1.0f / r[M_R12] + g[S_8];
    S.igp = 1.0f / (1.0f / r[M_R11] + g[S_7]);
    S.gl = 1.0f / (PG * (1.0f - gain) + r[M_R10] + S.igp);
    S.ig = 1.0f / (S.gf + S.gl);
    S.a = S.gf * S.ig;
    S.kk = S.a * S.k * S.ivl;
    S.ikk = 1.0f / (1.0f + S.kk);

    /* the clean network: t (R5 R8 C6), w (the pot's wiper), nx (behind C10) */
    float gb1 = pot(PG * (1.0f - cl)), gb2 = pot(PG * cl), rest;
    S.g4 = 1.0f / r[M_R5] + g[S_4];
    S.i6 = 1.0f / g[S_6];
    S.g6s = 1.0f / (r[M_R9] + S.i6);
    rest = S.g4 + 1.0f / r[M_R8] + S.g6s;
    S.kt = 1.0f / (rest + gb1);
    S.gbk = gb1 * S.kt;
    S.i11 = 1.0f / g[S_11];
    S.g11s = 1.0f / (r[M_R15] + S.i11);
    S.i12 = 1.0f / g[S_12];
    S.g12s = 1.0f / (r[M_R18] + S.i12);
    S.g17 = 1.0f / r[M_R17];
    S.kw = 1.0f / (S.gbk * rest + gb2 + S.g17 + S.g12s + S.g11s);
    S.g16 = 1.0f / r[M_R16];
    rest = S.g16 + S.g11s * (1.0f - S.g11s * S.kw);
    S.kx = 1.0f / (g[S_10] + rest);
    S.g10k = g[S_10] * S.kx;

    S.i9 = 1.0f / g[S_9];
    S.gs = 1.0f / (r[M_R13] + S.i9);
    S.gd = S.gs + S.g10k * rest;
    S.igd = 1.0f / S.gd;
    int dp = pick(p[P_DP], 6, r[M_DP]), dn = pick(p[P_DN], 6, r[M_DN]);
    S.nd = (dp != 4) + (dn != 4);
    S.dkp = bld_diodes[dp][0];
    S.dlp = bld_diodes[dp][1];
    S.dkn = bld_diodes[dn][0];
    S.dln = bld_diodes[dn][1];
    S.isd = bld_diodes[dp][2] - bld_diodes[dn][2];
    float l2 = log2_up(4.0f * S.rail * S.gs + 8.0f * S.g10k * rest);
    S.vmp = clampf((l2 - S.dlp) / S.dkp, 0.0f, 20.0f);
    S.vmn = clampf((l2 - S.dln) / S.dkn, 0.0f, 20.0f);
    S.d = clampf(S.d, -S.vmn, S.vmp);

    /* summing and tone stages */
    S.zs = 1.0f / (1.0f / r[M_R20] + g[S_13]);
    S.gsrc = S.i19 + S.g16 + S.g17 + S.g12s;                        /* sources taken as stiff behind their resistors */
    S.zsat = 1.0f / (1.0f / S.zs + S.gsrc);
    float t = clampf(p[P_TREB], 0.0f, 100.0f) * 0.01f;
    float gta = 1.0f / (r[M_R21] + PT * (1.0f - t)), gtb = 1.0f / (r[M_R23] + PT * t), kw = 1.0f / (gta + gtb + g[S_14]);
    float ko = 1.0f / (1.0f / r[M_R24] + g[S_14] * gtb * kw);
    S.kwa = gta * kw;
    S.kwb = gtb * kw;
    S.kws = kw;
    S.ka2 = -ko * (1.0f / r[M_R22] + g[S_14] * gta * kw);
    S.ks14 = ko * (gta + gtb) * kw;
    S.g22 = 1.0f / r[M_R22];
    S.g24 = 1.0f / r[M_R24];
    S.kmw = (gta + gtb) * kw;                                       /* w - mj falls by this much per volt at mj */
    S.kmj = 1.0f / (S.g22 + S.g24 + g[S_14] * S.kmw);
    S.hi = 1.5f * vcc - 3.3f;                                       /* charge pump: 2 vcc - 1.8 and -(vcc - 0.4) */
    S.lo = -1.5f * vcc + 1.9f;
    S.i15 = 1.0f / g[S_15];
    S.g15s = 1.0f / (r[M_R25] + PV + S.i15);
}

static void set_level(const float *p)
{
    float a = taper_log(p[P_OUT]), lo = a * PV, hi = (1.0f - a) * PV + 0.56f;
    S.lev = lo / (1.0f + lo * hi / (lo + hi) * (1.0f / RLOAD)) * BLD_OUT;
}

static void restart(const float *params)
{
    for (int i = 0; i < NP; i++)
        S.p[i] = params[i];
    design(params, 1);
    set_level(params);
    for (int l = 0; l < BLD_OS_LOG2; l++)
        for (int i = 0; i < 2 * HB_N + 2; i++)
            S.up[l][i] = S.dn[l][i] = 0.0f;
    S.hpx = S.hpy = S.sl = S.vo = S.d = 0.0f;
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    restart(params);
}

/* In: the input buffer's output. Out: x = the gain op-amp's output, mix = current of the bass path, cl = the input. */
static __attribute__((noinline)) void run_gain(float *restrict x, float *restrict mix, float *restrict cl, int n)
{
    const float g3 = S.g[S_3], g5 = 2.0f * S.g[S_5], g16 = 2.0f * S.g[S_16], g56 = S.g56, ka = S.ka, da = S.da;
    const float g7 = S.g7, k16 = S.k16, x3 = S.x3, i19 = S.i19, rin = S.rin;
    const float gl = S.gl, igp = S.igp, ig = S.ig, a = S.a, k = S.k, ivl = S.ivl, kk = S.kk, ikk = S.ikk, rail = S.rail;
    const float g8 = 2.0f * S.g[S_8], gc7 = 2.0f * S.g[S_7];
    float s3 = S.s[S_3], s5 = S.s[S_5], s16 = S.s[S_16], s7 = S.s[S_7], s8 = S.s[S_8], sl = S.sl, vo = S.vo;
    for (int i = 0; i < n; i++) {
        float v0 = clampf(x[i], -rin, rin);
        cl[i] = v0;
        float n3 = x3 * MA(g3, v0, MA(s5, da, MA(g7 * k16, s16, -s3)));
        float vp = ka * MA(g56, n3, -s5), v16 = k16 * MA(g7, n3, s16);
        s3 = MA(2.0f * g3, v0 - n3, -s3);
        s5 = MA(g5, n3 - vp, -s5);
        s16 = MA(g16, v16, -s16);
        mix[i] = v16 * i19;

        float e7 = s7 * igp, b = ig * MA(gl, e7, -s8), h = vo + sl;
        /* u + kk tanh u = c, u = (v+ - v-) / vl: started below the root, Newton climbs to it without overshoot */
        float c = (vp - b - a * h) * ivl, q = c < 0.0f ? -c : c, u = q * ikk;
        if (q - kk > u)
            u = q - kk;
        float th;
        int it = 0;
        for (;;) {
            if (u < 0.15f)
                th = u * MA(u * u, MA(u * u, 2.0f / 15.0f, -1.0f / 3.0f), 1.0f);
            else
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
        float m = MA(a, vo, b), il = gl * (m - e7);
        s7 = MA(gc7, igp * (il + s7), -s7);
        s8 = MA(g8, vo - m, -s8);
        x[i] = vo;
    }
    S.s[S_3] = s3;
    S.s[S_5] = s5;
    S.s[S_16] = s16;
    S.s[S_7] = s7;
    S.s[S_8] = s8;
    S.sl = sl;
    S.vo = vo;
}

/* C9 R13, the diodes, C10 and the clean network. Adds both paths' currents to mix. */
static inline __attribute__((always_inline)) void clip_loop(const float *restrict x, float *restrict mix, const float *restrict cl,
                                                            int n, const int nd)
{
    const float gs = S.gs, i9 = S.i9, gd = S.gd, igd = S.igd, vmp = S.vmp, vmn = -S.vmn;
    const float dkp = S.dkp, dlp = S.dlp, dkn = -S.dkn, dln = S.dln, isd = S.isd;
    const float qkp = dkp * 0.693147180559945f, qkn = dkn * 0.693147180559945f;
    const float g4 = S.g4, gc4 = 2.0f * S.g[S_4], g6s = S.g6s, i6 = S.i6, kt = S.kt, gbk = S.gbk, kw = S.kw, g11s = S.g11s;
    const float i11 = S.i11, g12s = S.g12s, i12 = S.i12, g17 = S.g17, kx = S.kx, g10k = S.g10k, g10 = 2.0f * S.g[S_10], g16 = S.g16;
    float s9 = S.s[S_9], s10 = S.s[S_10], s11 = S.s[S_11], s12 = S.s[S_12], s4 = S.s[S_4], s6 = S.s[S_6], d = S.d;
    for (int i = 0; i < n; i++) {
        float e6 = s6 * i6, e11 = s11 * i11, e12 = s12 * i12, v0 = cl[i];
        float rt = MA(g4, v0, MA(g6s, e6, -s4));
        float rw = MA(gbk, rt, MA(g12s, e12, -g11s * e11));
        float rx = MA(g11s, MA(kw, rw, e11), -s10);
        float v9 = MA(-s9, i9, x[i]);
        float c = MA(gs, v9, MA(g10k, rx, s10)), dl = c * igd;  /* dl: without diodes, always beyond the solution */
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
                float dd = (c - MA(gd, d, ep - en - isd)) / MA(ep, qkp, MA(-en, qkn, gd)), o = d;
                d = clampf(d + dd, vmn, vmp);
                dd = d - o;
                if (dd < 0.003f && dd > -0.003f)
                    break;
            }
        } else {
            d = dl;
        }
        float nx = MA(g10k, d, kx * rx), w = kw * MA(g11s, nx, rw), t = MA(kt, rt, gbk * w);
        s9 = MA(2.0f * gs, v9 - d, s9);
        s10 = MA(g10, d - nx, -s10);
        s11 = MA(2.0f * g11s, nx - w - e11, s11);
        float ic = g12s * (w - e12);
        s12 = MA(2.0f, ic, s12);
        s6 = MA(2.0f * g6s, t - e6, s6);
        s4 = MA(gc4, v0 - t, -s4);
        mix[i] = MA(g16, nx, MA(g17, w, mix[i] + ic));
    }
    S.s[S_9] = s9;
    S.s[S_10] = s10;
    S.s[S_11] = s11;
    S.s[S_12] = s12;
    S.s[S_4] = s4;
    S.s[S_6] = s6;
    S.d = d;
}

static __attribute__((noinline)) void run_clip(int n)
{
    if (S.nd == 2)
        clip_loop(S.x, S.mix, S.cl, n, 2);
    else if (S.nd == 1)
        clip_loop(S.x, S.mix, S.cl, n, 1);
    else
        clip_loop(S.x, S.mix, S.cl, n, 0);
}

/* The summing op-amp, the Treble stage, the Output pot. */
static __attribute__((noinline)) void run_tone(const float *restrict mix, float *restrict x, int n, float lev)
{
    const float zs = S.zs, g13 = 2.0f * S.g[S_13], g14 = 2.0f * S.g[S_14], ka2 = S.ka2, ks14 = S.ks14, lo = S.lo, hi = S.hi;
    const float gsrc = S.gsrc, zsat = S.zsat, gc14 = S.g[S_14], kwa = S.kwa, kwb = S.kwb, kws = S.kws, g15s = S.g15s, i15 = S.i15, dl = (S.lev - lev) / (float)n;
    float s13 = S.s[S_13], s14 = S.s[S_14], s15 = S.s[S_15];
    for (int i = 0; i < n; i++) {
        float vf = zs * (mix[i] + s13);                         /* across R20 and C13; the output is -vf */
        float v2 = -vf;
        if (__builtin_expect(!(v2 < hi && v2 > lo), 0)) {       /* at its swing: the - input moves with the sources */
            v2 = v2 > 0.0f ? hi : lo;
            vf = MA(-gsrc, v2, mix[i] + s13) * zsat;
        }
        s13 = MA(g13, vf, -s13);
        float o = MA(ka2, v2, ks14 * s14), w14;
        if (__builtin_expect(!(o < hi && o > lo), 0)) {
            o = o > 0.0f ? hi : lo;
            float w0 = MA(kwa, v2, MA(kwb, o, kws * s14));      /* C14's left end with the - input at 0 */
            float mj = (MA(S.g22, v2, MA(S.g24, o, MA(gc14, w0, -s14)))) * S.kmj;
            w14 = w0 - mj * S.kmw;
        } else {
            w14 = MA(kwa, v2, MA(kwb, o, kws * s14));
        }
        s14 = MA(g14, w14, -s14);
        float ip = g15s * MA(-i15, s15, o);
        s15 = MA(2.0f, ip, s15);
        lev += dl;
        x[i] = ip * lev;
    }
    S.s[S_13] = s13;
    S.s[S_14] = s14;
    S.s[S_15] = s15;
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key,
          const uint8_t *restrict enable)
{
    (void)key;
    if (*enable == 0)
        return;
    int part = 0;
    for (int i = 0; i < NP; i++)
        if (i != P_OUT)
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
#if BLD_OS_LOG2 > 1
    up2(S.up[1], hb_coef2, HB_N2, x, 2 * m);
#endif
#if BLD_OS_LOG2 > 2
    up2(S.up[2], hb_coef2, HB_N2, x, 4 * m);
#endif
    run_gain(x, S.mix, S.cl, m * OS);
    run_clip(m * OS);
    run_tone(S.mix, x, m * OS, lev);
#if BLD_OS_LOG2 > 2
    down2(S.dn[2], hb_coef2, HB_N2, x, 4 * m);
#endif
#if BLD_OS_LOG2 > 1
    down2(S.dn[1], hb_coef2, HB_N2, x, 2 * m);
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
