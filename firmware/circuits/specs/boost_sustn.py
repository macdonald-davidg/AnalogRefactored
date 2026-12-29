# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Boost Sustn: Booster into sustaining fuzz. A germanium treble booster in front of a sustaining fuzz: from almost clean with little Distortion to a wall of sustain with a sharp attack.
from nearly clean to a wall. Bias: 0 as the switch is drawn, 1 with R4 and R6 in: colder. germanium of gain 90 with .02 mA leakage for both; silicon of gain 400; 1 MOhm of leakage across the second one's base and
emitter.
"""
NAME, ID, DOC = "Boost Sustn", 0x1D1, ""
from kit import *
from fuzz_stages import base, gain, load, last, joined
PARTS = """R1 1M R2 100k R3 680k R4 100k R5 4k7 R6 4k7 R7 470k R8 33k R9 100k R10 470k R11 10k R12 470R R13 10k R14 100k R15 470k R16 10k R17 100R R18 10k R19 100k R20 470k R21 15k R22 100R R23 39k R24 100k R25 470k R26 100k R27 10k R28 2k2 R29 12k R30 100k
 C1 10n C2 2.2u C3 6n8 C4 10u C5 470p C6 470n C7 470n C8 470p C9 100n C10 10u C11 470p C12 100n C13 4n7 C14 10n C15 1u C16 10u PB 10k PS 100k PT 100k PV 100k ND 1 H 400 HG 90 LK 0.02 RS 5k"""
KNOBS = [F("Volume", "vol", 50, 20), F("Tone", "tone"), F("Distortion", "dist", 60, 10), F("Boost", "boost", 70, 20), SW("Bias", "bias", 1), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 470), PK("Boost nF", "C3", 1e-3, 1, 470), PK("Clip nF", "C9 C12", 1e-3, 1, 1000),
         PK("Smooth pF", "C5 C8 C11", 1e-6, 10, 5000, 10), PK("Emit ohm", "R17 R22", 1e-3, 10, 2000, 10), PK("Low nF", "C14", 1e-3, 1, 220), PK("High nF", "C13", 1e-3, .5, 100, .5), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
GAINKEY, OUT = "dist", 0.4
STAGES = [dict(what="germanium booster, first Distortion", out="w", net="""
R IN 0 R1
R IN i RS
C i b C1
R b 0 R2
R VA b R3
R b 0 ifgt(bias,0.5,R4,10000000)
Q c b e GN HG LK
Q e c h GP HG LK
R c h 1000
R e 0 ifgt(bias,0.5,par(R5,R6),R5)
C e 0 C2
R VA k PB*lin(boost)+0.001
R k h PB*(1-lin(boost))+0.001
C k t C3
R t 0 R7
R t w PS*(1-alog(dist))
R w 0 PS*alog(dist)
~R w z R8
~R z 0 25
"""), dict(what="second stage, second Distortion", out="w", net="R IN r R8\nC r b C4\nR b 0 R9\nR c b R10\nC c b C5\nR VA c R11\nR e 0 R12\nQ c b e N H\nC c t C6\nR t w PS*(1-alog(dist))\nR w 0 PS*alog(dist)\n~C w z C7\n" + base("R13", "R14", "R15", "C8", "R16", "R17", "H")),
          dict(what="first clipper", out="c", net=gain("C7", "R13", "R14", "R15", "C8", "R16", "R17", "H", clip=("C9", "$ND"), out=load("C10", base("R18", "R19", "R20", "C11", "R21", "R22", "H")))),
          dict(what="second clipper", out="c", dc="va*0.5", net=gain("C10", "R18", "R19", "R20", "C11", "R21", "R22", "H", clip=("C12", "$ND"), out="~C c q C13\n~R q 0 par(R24,PT)\n~R c l R23\n~C l 0 C14\n~R l 0 PT\n")),
          dict(what="tone control, last stage, follower", out="out", dc="va*0.5", net="C IN q C13\nR q 0 R24\nR IN l R23\nC l 0 C14\nR q x PT*(1-lin(tone))\nR x l PT*lin(tone)\nC x b C15\nR VA b R25\nR b 0 R26\nR VA c R27\nR e 0 R28\nQ c b e N H\nQA VA c e2 N H\nR e2 0 R29\nC e2 o C16\nR o 0 R30\nR o out PV*(1-lin(vol))\nR out 0 PV*lin(vol)\n")]
STAGES = [STAGES[0], {**STAGES[2], **joined(STAGES[1:3])[0]}, {**STAGES[4], **joined(STAGES[3:])[0]}]      # pairs solved together: one by one the harmonics were twice as far off
