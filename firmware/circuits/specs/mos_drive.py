# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""MOS Drive: 1980s style MOS overdrive. Warm, natural overdrive with a MOS op-amp and a full three-band tone control.
CMOS op-amp drive with a passive three-band tone control and a recovery stage. The CA3260 is taken as an op-amp that swings to 0.1 V from its rails. C4: 51 pF in the original;
"""
NAME, ID, DOC = "MOS Drive", 0x10D, ""
from kit import *
PARTS = """R1 1k R2 510k R3 9k1 R4 22k R5 10k R6 220R R7 1M R8 2k7 R9 47k R10 10k R11 1M R12 10k R13 47k R14 1k R15 510k R16 10k R17 470R R18 100k
 C1 22n C3 1u C4 51p C5 220n C6 68n C7 33n C8 15n C9 330p C10 1u C11 1n C12 1u C13 100n C14 1u PD 500k PM 50k PB 250k PT 250k PL 100k ND 6"""
DOCNOT = {"C4": "51 pF original, 47 pF in the parts list"}
OUT = 0.65
RAILS = {"VC": "va*R4/(R3+R4)"}
KNOBS = [F("Distortion", "dist"), F("Treble", "treble"), F("Middle", "mid"), F("Bass", "bass"), F("Level", "level", 50, 20), DK("Diodes", "ND"), PK("Gain k", "R8", 1, .1, 47, .1),
         PK("Gain nF", "C5", 1e-3, 1, 2200), PK("Cut pF", "C4", 1e-6, 10, 2000, 10), PK("Treble pF", "C9", 1e-6, 50, 3000, 10), PK("Mid nF", "C6", 1e-3, 1, 470), PK("Slope k", "R9", 1, 5, 220),
         SUP()]
STAGES = [dict(what="buffer, clipping stage", out="o", net="""
C IN a C1
R a b R1
R b VC R2
~OA b e e
!Q VA b e N 400
!R e 0 R5
C e f C3
R f p R6
R p VB R7
OS p m o VB va/2-0.1
R m g R8
C g VB C5
C m o C4
DP m o $ND
R m o PD*alog(dist)
"""), dict(what="tone control and recovery stage", out="o", dc="VB", net="""
R IN a R9
C a g C6
C g VB C8
R g VB PM*alog(mid)
C a d C7
R d h R10
R h VB PB*alog(bass)
C IN t C9
R t p PT*(1-alog(treble))
R p d PT*alog(treble)
R p VB R11
OS p m o VB va/2-0.1
R m n R12
C n VB C10
R m o R13
C m o C11
"""), dict(what="level and output buffer", out="out", dc="VB", net="""
C IN a C12
R a b R14
R b w PL*(1-lin(level))
R w VB PL*lin(level)
C w g C13
R g VB R15
~OA g e e
!Q VA g e N 400
R e 0 R16
R e q R17
C q out C14
R out 0 R18
""")]
