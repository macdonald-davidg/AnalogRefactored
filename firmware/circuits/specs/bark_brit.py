# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Bark Brit: 1980s amp preamp, in FETs. A 1980s British-style preamp as a pedal: tight, barking rhythm. Takes a boost in front as an amp does.
Tight and barking; takes a boost in front as the amp does. Our own design after the amp: tone controls. J201 in place of the tubes: square law, cut-off -0.8 V, beta 0.94 mA/V^2 (OUR CHOICE from its data sheet: 0.6 mA at
0 V), drain resistors for 4.5 V at every drain; the follower is taken as perfect; the cabinet filter at the end is two plain RC stages (12k, 2.7 nF: OUR CHOICE, 3 dB down at 1.8 kHz). Not a copy of a pedal on sale.
"""
NAME, ID = "Bark Brit", 0x1AF
from kit import *
PARTS = """R1 68k R2 1M R3 2k7 R4 470k R5 470k R6 10k R7 470k R8 470k R9 820R R10 33k R11 12k R12 12k C1 680n C2 22n C3 1n C4 470p C5 22n C6 470p C7 22n C8 22n C9 2n7 C10 2n7
 RD1 30.4k RD2 80k RD3 15.4k PG 1M PT 220k PB 1M PM 22k PV 100k JB 0.94 JV -0.8"""
KNOBS = [F("Master", "vol", 60, 20), F("Bass", "bass"), F("Mid", "mid", 60), F("Treble", "treble"), F("Gain", "drive", 60), PK("Fat nF", "C1", 1e-3, 10, 47000, 10, (100, 10000)), PK("Bright pF", "C3", 1e-6, 50, 5000, 50), PK("Peak pF", "C4", 1e-6, 50, 5000, 50), PK("Link nF", "C2 C5", 1e-3, .5, 220, .5),
         PK("Cold k", "R6", 1, 1, 22, .5, (4, 15)), PK("Slope k", "R10", 1, 10, 100, 1), PK("Cab nF", "C9 C10", 1e-3, .1, 22, .1), PK("Cut-off V", "JV", -1, .3, 2, .1, (.7, 1.0)), SUP(7)]
GAINKEY, OUT, VDROP, OS = "drive", 0.5, 0, 1
CTOL = 0.15          # as strict as before 2026-12-25: the wider 0.3 cost this one 10 dB of accuracy and saves next to nothing
STAGES = [dict(what="first JFET, Gain", out="w", net="""
R IN g R1
R g 0 R2
JN d g s JB JV
R VA d RD1
R s 0 R3
C s 0 C1
C d t C2
R t w PG*(1-alog(drive))+0.01
R w 0 PG*alog(drive)+0.01
C t w C3
~R w g2 R4
~C w g2 C4
~R g2 0 R5
"""), dict(what="cold clipper", out="d", net="""
R IN g R4
C IN g C4
R g 0 R5
JN d g s JB JV
D g s SI
R VA d RD2
R s 0 R6
~C d h C5
~R h 0 R7+R8
"""), dict(what="third JFET, tone controls, output filter, Master", out="u", dc="va/2", net="""
C IN p C5
R p g R7
R g 0 R8
JN d g s JB JV
D g s SI
R VA d RD3
R s 0 R9
OA d e e
C e t C6
R t w PT*(1-lin(treble))+0.01
R w b PT*lin(treble)+0.01
R e x R10
C x b C7
C x m C8
R b m PB*alog(bass)+0.01
R m 0 PM*lin(mid)+0.01
OA w o o
R o a R11
C a 0 C9
R a c R12
C c 0 C10
R c u PV*(1-alog(vol))
R u 0 PV*alog(vol)+0.001
""")]
