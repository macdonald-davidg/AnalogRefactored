# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Flange: Compact flanger. The classic flanger: jet sweep with Resonance up, a metallic chorus with it down.
the chorus's companion with a short, swept delay, a limiter in front of the delay chip and Resonance around it. Manual moves the clock from 40 to 500 kHz (the service figures: 12.8 to 1.0 ms); Depth fades from Manual to
the oscillator, as the pedal's pot does. The oscillator's rate follows from its parts (13 s to 0.08 s). the clock follows its control voltage logarithmically; the resonance trimmer where the build notes put it, just
below the point where the pedal howls by itself with Resonance full up (30 k here, a little beyond the real 22 k trimmer because our delay chip loses nothing); the delay chip as an ideal delay with a soft limit near 1 V.
Speed 0 holds the sweep in its centre.
"""
NAME, ID, DOC, SLOT = "Flange", 0x13B, "", "MOD"
from kit import *
PARTS = """R1 1k R2 470k R3 10k R4 10k R5 47k R7 47k R8 47k R9 10k R10 47k R11 470R R12 82k R13 220k R15 47k R16 4k7 R17 10k R18 10k R19 10k R20 100k R21 56k R22 330k R23 10k R24 10k R25 10k R26 10k R27 47k R28 22k
 R29 47k R30 27k R31 39k R46 180k R47 1k5 R48 220k R51 100k C1 47n C2 1u C3 6n8 C4 100p C5 6n8 C6 100p C7 1u C8 220p C9 47n C10 12n C11 150p C12 33n C15 33n C16 3n9 C17 8n2 C18 330p C19 220n C20 1n C21 150p
 C22 220n C23 47n C24 47n CL 16.5u PS 250k PR 50k RT 30k FL 40 FH 500"""
KIT_UNUSED = "R2 R3 R11 R19 R21 R26".split()
KNOBS = [F("Manual", "man"), F("Depth", "depth"), F("Speed", "speed", 35), F("Resonance", "res"), PK("Wet k", "R30", 1, 10, 220), PK("Res trim k", "RT", 1, .1, 200, .1), PK("Emph nF", "C3 C5", 1e-3, .5, 47, .1), PK("LFO uF", "CL", 1, 1, 100, .5),
         PK("Clock lo k", "FL", 1, 15, 400), PK("Clock hi k", "FH", 1, 50, 1200, 10), SUP()]
KNOBS[3]["name"] = "Resonance"
OS, OUT, GAINKEY, HOLD, LIMIT = 1, 1.0, "res", dict(speed=0), 85
LET = """rr = R31+RT+0.001
rp = PR*(1-alog(100-res))
dl = 512/(FL*powb(FH/FL,man*0.01*(1-lin(depth))+0.5*lin(depth)))"""
_load = "C IN wt C22\nR wt 0 R30\nC wt q C23\nR q w2 PR*alog(100-res)\nR w2 0 rp\nR w2 k rr\nC k {0} C24\n"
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
""", dc="0"), dict(what="feed of the limiter; out: minus its current times 47 k", out="o", net="R IN a R12\nR IN b R13\nC b a C8\nC a m C9\nOA 0 m o\nR m o R15\n"),
    dict(what="feedback into the limiter, the same way", out="o", net=_load.format("m") + "OA 0 m o\nR m o R15\n"),
    dict(what="limiter; IN: the two currents, already times -47 k, so it follows", out="o", net="R IN m R15\nOA 0 m o\nR m o R15\nR m k R16\nDP k o SI\n"),
    dict(what="filter in front of the delay chip", out="z", net="R IN a R17\nC a f C10\nR a b R18\nC b 0 C11\nOA b f f\nC f z C12\nR z 0 R20\n"),
    dict(what="filters behind it", out="o", net="""
C IN a C15
R a 0 R22
R a b R23
C b 0 C16
R b c R24
C c f C17
R c d R25
C d 0 C18
OA d f f
C f x C19
R x n R27
C n 0 C20
R n m R28
R n o R29
OA 0 m o
C m o C21
"""), dict(what="coupling to the mixer", out="wt", net=_load.format("0")),
    dict(what="mixer", out="w", dc="VB", net="R IN m R8\nR m o R10\nC m o C6\nC m b C5\nR b o R9\nOS VB m o\nC o w C7\nR w 0 R51\n")]
STATE = """
#define BUF 4096
static struct { float s[1], t, u; int up, w; } X;
static struct { float dt, dep, man, lf, wet; } Y;
static float line[BUF];"""
DESIGN = """
    float a = r[M_R46] / r[M_R48];                                  /* the triangle's height over the comparator's; slope 1 / (R C) */
    Y.dt = p[P_SPEED] > 0.0f ? 1.0f / (a * (r[M_R47] + r[M_PS] * k_alog(100.0f - p[P_SPEED])) * r[M_CL] * 88.2f) : 0.0f;
    Y.dep = k_lin(p[P_DEPTH]);
    Y.man = k_lin(p[P_MAN]) * (1.0f - Y.dep);
    Y.lf = clog2(r[M_FH] / r[M_FL]);
    Y.wet = r[M_R8] / r[M_R30];
    if (full) {
        X.t = 0.0f;
        X.up = 1;
        X.u = l_dl * 88.2f;
        for (int i = 0; i < BUF; i++)
            line[i] = 0.0f;
    }"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.t > -2.0f && X.t < 2.0f) || !(X.u > 0.0f && X.u < BUF)) {
        X.t = 0.0f;
        X.u = 100.0f;
    }
    X.t += X.up ? Y.dt * (float)n : -Y.dt * (float)n;
    if (X.t > 1.0f || X.t < -1.0f) {
        X.up = X.t < 0.0f;
        X.t = clampf(X.t, -1.0f, 1.0f);
    }
    if (Y.dt == 0.0f)
        X.t = 0.0f;
    float to = clampf(512.0f * 88.2f / parts[S.ver][M_FL] * Y_lo(), 3.0f, BUF - 4.0f), d = X.u, dd = (to - d) / (float)n;
    X.u = to;
    for (int i = 0; i < n; i++) {
        d += dd;
        int m = (int)d;
        float f = d - (float)m, y0 = line[(X.w - m + 2) & (BUF - 1)], y1 = line[(X.w - m + 1) & (BUF - 1)], y2 = line[(X.w - m) & (BUF - 1)], y3 = line[(X.w - m - 1) & (BUF - 1)];
        float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        float dry = STEP0(x[i]), b = STEP5(MA(MA(MA(c3, f, c2), f, c1), f, y1)), lim = -STEP3(STEP1(dry) + STEP2(b)), a = STEP4(lim);
        a = ftanh(a);
        X.w = (X.w + 1) & (BUF - 1);
        line[X.w] = dsp_finite(a) ? a : 0.0f;
        x[i] = STEP7(MA(Y.wet, STEP6(b), dry));
    }
}
"""
STATE += "\nstatic float Y_lo(void);"
RUN = RUN.replace("512.0f * 88.2f / parts[S.ver][M_FL] * Y_lo()", "Y.k * fexp2(-Y.lf * (Y.man + Y.dep * (0.5f + 0.5f * X.t)))")
STATE = STATE.replace("\nstatic float Y_lo(void);", "").replace("lf, wet; } Y;", "lf, wet, k; } Y;")
DESIGN = DESIGN.replace("    Y.wet =", "    Y.k = 512.0f * 88.2f / r[M_FL];\n    Y.wet =")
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
R o la R12
R o lb R13
C lb la C8
C la lm C9
OA VB lm lo
R lm lo R15
R lm lk R16
DP lk lo SI
R lo pa R17
C pa pf C10
R pa pb R18
C pb 0 C11
Q VA pb pf N 400
R pf 0 R19
C pf z C12
R z VX R20
DLY z bo dl
R bo a2 0.001
C a2 a3 C15
R a3 VB R22
R a3 b2 R23
C b2 0 C16
R b2 c2 R24
C c2 e2 C17
R c2 d2 R25
C d2 0 C18
Q VA d2 e2 N 400
R e2 0 R26
C e2 x C19
R x n R27
C n 0 C20
R n mm R28
R n w R29
OA VB mm w
C mm w C21
C w wt C22
R wt sm R30
C wt q C23
R q w2 PR*alog(100-res)
R w2 0 rp
R w2 k rr
C k lm C24
R o sm R8
R sm oo R10
C sm oo C6
C sm b3 C5
R b3 oo R9
OS VB sm oo
C oo z2 C7
R z2 out R11
R out 0 R51
"""
RAILS = {"VX": "2.5"}
