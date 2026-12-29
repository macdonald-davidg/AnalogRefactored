# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Warm Boost: Small FET booster. A small booster: up to 20 dB, clean at first and pleasantly thick when it hits an amp. Bass and Bright choose how much body and top it has.
Bass: 0 22 nF alone, 1 adds 1 uF, 2 adds 10 uF. Bright 1 shorts the 15 kOhm before the treble cut. 2N5457: square law, cut-off -1.37 V, beta 1.125 mA/V^2 (typical figures).
"""
NAME, ID, DOC, SLOT = "Warm Boost", 0x12C, "", "PRE"
from kit import *
PARTS = "R1 33k R2 1M R3 4k7 R4 8k2 R5 1k R6 15k R7 1M R8 10k R9 100R C1 47n C2 22n C3 1u C4 10u C6 1u C7 3n3 C9 1u PG 10k PV 50k JB 1.125 JV -1.372"
KNOBS = [F("Boost", "gain"), F("Volume", "vol", 70, 20), SW("Bass", "bass", 2, 2), SW("Bright", "bright", 1), PK("In k", "R1", 1, .1, 220, .1), PK("Source k", "R3", 1, 1, 22, .1), PK("Drain k", "R4", 1, 1, 47, .1), PK("Presnc nF", "C2", 1e-3, 1, 1000),
         PK("Cut nF", "C7", 1e-3, .1, 47, .1), PK("Cut-off V", "JV", -1, .5, 4, .1, (.8, 3)), SUP()]
GAINKEY, OUT = "gain", 1.6
STAGES = [dict(what="JFET stage", out="b", net="""
C IN a C1
R a g R1
R g 0 R2
JN d g s JB JV
R VA d R4
R s 0 R3
C s k C2+ifgt(bass,1.5,C4,ifgt(bass,0.5,C3,0))
R k 0 PG*alog(100-gain)
C d x C6
R x b R5+ifgt(bright,0.5,0,R6)
R VB b R7
C b 0 C7
"""), dict(what="follower, volume", out="w", dc="VB-0.4", net="""
QA VA IN e N 400
R e 0 R8
C e a C9
R a w R9+PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
