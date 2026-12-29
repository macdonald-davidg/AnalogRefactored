# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Env Filter: Funk envelope filter. The funk envelope filter: opens with your picking. Use a clean, strong signal and set Gain so that soft notes just move it.
state-variable filter whose two resistors are photocouplers lit by the envelope of the playing. Filter: 0 low-pass, 1 band-pass, 2 high-pass. Range: 0 Lo, 1 Med, 2 Hi. Sweep: 0 Up, 1 Down, 2 our addition: no envelope,
Bias moves the filter by hand (for an expression pedal). OUR MODEL: the photocouplers as in Trem (R = 5 kOhm (I / 10 mA)^-0.8, 3 ms on, 25 ms off).
"""
NAME, ID, DOC, SLOT = "Env Filter", 0x13D, "", "MOD"
from kit import *
PARTS = "R1 3k3 R2 120k R4 4k7 R5 12k R6 390k R7 22k R8 22k R9 220k R10 220k R11 560R R12 22k R13 12k R15 1M R16 330R R17 47k R22 680R C1 1u C2 10p C4 2n2 C5 1n C6 1n8 C10 1u C11 2.2u C12 4.7u PG 1M PQ 250k PB 5k PV 100k RL 5 TOFF 25"
KIT_UNUSED = "R7 R8 R10 R16".split()
KNOBS = [F("Gain", "gain", 55), F("Peak", "peak", 60), F("Volume", "vol", 70, 20), SW("Filter", "mode", 2, 1), SW("Range", "range", 2, 1), SW("Sweep", "sweep", 2), F("Bias", "bias"), PK("Decay uF", "C12", 1, .5, 47, .5), PK("LDR ohm", "RL", 1e-3, 200, 10000, 100),
         PK("LDR ms", "TOFF", 1, 5, 200), PK("Peak k", "R5", 1, 2, 100), SUP(7)]
OS, OUT, GAINKEY, HOLD, LIMIT = 1, 4.0, "gain", dict(sweep=2), 90
LET = """cc = C6+ifgt(range,1.5,0,ifgt(range,0.5,C5,C4))
ih = 0.02*powb(300,lin(bias))
ro = par(RL*powm(ih/10),R9)
rq = R5+par(PQ*alog(peak)+0.001,R6)"""
STAGES = [dict(what="input amplifier", out="o", net="R IN a R1+PG*alog(100-gain)\nC a m C1\nR m o R2\nC m o C2\nOS 0 m o 0 va-1.5\n"),
          dict(what="output", out="w", net="~DP IN 0 NONE\nR IN a R11\nC a b C10\nR b w PV*(1-alog(vol))\nR w 0 PV*alog(vol)\n")]
STATE = """
static struct { float s1, s2, c, env, led, r; } X;
static struct { float a, b, tc, rl, off, ga, dis, va, gi, gd, ih, lim, r9; int mode, sweep; } Y;
static float ldr(float i) { float q = Y.rl * fexp2(-0.8f * clog2(cmax(i, 0.002f) * 0.1f)); return q * Y.r9 / (q + Y.r9); }"""
DESIGN = """
    const float dt = 1.0f / (44.1f * (1 << OS_LOG2));
    float gx = 1.0f / r[M_R4], gq = 1.0f / l_rq;
    Y.a = 2.0f * gx / (gx + gq);
    Y.b = 2.0f * gq / (gx + gq);
    Y.tc = 0.5f * dt / l_cc;
    Y.rl = r[M_RL];
    Y.r9 = r[M_R9];
    Y.off = 1.0f - fexp2(-CLOG2E * (64.0f / 44.1f) / r[M_TOFF]);
    float ri = p[P_SWEEP] > 0.5f ? k_par(r[M_R12], r[M_R13]) : r[M_R12];
    Y.ga = r[M_R15] / ri;                                           /* the rectifier's gain; C11 before it */
    Y.gd = dt / (ri * r[M_C11]);
    Y.dis = 1.0f / (r[M_R17] * r[M_C12] * 88.2f);
    Y.gi = 1.0f / (r[M_R22] + r[M_PB] * k_lin(p[P_BIAS]) + 0.001f);
    Y.va = va;
    Y.lim = va - 1.5f;
    Y.ih = l_ih;
    (void)l_ro;
    Y.mode = pick(p[P_MODE], 3);
    Y.sweep = pick(p[P_SWEEP], 3);
    if (full) {
        X.s1 = X.s2 = X.c = X.env = 0.0f;
        X.led = Y.sweep == 2 ? Y.ih : 0.005f;
        X.r = ldr(X.led);
    }"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.env >= -1.0f && X.env < 99.0f) || !(X.led >= 0.0f && X.led < 99.0f) || !(X.s1 > -999.0f && X.s1 < 999.0f) || !(X.s2 > -999.0f && X.s2 < 999.0f) || !(X.c > -99.0f && X.c < 99.0f)) {
        X.s1 = X.s2 = X.c = X.env = 0.0f;
        X.led = Y.ih;
    }
    float i = Y.sweep == 2 ? Y.ih : Y.sweep ? (0.8f * Y.va - X.env) * Y.gi : X.env * Y.gi;
    i = clampf(i, 0.005f, 20.0f);
    X.led = Y.sweep == 2 ? i : X.led + (i > X.led ? 0.38f : Y.off) * (i - X.led);
    float to = ldr(X.led), r = X.r, dr = (to - r) / (float)n;
    X.r = to;
    for (int j = 0; j < n; j++) {
        r += dr;
        float in = STEP0(x[j]), g = Y.tc / r;
        float h = (Y.a * in + (Y.b + g) * X.s1 - X.s2) / (1.0f + g * (Y.b + g));
        h = clampf(h, -Y.lim, Y.lim);
        float b = clampf(MA(-g, h, X.s1), -Y.lim, Y.lim), l = clampf(MA(-g, b, X.s2), -Y.lim, Y.lim);
        X.s1 = MA(-g, h, b);
        X.s2 = MA(-g, b, l);
        float e = in - X.c;                                         /* the detector: positive peaks of the inverted signal, through one diode */
        X.c = MA(Y.gd, e, X.c);
        float pk = clampf(-Y.ga * e, 0.0f, Y.lim) - 0.6f;
        X.env = pk > X.env ? X.env + 0.0073f * (pk - X.env) : X.env - Y.dis * (X.env + Y.va);      /* 330 ohm into the capacitor; 47 k to the negative supply */
        X.env = cmax(X.env, 0.0f);
        x[j] = STEP1(Y.mode == 0 ? l : Y.mode == 1 ? b : h);
    }
}
"""
REFNET = """
R IN i R1+PG*alog(100-gain)
C i m C1
R m o R2
C m o C2
OS 0 m o 0 va-1.5
R o p R4
R p bp rq
R n lp R8
R n hp R7
OS p n hp 0 va-1.5
R hp m1 ro
C m1 bp cc
OS 0 m1 bp 0 va-1.5
R bp m2 ro
C m2 lp cc
OS 0 m2 lp 0 va-1.5
R bp s ifgt(abs(mode-1),0.5,1000000000,0.0001)
R lp s ifgt(mode,0.5,1000000000,0.0001)
R hp s ifgt(mode,1.5,0.0001,1000000000)
R s a R11
C a b C10
R b out PV*(1-alog(vol))
R out 0 PV*alog(vol)
"""
