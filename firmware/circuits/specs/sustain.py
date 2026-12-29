# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Sustain: Sustainer with a tone tilt. Evens notes out hard and clean, with a tilt for the treble. Attack sets how slowly it lets go, Sustain how far it lifts quiet notes. Blend keeps the pick when you squeeze hard.
a feedback compressor around a voltage-controlled amplifier. Two transistors, one for each half of the wave, pull a capacitor down when the output passes about half a volt; Attack is how slowly it comes back, Sustain how
far (that is the gain of a quiet note, 5 to 39 dB), Tone tilts the treble. the amplifier chip NEC uPC1252H2 by its data sheet (NEC, Integrated Circuits for Consumer Use, 1983, p. 256): 5.9 mV for a dB, its own distortion
(.01 %) left out. the follower Q7 gives .2 V more than its gate; IC4 comes no nearer to its supply than 1.5 V; both transistors of gain 300. Blend is ours.
"""
NAME, ID, DOC, SLOT = "Sustain", 0x17A, "", "PRE"
from kit import *
PARTS = """R1 10k R3 1M R9 10k R10 1k R11 15k R6 10k R5 10k R4 10k R36 10k R2V 22k R3V 22k R4V 4k7 R1V 4k7 R12 47k R14 1M R17 47k R18 1M
 C2 22n C4 1u C5 1n8 C13 47n C1V 27n C7 10n C9 10n C8 4u7 PA 250k PT 20k PS 20k PV 50k H 300"""
KIT_UNUSED = "R10 R11 R2V R3V R4V PA PS H".split()
KNOBS = [F("Level", "vol", 75, 20), F("Tone", "tone"), F("Attack", "att"), F("Sustain", "sus"), F("Blend", "blend", 100), PK("Hold uF", "C8", 1, .5, 47, .1, (1, 22)), PK("Detect nF", "C7 C9", 1e-3, 1, 100, .5), PK("Smooth nF", "C5", 1e-3, .1, 22, .1), PK("Tone nF", "C1V", 1e-3, 1, 220, 1), PK("In nF", "C2", 1e-3, 1, 220)]
RAILS = {"VS": "min(va*(R3V+PS*lin(sus))/(R3V+PS+R4V),va-1.5)", "VX": "0.39464"}
GAINKEY, OUT, SETTLE, LIMIT, VDROP = "sus", 1.0, 400, 80, 0.0
_det = "R IN x {r}\nC x b {c}\nR b 0 {q}\nD 0 b SI\nQA c b 0 N H\nR VA c 0.001\n"
STAGES = [dict(what="input", out="v", net="C IN a C2\nR a 0 R3+R1\nOA a e e\nC e b C4\nR b 0 R9\nOA b v v\n"),
    dict(what="behind the amplifier chip", out="y", net="R IN m R9\nR m y R6\nC m y C5\nOA 0 m y\n"),
    dict(what="detector, one half of the wave; out: its collector current", out="c", net=_det.format(r="R12", c="C7", q="R14")), dict(what="detector, the other half", out="c", net=_det.format(r="R17", c="C9", q="R18")),
    dict(what="Tone, Level", out="out", net="""
R IN p R5
R p w PT*(1-lin(tone))
R w m PT*lin(tone)
R w k R1V
C k 0 C1V
R m o R4
OA p m o
C o h C13
R h z R36
R z out PV*(1-alog(vol))
R out 0 PV*alog(vol)
""")]
STATE = "static struct { float v, y; } X;                                 /* the hold capacitor, the last output */\nstatic struct { float c, up, top, wet, dry; } Y;"
DESIGN = """
    float ra = r[M_R2V] + r[M_PA] * (1.0f - k_alog(100.0f - p[P_ATT]));
    Y.top = v_VS + 0.0453f * CLN2 * clog2((va - v_VS - 0.4f) / (ra * 2.52e-6f));      /* the diode D6 holds the capacitor there */
    Y.c = 1.0f / (44.1f * (1 << OS_LOG2) * r[M_C8]);
    Y.up = Y.c / ra;
    float m = k_lin(p[P_BLEND]);
    Y.wet = m < 0.5f ? 2.0f * m : 1.0f;
    Y.dry = m < 0.5f ? 1.0f : 2.0f - 2.0f * m;
    if (full) {
        X.v = Y.top;
        X.y = 0.0f;
    }"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.v >= 0.0f && X.v < 99.0f) || !(X.y > -99.0f && X.y < 99.0f)) {
        X.v = X.y = 0.0f;
        x[0] = 1e30f;                                               /* not a number got in: the frame starts everything again */
    }
    for (int i = 0; i < n; i++) {
        float g = cexp2((X.v + 0.2f - 4.5f) * (62.5f / (5.9f * 6.0206f)));      /* 15 k and 1 k lead a sixteenth of it to the chip */
        float y = clampf(-STEP1(g * STEP0(x[i])), -3.8f, 3.8f);
        float c = -1000.0f * (STEP2(y) + STEP3(-y));                /* what both transistors draw, mA */
        c = cmax(c, 0.0f) * clampf(X.v * 10.0f, 0.0f, 1.0f);
        X.v = clampf(X.v + Y.up * (9.0f - X.v) - Y.c * c, 0.0f, Y.top);
        x[i] = MA(Y.wet, STEP4(y), Y.dry * x[i]);
    }
}
"""
REFNET = """
R IN i R1
C i a C2
R a 0 R3
OA a e e
C e b C4
R b 0 R9
R b a1 1000000
R a1 0 1000
OTA 0 a1 o bb 2e-11
R o 0 5175.7
OA hd f f
R f vb 30.7188
R vb VX 1
OA vb bb bb
OA o q q
R q m R6
R m y R6
C m y C5
OS 0 m y 0 3.8
R y x1 R12
C x1 b1 C7
R b1 0 R14
D 0 b1 SI
Q hd b1 0 N H
R y im 100
R im iy 100
OA 0 im iy
R iy x2 R17
C x2 b2 C9
R b2 0 R18
D 0 b2 SI
Q hd b2 0 N H
C hd 0 C8
R VA hd R2V+PA*(1-alog(100-att))
D hd VS SI
R y p R5
R p w PT*(1-lin(tone))
R w n PT*lin(tone)
R w k R1V
C k 0 C1V
R n o2 R4
OA p n o2
C o2 h C13
R h z R36
R z l PV*(1-alog(vol))
R l 0 PV*alog(vol)
OA l q9 q9
R q9 j ifgt(blend,50,1,1/(0.02*blend+0.0001))
R IN j ifgt(blend,50,1/(2.0001-0.02*blend),1)
R j jo 1
OA 0 j jo
R jo jj 1
R jj out 1
OA 0 jj out
"""
