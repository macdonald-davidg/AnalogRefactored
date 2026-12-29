# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Vibrato: Real pitch vibrato. Real pitch wobble, all of the sound through the delay line, no dry signal. Rise lets it grow after you switch it on; Mix at 50 makes a chorus of it.
the whole signal goes through a bucket-brigade line whose clock is swept by a sine, so the pitch bends up and down; Rise Time lets the wobble grow after the pedal is switched on. Mix is ours: 100 is the pedal, below it
the dry note comes in (a chorus at 50). Rate from the band-pass oscillator's parts (1.9 to 14.3 Hz; Above some 5 Hz the filter takes the sweep back, as in the pedal. 4 ms in the middle of the sweep (a trimmer sets it in
the pedal, 2.6 to 9 ms by the parts; no measured unit found), the delay chip as an ideal delay with a soft limit near 1.5 V.
"""
NAME, ID, DOC, SLOT = "Vibrato", 0x146, "", "MOD"
from kit import *
PARTS = """R2 10k R3 10k R4 1M R8 1k R7 100k R9 10k R10 47k R11 47k R13 47k R14 47k R15 15k R16 15k R17 10k R18 10k R19 10k R20 10k R21 10k R22 10k R23 10k R24 330k R26 10k R27 10k R28 10k R29 56k
 R37 470k R45 100k R47 1M R48 1M R53 1M R54 4k7 R56 15k R58 15k R42 330k R43 1k R55 33k R41 100k
 C1 22n C2 6n8 C3 1u C5 1u C6 33p C7 6n8 C8 100n C9 33p C10 10n C12 47p C13 150p C14 3n9 C15 47p C16 220p C17 4n7 C18 2n7 C19 47n C21 47n C24 47n C26 6u8 PR 250k PD 50k PT 250k T0 4"""
KIT_UNUSED = "R4 R7 R3".split()
KNOBS = [F("Rate", "rate"), F("Depth", "depth", 30), F("Rise", "rise", 0), F("Mix", "mix", 100), PK("Delay ms", "T0", 1, 1, 15, .1, (2, 9)), PK("Emph nF", "C2 C7", 1e-3, .5, 47, .1), PK("Filter nF", "C17 C14", 1e-3, .5, 22, .1), PK("LFO nF", "C24", 1e-3, 5, 470, 5), SUP()]
OS, OUT, GAINKEY, HOLD, LIMIT = 1, 1.0, "mix", dict(depth=0), 85
STAGES = [dict(what="input and pre-emphasis", out="o", dc="0", net="""
R IN h R2
C h g C1
R g 0 R4
OA g e e
C e a C3
R a m R14
C a b C2
R b m par(R15,R16)
R m o R13
C m o C9
OS VB m o
"""), dict(what="filter in front of the delay chip", out="f", dc="VB", net="""
R IN a R17
C a f C10
R a b R18
C b 0 C12
QA VA b f N 400
R f 0 R22
"""), dict(what="first filter behind it", out="f", net="""
C IN i C19
R i VB R24
R i a R28
C a 0 C18
R a b R27
C b f C17
R b c R26
C c 0 C16
QA VA c f N 400
R f 0 R23
~R f x R21
~C x f C14
"""), dict(what="second filter, de-emphasis, output", out="out", dc="VB", net="""
R IN a R21
C a f C14
R a b R20
C b 0 C15+C13
OA b f f
C f k C8
R k m R11
R m o R10
C m o C6
C m n C7
R n o R9
OS VB m o
R o z R8
C z out C5
R out 0 R7
""")]
STATE = """
#define PEDAL_WAKE
static int asleep = 1;
#define BUF 2048
static struct { float ph, lp, env, d; int w; } X;
static struct { float hz, up, u, a, t0, wet, dry; } Y;
static float line[BUF];
INL float sine(float x)                                             /* x in turns, 0..1 */
{
    float s, c;
    dsp_sincos(DSP_PI * (x < 0.5f ? 2.0f * x : 2.0f * x - 2.0f), &s, &c);
    return s;
}""".replace("static int asleep = 1;", "static int asleep;")
DESIGN = """
    /* the oscillator: 1 / (2 pi C sqrt(R Rf)), Rf the T of three resistors; its strength: a square wave of .66 V times Rf / 2 R53 */
    float rf = r[M_R47] + r[M_R48] + r[M_R47] * r[M_R48] / r[M_R45], ri = r[M_R54] + r[M_PR] * k_alog(100.0f - p[P_RATE]), f = 1.0f / (6.2831853f * r[M_C24] * fsqrt(ri * rf)) * 1000.0f;
    float v = 0.42f * 0.5f * rf / r[M_R53] * r[M_PD] / (r[M_PD] + r[M_R56]) * k_lin(p[P_DEPTH]) * r[M_R43] / r[M_R42];
    v *= 6.9f / r[M_R55] * 19.2f * r[M_R41];                        /* the OTA with its bias current at the end of the rise */
    float w = f * (0.001f * 6.2831853f) * r[M_R37] * r[M_C21];
    Y.u = clampf(v * 0.82f / 6.0f / fsqrt(1.0f + w * w), 0.0f, 0.29f);      /* behind the filter, at the clock: share of the voltage its capacitor charges from */
    Y.hz = f * (1.0f / 44100.0f);
    Y.up = 1.0f / (44.1f * r[M_C26] * (r[M_R58] + r[M_PT] * k_alog(p[P_RISE])));
    Y.t0 = r[M_T0] * 44.1f * (1 << OS_LOG2);
    float m = k_lin(p[P_MIX]);
    Y.wet = m < 0.5f ? 2.0f * m : 1.0f;
    Y.dry = m < 0.5f ? 1.0f : 2.0f - 2.0f * m;
    if (full) {
        X.ph = X.env = 0.0f;
        X.d = Y.t0;
        for (int i = 0; i < BUF; i++)
            line[i] = 0.0f;
    }"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (asleep) {                                                   /* switched on: the wobble starts anew */
        asleep = 0;
        X.env = 0.0f;
    }
    if (!(X.ph >= 0.0f && X.ph < 2.0f) || !(X.env >= 0.0f && X.env < 2.0f) || !(X.d > 0.0f && X.d < BUF)) {
        X.ph = X.env = 0.0f;
        X.d = Y.t0;
    }
    int turns_ = n >> OS_LOG2;
    X.ph += Y.hz * (float)turns_;
    X.ph -= (float)(int)X.ph;
    X.env += (1.15f - X.env) * (1.0f - fexp2(-1.4427f * Y.up * (float)turns_));     /* the capacitor; the OTA wakes up at 1.2 V of its 8 and has its full current at the end */
    float e = clampf(X.env * (1.0f / 1.0f) - 0.15f, 0.0f, 1.0f);
    float to = clampf(Y.t0 * (1.0f + CLN2 * clog2(1.0f - Y.u * e * sine(X.ph)) * (1.0f / 0.358f)), 8.0f, BUF - 8.0f), d = X.d, dd = (to - d) / (float)n;
    X.d = to;
    for (int i = 0; i < n; i++) {
        float a = STEP1(STEP0(x[i]));
        a = 1.5f * ftanh(a * (1.0f / 1.5f));
        X.w = (X.w + 1) & (BUF - 1);
        line[X.w] = dsp_finite(a) ? a : 0.0f;
        d += dd;
        int m = (int)d;
        float f = d - (float)m, y0 = line[(X.w - m + 1) & (BUF - 1)], y1 = line[(X.w - m) & (BUF - 1)], y2 = line[(X.w - m - 1) & (BUF - 1)], y3 = line[(X.w - m - 2) & (BUF - 1)];
        float c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2.0f * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2);
        float wet = STEP3(STEP2(MA(MA(MA(c3, f, c2), f, c1), f, y1)));     /* cubic interpolation */
        x[i] = MA(Y.wet, wet, Y.dry * x[i]);
    }
}
"""
REFNET = """
R IN h R2
C h g C1
R g VB R4
Q VA g e N 400
R e 0 R3
C e a C3
R a m R14
C a b C2
R b m par(R15,R16)
R m o R13
C m o C9
OS VB m o
R o a1 R17
C a1 f1 C10
R a1 b1 R18
C b1 0 C12
Q VA b1 f1 N 400
R f1 0 R22
R f1 bi 1
R bi 0 1000000
DLY bi bo T0
R bo c0 0.01
R c0 0 R29
C c0 i2 C19
R i2 VB R24
R i2 a2 R28
C a2 0 C18
R a2 b2 R27
C b2 f2 C17
R b2 c2 R26
C c2 0 C16
Q VA c2 f2 N 400
R f2 0 R23
R f2 a3 R21
C a3 f3 C14
R a3 b3 R20
C b3 0 C15+C13
Q VA b3 f3 N 400
R f3 0 R19
C f3 k C8
R k mm R11
R mm oo R10
C mm oo C6
C mm n C7
R n oo R9
OS VB mm oo
R oo z R8
C z o9 C5
R o9 0 R7
OA o9 q9 q9
R q9 out ifgt(mix,50,1,1/(0.02*mix+0.0001))
R IN out ifgt(mix,50,1/(2.0001-0.02*mix),1)
OI 0 0 0
"""
REFNET = REFNET[:REFNET.index("R q9 out")] + "R q9 j ifgt(mix,50,1,1/(0.02*mix+0.0001))\nR IN j ifgt(mix,50,1/(2.0001-0.02*mix),1)\nR j jo 1\nOA 0 j jo\nR jo jj 1\nR jj out 1\nOA 0 jj out\n"
