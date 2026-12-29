# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Full Drive: Full lows, no mid hump. A session overdrive: full low end, no mid hump, natural. Spectrum moves bass and treble together. Two versions.
JFET input, op-amp clipper, hard diodes behind it, the Spectrum control and a fixed treble stage. Bass Cut is the Andromeda's Bass pot and Boost a free amount that scales the clipper's gain, both OUR CHOICE. Op-amps have
no slew rate here (the older module had); the Spectrum transistor is a linear follower in the module, whole in the reference.
"""
NAME, ID, VDROP = "Full Drive", 0x182, .45
from kit import *
PARTS = """R1 33k R2 1M R3 3k3 R4 2k7 R5 10k R6 1k8 R7 820R R8 1k5 R9 12k R10 39k R11 10k R12 12k R13 5k1 R14 2k2 R15 150k R16 3k3 R17 1k2 R18 43k R19 10k R20 20k R21 4k7 R22 22k R23 5k1 R24 1k2 R25 150k
 C1 68n C2 22n C3 120p C4 82n C5 2.2u C7 2.7n C8 82n C9 1n C10 22n C11 27n C12 100n C13 8.2n C14 560p C15 8.2n C16 4.7n C17 82n C18 1u C20L 470n PG 250k PS 30k PL 50k BJ 0.320304 VP 3.06 NU 1 ND 1 PB 50k C19 2.2u CIN 2.2u DH 1"""
VERSIONS = {"Standard": "", "Newer": "PS 25k DH 6"}
KNOBS = [F("Drive", "drive"), F("Spectrum", "spec"), F("Level", "level", 50, 20), F("Bass Cut", "cut", 0), dict(F("Boost dB", "boost", 0), hi=20, fmt=OFFF, test=(6, 20)), DK("Soft D +", "NU"), DK("Soft D -", "ND"), DK("Hard D", "DH"),
         PK("Cut pF", "C3", 1e-6, 10, 2000, 10), PK("In nF", "C2", 1e-3, 1, 100), PK("Peak nF", "C13", 1e-3, 1, 50), PK("Gain k", "R7", 1, .1, 10, .1), SUP(6)]
LET = "bo = powb(10,boost/20)\nre = 0.02585*R16/(VB-0.62)"
_o = "va/2 va/2-1.5"
STAGES = [dict(what="input transistor", out="p1", net="""
R IN g R1
R g 0 R2
JS VA g s BJ 0-VP
R s 0 R3
C s c1 C1
R c1 p1 R4
C p1 0 C2
R p1 VB R5
"""), dict(what="clipper", out="o1", dc="VB", net=f"""
OS IN m1 o1 {_o}
R m1 l2 R7/bo
C l2 0 C4*bo
R m1 l1 (PB*alog(cut)+R8)/bo
C l1 0 C5*bo
R m1 o1 PG*alog(drive)+R6
C m1 o1 C3
D o1 m1 $NU
D m1 o1 $ND
"""), dict(what="hard diodes, filter, Spectrum", out="o2", dc="VB", net=f"""
C IN c6 CIN
R c6 h R9
!C h 0 C7
~C h 0 C7*0.965
DP h VB $DH
R h n1 R10
C n1 n8 C8
C n8 0 C9
R n8 0 R12
R n1 p2 R11
OS p2 m2 o2 {_o}
R p2 VB R18
C p2 s1 C10
R p2 s1 R13
R s1 w PS*lin(spec)
R w m2 PS*(1-lin(spec))+R17
C w 0 C11
C w q1 C12
C q1 b C13
R q1 e R14
R b VB R15
R e 0 R16
!Q VA b e N 400
~OA b f f
~R f e re
~R b e 401*re
R m2 o2 R20
!C m2 o2 C14
~C m2 o2 C14*0.965
R m2 VB R19
"""), dict(what="treble stage, Level", out="p4", dc="VB", net=f"""
OS p3 m3 o3 {_o}
R IN p3 R21
!C p3 0 C15
~C p3 0 C15*0.965
R m3 l4 R24
C l4 0 C18
R m3 o3 R22
!C m3 o3 C16
~C m3 o3 C16*0.965
R m3 l5 R23
C l5 o3 C17
C o3 v1 C19
R v1 v2 PL*(1-alog(level))
R v2 VB PL*alog(level)
C v2 p4 C20L
R p4 VB R25
""")]
