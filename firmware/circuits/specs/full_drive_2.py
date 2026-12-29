# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Full Drive 2: Full range, with Mid control. A relative of Full Drive with Low Cut, a real Mid control and ODC for more punch.
Low Cut, a Mid control around 1 kHz and ODC, which puts LEDs in series with the soft diodes for more punch. green LEDs of 2.0 V at 1 mA; Boost is a free amount that scales the clipper's gain. Op-amps have no slew rate
here (the older module had); the two filter transistors are linear followers in the module, whole in the reference.
"""
NAME, ID, VDROP = "Full Drive 2", 0x183, .45
from kit import *
PARTS = """R1 33k R2 1M R3 3k3 R4 2k7 R5 10k R6 1k2 R7 820R R8 1k5 R9 12k R10 39k R11 10k R12 12k R13 5k1 R14 2k2 R15 150k R16 3k3 R17 1k2 R18 43k R19 10k R20 22k R21 4k7 R22 22k R23 5k1 R24 1k R25 150k
 C1 68n C2 22n C3 150p C4 82n C5 2.2u C7 2.7n C8 82n C9 1n C10 22n C11 27n C12 100n C13 8.2n C14 1n C15 8.2n C16 4.7n C17 82n C18 1u C20L 100n PG 250k PS 50k PL 50k BJ 0.320304 VP 3.06 NU 1 ND 1 C19 1u CIN 1u DH 1
 CP 220n PLC 25k R9L 2k2 C7L 220n PO 25k CN9 1u C20 1u RLS 1k2 RLP 150k RM1 3k3 RM3 100R RMS 100R RMB 100k RME 10k RMG 1k2 CM1 68n CM2 2.7n PM 50k"""
RAILS = {"VB": "va*13/23"}
KNOBS = [F("Drive", "drive"), F("Spectrum", "spec"), F("Level", "level", 50, 20), F("Low Cut", "cut", 0), F("Mid", "mid"), F("ODC", "odc", 0), dict(F("Boost dB", "boost", 0), hi=20, fmt=OFFF, test=(6, 20)), DK("Soft D +", "NU"), DK("Soft D -", "ND"), DK("Hard D", "DH"),
         PK("Cut pF", "C3", 1e-6, 10, 2000, 10), PK("In nF", "C2", 1e-3, 1, 100), PK("Peak nF", "C13", 1e-3, 1, 50), SUP(6)]
LET = "bo = powb(10,boost/20)\nre = 0.02585*R16/(VB-0.62)\nrg = 0.02585*RME/(VB-0.62)"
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
R m1 x PLC*lin(cut)/bo
C m1 x CP*bo
R x l1 R8/bo
C l1 0 C5*bo
R m1 l3 (PLC*(1-lin(cut))+R9L)/bo
C l3 0 C7L*bo
R m1 o1 PG*alog(drive)+par(R6,PG*(1-alog(drive)))
C m1 o1 C3
D o1 dx $NU
D dx o1 $ND
DPI dx m1 GRN
R dx m1 PO*lin(odc)
"""), dict(what="hard diodes, filter, Spectrum, Mid", out="o2", dc="VB", net=f"""
C IN c6 CIN
R c6 h R9
!C h 0 C7
~C h 0 C7*0.965
DP h 0 $DH
R h 0 1000
R h n1 R10
C n1 n8 C8
C n8 0 C9
R n8 0 R12
R n1 n9 R11
C n9 p2 CN9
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
R p2 wm RM1+PM*lin(mid)
R wm m2 RM3+PM*(1-lin(mid))
C wm q2 CM1
R q2 q3 RMS
C q3 b2 CM2
R q3 e2 RMG
R b2 VB RMB
R e2 0 RME
!Q VA b2 e2 N 400
~OA b2 f2 f2
~R f2 e2 rg
~R b2 e2 401*rg
C m2 q4 C20
R q4 0 R19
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
R v1 v2 PL*(1-alog(level))+RLS
R v2 0 PL*alog(level)
R v2 0 RLP
C v2 p4 C20L
R p4 VB R25
""")]
