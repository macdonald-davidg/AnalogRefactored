# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Vowel Drive: Sharp filter, hard clipping. A sharp filter that is always on, straight into heavy clipping. EQ chooses the vowel. For special parts, not all night.
a sharp resonant filter, 130 to 900 Hz, that cannot be switched off, into an op-amp of 400 times gain and two diodes. A cocked wah that growls. 2N5458 with 0.5 mA/V^2 and -3.5 V; op-amps ideal between their rails (the
real LM1458 is slower and hisses).
"""
NAME, ID, DOC = "Vowel Drive", 0x1CE, ""
from kit import *
PARTS = "R1 10k R2 10M R3 3k3 R4 15k R5 300k R6 220R R7 5k1 R8 2M R9 100k R10 22k R11 300k R12 100k R13 10k R14 5k1 R15 1M C1 1n C2 10u C3 22n C4 22n C5 10u C6 100n C7 10u C8 100n C9 100n PD 50k PQ 50k PV 50k JB 0.5 JV -3.5 ND 1 H 400"
KIT_UNUSED = ["R9"]
KNOBS = [F("Volume", "vol", 60, 20), F("EQ", "eq", 60), F("Distortion", "dist", 60), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, .1, 47, .1), PK("Filter nF", "C3 C4", 1e-3, 1, 220), PK("Peak k", "R5", 1, 20, 1000, 10), PK("Gain k", "R8", 1, 22, 2000, 1), PK("Link nF", "C6", 1e-3, 1, 1000), SUP()]
GAINKEY, OUT = "dist", 2.0
STAGES = [dict(what="JFET follower, resonant filter, Distortion", out="w", net="""
R IN a R1
C a g C1
R g 0 R2
JN VA g s JB JV
R s 0 R3
C s t C2
R t x R4
R x 0 PQ*alog(100-eq)+R6
C x m C3
C x o C4
R m o R5
OS VB m o
C o p C5
R p w PD*(1-rlog(dist))
R w 0 PD*rlog(dist)
~C w z C6
~R z 0 R7
"""), dict(what="op-amp, diodes, Volume", out="v", net="""
C IN a C6
R a m R7
OS VB m o
R m o R8
C o b C7
R b d R10
DP d 0 $ND
R d v PV*(1-alog(vol))
R v 0 PV*alog(vol)
~C v z C8
~R z 0 65
"""), dict(what="output transistor", out="out", net="""
C IN b C8
R VA b R11
R b 0 R12
R VA c R13
R e 0 R14
Q c b e N H
C c out C9
R out 0 R15
""")]
