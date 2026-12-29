# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Mid Preamp: Medium-gain preamp. A medium-gain preamp with strong Bass and Treble and an extra stage. Smooth sustain; Fuller has more body, Bass is for bass guitar.
Diodes in the AT version: one of each pair bridged.
"""
NAME, ID, DOC = "Mid Preamp", 0x130, ""
from kit import *
PARTS = """R1 1k R2 470k R3 10k R4 10k R5 10k R6 4k7 R7 1k R8 10k R9 1k R10 18k R11 220R R12 1k R13 1k R14 47k R15 10k R16 47k R17 4k7 R18 4k7 R19 33k R20 10k R21 470k R22 10k R23 470R R24 100k
 C1 22n C2 1u C3 47p C4 47n C5 220n C6 220n C8 1u C9 100n C10 150p C11 33n C12 33n C13 4n7 C14 4n7 C15 1u C16 100n C17 1u PG 1M PX 100k PB 50k PT 50k PV 100k ND 6"""
VERSIONS = {"Standard": "", "Fuller": "ND 1", "Bass": "R5 4k7 R6 10k R11 2R R14 22k C2 100n C4 10u C5 0 C6 1u C9 10u C13 10n C14 10n C15 10u"}
KNOBS = [F("Gain", "gain"), F("Treble", "treble"), F("Bass", "bass"), F("Volume", "vol", 50, 20), F("Boost", "boost", 0), DK("Diodes", "ND"), PK("Gain k", "R6", 1, .5, 47, .1), PK("Gain nF", "C4", 1e-3, 1, 1000),
         PK("Cut pF", "C3", 1e-6, 10, 2000, 10), PK("Tone nF", "C5 C6", 1e-3, 10, 1000, 10), PK("Treble nF", "C13 C14", 1e-3, .5, 47, .1), PK("Bass nF", "C11 C12", 1e-3, 1, 220), SUP()]
OUT = 0.6
STAGES = [dict(what="buffer, clipping stage, fixed tone stage", out="o2", net="""
R IN a R1
C a b C1
R b VB R2
QA VA b e N 400
R e 0 R3
C e p C2
R p VB R4
OS p m o
C m o C3
C m g C4
R g VB R6
R m o R5+PG*lin(gain)
DP m o $ND
R o p2 R7
C p2 0 C5
R p2 VB R8
R p2 n R9
R n m2 R10
C n h C6
R h 0 R11
R m2 o2 R12
OA p2 m2 o2
"""), dict(what="second gain stage", out="o", dc="VB", net="""
C IN a C8
R a b R13+par(R14,PX*(1-lin(boost))+0.001)
C b c C9
R c m R15
OS VB m o
C m o C10
R m o R16
"""), dict(what="tone control", out="o", dc="VB", net="""
R IN b1 R17
C b1 bw C11
R b1 bw PB*(1-lin(bass))
R bw b2 PB*lin(bass)
C bw b2 C12
R b2 o R18
R bw m R19
C IN t1 C13
R t1 tw PT*(1-lin(treble))
R tw t2 PT*lin(treble)
C t2 o C14
R tw m R20
OS VB m o
"""), dict(what="volume, output buffer", out="out", dc="VB", net="""
C IN a C15
R a w PV*(1-lin(vol))
R w VB PV*lin(vol)
C w g C16
R g VB R21
~OA g e e
!Q VA g e N 400
R e 0 R22
C e q C17
R q out R23
R out 0 R24
""")]
