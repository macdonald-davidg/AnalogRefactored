# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Chorus: Warm compact chorus. A compact chorus: warm, round, never sickly.
pre-emphasis, bucket-brigade delay between two filters, triangle oscillator, and a mixer that undoes the emphasis. 0 only lowers the wet signal). The oscillator's rate follows from its parts (0.3 to 3.6 Hz). 3.4 ms with
Depth at 0, 2.2 to 4.5 ms at 100 (knob Delay ms moves all of it). the delay chip as an ideal delay with a soft limit near 1.5 V. Rate 0 stops the sweep. The emitter followers of both filters are in, with their own faint
second harmonic.
"""
NAME, ID, DOC, SLOT = "Chorus", 0x139, "", "MOD"
from kit import *
PARTS = """R1 1k R2 470k R3 10k R4 10k R5 47k R7 47k R8 47k R9 47k R10 10k R11 470R R12 100k R13 100k R14 10k R15 10k R16 10k R17 10k R18 4k7 R19 56k R20 330k R21 10k R22 10k R23 10k R24 10k R25 1M R26 47k
 R30 47k R31 33k R32 10k R33 1M R34 220k C1 47n C2 470n C3 6n8 C4 100p C5 100p C6 6n8 C7 1u C8 33n C9 3n3 C10 8n2 C11 470p C13 33n C14 3n3 C15 8n2 C16 470p C17 33n C19 100n C20 10n PR 100k PM 250k T0 3.35"""
KIT_UNUSED = "R2 R3 R12 R18 R19".split()
KNOBS = [F("Rate", "rate", 40), F("Depth", "depth"), F("Mix", "mix", 100), PK("Delay ms", "T0", 1, 1, 15, .1, (1.5, 12)), PK("Emph nF", "C3 C6", 1e-3, .5, 47, .1), PK("Filter nF", "C9 C14", 1e-3, .5, 22, .1), PK("LFO nF", "C19", 1e-3, 20, 1000, 10), SUP()]
OS, OUT, GAINKEY, HOLD, LIMIT = 1, 1.0, "mix", dict(rate=0), 85
_lpf = "C IN a {0}\nR a VB {1}\nR a b {2}\nC b 0 {3}\nR b c {4}\nC c f {5}\nR c d {6}\nC d 0 {7}\nQA VA d f N 400\nR f 0 {8}\n"
STAGES = [dict(what="input and pre-emphasis", out="o", net="""
C IN g C1
R g 0 R2
OA g e e
C e a C2
R a m R5
C a b C3
R b m R4
R m o R7
C m o C4
OS VB m o
""", dc="0"), dict(what="filter in front of the delay chip", out="f", net=_lpf.format("C8", "R13", "R14", "C9", "R15", "C10", "R16", "C11", "par(R17,R18+100)")),
    dict(what="filter behind it", out="wt", net=_lpf.format("C13", "R20", "R21", "C14", "R22", "C15", "R23", "C16", "R24") + "C f wt C17\nR wt 0 par(R25,R26+PM*alog(100-mix))\n"),
    dict(what="mixer; IN is dry + wet as currents into 47 k", out="w", dc="VB", net="""
R IN m R8
R m o R9
C m o C5
C m b C6
R b o R10
OS VB m o
C o w C7
R w 0 R12
""")]
STATE = """
#define BUF 4096
static struct { float s[1], t, lp; int up, w; } X;                   /* the triangle, smoothed, its direction; the delay line */
static struct { float dt, t0, dep, wet, sm; } Y;
static float line[BUF];"""
DESIGN = """
    /* triangle between -1 and 1: slope from the integrator, amplitude from the Schmitt trigger's resistors */
    float k = (r[M_R32] + r[M_PR] * k_lin(p[P_RATE])) / (r[M_R32] + r[M_PR]);
    Y.dt = p[P_RATE] > 0.0f ? k * (r[M_R30] / r[M_R31]) / (r[M_R33] * r[M_C19]) / (44.1f * (1 << OS_LOG2)) : 0.0f;
    Y.sm = 1.0f / (44.1f * (1 << OS_LOG2) * r[M_R34] * r[M_C20]);
    Y.t0 = r[M_T0] * 44.1f * (1 << OS_LOG2);
    Y.dep = 0.343f * k_lin(p[P_DEPTH]);
    Y.wet = r[M_R8] / (r[M_R26] + r[M_PM] * k_alog(100.0f - p[P_MIX]));
    if (full) {
        X.t = X.lp = 0.0f;
        X.up = 1;
        for (int i = 0; i < BUF; i++)
            line[i] = 0.0f;
    }"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.lp > -2.0f && X.lp < 2.0f) || !(X.t > -2.0f && X.t < 2.0f))
        X.t = X.lp = 0.0f;
    for (int i = 0; i < n; i++) {
        X.t += X.up ? Y.dt : -Y.dt;
        if (X.t > 1.0f || X.t < -1.0f) {
            X.up = X.t < 0.0f;
            X.t = clampf(X.t, -1.0f, 1.0f);
        }
        if (Y.dt == 0.0f)
            X.t = 0.0f;
        X.lp = MA(Y.sm, X.t - X.lp, X.lp);
        float dry = STEP0(x[i]), a = STEP1(dry);
        a = 1.5f * ftanh(a * (1.0f / 1.5f));
        X.w = (X.w + 1) & (BUF - 1);
        line[X.w] = dsp_finite(a) ? a : 0.0f;
        float d = clampf(Y.t0 * (1.0f + Y.dep * X.lp), 2.0f, BUF - 4.0f);
        int m = (int)d;
        float f = d - (float)m, y0 = line[(X.w - m + 1) & (BUF - 1)], y1 = line[(X.w - m) & (BUF - 1)], y2 = line[(X.w - m - 1) & (BUF - 1)], y3 = line[(X.w - m - 2) & (BUF - 1)];
        float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        float wet = STEP2(MA(MA(MA(c3, f, c2), f, c1), f, y1));     /* cubic interpolation */
        x[i] = STEP3(MA(Y.wet, wet, dry));
    }
}
"""
REFNET = """
R IN i R1
C i g C1
R g VB R2
Q VA g e N 400
R e 0 R3
C e a C2
R a m R5
C a b C3
R b m R4
R m o R7
C m o C4
OS VB m o
C o a1 C8
R a1 VB R13
R a1 b1 R14
C b1 0 C9
R b1 c1 R15
C c1 e1 C10
R c1 d1 R16
C d1 0 C11
Q VA d1 e1 N 400
R e1 0 R17
R e1 bi R18
R bi 0 1000000
DLY bi bo T0
R bo c0 0.01
R c0 0 R19
C c0 a2 C13
R a2 VB R20
R a2 b2 R21
C b2 0 C14
R b2 c2 R22
C c2 e2 C15
R c2 d2 R23
C d2 0 C16
Q VA d2 e2 N 400
R e2 0 R24
C e2 wt C17
R wt VB R25
R wt mm R26+PM*alog(100-mix)
R o mm R8
R mm oo R9
C mm oo C5
C mm b3 C6
R b3 oo R10
OS VB mm oo
R oo z R11
C z out C7
R out 0 R12
"""
