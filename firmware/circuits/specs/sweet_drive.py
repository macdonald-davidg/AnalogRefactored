# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Sweet Drive: Low-gain, touch-sensitive. Sweet, low-gain and touch-sensitive. Nature goes from dark and round to bright and tight. Bass is the version for bass guitar.
LED clipping in the op-amp stage, a second pair of rectifier diodes inside the feedback, JFET output. Nature works on both halves of its pot: gain and bass of the op-amp stage, and at the other end bass of the JFET (Mode
0) or treble cut (Mode 1). Low: 0 stock, 1 less, 2 more bass. 2N5457: square law, cut-off -1.37 V, beta 1.125 mA/V^2 (typical figures of common models). CA3130: swings to 0.1 V from its rails.
"""
NAME, ID, DOC = "Sweet Drive", 0x110, ""
from kit import *
PARTS = """R1 360k R2 15k R3 3k R4 1k R5 1k R6 27k R7 10k R8 147k R9 1M R10 5k6 R11 2k2 R12 4k7 R14 47k C1 47n C3 220n C4 220n C5 220n C6 22u C7 1u C8 22n
 C9 4n7 C10 22n C11 4n7 C12 220n C13 1u C14 4n7 C15 4n7 PD 500k PN 50k PV 50k ND 8 NE 9 JB 1.125 JV -1.372"""
DX = ["GLED", "N4007"]
VERSIONS = {"First": "", "Second": "R11 2.61 C11 22n", "Third": "R3 3k6 R11 2k6 C11 47n",
            "Bass": "R12 2k R14 27k C1 22n C11 47n C12 22n C14 0 C15 2n2 ND 3"}
KNOBS = [F("Drive", "drive"), F("Nature", "nature"), F("Volume", "vol", 50, 20), SW("Mode", "mode", 1), SW("Low", "low", 2), DK("Diodes 1", "ND"), DK("Diodes 2", "NE"), PK("Gain k", "R4", 1, .1, 22, .1),
         PK("Feed nF", "C8", 1e-3, 1, 220), PK("JFET nF", "C11", 1e-3, 1, 220), PK("Source k", "R11", 1, .5, 22, .1), PK("Bypass nF", "C12", 1e-3, 1, 1000), PK("Treble nF", "C14", 1e-3, .1, 47, .1), SUP()]
LET = """cl = ifgt(low,1.5,C5+C3*C4/(C3+C4),ifgt(low,0.5,C3*C4/(C3+C4),C3))
na = alog(nature)"""
STAGES = [dict(what="op-amp stage with both clippers", out="y", net="""
C IN a C1
R a VB R1
R a p R2
OS p m o VB va/2-0.1
DP m o $ND
R m o R3+PD*alog(drive)
R m k R4
C k 0 cl
C k n C6
R n 0 PN*na
R o q R5
C q x C7
DP x 0 $NE
C x z C8
R z m R6
R x y R7
C y u C9
R u m R8
C y 0 C10
"""), dict(what="JFET stage and volume", out="w", net="""
C IN g C11
R g 0 R9
JN d g s JB JV
R d VA R10
R s 0 R11
R s h R12+ifgt(mode,0.5,100000,0)
C h n C12
R n 0 PN*(1-na)
C d t C13
R t v R14
C t v C14
C v n2 C15
R n2 0 PN*(1-na)+ifgt(mode,0.5,0,100000)
R v w PV*(1-lin(vol))
R w 0 PV*lin(vol)
""")]
