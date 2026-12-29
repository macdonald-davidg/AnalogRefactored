# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Twin Boost: One or two MOSFET boosters. One or two MOSFET boosters in a row. The first alone is loud, open and clean; with the second it overdrives itself, still very touch-sensitive.
one or two MOSFET boosters. Clean and very loud; the second stage overdrives after the first. Second 0 is the single Super Hard On, 1 runs both. BS170: square law, threshold 1.9 V, beta 60 mA/V^2 (OUR CHOICE from typical
figures); the protection zeners are left out.
"""
NAME, ID, DOC, SLOT = "Twin Boost", 0x12D, "", "PRE"
from kit import *
PARTS = "R1 10M R2 10M R3 5k1 R4 100k R5 10M R6 10M R7 5k1 C1 100n C2 10u C3 100n C4 10u PG 5k PV 50k BM 60 VT 1.9"
KNOBS = [F("Gain", "gain"), F("Volume", "vol", 70, 20), SW("Second", "second", 1), F("Gain 2", "gainb", 0), PK("In nF", "C1", 1e-3, 1, 470), PK("Link nF", "C3", 1e-3, 1, 470), PK("Load k", "R3 R7", 1, 1, 47, .1), PK("Pot k", "PG", 1, .5, 50, .5),
         PK("Vth V", "VT", 1, .8, 3.5, .1), SUP()]
OUT = 0.5
CTOL = 0.15          # as strict as before 2026-12-25: with the wider 0.3 quiet notes were off by a dB more
CFTOL = 0.005        # V: these MOSFETs are steep; with the usual .05 a stage at its rail could jump far beyond the supply for a sample or three (Load k above about 10, both stages on;
STAGES = [dict(what="first MOSFET", out="q", net="""
C IN g C1
R g 0 R1
R g d R2
JN d g s BM VT
R VA d R3
R s 0 PG*alog(100-gain)
C d q C2
R q 0 R4
~R q 0 ifgt(second,0.5,1000000,PV)
"""), dict(what="second MOSFET, volume", out="w", net="""
C IN g C3
R g 0 R5
R g d R6
JN d g s BM VT
R VA d R7
R s 0 PG*alog(100-gainb)
C d v C4*ifgt(second,0.5,1,0)
R IN v ifgt(second,0.5,10000000,0.01)
R v w PV*(1-lin(vol))
R w 0 PV*lin(vol)
""")]
