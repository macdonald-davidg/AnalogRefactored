# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Follow Dist: Follows your picking. A distortion whose gain follows your picking: soft is clean-ish, hard gets dense. Unleashed gives it more.
An envelope detector dims a photocoupler across the feedback of the distorting op-amp: harder playing, more gain. Drive replaces the original's two gain switches. Mode 1 is its "Forbidden Mode" (only the photocoupler
limits the gain); Bass 1 adds the large output capacitor. React is OUR KNOB: how strongly the envelope works (100 as built, 0 the photocoupler stays as at rest). OUR MODEL of the photocoupler (H11F1): 150 Ohm at 16 mA,
falling with the current to the power 0.9, without delay; LED voltage 1.25 V.
"""
NAME, ID, DOC = "Follow Dist", 0x17D, ""
from kit import *
PARTS = """R1 100k R2 2M2 R3 2M2 R4 43k R5 240R R6 47R R7 560R R8 1k1 R9 1k5 R10 1M R11 11k R12 100k R13 51k R14 820k R15 4k7 R16 47k R17 4k7 R18 47R C1 100n C3 1u C4 22n C5 1n C6 100p C8 4.7u C9 2.2u C10 4.7u C11 3n3 C12 100n
 C13 100n C14 10u C15 100n PG 1M PD 1k PT 100k PL 1M ND 1 RL 150R"""
KIT_UNUSED = ("R15", "R16")
KNOBS = [F("Level", "vol", 60, 20), F("Gain", "gain"), F("Drive", "drive"), F("Tone", "tone"), dict(F("React", "react", 100), hi=200), SW("Mode", "mode", 1), SW("Bass", "bass", 1), DK("Diodes", "ND"), PK("Opto ohm", "RL", 1e-3, 30, 1000, 10),
         PK("Decay nF", "C15", 1e-3, 5, 2000, 5), PK("Couple nF", "C4", 1e-3, 1, 470), PK("Cut pF", "C6", 1e-6, 10, 2000, 10), PK("Tone nF", "C11", 1e-3, .5, 47, .1), SUP(7)]
GAINKEY, OUT, OS, HOLD = "gain", 0.55, 1, dict(react=0)
LET = """il = max(va/2-1.25,0.01)/(R17+R18)
gr = powb(il/16,0.9)/RL"""
_fr = """R n 0 R2
C n q C4
R q VB R3
R q p R4
C p 0 C5
OS p m o
C m o C6
R m za R6
C za 0 C9
R m zb R7
C zb 0 C8
R m o ifgt(mode,0.5,10000000,R5+PD*lin(drive))
GV m o gr
"""
STAGES = [dict(what="Gain", out="o", net="C IN a C1\nR a m R1\nR m o PG*lin(gain)\nOS VB m o\n"), dict(what="envelope detector", out="e", dc="VB", net="D IN e SI\nC e VB C15\nR e VB R12\n"),
          dict(what="distorting op-amp, photocoupler across its feedback", out="o", dc="VB", net="C IN n C3\n" + _fr),
          dict(what="diodes, Tone", out="x", dc="VB", net="R IN a R8\nC a d C10\nDP d 0 $ND\nR d t PT*alog(100-tone)\nR t c R9\nC c 0 C11\nC c x C12\nR x VB R10\n"),
          dict(what="Level", out="v", dc="VB", net="R IN m R10\nR m o PL*lin(vol)\nOS VB m o\nC o v C13+ifgt(bass,0.5,C14,0)\nR v 0 R11\n")]
STATE = "static struct { float led, k, max, rs, rl; } Y;"
DESIGN = """
    Y.rs = 1.0f / (r[M_R17] + r[M_R18]);
    Y.led = va * 0.5f - 1.25f;                                      /* what the LED's resistors see at rest */
    Y.k = (1.0f + r[M_R14] / r[M_R13]) * p[P_REACT] * 0.01f;
    Y.max = va * 0.5f - 0.6f;                                       /* as high as the driver gets */
    Y.rl = 1.0f / r[M_RL];
    (void)l_il;"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    for (int i = 0; i < n; i++) {
        float o = STEP0(x[i]), e = clampf(Y.k * STEP1(o), 0.0f, Y.max);
        float a = cmax((Y.led - e) * Y.rs, 1e-4f);                  /* LED current, mA */
        S.s[2].j.la[1] = fexp2(0.9f * clog2(a * 0.0625f)) * Y.rl;
        o = STEP2(o);
        o = STEP3(o);
        x[i] = STEP4(o);
    }
}
"""
REFNET = "C IN a0 C1\nR a0 m0 R1\nR m0 o0 PG*lin(gain)\nOS VB m0 o0\nD o0 e SI\nC e VB C15\nR e VB R12\nC o0 n C3\n" + _fr + """R o a R8
C a d C10
DP d 0 $ND
R d t PT*alog(100-tone)
R t c R9
C c 0 C11
C c x C12
R x m1 R10
R m1 o1 PL*lin(vol)
OS VB m1 o1
C o1 out C13+ifgt(bass,0.5,C14,0)
R out 0 R11
"""
