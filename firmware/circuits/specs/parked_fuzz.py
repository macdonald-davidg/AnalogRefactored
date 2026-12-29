# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Parked Fuzz: Fuzz with a parked filter. A parked, rough filter fuzz of the mid-1970s kind. Envelope moves the filter by hand; nothing follows your playing.
Kevin Shields's "Sometimes"): a resonant filter with a peak that Envelope moves by hand, then an op-amp with two diodes: a rough, vocal, half-open wah. Envelope is the original's name, nothing follows the playing. op-
amps ideal between their rails.
"""
NAME, ID, DOC = "Parked Fuzz", 0x1CF, ""
from kit import *
PARTS = "R1 10k R2 220k R3 220k R5 10k R6 330k R7 270R R8 10k R9 100k R10 10k R11 220k R12 47k R13 100R C1 47n C3 22n C4 22n C5 1u PD 100k PE 10k PV 50k ND 1"
KIT_UNUSED = "C2 R4".split()
KNOBS = [F("Output", "vol", 60, 20), F("Envelope", "wah", 60), F("Distortion", "dist", 80), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 470), PK("Filter nF", "C3 C4", 1e-3, 1, 220), PK("Peak k", "R6", 1, 20, 1000, 10), PK("Gain k", "R9", 1, 10, 2000, 10), PK("Drive k", "R8", 1, .5, 100, .5), SUP()]
GAINKEY, OUT = "dist", 2.0
STAGES = [dict(what="buffer, resonant filter", out="o", net="""
R IN a R1
R a 0 R2
C a b C1
R b VB R3
OS b y y
R y x R5
R x VB R7+PE*lin(100-wah)
C x m C3
C x o C4
R m o R6
OS VB m o
"""), dict(what="Distortion, op-amp with diodes, Output", out="out", dc="VB", net="""
R IN w R8
R w VB PD*lin(dist)
R w m PD*(1-lin(dist))
OS VB m o
R m o R9
DP m o $ND
R o v PV*(1-alog(vol))
R v VB PV*alog(vol)
R v p R10
R p VB R11
OS p q q
C q r C5
R r 0 R12
R r out R13
R out 0 1000
""")]
