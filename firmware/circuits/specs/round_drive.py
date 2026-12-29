# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Round Drive: Two-stage overdrive. A rounder, fuller overdrive with two stages and a tight low end. An easy all-round sound, also for bass.
discrete op-amp overdrive, then a JFET stage with diodes from drain to gate, and a fixed equaliser. JFETs 2SK184/209-GR as in Glassy Drive (square law, cut-off -0.53 V, beta 14 mA/V^2). the original has none.
"""
NAME, ID, DOC = "Round Drive", 0x119, ""
from kit import *
PARTS = """R1 10k R2 1M R4 100k R6 10k R7 3k3 R8 10k R9 220k R10 220k R11 2k7 R12 6k8 R13 470R R14 3k3 R15 2k7 R16 100k R17 33k R18 10k R19 1k R20 2k2 R21 4k7 R22 47k R23 150k R24 1k
 R25 6k8 R26 12k R27 4k7 R28 12k R29 4k7 R30 100k R31 10k R32 100k R33 1k C1 47n C2 18n C3 1u C4 10n C5 56n C6 1u C7 470n C8 47p C9 56n C10 1n2 C11 470n C12 10u C13 12n C14 1u C15 10u C16 6n8
 C17 18n C18 33n C19 22n C20 1u C21 1u PD 100k PT 10k PV 100k NA 1 NB 1 JB 14 JV -0.53"""
KNOBS = [F("Level", "vol", 50, 20), F("Tone", "tone"), F("Drive", "drive"), DK("Diodes 1", "NA"), DK("Diodes 2", "NB"), PK("In nF", "C2", 1e-3, 1, 1000), PK("Gain ohm", "R13", 1e-3, 100, 10000, 100),
         PK("Low nF", "C7", 1e-3, 10, 2200, 10), PK("Mid nF", "C5", 1e-3, 1, 470), PK("Second nF", "C9", 1e-3, 1, 470), PK("Smooth nF", "C13", 1e-3, 1, 100), PK("Bright nF", "C16", 1e-3, .5, 100, .5), SUP(7)]
GAINKEY, OUT = "drive", 0.55
STAGES = [dict(what="buffers, input filter", out="n", net="""
R IN a R1
C a b C1
R VB b R2
OA b c c
C c d C2
R VB d R4
OA d e e
C e f C3
C f n C4
R f k R6
R n k R8
R k g R7
C g 0 C5
DP n h SI
C h 0 C6
R n VA R9
R n 0 R10
"""), dict(what="discrete op-amp with diodes", out="o", dc="VB", guess=("-0.34", "-0.4", "0.6", "0", "0.6-va/2"), net="""
JS VA m s JB JV
JS d IN s JB JV
R s 0 R12
R VA d R11
Q o d VA P 200
R o 0 R15
C m o C8
C m g C7
R g 0 R13
R m o R14+PD*alog(drive)
DP m o $NA
"""), dict(what="JFET stage", out="x", dc="VB", net="""
C IN a C9
R a g R16
R g 0 R17
C g 0 C10
JN d g s JB JV
R VA d R18
R s 0 R20
R s h R19
C h 0 C12
C d f C11
DP g f $NB
R d x R21
C x 0 C13
"""), dict(what="recovery", out="o", dc="VA*0.6", net="""
C IN a C14
R a p R22
R p VB R23
OS p m o
R m k R24
C k 0 C15
R m o R25
"""), dict(what="fixed equaliser", out="o", dc="VB", net="""
R IN m R26
C IN a C16
R a m R27
OS VB m o
R m o R28
R m b R29
C b o C17
"""), dict(what="tone, level, buffer", out="out", dc="VB", net="""
C IN a C18
R a w PT*(1-lin(tone))
R w b PT*lin(tone)
C b 0 C19
R w v PV*(1-lin(vol))
R v 0 PV*lin(vol)
C v g C20
R VB g R30
~OA g e e
!Q VA g e N 400
R e 0 R31
C e h C21
R h 0 R32
R h out R33
""")]
