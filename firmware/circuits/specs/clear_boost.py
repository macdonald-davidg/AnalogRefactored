# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Clear Boost: Booster with Bass and Treble. Two active boosters with real Bass and Treble. Clean stays round; Thick drives more. Bass keeps the bottom for bass guitar.
inverting clipping stage, then an active Baxandall tone control. C2 of the AC Booster: D5 of the AC Booster joins two points between which no current can flow; it is left out.
"""
NAME, ID, DOC = "Clear Boost", 0x10C, ""
from kit import *
PARTS = """R1 10k R2 1M R3 10k R4 10k R5 47k R6 1k R7 4k7 R8 4k7 R9 33k R10 10k R11 470k R12 10k R13 470R R14 100k R15 15k R16 6k8 R17 22k
 C1 22n C2 47n C3 150p C4 100n C5 33n C6 33n C7 4n7 C8 4n7 C9 1u C10 100n C11 10u PG 1M PB 50k PT 50k PL 100k ND 6"""
_rc = "C1 1u C2 1u C4 0 R4 22k R6 2R PG 250k ND 8"
VERSIONS = {"Thick": "", "Clean": _rc, "Bass": _rc + " C1 100n C7 10n C8 10n R5 22k ND 5"}
DX = ["3*SI"]
RAILS = {"VB": "va*R17/(R15+R16+R17)", "VC": "va*(R16+R17)/(R15+R16+R17)"}
KNOBS = [F("Gain", "gain"), F("Treble", "treble"), F("Bass", "bass"), F("Level", "level", 50, 20), DK("Diodes", "ND"), PK("In nF", "C2", 1e-3, 1, 1000), PK("In k", "R4", 1, 1, 100, .1),
         PK("Cut pF", "C3", 1e-6, 10, 2000, 10), PK("Treble nF", "C7 C8", 1e-3, .5, 47, .1), PK("Bass nF", "C5 C6", 1e-3, 1, 220), PK("Smooth nF", "C4", 1e-3, 1, 470), SUP()]
OUT = 0.6
STAGES = [dict(what="buffer, clipping stage", out="o", net="""
R IN a R1
C a b C1
R b VC R2
~OA b e e
!Q VA b e N 400
!R e 0 R3
C e f C2
R f m R4
OS VB m o
C m o C3
DP m o $ND
R m o R5+PG*lin(gain)
"""), dict(what="tone control", out="o", dc="VB", net="""
R IN x R6
C x 0 C4
R x b1 R7
C b1 bw C5
R b1 bw PB*(1-lin(bass))
R bw b2 PB*lin(bass)
C bw b2 C6
R b2 o R8
R bw m R9
C x t1 C7
R t1 tw PT*(1-lin(treble))
R tw t2 PT*lin(treble)
C t2 o C8
R tw m R10
OS VB m o
"""), dict(what="level and output buffer", out="out", dc="VB", net="""
C IN a C9
R a w PL*(1-lin(level))
R w VB PL*lin(level)
C w g C10
R g VB R11
~OA g e e
!Q VA g e N 400
R e 0 R12
C e q C11
R q out R13
R out 0 R14
""")]
