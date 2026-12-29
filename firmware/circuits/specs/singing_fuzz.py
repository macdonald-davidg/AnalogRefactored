# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Singing Fuzz: Mid-1970s smooth fuzz. Smooth, singing fuzz: long sustain and rounded highs. Try it before a phaser; Drive below half gives an overdrive.
100 = the original. 2N3904 of gain 200 for the 2SC1000GR (OUR CHOICE of gain). The LM741's own bandwidth is left out: C6 cuts far below it.
"""
NAME, ID, DOC = "Singing Fuzz", 0x1C1, ""
from kit import *
PARTS = """R2 15k R3 220k R4 470k R5 470k R6 15k R7 1k R8 10k R9 10k R10 10k R11 2M2 R12 10k R13 33k R14 33k R15 1M R16 100k R17 56k R18 15k R19 6k8 C1 22n C2 10u C3 10u C4 10n C5 10u C6 270p C7 47n C8 2n2 C9 1n C10 47n C11 1u C12 47n
 PD 1M PT 100k PV 50k H 200 ND 1"""
KNOBS = [F("Drive", "drive", 85), F("Tone", "tone"), F("Volume", "vol", 50, 20), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, .5, 470, .5), PK("Link nF", "C4", 1e-3, .5, 220, .5), PK("Smooth pF", "C6", 1e-6, 10, 5000, 10), PK("Loop k", "R11", 1, 100, 5000, 50),
         PK("Bass nF", "C9", 1e-3, .1, 47, .1), PK("Treble nF", "C8", 1e-3, .1, 47, .1), PK("Clip k", "R12", 1, 1, 100, 1), PK("Pickup k", "R2", 1, 1, 220, 1), PK("hFE", "H", 1, 50, 800, 10), SUP()]
OUT = 2.0
STAGES = [dict(what="first transistor", out="p", net="""
R IN i R2
C i b C1
R b 0 R3
R b f R4
C f 0 C2
R f c R5
Q c b 0 N H
R c k R6
C k 0 C3
R k VA R7
C c q C4
R q p R8
R p VB R9
"""), dict(what="op-amp, diodes, tone", out="w", dc="VB", net="""
OS IN m o
R m o R11
C m o C6
R m k R10+PD*alog(100-drive)
C k VB C5
R o x R12
C x d C7
DP d 0 $ND
C d t C8
R t 0 R14
R t w PT*(1-lin(tone))
R w u PT*lin(tone)
R d u R13
C u 0 C9
~R w 0 620
"""), dict(what="second transistor, Volume", out="out", net="""
C IN b C10
R b g R15
R VA g R16
R g 0 R17
C g e C11
~QA c b e N H
!Q c b e N H
R VA c R18
R e 0 R19
C c v C12
R v out PV*(1-alog(vol))
R out 0 PV*alog(vol)
""")]
