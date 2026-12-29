# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Thin Fuzz: Scooped, buzzing fuzz. Thin, buzzing, scooped: the spluttering fuzz of 1960s garage and later noise-pop records.
two starved high-gain transistors, thin and buzzy, with the scooped filter at the end. its optional booster is left out.
"""
NAME, ID, DOC = "Thin Fuzz", 0x126, ""
from kit import *
PARTS = "R1 2M2 R2 22k R3 2M2 R4 47k R5 100k R6 10k R7 15k C1 47n C2 1n C3 47n C4 47n C5 3n3 C6 2n2 C7 1n C8 100n PF 50k PS 50k PV 50k H 230 RS 1k"
KNOBS = [F("Volume", "vol", 50, 20), F("Fuzz", "fuzz"), F("Scoop", "scoop", 100), PK("In nF", "C1", 1e-3, 1, 470), PK("Tame pF", "C2", 1e-6, 50, 10000, 50), PK("Link nF", "C3", 1e-3, 1, 470), PK("Out nF", "C5", 1e-3, .5, 100, .5),
         PK("Clean nF", "C6", 1e-3, .5, 100, .5), PK("Scoop nF", "C8", 1e-3, 5, 1000, 5), PK("hFE", "H", 1, 50, 800, 10), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
GAINKEY, OUT = "fuzz", 5.5
STAGES = [dict(what="two transistors, Fuzz, filter", out="w", net="""
R IN i RS
C i b C1
Q c b 0 N H
R b c R1
C b c C2
R VA c R2
C c b2 C3
Q c2 b2 0 N H
R b2 c2 R3
R c2 k R4
R VA k R5
C VA k C4
C c2 p C5
R p x PF*(1-lin(fuzz))
R x n PF*lin(fuzz)
C c x C6
R n s R6
C n o C7
R o s R7
C s t C8
R t 0 PS*(1-lin(scoop))
R o w PV*(1-lin(vol))
R w 0 PV*lin(vol)
""")]
