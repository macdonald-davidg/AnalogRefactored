# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Belt Pre: FET preamp, Bass and Treble. A gentle lift with Bass and Treble that opens up single coils. Leave it on all the time or use it for solos.
a small belt preamp of the early 1980s: JFET input, op-amp gain up to 30 dB, Baxandall tone controls. The JFET is an ideal follower, the op-amps ideal between their rails (the bias sits
well below half the supply, so the lower side clips first). Cut 1 is the original's low cut.
"""
NAME, ID, SLOT, DOC = "Belt Pre", 0x173, "PRE", ""
from kit import *
PARTS = "R1 10k R2 3M3 R3 10k R4 470k R5 15k R6 470k R7 8k2 R8 8k2 R9 33k R10 10k R11 470R R12 100k R13 22k R14 6k8 R15 15k C1 10n C2 470n C3 47n C4 10u C5 10u C6 33n C7 33n C8 5n6 C9 5n6 C10 10u PV 1M PB 50k PT 50k"
RAILS = {"VB": "va*(R14+R15)/(R13+R14+R15)"}
KIT_UNUSED = ("R3",)
KNOBS = [F("Volume", "vol", 50, 20), F("Bass", "bass"), F("Treble", "treble"), SW("Cut", "cut", 1), PK("In nF", "C1", 1e-3, 1, 470), PK("Gain k", "R5", 1, 1, 100), PK("Cut nF", "C3", 1e-3, 1, 470), PK("Bass nF", "C6 C7", 1e-3, 1, 470), PK("Treble nF", "C8 C9", 1e-3, .5, 100, .5), SUP()]
OUT = 0.7
STAGES = [dict(what="input, gain op-amp", out="o", net="""
R IN a R1
C a g C1
R g VB R2
OA g f f
C f y C2
R y x ifgt(cut,0.5,R4,0.002)
C f x C3
R x m R5
OS VB m o
R m o R6
C o z C4
R z m PV*alog(vol)
"""), dict(what="Baxandall tone stage", out="out", dc="VB", net="""
C IN j C5
R j b1 R7
C b1 w C6
C w b2 C7
R b1 w PB*(1-lin(bass))
R w b2 PB*lin(bass)
R b2 o R8
R w m R9
R m t R10
C j t1 C8
R t1 t PT*(1-lin(treble))
R t t2 PT*lin(treble)
C t2 o C9
OS VB m o
R o q R11
C q out C10
R out 0 R12
""")]
