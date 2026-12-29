# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Body Drive: Dark, full overdrive. Dark, full overdrive with one clever Body control that acts before and after the clipping. Warm rhythm sounds.
LED-clipping op-amp drive whose one tone control works before and after the clipping at once. The JFET input stage is taken as an ideal follower.
"""
NAME, ID, DOC = "Body Drive", 0x134, ""
from kit import *
PARTS = "R1 5k6 R2 1M R3 10k R4 5k6 R5 27k R6 5k6 R7 1k R9 2k R10 2k R11 27k R12 2k R13 470R R15 5k6 C1 47n C2 1u C3 100p C4 1u C5 220n C6 100n C7 47n C8 1u PD 500k PA 20k PB 20k PV 50k ND 8"
DX = ["GLED"]
KNOBS = [F("Volume", "vol", 50, 20), F("Body", "tone"), F("Drive", "drive"), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 470), PK("Gain k", "R9", 1, .2, 47, .1), PK("Gain nF", "C5", 1e-3, 5, 2200, 5), PK("Fat uF", "C4", 1, .01, 10, .01),
         PK("Cut pF", "C3", 1e-6, 10, 2000, 10), PK("Smooth nF", "C6", 1e-3, 5, 470, 5), PK("Bright nF", "C7", 1e-3, 1, 470), SUP(6)]
KNOBS[7]["fmt"] = TWO
GAINKEY, OUT = "drive", 0.28
KIT_UNUSED = ("R3",)
_o = "va/2 va/2-1.5"
STAGES = [dict(what="buffer, clipping stage", out="o", net=f"""
R IN a R1
C a b C1
R b VB R2
OA b e e
C e f C2
R f p R4
R p VB R5
OS p m o {_o}
R m g R9
C g 0 C5
R m h R7
C h t C4
R t 0 PA*alog(tone)
C m o C3
DP m o $ND
R m o R6+PD*alog(drive)
"""), dict(what="second stage, volume", out="w", dc="VB", net=f"""
R IN p R10
C p 0 C6
R p VB R11
OS p m o {_o}
R m o R12
R m k R13
C k t C7
R t 0 par(PB*alog(tone)+0.001,PB*(1-alog(tone))+0.001)
C o a C8
R a w R15+PV*(1-lin(vol))
R w 0 PV*lin(vol)
""")]
