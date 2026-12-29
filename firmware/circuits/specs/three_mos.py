# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Three MOS: Three MOSFET stages. Three MOSFET stages that behave like an amp with everything on ten, cleaning up from the guitar's volume.
three MOSFET stages in a row, tone control, two-pole treble cut. Sub: 0 none, 1 adds 47 nF, 2 adds 820 nF. The pedal's separate booster is Twin Boost. BS170: square law, threshold 1.9 V, beta 60 mA/V^2 (OUR CHOICE from
typical figures); the protection zeners are left out.
"""
NAME, ID, DOC = "Three MOS", 0x12B, ""
from kit import *
PARTS = """R1 1M R2 1M R3 5k1 R4 470k R5 1M R6 1M R7 180R R8 5k1 R9 1M R10 1M R11 5k1 R12 330R R13 390R R14 47k R15 82k R16 10k R17 10k
 C1 100n C2 22n C3 470p C4 22n C5 56n C6 47n CS 820n C10 22n C11 100n C12 2n C13 2n PG 5k PT 100k PV 100k BM 60 VT 1.9"""
DOCNOT = {k: "original value; the parts list has the nearest common one" for k in ("R16", "R17", "C12", "C13")}
KNOBS = [F("Volume", "vol", 50, 20), F("Tone", "tone"), F("Drive", "drive"), SW("Hi gain", "hi", 1), SW("Sub", "sub", 2), PK("In nF", "C1", 1e-3, 1, 470), PK("Bright pF", "C3", 1e-6, 50, 10000, 50), PK("Link nF", "C4", 1e-3, 1, 220),
         PK("Out nF", "C5", 1e-3, 5, 1000, 5), PK("Bass nF", "C10", 1e-3, 1, 220), PK("Treble nF", "C11", 1e-3, 1, 470), PK("Smooth nF", "C12 C13", 1e-3, .1, 47, .1), SUP()]
GAINKEY, OUT = "drive", 0.25
CTOL = 0.15          # as strict as before 2026-12-25: the wider 0.3 cost this one 10 dB of accuracy and saves next to nothing
CFTOL = 0.01          # V: steep MOSFETs: error 20 dB lower than with the usual .05 (2026-12-25)
STAGES = [dict(what="first MOSFET", out="d", net="""
C IN g C1
R g 0 R1
R g d R2
JN d g s BM VT
R VA d R3
R s 0 PG*alog(100-drive)
~C d h C2
~R h 0 1000
"""), dict(what="second MOSFET", out="d", dc="3", net="""
C IN a C2
C a g C3
R a g R4
R g 0 R5
R g d R6
JN d g s BM VT
R VA d R8
R s 0 R7
~C d h C4
~R h 0 500
"""), dict(what="third MOSFET, tone, filter, volume", out="w", dc="3", net="""
C IN g C4
R g 0 R9
R g d R10
JN d g s BM VT
R VA d R11
R s 0 par(R12,ifgt(hi,0.5,R13,0))
C d x C5+ifgt(sub,1.5,CS,ifgt(sub,0.5,C6,0))
R x a R14
C a 0 C10
C x b C11
R b 0 R15
R a t PT*lin(tone)
R t b PT*(1-lin(tone))
R t u R16
C u 0 C12
R u v R17
C v 0 C13
R v w PV*(1-lin(vol))
R w 0 PV*lin(vol)
""")]
