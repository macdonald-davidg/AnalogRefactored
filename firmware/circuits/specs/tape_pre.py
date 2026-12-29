# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Tape Pre: Preamp of a 1970s tape echo. The transistor preamp of a 1970s tape echo, which many players left on for the sound alone: a little fatter, a little brighter, a small push. Good first in the chain as an always-on sweetener.
two JFET stages, the "always on" colour of the tape echo; also the root of many boutique boosters. JFETs: square law from the measured cut-off and saturation current. The supply is the pedal's charge pump: twice the
battery less its diodes. Fat:
"""
NAME, ID, DOC, SLOT = "Tape Pre", 0x11F, "", "PRE"
from kit import *
PARTS = """R1 100k R2 1M R3 3k3 R4 22k R7 220k R8 100k R9 470k R10 220k R11 1M R12 10k R13 15k R14 22k R15 100k C1 220p C2 22n C3 22n C4 47u C5 100n C6 220p C7 22n C8 470n PV 500k
 B1 1.711 V1 -1.27 B2 1.027 V2 -2.66"""
RAILS = {"VH": "2*va-0.7"}
KNOBS = [F("Volume", "vol", 50, 20), SW("Fat", "fat", 2), PK("In k", "R1", 1, 1, 470), PK("Roll pF", "C1", 1e-6, 10, 2000, 10), PK("Source k", "R3", 1, .5, 22, .1), PK("Drain k", "R4", 1, 2, 100, .5), PK("Bypass uF", "C4", 1, .1, 100, .1),
         PK("Source 2 k", "R12", 1, 1, 47, .5), PK("Drain 2 k", "R13", 1, 1, 47, .5), PK("Out k", "R14", 1, .1, 100, .1), SUP()]
OUT = 0.25
STAGES = [dict(what="first stage, Volume", out="g2", net="""
R IN a R1
C a 0 C1
C a g C2
R g 0 R2
JN d g s B1 V1
R VH d R4
R s 0 R3
C s 0 ifgt(fat,1.5,0,ifgt(fat,0.5,C3,C4))
C d x C5
R x 0 R7
R x y R8
R y 0 par(R9,PV*lin(vol)+0.001)
R y z R10
C z 0 C6
C z g2 C7
R g2 0 R11
"""), dict(what="second stage", out="out", net="""
JN d IN s B2 V2
R VH d R13
R s 0 R12
C d e C8
R e out R14
R out 0 R15
""")]
