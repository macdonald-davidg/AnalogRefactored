# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Twin Filter: Two filters, every note. Two sharp filters that open together with every note, like a mouth: made for bass, odd and vocal on guitar. Fuzz sends a hard-clipped copy through the filters. Low and High set how far each one opens; Blend brings the clean sound back.
one envelope moves two sharp filters at once, a low and a high one, so that a note opens like a mouth; Fuzz sends the detector's half wave through them instead of the clean sound. Low and High are its two trimmers
inside, Blend and Level are ours. The filters pass the lows at gain 1 and peak where they stand. OUR MODEL: a transistor without collector current of its own as a resistor that falls with its base current (gain 400, 5
backwards: 4.4 kOhm at 1 uA), beside 47 kOhm; the op-amps ideal down to 0.1 V (detector) and within 1 V of the supply (filters).
"""
NAME, ID, DOC, SLOT = "Twin Filter", 0x1D4, "", "MOD"
from kit import *
PARTS = "RI 470k RF 470k RP 47k RB 22k RS 4k7 RG 220k RD 100R RH 330k RX 100k RY 47k RO 2k7 RL 47k CI 47n CS 470n CH 4.7u CX 47n CL 22n CT 4n7 CO 1u PS 10k PT 10k"
KNOBS = [F("Sens", "sens", 75), SW("Fuzz", "fuzz", 1), F("Low", "low", 75), F("High", "high", 75), F("Blend", "blend", 100), F("Level", "vol", 50, 20), PK("Low nF", "CL", 1e-3, 1, 220), PK("High nF", "CT", 1e-3, .5, 100, .5), PK("Peak k", "RF", 1, 47, 2000, 1), PK("Decay uF", "CH", 1, .5, 47, .5), PK("In nF", "CI", 1e-3, 1, 470), SUP(7)]
OS, OUT, GAINKEY, HOLD, LIMIT = 1, 10.0, "sens", dict(sens=0, fuzz=0), 90
STAGES = [dict(what="input", out="b", net="C IN b CI\nR b 0 par(220,0.5*RI)\n"),
          dict(what="output", out="w", net="~DP IN 0 NONE\nR IN a 0.5*RO\nC a w CO\nR w 0 RL\n")]
STATE = """
typedef struct { float v1, v2, i1, i2, g; } peak_t;
static struct { peak_t a, b; float c, env, x, q; } X;
static struct { float ga, gb, gi, gf, gp, gs, gd, up, dis, va, lim, low, high, lowb, highb, rb, xk, xg, dry, wet; int fuzz; } Y;
static void rest(peak_t *f)
{
    f->v1 = f->v2 = 0.0f;
    f->i1 = f->i2 = 0.0f;
    f->g = Y.gp;
}
/* one filter: input resistor and RF at the op-amp's input, a capacitor from there and one from the output to the node the transistor pulls down */
static float peak(peak_t *restrict f, float in, float g, float gx)
{
    float j1 = -g * f->v1 - f->i1, j2 = -g * f->v2 - f->i2;         /* trapezoid: i = g v + j; v1 = node (less the input's voltage, 0 while the op-amp works), v2 = node - output */
    /* node: i1 + i2 + gx v = 0; input: in gi + out gf + i1 = 0 */
    float d = 1.0f / (2.0f * g + gx), k = g * d, v0 = -(j1 + j2) * d;          /* node = k out + v0 */
    float o = -(in * Y.gi + g * v0 + j1) / (Y.gf + g * k);
    if (__builtin_expect(o > Y.lim || o < -Y.lim, 0)) {             /* the op-amp at its end: its input is held no longer and moves to u. Left at 0, the capacitors' memories swung from sample to sample for ever, at 22 kHz (seen on the pedal, 2026-12-26) */
        o = clampf(o, -Y.lim, Y.lim);
        float t = 1.0f / (Y.gi + Y.gf + g), b = (in * Y.gi + o * Y.gf + j1) * t, w = g * t;          /* u = b + w v */
        float v = (g * (b + o) - j1 - j2) / (2.0f * g + gx - g * w), u = MA(w, v, b);
        f->v1 = v - u;
        f->i1 = MA(g, v - u, j1);
        f->v2 = v - o;
        f->i2 = MA(g, v - o, j2);
        return o;
    }
    float v = MA(k, o, v0);
    f->v1 = v;
    f->i1 = MA(g, v, j1);
    f->v2 = v - o;
    f->i2 = MA(g, v - o, j2);
    return o;
}"""
DESIGN = """
    const float dt = 1.0f / (44.1f * (1 << OS_LOG2));
    Y.ga = 2.0f * r[M_CL] / dt;
    Y.gb = 2.0f * r[M_CT] / dt;
    Y.gi = 1.0f / r[M_RI];
    Y.gf = 1.0f / r[M_RF];
    Y.gp = 1.0f / r[M_RP];
    float sn = k_lin(p[P_SENS]), rs = r[M_RS] + r[M_PS] * sn * (1.0f - sn);
    Y.gs = sn * r[M_RG] / rs;
    Y.gd = dt / (rs * r[M_CS]);
    Y.up = 1.0f - fexp2(-CLOG2E * dt / ((r[M_RD] + 0.03f) * r[M_CH]));
    Y.dis = 1.0f - fexp2(-CLOG2E * dt / (k_par(r[M_RH], 2000.0f) * r[M_CH]));
    Y.va = va;
    Y.lim = 0.5f * va - 1.0f;
    float a = k_lin(p[P_LOW]), b = k_lin(p[P_HIGH]);
    Y.lowb = 1.0f / (r[M_RB] + r[M_PT] * a * (1.0f - a));
    Y.highb = 1.0f / (r[M_RB] + r[M_PT] * b * (1.0f - b));
    Y.low = a * Y.lowb;
    Y.high = b * Y.highb;
    Y.rb = 229.0f;                                                  /* conductance of the transistor for 1 mA into its base, 1/kOhm */
    Y.xk = r[M_RY] / (r[M_RX] + r[M_RY]);
    Y.xg = dt / ((r[M_RX] + r[M_RY]) * r[M_CX]);
    Y.fuzz = p[P_FUZZ] > 0.5f;
    float q = k_alog(p[P_VOL]);
    Y.wet = k_lin(p[P_BLEND]) * q;
    Y.dry = (1.0f - k_lin(p[P_BLEND])) * q;
    if (full) {
        rest(&X.a);
        rest(&X.b);
        X.c = X.env = X.x = 0.0f;
    }"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    float s = X.a.v1 + X.a.v2 + X.a.i1 + X.a.i2 + X.b.v1 + X.b.v2 + X.b.i1 + X.b.i2;
    if (!(X.env >= 0.0f && X.env < 99.0f) || !(X.c > -99.0f && X.c < 99.0f) || !(X.x > -99.0f && X.x < 99.0f) || !(s > -1e5f && s < 1e5f) || !(X.a.g > 0.0f && X.b.g > 0.0f)) {
        rest(&X.a);
        rest(&X.b);
        X.c = X.env = X.x = 0.0f;
    }
    float e = cmax(X.env - 0.6f, 0.0f);                             /* Q1 */
    float ia = cmax(e * Y.low - 0.5f * Y.lowb, 0.0f), ib = cmax(e * Y.high - 0.5f * Y.highb, 0.0f);
    float ta = Y.gp + Y.rb * ia, tb = Y.gp + Y.rb * ib;
    float ga = X.a.g, gb = X.b.g, da = (ta - ga) / (float)n, db = (tb - gb) / (float)n;
    for (int j = 0; j < n; j++) {
        ga += da, gb += db;
        float in = STEP0(x[j]), u = in - X.c;
        X.c = MA(Y.gd, u, X.c);
        float d = clampf(-Y.gs * u, 0.1f, Y.va - 1.2f), pk = d - 0.6f;          /* the detector: one half wave, down to ground */
        X.env = pk > X.env ? MA(Y.up, pk - X.env, X.env) : MA(-Y.dis, X.env, X.env);
        float h = d - X.x;
        X.x = MA(Y.xg, h, X.x);
        float f = Y.fuzz ? h * Y.xk : in;
        x[j] = STEP1(Y.dry * in + Y.wet * 0.5f * (peak(&X.a, f, Y.ga, ga) + peak(&X.b, f, Y.gb, gb)));
    }
    X.a.g = ta;
    X.b.g = tb;
}
"""
REFNET = """
C IN b CI
R b 0 par(220,0.5*RI)
OA b f f
R f m1 RI
R m1 o1 RF
C m1 x1 CL
C x1 o1 CL
R x1 0 RP
OS 0 m1 o1 0 va/2-1
R f m2 RI
R m2 o2 RF
C m2 x2 CT
C x2 o2 CT
R x2 0 RP
OS 0 m2 o2 0 va/2-1
R o1 s 1000
R o2 s 1000
OA s sb sb
R sb mx 0.001+1000*(1-lin(blend))
R mx f 0.001+1000*lin(blend)
OA mx my my
R my ro 0.5*RO
C ro w CO
R w out RL*(1-alog(vol))
R out 0 RL*alog(vol)
"""
