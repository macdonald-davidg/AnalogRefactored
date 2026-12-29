# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Depth Fuzz: Gated two-transistor fuzz. Two gated transistors and a Depth knob between a thick and a wasp-thin sound.
two gated transistors and the Depth blend. 3-4, notes p.
"""
NAME, ID, DOC = "Depth Fuzz", 0x128, ""
from kit import *
PARTS = "R1 0 R2 0 R3 470k R4 470k R5 2R R6 0 R7 0 R8 470k R9 470k R10 2R R11 2R R12 22k R13 1M2 R14 100k C1 47n C2 0 C3 47n C4 0 C5 0 C6 2n2 C7 4n7 C8 2n2 C9 4n7 PD 500k PV 50k H 200 RS 1k"
VERSIONS = {"Standard": "", "Second": "R3 10M R4 22k R8 1M R9 47k R10 100k R13 0 R14 0 C1 100n C3 100n C4 100n",
            "Third": "R1 470k R2 47k R3 0 R4 22k R5 680R R6 470k R7 47k R8 0 R9 47k R11 680R R13 0 R14 0 C1 100n C2 47u C3 100n C5 4.7u C6 3n3 C8 3n3"}
KNOBS = [F("Volume", "vol", 50, 20), F("Depth", "depth"), SW("Mode", "mode", 1), PK("In nF", "C1", 1e-3, 1, 470), PK("Link nF", "C3", 1e-3, 1, 470), PK("Fuzz nF", "C6", 1e-3, .5, 100, .5), PK("Clean nF", "C8", 1e-3, .5, 100, .5),
         PK("Load 1 k", "R4", 1, 5, 1000, 5), PK("Load 2 k", "R9", 1, 5, 1000, 5), PK("Shunt k", "R12", 1, 1, 470), PK("hFE", "H", 1, 50, 800, 10), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
GAINKEY, OUT = "depth", 8
CTOL = 0.15          # as strict as before 2026-12-25: the wider 0.3 cost this one 10 dB of accuracy and saves next to nothing
STAGES = [dict(what="the whole pedal", out="w", net="""
R IN i RS
C i b C1
R VA b R1
R b 0 R2
R b c R3
Q c b e N H
R VA c R4
R e 0 R5
C e 0 C2
C c b2 C3
R VA b2 R6
R b2 0 R7
R b2 c2 R8
Q c2 b2 e2 N H
R e2 0 R11
C e2 0 C5
R c2 k R9
R VA k R10
C k 0 C4
C c2 t C6+ifgt(mode,0.5,C7,0)
R t 0 R12
R t u R13
C c u C8+ifgt(mode,0.5,C9,0)
R t x PD*(1-lin(depth))
R x u PD*lin(depth)
R x 0 R14
R x w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
