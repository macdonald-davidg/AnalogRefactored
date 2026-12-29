# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Free Filter: Envelope filter, all controls. The envelope filter with everything on the outside: quacks up or down, four ranges, Attack and Decay of its own. Sweep Off parks the filter where Intensity says. Try it behind a fuzz.
Attack, Decay, four ranges an octave apart, Color up to a whistle, clean Blend, sweeps up or down, and an envelope that can be switched off for a parked filter. Mode: 0 low-pass, 1 band-pass, 2 high-pass. Sweep: 0 Up, 1
Down, 2 Off (Intensity moves the filter by hand). Trigger: 0 the whole signal, 1 its highs. OUR MODEL: the photoresistors (GL5537 behind a green LED) as R = 25 kOhm at 1 mA, falling with I^0.8, 2 MOhm in the dark, faster
on than off (LDR ms); LEDs of 1.9 V; the detector's bias just below the point where they light. The Moog switch is left out.
"""
NAME, ID, DOC, SLOT = "Free Filter", 0x1D3, "", "MOD"
from kit import *
PARTS = "R3 100k R5 4k7 R7 1M8 R8 100R R9 1k5 R10 330R R11 330R R13 10k R14 10k R15 1k5 R17 10k R18 220k R19 120k C3 10u C5 22n C6 470n C7 10u C8 10u C10 2n2 C11 3n3 C12 6n8 C13 15n C14 2n2 C15 3n3 C16 6n8 C17 15n PS 10k PC 100k PA 5k PD 100k PI 1k RL 25 TOFF 25"
KIT_UNUSED = "R1 R2 R4 R6 R12 R16 R20 R21 R22 R23 C1 C2 C4 C9 C18 C19 C20".split()
KNOBS = [F("Sens", "sens", 70), F("Color", "color", 75), F("Intensity", "inten", 90), F("Attack", "att", 10), F("Decay", "dec", 35), F("Blend", "blend", 100), SW("Mode", "mode", 2), SW("Range", "range", 3, 2), SW("Sweep", "sweep", 2), SW("Trigger", "trig", 1), F("Level", "vol", 50, 20),
         PK("LDR k", "RL", 1, 2, 200), PK("LDR ms", "TOFF", 1, 5, 200), PK("Hold uF", "C7", 1, .5, 100, .5), SUP(7)]
OS, OUT, GAINKEY, HOLD, LIMIT = 1, 10.0, "sens", dict(sweep=2), 90
LET = """ca = C10+ifgt(range,2.5,0,ifgt(range,1.5,C11,ifgt(range,0.5,C12,C13)))
cb = C14+ifgt(range,2.5,0,ifgt(range,1.5,C15,ifgt(range,0.5,C16,C17)))
ih = 0.05*powb(200,lin(inten))
ld = RL*powm(ih)
ra = par(min(ld,2000),R18)
rb = par(min(ld,2000),R19)
q3 = 3*R15/(R15+PC*(1-lin(color)))"""
STAGES = [dict(what="input", out="o", net="C IN b C8\nR b 0 R13\nOA b o o\n"),
          dict(what="output", out="w", net="~DP IN 0 NONE\nC IN w C3\nR w 0 R3\n")]
STATE = """
static struct { float s1, s2, c, env, led, r; } X;
static struct { float ga, gb, qk, gs, gd, up, dis, va, gi, off, rl, r18, r19, ih, lim, dry, wet; int mode, sweep; } Y;
static float ldr(float i) { return cmin(Y.rl * fexp2(-0.8f * clog2(cmax(i, 0.0001f))), 2000.0f); }"""
DESIGN = """
    const float dt = 1.0f / (44.1f * (1 << OS_LOG2));
    Y.ga = 0.5f * dt / l_ca;
    Y.gb = 0.5f * dt / l_cb;
    Y.qk = l_q3;
    Y.rl = r[M_RL];
    Y.r18 = r[M_R18];
    Y.r19 = r[M_R19];
    Y.off = 1.0f - fexp2(-CLOG2E * (64.0f / 44.1f) / r[M_TOFF]);
    float sn = k_lin(p[P_SENS]), r5 = r[M_R5] + r[M_PS] * sn * (1.0f - sn);
    Y.gs = sn * r[M_R7] / r5;                                       /* the detector amplifier, then how fast its coupling capacitor follows */
    Y.gd = dt / (r5 * (p[P_TRIG] > 0.5f ? r[M_C5] : r[M_C6]));
    Y.up = 1.0f - fexp2(-CLOG2E * dt / ((r[M_R8] + r[M_PA] * k_lin(p[P_ATT]) + 0.03f) * r[M_C7]));
    Y.dis = 1.0f - fexp2(-CLOG2E * dt / ((r[M_R9] + r[M_PD] * k_alog(p[P_DEC])) * r[M_C7]));
    Y.gi = 1.0f / (r[M_R10] + r[M_PI] * (1.0f - k_lin(p[P_INTEN])) + 0.5f * r[M_R11]);      /* two LEDs side by side, each behind its resistor */
    Y.va = va;
    Y.lim = 0.5f * va - 1.2f;
    Y.ih = l_ih;
    float b = k_lin(p[P_BLEND]);
    Y.dry = (1.0f - b) * k_alog(p[P_VOL]);
    Y.wet = b * k_alog(p[P_VOL]);
    Y.mode = pick(p[P_MODE], 3);
    Y.sweep = pick(p[P_SWEEP], 3);
    (void)l_ra;
    (void)l_rb;
    if (full) {
        X.s1 = X.s2 = X.c = X.env = 0.0f;
        X.led = Y.sweep == 2 ? Y.ih : 0.0001f;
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
    float i = Y.sweep == 2 ? Y.ih : Y.sweep ? 0.5f * (Y.va - 1.9f - X.env) * Y.gi : 0.5f * (X.env - 1.9f) * Y.gi;
    i = clampf(i, 0.0001f, 20.0f);
    X.led = Y.sweep == 2 ? i : X.led + (i > X.led ? 0.38f : Y.off) * (i - X.led);
    float to = ldr(X.led), r = X.r, dr = (to - r) / (float)n;
    X.r = to;
    for (int j = 0; j < n; j++) {
        r += dr;
        float in = STEP0(x[j]), a = Y.ga * (r + Y.r18) / (r * Y.r18), b = Y.gb * (r + Y.r19) / (r * Y.r19);
        /* h = -in - l + q b;  b, l: inverting integrators */
        float h = ((Y.qk + b) * X.s1 - in - X.s2) / (1.0f + a * (Y.qk + b));
        h = clampf(h, -Y.lim, Y.lim);
        float bp = clampf(MA(-a, h, X.s1), -Y.lim, Y.lim), l = clampf(MA(-b, bp, X.s2), -Y.lim, Y.lim);
        X.s1 = MA(-a, h, bp);
        X.s2 = MA(-b, bp, l);
        float e = in - X.c;                                         /* the detector: rests just below the LEDs' light, one diode, the capacitor of the hold */
        X.c = MA(Y.gd, e, X.c);
        float pk = clampf(1.8f - Y.gs * e, 0.0f, Y.va - 1.5f) - 0.1f;
        X.env = pk > X.env ? MA(Y.up, pk - X.env, X.env) : MA(-Y.dis, X.env, X.env);
        x[j] = STEP1(Y.dry * in + Y.wet * (Y.mode == 0 ? l : Y.mode == 1 ? bp : h));
    }
}
"""
REFNET = """
C IN b C8
R b 0 R13
OA b o o
R o n R13
R n hp R14
R n lp R17
R p 0 R15
R p bp PC*(1-lin(color))
OS p n hp 0 va/2-1.2
R hp m1 ra
C m1 bp ca
OS 0 m1 bp 0 va/2-1.2
R bp m2 rb
C m2 lp cb
OS 0 m2 lp 0 va/2-1.2
R bp s ifgt(abs(mode-1),0.5,1000000000,0.0001)
R lp s ifgt(mode,0.5,1000000000,0.0001)
R hp s ifgt(mode,1.5,0.0001,1000000000)
OA s sb sb
R o x 1000*lin(blend)+0.001
R x sb 1000*(1-lin(blend))+0.001
OA x xb xb
R xb yy 1*(1-alog(vol))
R yy 0 1*alog(vol)
OA yy y y
C y out C3
R out 0 R3
"""
