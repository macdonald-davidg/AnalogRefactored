# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Hard Dist: Bright, hard distortion. Bright, hard distortion with scooped mids. Loves an amp that is already a little dirty. Two versions, early and later.
transistor booster, op-amp stage, diodes to ground and the passive tone control with its mid scoop. the op-amp is taken as ideal between its rails, so the original's TA7136 is not told apart. D4, D11 (protection for
another op-amp) never conduct here.
"""
NAME, ID, DOC = "Hard Dist", 0x11B, ""
from kit import *
PARTS = """R1 1k R2 470k R4 100k R5 470k R6 10k R7 22R R8 100k R11 4k7 R12 2k2 R13 6k8 R14 2k2 R15 6k8 R16 10k R17 1M R18 10k R19 1k R20 100k
 C1 47n C2 47n C3 250p C5 470n C6 250p C7 1u C8 470n C9 10n C10 22n C11 100n C12 47n C13 1u PD 100k PT 25k PL 100k ND 1 H 400"""
VERSIONS = {"Pre-1994": "", "Post-1994": "C5 68n C6 100p C7 470n"}
KNOBS = [F("Tone", "tone"), F("Level", "vol", 50, 20), F("Dist", "dist"), DK("Diodes", "ND"), PK("In nF", "C1 C2", 1e-3, 1, 1000), PK("Low nF", "C5", 1e-3, 1, 1000), PK("Gain k", "R11", 1, .5, 47, .1),
         PK("Cut pF", "C6", 1e-6, 10, 5000, 10), PK("Boost ohm", "R7", 1e-3, 10, 2000, 10), PK("Clip nF", "C9", 1e-3, 1, 220), PK("Bass nF", "C11", 1e-3, 1, 470), PK("Treble nF", "C10", 1e-3, 1, 220), SUP()]
GAINKEY, OUT = "dist", 1.9
STAGES = [dict(what="buffer, transistor booster", out="p", net="""
R IN a R1
C a b C1
R VB b R2
OA b f f
C f b2 C2
R b2 0 R4
R b2 c R5
C b2 c C3
Q c b2 e N H
R e 0 R7
R VA c R6
C c p C5
R p VB R8
"""), dict(what="op-amp stage", out="o", dc="VB", net="""
OS IN w o
R o w PD*lin(dist)
C o w C6
R w k R11+PD*(1-lin(dist))
C k 0 C7
"""), dict(what="diodes, tone, level", out="v", dc="VB", net="""
R IN a R12
C a d C8
DP d 0 $ND
C d 0 C9
R d s R13
C s 0 C11
C d h C10
R h t R14
R t 0 R15
R s w PT*lin(tone)
R w t PT*(1-lin(tone))
R w v PL*(1-lin(vol))
R v 0 PL*lin(vol)
"""), dict(what="output buffer", out="out", net="""
R IN a R16
C a b C12
R VB b R17
~OA b e e
!Q VA b e N H
R e 0 R18
R e f R19
C f out C13
R out 0 R20
""")]
