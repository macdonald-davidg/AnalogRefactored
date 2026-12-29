# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Bloom Drive: Overdrive with more bass. An overdrive with soft clipping, more bass than most, little compression and sparkle. Bright drives harder.
The base version has one diode bridged: one against two.
"""
NAME, ID, DOC = "Bloom Drive", 0x132, ""
from kit import *
PARTS = "R2 1M R3 1k R4 10k R5 1k R6 470R R7 1k C1 47n C2 220n C3 10p C4 150n C5 150n C6 1u PD 100k PT 5k PV 100k NU 1 ND 6"
VERSIONS = {"Standard": "", "Bright": "C5 220n R6 330R NU 6"}
KNOBS = [F("Level", "vol", 50, 20), F("Glass", "tone"), F("Drive", "drive"), DK("Diode up", "NU"), DK("Diode dn", "ND"), PK("In nF", "C1", 1e-3, 1, 470), PK("Gain k", "R3", 1, .2, 22, .1), PK("Gain nF", "C2", 1e-3, 5, 2200, 5),
         PK("Cut pF", "C3", 1e-6, 10, 2000, 10), PK("Smooth nF", "C4", 1e-3, 5, 1000, 5), PK("Glass nF", "C5", 1e-3, 5, 1000, 5), PK("Drive k", "PD", 1, 20, 1000, 10), SUP()]
GAINKEY, OUT = "drive", 2.0
STAGES = [dict(what="clipping stage", out="o", net="""
C IN p C1
R p VB R2
OS p m o
C m o C3
D m o $NU
D o m $ND
R m o R4+PD*lin(drive)
R m k R3
C k VB C2
"""), dict(what="tone stage, volume", out="w", dc="VB", net="""
R IN p R5
C p 0 C4
R p t PT*lin(tone)
R t m PT*(1-lin(tone))
R t k R6
C k 0 C5
R m o R7
OS p m o
C o a C6
R a w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
