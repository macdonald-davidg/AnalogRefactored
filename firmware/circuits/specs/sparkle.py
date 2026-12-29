# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Sparkle: Harmonic enhancer. Makes dull strings sparkle without turning up the hiss: only the first moment of each high note gets new overtones. Girth and Overhang hold up the lowest notes. Use a little.
above Tune the highs pass a diode that bends only their first moment, so strings and pick sparkle while hiss stays down; that and the highs themselves are added (Mix). Below 80 Hz a leveler holds the lowest notes:
Overhang drives it, Girth adds it. Harmonics: 0 normal, 1 high. The supply of 30 V is never reached. the leveler (LM13700, two rectifier diodes, two transistors, 1 uF) is calculated by its formulas: gain by its control
current, let down through 470 ohm while the bass passes 1 V, back in .2 s; it is not part of the comparison with the reference circuit.
"""
NAME, ID, DOC, SLOT = "Sparkle", 0x1B1, "", "PRE"
from kit import *
PARTS = """R117 20k R118 20k R119 10k R120 10k R121 270k R122 2M2 R123 4k7 R124 10k R125 39k RN 10k R126 91k R127 91k R128 68k R129 33k R130 33k R140 220k R142 470R C113 2n2 C114 2n2 C115 100n C116 1u C120 47n C121 10n C124 22n C108 1u PT 100k ND 1"""
KIT_UNUSED = "R128 R129 R130 R140 R142 C124 C108".split()
RAILS = {"VL": "0-15"}
def quiet(k): return dict(k, test=())                               # the leveler's knobs: not in the comparison
KNOBS = [F("Tune", "tune"), F("Mix", "mix", 65), F("Level", "level", 50, 20), SW("Harmonics", "harm", 1), quiet(F("Girth", "girth", 0)), quiet(F("Overhang", "over", 50)), DK("Diode", "ND"), PK("Hold nF", "C115", 1e-3, 1, 1000, 1), PK("Tune nF", "C113 C114", 1e-3, .5, 22, .1), PK("Bass nF", "C120 C121", 1e-3, 2, 220, 1)]
OS, OUT, GAINKEY, LIMIT, VDROP = 1, 1.0, "mix", 85, 0.0
STAGES = [dict(what="high-pass, diode, their sum", out="s", dc="0", net="""
C IN a C113
C a p C114
R a o R117+PT*alog(100-tune)
R p 0 R118+PT*alog(100-tune)
R m 0 R119
R m o R120
OA p m o
R o k R121
C o k C115
R k VL R122
D j k $ND
R n j R123
R n h R124
OA 0 n h
C h g C116
R g q R125*ifgt(harm,0.5,0.0001,1)+RN
R q 0 RN
R o r RN
R r s RN
OA q r s
"""), dict(what="low-pass for the leveler", out="b", net="R IN a R126\nC a b C120\nR a p R127\nC p 0 C121\nOA p b b\n")]
STATE = "static struct { float v, c, h; } X;                              /* the leveler's hold capacitor, its output capacitor, coupling */\nstatic struct { float mix, girth, in, lv, up, dn, kc; } Y;"
DESIGN = """
    const float fs = 44.1f * (1 << OS_LOG2);
    Y.mix = 0.909f * k_alog(p[P_MIX]);
    Y.lv = 0.02f * p[P_LEVEL];
    Y.girth = 0.909f * 5.17f * k_lin(p[P_GIRTH]);
    Y.in = k_alog(p[P_OVER]) * 0.01204f * 19.2f / r[M_R129] * r[M_R130];      /* the dividers in front of the LM13700, its transconductance a mA, its load */
    Y.up = 1.0f / (fs * r[M_R140] * (1.0f / 1.1f) * r[M_C108]);
    Y.dn = 1.0f / (fs * r[M_R142] * r[M_C108]);
    Y.kc = 1.0f / (0.5f + fs * r[M_R130] * r[M_C124]);
    if (full) {
        X.v = 22.0f;
        X.c = X.h = 0.0f;
    }"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.v >= 0.0f && X.v < 99.0f) || !(X.c > -999.0f && X.c < 999.0f)) {
        X.v = 22.0f;
        X.c = X.h = 0.0f;
    }
    for (int i = 0; i < n; i++) {
        float u = x[i], y = MA(-Y.mix, STEP0(u), u);
        X.c = MA(Y.kc, STEP1(u) * Y.in * cmax(X.v - 1.2f, 0.0f) - X.c, X.c);
        float a = __builtin_fabsf(X.c);
        X.v = clampf(MA(Y.up, 22.0f - X.v, X.v) - Y.dn * X.v * clampf((a - 1.0f) * 30.0f, 0.0f, 1.0f), 0.0f, 22.0f);
        x[i] = Y.lv * MA(-Y.girth, X.c, y);
    }
}
"""
REFNET = STAGES[0]["net"] + """OA s s0 s0
R IN w8 1
R w8 w9 1
OA 0 w8 w9
R w9 w3 1
R s0 w3 1/(0.0001+0.909*alog(mix))
R w3 out 0.02*level
OA 0 w3 out
"""
