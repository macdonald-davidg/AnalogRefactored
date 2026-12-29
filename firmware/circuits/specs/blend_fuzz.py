# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Blend Fuzz: Octave fuzz with a clean blend. Octave fuzz with Blend for a little clean guitar, a deep scoop, and Boost that fills it in. Huge, doomy chords.
a splitter whose two halves meet at two germanium diodes, so the wave folds up an octave, then hard clipping, a scooped tone control with a Boost past it, and a little of the clean guitar, taken under the Sustain
control, blended in. Boost 1 goes past the tone control (S1). 2N5088 of gain 400, the germanium diodes as in the other pedals.
"""
NAME, ID, DOC, VDROP = "Blend Fuzz", 0x1AD, "", 0.0
from kit import *
PARTS = """R1 15k R2 150k R3 560k R4 47k R5 1k5 R6 120k R7 10k R8 680R R9 220k R10 150k R11 8k2 R12 8k2 R13 27k R14 27k R15 100k R16 10k R17 820R R18 27k R19 3k9 R20 47k R21 100k R22 10k R23 150k R24 18k R25 3k9 R26 820R R27 10k
 C1 100n C2 50n C3 10u C4 100n C5 10u C6 10u C7 10u C8 10u C9 10u C10 3n C11 100n C12 10u C13 1n C14 10u C15 10u C16 100n PS 10k PT 25k PL 50k PB 100k ND 2 NE 2 H 400 RL 1M"""
# the last transistor never saturates on what it gets (QA)
KNOBS = [F("Level", "vol", 50, 20), F("Tone", "tone"), F("Sustain", "sus", 60), F("Blend", "blend", 100), SW("Boost", "boost", 1), DK("Octave D", "ND"), DK("Clip D", "NE"), PK("In nF", "C1", 1e-3, 1, 1000), PK("Fuzz nF", "C4", 1e-3, 1, 1000),
         PK("Bias k", "R15", 1, 20, 1000, 10), PK("High nF", "C10", 1e-3, .1, 47, .1), PK("Low nF", "C11", 1e-3, 1, 1000), PK("hFE", "H", 1, 50, 900, 10), SUP()]
EXTRA, LAST = 400, 150          # a hard limit on the work of one block: white noise at full scale took more than the processor has
GAINKEY, OUT = "sus", 1.0
_in = "R IN a R1\nC a b C1\nR b 0 R2\nR b f R3\nR VA c R4\nR e 0 R5\nQ c b e N H\nQA VA c e2 N H\nR e2 f R6\nC f 0 C2\nR e2 0 R7\nC e2 s C3\n"
_oct = """R VA b3 R9
R b3 0 R10
R VA c3 R11
R e3 0 R12
Q c3 b3 e3 N H
C c3 p C5
R p 0 R13
C e3 q C6
R q 0 R14
R VA j R15
D j p $ND
D j q $ND
R VA c4 R16
R e4 0 R17
C e4 0 C7
Q c4 j e4 N H
C c4 d C8
DP d 0 $NE
"""
_tone = """C d t C9
C t h C10
R h w PT*(1-lin(tone))
R w l PT*lin(tone)
R l g R19
R t g R18
C g 0 C11
R t y ifgt(boost,0.5,R20,100000000)
R w y ifgt(boost,0.5,R21,10)
R y v PL*(1-alog(vol))
R v 0 PL*alog(vol)
C v x C12
R x b5 R22
R VA b5 R23
R b5 0 R24
R b5 m R25
C m c5 C13
R VA c5 R27
R e5 0 R26
C e5 0 C14
QA c5 b5 e5 N H
"""
STAGES = [dict(what="input transistors", out="s", net=_in + "~R s 0 PS+R8\n"),
          dict(what="Sustain, splitter, two diodes, clipper, tone control or Boost, Level, last transistor, Blend", out="out", dc="va*0.5", net="R IN w0 PS*(1-alog(sus))\nR w0 k PS*alog(sus)\nR k 0 R8\nC w0 b3 C4\n" + _oct + _tone + "C c5 u C15\nR u i PB*(1-lin(blend))\nR i k PB*lin(blend)\nC i out C16\nR out 0 RL\n")]      # one net: the clean guitar enters at the foot of Sustain, and Blend leads some of it back to the last collector
