# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Dark Delay: Bucket-brigade delay, 300 ms. A bucket-brigade delay with dark, warm echoes up to 300 ms. It sits with the modulations because of how the pedal's memory is divided.
bucket-brigade echo between steep filters, 20 to 300 ms, darker with every repeat. its 6.8 kHz clock gives 301 ms through 4096 stages. It sits in the MOD list: the DLY list's fast memory is too small for it. the
compander is left out (it only hides noise, and noise is not modelled), so is its pumping; the delay chip as an ideal delay with a soft limit near 2 V;
"""
NAME, ID, DOC, SLOT = "Dark Delay", 0x13C, "", "MOD"
from kit import *
PARTS = """R1 10k R2 470k R3 10k R4 10k R5 47k R6 47k R10 10k R11 10k R12 10k R13 10k R20 10k R21 10k R22 10k R23 10k R24 10k R25 10k R26 10k R27 22k R28 47k R29 47k R30 10k R31 47k R32 470R R33 100k
 C2 47n C3 1u C4 6n8 C5 100p C12 6n8 C13 82n C14 330p C19 2n2 C20 33n C21 1n C22 39n C23 330p C28 100n C29 1u C30 100p C31 6n8 C32 1u PF 50k PV 50k TMIN 20 TMAX 301"""
KIT_UNUSED = "R2 R3 R13 R23 R26 R27 R32 PF".split()
KNOBS = [F("Rate", "time", 70), F("Echo", "echo"), F("Intensity", "fb", 40), PK("Filter nF", "C12 C19", 1e-3, .5, 47, .1), PK("Emph nF", "C4 C31", 1e-3, .5, 47, .1), PK("Bass nF", "C28", 1e-3, 5, 1000, 5), PK("Max ms", "TMAX", 1, 50, 360, 5), SUP()]
KNOBS[0]["name"] = "Delay"
OS, OUT, GAINKEY, HOLD, LIMIT = 1, 1.0, "echo", dict(fb=0), 85
LET = "ms = TMIN*powb(TMAX/TMIN,0.01*time)"
_sk = "R IN a {0}\nC a 0 {1}\nR a b {2}\nC b f {3}\nR b c {4}\nC c 0 {5}\nOA c f f\n"
STAGES = [dict(what="input and pre-emphasis", out="o", net="""
C IN g C2
R g 0 R2
OA g e e
C e a C3
R a m R5
C a b C4
R b m R4
R m o R6
C m o C5
OS VB m o
""", dc="0"), dict(what="filter in front of the delay chip", out="f", net=_sk.format("R10", "C12", "R11", "C13", "R12", "C14")),
    dict(what="filters behind it", out="g", net=_sk.format("R20", "C19", "R21", "C20", "R22", "C21") + "R f d R24\nC d g C22\nR d h R25\nC h 0 C23\nOA h g g\n"),
    dict(what="feedback coupling", out="y", net="C IN y C28\nR y 0 R27+20\n"),
    dict(what="coupling to the mixer", out="y", net="R IN x PV*lin(echo)*(1-lin(echo))+0.001\nC x y C29\nR y 0 R28\n"),
    dict(what="mixer", out="w", dc="VB", net="R IN m R29\nR m o R31\nC m o C30\nC m b C31\nR b o R30\nOS VB m o\nC o w C32\nR w 0 R33\n")]
STATE = """
#define BUF 16384                                                   /* at 44.1 kHz, 16 bit: the line itself only carries what the filters let through */
static struct { float s[1], fb, d, h; int w; } X;
static struct { float to, wet, fb; } Y;
static int16_t line[BUF];"""
DESIGN = """
    Y.to = clampf(l_ms * 44.1f, 8.0f, BUF - 8.0f);
    Y.wet = k_lin(p[P_ECHO]) * r[M_R29] / r[M_R28];
    Y.fb = 1.05f * k_alog(p[P_FB]);
    if (full) {
        X.fb = X.h = 0.0f;
        X.d = Y.to;
        for (int i = 0; i < BUF; i++)
            line[i] = 0;
    }"""
RUN = """
INL float at(int i) { return (float)line[i & (BUF - 1)] * (4.0f / 32768.0f); }

static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.fb > -99.0f && X.fb < 99.0f) || !(X.d > 0.0f && X.d < BUF) || !(X.h > -99.0f && X.h < 99.0f)) {
        X.fb = X.h = 0.0f;
        X.d = Y.to;
    }
    float d = X.d, dd = (Y.to - d) * (0.05f / 64.0f);               /* the clock glides when Delay is turned: the echoes bend */
    for (int i = 0; i < n; i += 2) {
        float dry[2], a = 0.0f;
        d += dd;
        int m = (int)d;
        float f = d - (float)m, y0 = at(X.w - m + 2), y1 = at(X.w - m + 1), y2 = at(X.w - m), y3 = at(X.w - m - 1);
        float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2), q = MA(MA(MA(c3, f, c2), f, c1), f, y1);
        for (int j = 0; j < 2; j++) {
            dry[j] = STEP0(x[i + j]);
            float wet = STEP2(j ? q : 0.5f * (q + X.h));            /* the held output of the chip, one step smoother */
            X.fb = STEP3(wet);
            a = STEP1(MA(-Y.fb, X.fb, dry[j]));
            x[i + j] = STEP5(MA(Y.wet, STEP4(wet), dry[j]));
        }
        X.h = q;
        X.w = (X.w + 1) & (BUF - 1);
        a = 2.0f * ftanh(a * 0.5f);
        line[X.w] = (int16_t)(clampf(a, -3.9f, 3.9f) * (32768.0f / 4.0f));
    }
    X.d = d;
}
"""
REFNET = """
R IN i R1
C i g C2
R g VB R2
Q VA g e N 400
R e 0 R3
C e a C3
R a m R5
C a b C4
R b m R4
R m o R6
C m o C5
OS VB m o
R o a1 R10
C a1 0 C12
R a1 b1 R11
C b1 f1 C13
R b1 c1 R12
C c1 0 C14
OA c1 f1 f1
DLY f1 bo ms
R bo a2 R20
C a2 0 C19
R a2 b2 R21
C b2 f2 C20
R b2 c2 R22
C c2 0 C21
OA c2 f2 f2
R f2 d2 R24
C d2 g2 C22
R d2 h2 R25
C h2 0 C23
OA h2 g2 g2
C g2 v 100
R v vw PV*(1-lin(echo))
R vw 0 PV*lin(echo)
C vw y C29
R y mm R28
R o mm R29
R mm oo R31
C mm oo C30
C mm b3 C31
R b3 oo R30
OS VB mm oo
C oo z C32
R z out R32
R out 0 R33
"""
SETTLE = 60
