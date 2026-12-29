# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Simple Fuzz: One transistor, one diode. The simplest kind of fuzz: one transistor, one diode. Thick, square and gated, blooming as the note dies; very big on bass. Bias k tames it.
A fuzz with one transistor and one diode. The transistor runs into both ends of its battery; the diode behind it cuts one side and pushes the coupling capacitor off its rest, so the note spits, then blooms as it dies.
OUR OWN DESIGN, 2026-12-28: two resistors hold the base at a third of the collector (1M over 470k, so about 3.7 V there with either kind of transistor), 15k as its load, a single diode to ground behind 68 nF. Drive is
the resistor in front: together with the 1M it sets the gain. Thick has a darlington (two transistors of gain 100, 1 MOhm between them), Thin a single one of gain 400.
"""
NAME, ID = "Simple Fuzz", 0x1C2
from kit import *
PARTS = "R3 15k R2 0 RB 1M RD 470k C1 100n C2 68n C3 1n RS 100k RG 1k PV 100k HA 100 HB 100 DL 1 ND 1"
VERSIONS = {"Thick": "", "Thin": "HB 400 DL 0 C1 22n C2 47n"}
KNOBS = [F("Drive", "drive", 80), F("Volume", "vol", 50, 20), PK("In nF", "C1", 1e-3, .5, 5000, .5), PK("Load k", "R3", 1, 1, 47, .1), PK("Emitter R", "R2", 1e-3, 10, 2000, 10), PK("Bias k", "RB", 1, 100, 5000, 10, (500, 2500)), PK("Out nF", "C2", 1e-3, .5, 1000, .5),
         PK("Dark nF", "C3", 1e-3, .1, 220, .1), PK("Source k", "RG", 1, .1, 200, .1), DK("Diode", "ND"), PK("hFE", "HB", 1, 30, 800, 10), SUP()]
OUT, OS = 1.2, 1
STAGES = [dict(what="the transistor and its diode", out="w", net="""
R IN i RG+RS*(1-lin(drive))
C i b C1
R b c RB
R b 0 RD
Q c b m N HA
R b m ifgt(DL,0.5,1000,0.002)
Q c m e N HB
R VA c R3
R e 0 R2+0.002
C c o C2
D o 0 $ND
C o 0 C3
R o w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
