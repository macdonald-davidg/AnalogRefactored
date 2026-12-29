# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Chewy Fuzz: Fuzz with four settings. Lovely, chewy fuzz with four settings from starved to deeply scooped. Off to its own corner of vintage strangeness.
Mode 1..4 as its Off / Swiss / ... switch: 1 starved bias and thin tone, 2 the same tone with full bias, 3 a deeper scoop, 4 tone control out. Q3 is a transistor used as a diode (junction from base to emitter and
collector).
"""
NAME, ID, DOC = "Chewy Fuzz", 0x170, ""
from kit import *
PARTS = """R1 1k R2 330k R3 100k R4 470R R5 470k R6 10k R7 100k R8 1k R9 47k R10 47k R11 47k R12 330k R13 33k R14 15k R15 470R R19 47k R20 47k C1 47n C2 1n5 C3 47n C4 47p C5 47n C6 4.7u C7 47n C8 2n2 C9 6n8 C10 10n
 C11 47n C12 100p C13 100n C14 4.7u C15 4.7u PF 1k TR 500R PT 100k PV 10k H 450 ND 1"""
KNOBS = [F("Volume", "vol", 50, 20), F("Tone", "tone"), F("Fuzz", "fuzz"), SW("Mode", "mode", 3, 1), DK("Diodes", "ND"), PK("In nF", "C3", 1e-3, 1, 470), PK("Clip nF", "C7", 1e-3, 1, 470), PK("High nF", "C8", 1e-3, .5, 100, .5), PK("Low nF", "C10", 1e-3, 1, 470),
         PK("Starve k", "TR", 1, .1, 10, .1), PK("Smooth pF", "C4", 1e-6, 10, 2000, 10), PK("hFE", "H", 1, 50, 900, 10), SUP()]
GAINKEY, OUT = "fuzz", 3.2
STAGES = [dict(what="buffer, two transistors", out="c2", net="""
C IN a C1
R a b R1
C b 0 C2
R b VB R2
OA b f f
C f b1 C3
R b1 e2 R7
R VA c1 R3
R e1 0 R4
C c1 c2 C4
R e1 y R5
C y c2 C5
R VA c2 R6
R e2 w PF*(1-lin(fuzz))
R w 0 PF*lin(fuzz)
C w 0 C6
R w 0 ifgt(mode,0.5,1000000,TR+R8)
~C c2 z C7
~R z 0 R9
Q c1 b1 e1 N H
Q c2 c1 e2 N H
"""), dict(what="clippers, tone control", out="t", dc="va*0.6", net="""
C IN a C7
R a d R9
DP d 0 $ND
C d h C8+ifgt(mode,1.5,0,C9)
R h 0 R11
R d l R10
C l 0 C10
R h t0 PT*(1-lin(tone))
R t0 l PT*lin(tone)
R d n R19
R n 0 R20
R t0 t ifgt(mode,2.5,10000000,0.002)
R n t ifgt(mode,2.5,0.002,10000000)
~C t z C11
~R z 0 R12
"""), dict(what="op-amp, Volume", low=True, out="out", net="""
C IN p C11
R p VB R12
OS p m o
R m o R13
C m o C12
R m k R14
C k 0 C13
R o q R15
C q v C14+C15
R v out PV*(1-alog(vol))
R out 0 PV*alog(vol)
""")]
