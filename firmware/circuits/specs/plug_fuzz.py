# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Plug Fuzz: Tiny raw fuzz. A tiny fuzz of the kind that plugged straight into the guitar: raw, bright and cutting.
two transistors, diodes to ground, the raw buzzing fuzz of the late 1960s. a version with two NPN transistors (the original's second is a PNP). Diodes 1 is one silicon diode each way, 6 two.
"""
NAME, ID, DOC = "Plug Fuzz", 0x127, ""
NAME = "Plug Fuzz"
from kit import *
PARTS = "R1 33k R2 6.8M R3 100k R4 470R R5 560k R6 10k C1 22n C2 220p C3 22n C4 22n PA 100k PV 100k ND 1 H 100"
KNOBS = [F("Volume", "vol", 50, 20), F("Attack", "attack", 50, 20), DK("Diodes", "ND"), PK("In k", "R1", 1, .1, 220, .1), PK("In nF", "C1", 1e-3, 1, 470), PK("Link nF", "C3", 1e-3, 1, 470), PK("Out nF", "C4", 1e-3, 1, 470),
         PK("Tame pF", "C2", 1e-6, 10, 5000, 10), PK("Gain ohm", "R4", 1e-3, 10, 5000, 10), PK("hFE", "H", 1, 30, 600, 10), SUP()]
GAINKEY, OUT = "attack", 4.0
STAGES = [dict(what="the whole pedal", out="w", net="""
R IN a R1+PA*(1-lin(attack))
R a 0 PA*lin(attack)
C a b C1
Q c b e N H
R b c R2
C b c C2
R VA c R3
R e 0 R4
C c b2 C3
Q c2 b2 0 N H
R b2 c2 R5
R VA c2 R6
C c2 d C4
DP d 0 $ND
R d w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
