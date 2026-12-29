# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Squash: 1970s sustainer. The squashy country and funk compressor: notes jump out, then hold. Bright is noisier and snappier, Smooth is rounder. Put it before drives.
transconductance amplifier whose gain is pulled down by a two-phase peak detector. they agree on the circuit. the resistor that refills the 10 uF capacitor. transistor gain 400, the amplifier as an ideal tanh law (its
trimmer in the middle), the rail limits of the phase splitter as a plain clamp. NOT modelled: the input transistor's own clipping near 2 V (last lines of the driven list).
"""
NAME, ID, DOC, SLOT = "Squash", 0x136, "", "PRE"
from kit import *
def OWN(name, key, lo): return dict(name=name, key=key, lo=lo, hi=-lo or 100, step=1, d=0, fmt=29 if lo else INT, kind="face", test=())          # not in the reference: nothing to compare with
PARTS = """R1 10k R2 470k R3 470k R5 10k R6 1M R7 1k R8 1k R9 220k R10 220k R11 1M R12 15k R13 150k R14 27k R15 10k R16 10k R17 1M R18 10k R19 140k R21 1M R25 10k
 C2 10n C5 1u C8 10n C9 1u CT 1n C13 10n C14 10u C15 10n C16 50n PS 500k PL 50k H 400"""
VERSIONS = {"Bright": "", "Smooth": "CT 510p C16 100n"}
DOCNOT = {"R18": "the pedal has one 150 kOhm resistor; here R18 + R19 = 150", "R19": "see R18", "C16": "50 nF in the original (LTspice file), 100 nF in the document's circuit"}
RAILS = {"V3": "va*27/83"}
KNOBS = [F("Output", "vol", 50, 20), F("Sustain", "sus"), PK("Attack k", "R19", 1, 5, 500, 5), PK("Treble pF", "CT", 1e-6, 50, 10000, 50), PK("Hold uF", "C14", 1, .5, 100, .5, (2, 100)), PK("Load k", "R13", 1, 20, 470, 5),
         PK("In nF", "C2", 1e-3, 1, 220), PK("Detect nF", "C13 C15", 1e-3, 1, 100, .5), SUP(7),
         OWN("Tone", "tone", -50), OWN("Release", "rel", -100), OWN("Dry", "dry", 0)]
OWNS = "Tone, Release and Dry are not in the pedals but in many later ones; ours, neutral at 0, so that older patches keep their sound."
GAINKEY, OUT, SETTLE, LIMIT = "sus", 6.0, 160, 80
LET = "ri = R14+PS*alog(100-sus)"
_det = "C {0} b C13\nR b 0 R17\nD 0 b SI\nQA c b 0 N H\nR VA c 0.001\n"
STAGES = [dict(what="input buffer and both amplifier inputs; out: their difference", out="d", net="""
C IN i C2
R i V3 R2+R3
R i 0 H*10
OA i e e
C e a C5
R a 0 R6
R a h R7
R h b R8
R h VA R9+R10
R b 0 R11
R b k R12
C b k C8
C k 0 C9
R b p 1000000
R p 0 1000000
R a m 1000000
R m d 1000000
OA p m d
"""), dict(what="detector on the emitter side; out: its collector current", out="c", net=_det.format("IN")), dict(what="detector on the collector side", out="c", net="R IN x R15\n" + _det.format("x")),
    dict(what="output", out="w", net="""
C IN o C16
R o v R25
R v w PL*(1-alog(vol))
R w 0 PL*alog(vol)
""")]
STATE = "static struct { float o, g, a, v, i, c9, rr, rs, lo, hi, va, kc, lp; } X;                /* amplifier output and its capacitor; hold capacitor, bias current */\nstatic struct { float lo, hi, k, wet, dry; } Y;"
DESIGN = """
    X.va = va;
    X.a = 2.0f * 44.1f * (1 << OS_LOG2) * r[M_CT];                    /* the load's capacitor: conductance and state */
    X.g = 1.0f / (X.a + 1.0f / r[M_R13] + 1.0f / (8.5f * r[M_H]));  /* the phase splitter's base loads it */
    X.c9 = 1.0f / (44.1f * (1 << OS_LOG2) * r[M_C14]);
    X.rr = cexp2(clampf(p[P_REL], -100.0f, 100.0f) * -0.02f) / (r[M_R18] + r[M_R19]);  /* Release: what refills the hold capacitor, a quarter to four times as slowly */
    X.rs = 1.0f / l_ri;
    float ve = va * (27.0f / 83.0f) - 0.62f;
    X.lo = -ve;
    X.kc = r[M_R15] * (1.0f / r[M_R16] + 1.0f / (r[M_R25] + r[M_PL]));  /* the output network makes the collector side's signal larger */
    X.hi = (va - 2.0f * ve - 0.1f) / (1.0f + X.kc);
    Y.hi = cexp2(clampf(p[P_TONE], -50.0f, 50.0f) * 0.025f);
    Y.lo = 1.0f / Y.hi;                                             /* Tone: a tilt around 900 Hz, 7.5 dB either way */
    Y.k = 5.65f / (44.1f * (1 << OS_LOG2));
    float m = k_lin(p[P_DRY]);
    Y.wet = m < 0.5f ? 1.0f : 2.0f - 2.0f * m;
    Y.dry = m < 0.5f ? -2.0f * m : -1.0f;                          /* the pedal turns the wave over */
    if (full) {
        X.lp = 0.0f;
        X.o = 0.0f;
        X.v = va - 0.03f;
        X.i = 0.5f * va * X.rs;
    }
"""
RUN = """
static void run(float *x, int n)
{
    float st = X.o;
    net_left = NET_WORK; net_extra = NET_EXTRA;
    for (int i = 0; i < n; i++) {
        float d = STEP0(x[i]), t = ftanh(d * (0.5f / CVT)) * X.i;
        float o = (t + st) * X.g;                                   /* into R13 and the capacitors */
        st = 2.0f * X.a * o - st;
        float e = clampf(0.985f * o, X.lo, X.hi);
        float c = -1000.0f * (STEP1(e) + STEP2(-X.kc * e));                /* what both detectors draw, mA */
        c = cmax(c, 0.0f) * clampf(X.v * 10.0f, 0.0f, 1.0f);
        X.v = clampf(X.v + X.c9 * ((X.va - X.v) * X.rr - c - X.i * (1.0f / 400.0f)), 0.0f, X.va);
        X.i = cmax(X.v - 1.155f - 0.0358f * clog2(cmax(X.i * 10.0f, 1e-6f)), 0.0f) * X.rs;
        X.i = cmax(X.i, 1e-6f);
        float y = STEP3(e);
        X.lp = MA(Y.k, y - X.lp, X.lp);
        x[i] = MA(Y.wet, MA(Y.hi, y - X.lp, Y.lo * X.lp), Y.dry * x[i]);
    }
    X.o = st;
    if (!(X.o < 1e4f && X.o > -1e4f) || !(X.v >= 0.0f) || !(X.i >= 0.0f)) {
        X.o = 0.0f;
        X.v = X.i = 0.0f;
        x[0] = 1e30f;                                               /* not a number got in: the frame starts everything again */
    }
}
"""
REFNET = """
C IN i C2
R i i2 R1
R i2 V3 R2+R3
Q VA i2 e N H
R e 0 R5
C e a C5
R a 0 R6
R a h R7
R h b R8
R h VA R9+R10
R b 0 R11
R b k R12
C b k C8
C k 0 C9
OTA b a o bi 2e-11
R o V3 R13
C o V3 CT
Q cc o ee N H
R VA cc R15
R ee 0 R16
C cc b3 C13
R b3 0 R17
D 0 b3 SI
Q hd b3 0 N H
C ee b4 C15
R b4 0 R21
D 0 b4 SI
Q hd b4 0 N H
C hd 0 C14
R VA hd R18+R19
Q VA hd ef N H
R ef bi ri
C ee q C16
R q v R25
R v out PL*(1-alog(vol))
R out 0 PL*alog(vol)
"""
