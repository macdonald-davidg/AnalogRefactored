# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Big Clean: Two-stage clean booster. A clean booster with two transistor stages on a doubled supply. With Boost on it gets fatter and begins to push back.
two JFET stages in a row on a doubled supply; 2N5484: square law, cut-off -1.4 V, beta 2 mA/V^2 (OUR CHOICE from its data sheet range). Supply V is the pedal's own doubled rail (17 V).
"""
NAME, ID, SLOT, DOC = "Big Clean", 0x172, "PRE", ""
from kit import *
PARTS = "R1 1M R2 680R R3 4k7 R4 1M R5 680R R6 4k7 C1 220p C2 220n C3 10u C4 220n C5 10u C6 220n C7 15n C8 1n PV 250k JB 2 JV -1.4 VH 17 RS 1k"
RAILS = {"VS": "VH"}
KNOBS = [F("Volume", "vol", 60, 20), SW("Boost", "boost", 1), PK("In nF", "C2", 1e-3, 1, 470), PK("Link nF", "C4", 1e-3, .5, 470, .5), PK("Drain k", "R3 R6", 1, 1, 22, .1), PK("Source ohm", "R2 R5", 1e-3, 100, 5000, 100), PK("Dark nF", "C7", 1e-3, .5, 100, .5),
         PK("Cut-off V", "JV", -1, .5, 4, .1, (.8, 3)), PK("Pickup k", "RS", 1, .1, 50, .1), PK("Supply V", "VH", 1, 8, 24, 1)]
OUT = 0.5
STAGES = [dict(what="first JFET", out="d", net="""
R IN i RS
C i 0 C1
C i g C2
R g 0 R1
JN d g s JB JV
R VS d R3
R s 0 R2
C s k C3
R k 0 ifgt(boost,0.5,0.001,10000)
"""), dict(what="second JFET, Volume", out="w", dc="VH*0.6", net="""
C IN g C4
R g 0 R4
JN d g s JB JV
R VS d R6
R s 0 R5
C s k C5
R k 0 ifgt(boost,0.5,0.001,10000)
C d v C6
C v 0 C8+ifgt(boost,0.5,C7,0)
R v w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
