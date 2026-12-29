# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Cream Drive: Two soft clippers in a row. Two soft clippers in a row for a creamy, singing lead that never gets harsh, with three tone controls. Bigger is leaner in the bass and has more level.
two soft clipping stages with a resistor behind the diodes, then a three-band active tone control. TL072: swings to 1.5 V from its rails.
"""
NAME, ID, DOC = "Cream Drive", 0x118, ""
from kit import *
PARTS = """R2 1k R3 120k R4 120k R5 200k R6 7k5 R7 10k R8 51R R9 10M R10 1M R11 51k R12 22k R13 1k2 R14 51k R16 100k R17 51k R18 1k8 R19 1k8 R20 3k3 R21 3k3 R22 11k R23 11k R24 11k R26 1M R28 10k
 C1 100n C2 4.7u C3 1n C4 22u C5 10n C6 470p C7 470n C8 4n7 C9 220n C10 470p C11 1u C12 10n C13 4n7 C14 22n C15 10n C16 1u C17 1n2 C18 22u PG 50k PT 100k PM 100k PB 100k PV 10k NA 1 NB 1"""
VERSIONS = {"Standard": "", "Bigger": "R11 150k R12 2R R13 470R R14 15k R16 47k R17 39k C5 100n C7 1u C8 0 C9 470n C13 3n3 C17 220p"}
KNOBS = [F("Gain", "gain"), F("Bass", "bass"), F("Mid", "mid"), F("Treble", "treble"), F("Volume", "vol", 50, 20), DK("Diodes 1", "NA"), DK("Diodes 2", "NB"), PK("In nF", "C5", 1e-3, 1, 470),
         PK("Soft 1 k", "R12", 1, .1, 220, .1), PK("Soft 2 k", "R17", 1, .1, 220, .1), PK("Cut 1 pF", "C6", 1e-6, 10, 5000, 10), PK("Cut 2 pF", "C10", 1e-6, 10, 5000, 10), SUP(7)]
OUT = 2.6
_o = "va/2 va/2-1.5"
STAGES = [dict(what="buffer, first clipping stage", out="o", net=f"""
~C IN p C1*C5/(C1+C5)
!C IN a C1
!R a b R2
!R b d R3
!R VA d R4
!R d 0 R5
!C d e C2
!C b e C3
!Q VA b e N 400
!R e 0 R6
!C e f C4
!R f 0 R7
!R f g R8
!R g 0 R9
!C g p C5
R VB p R10
OS p m o {_o}
C m g2 C7
R g2 0 R13+PG*alog(100-gain)
C g2 0 C8
C m o C6
R m o R11
DP m z $NA
R z o R12
"""), dict(what="second clipping stage", out="o", dc="VB", net=f"""
C IN a C9
R a m R14
OS VB m o {_o}
C m o C10
R m o R16
DP m z $NB
R z o R17
"""), dict(what="tone control and volume", out="w", dc="VB", net=f"""
C IN x C11
R x a R18+PT*(1-lin(treble))
R a y R19+PT*lin(treble)
C a m C12
R x c R20
R c d PM*(1-lin(mid))
R d e PM*lin(mid)
R e y R21
C c e C13
C d m C14
R x f R22
R f g PB*(1-lin(bass))
R g h PB*lin(bass)
R h y R23
C f h C15
R g m R24
C y o C16
OS VB m o {_o}
C m o C17
R m o R26
C o q C18
R q 0 R28
R q w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
