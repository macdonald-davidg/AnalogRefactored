# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Desk Fuzz: Transistors and transformer. One silicon and one germanium transistor into a transformer, like the input of an old mixing desk. Fat boost at first, spluttering fuzz at the end.
a silicon and a germanium transistor in one loop, like the input of an old broadcast desk, then a transformer; from fat boost to spluttering fuzz. The transformer (10k to 10k) is ideal but for a magnetising inductance of
8 H (OUR CHOICE from its size); its saturation is not modelled. Gain Mode 0 low, 1 with 470 Ohm, 2 the loudest. Trim is the inside trimmer. Supply V is the rail itself: 9, 18 or 24 V.
"""
NAME, ID, DOC = "Desk Fuzz", 0x174, ""
from kit import *
PARTS = """R1 220k R2 5k6 R3 5k6 R4 68R R5 470R R6 5k6 R7 4k7 R8 5k6 R9 15k R10 33k R11 1k R12 56k R13 33k C1 10u C2 1u C3 330p C4 100u C5 100u C6 100u C7 1n C8 330n C9 330u C10 100u PT 1k PG 250k PC 10k PL 100k LM 8
 H 450 HG 80 LK 0.1 RS 1k"""
RAILS = {"VD": "va*R13/(R12+R13)"}
KNOBS = [F("Level", "vol", 50, 20), F("Gain", "gain"), F("Low Cut", "cut", 0), SW("Gain Mode", "mode", 2, 1), F("Trim", "trim"), PK("Drive nF", "C8", 1e-3, 10, 2200, 10), PK("Smooth nF", "C7", 1e-3, .1, 47, .1), PK("Trafo H", "LM", 1, .2, 40, .2), PK("Ge hFE", "HG", 1, 20, 300, 5),
         PK("Leak uA", "LK", 1e-3, 10, 1000, 10), PK("Source k", "RS", 1, .1, 50, .1), SUP(7, 24)]
GAINKEY, OUT = "gain", 1.2
STAGES = [dict(what="two transistors in a loop, transformer, Level", out="out", net="""
R IN i RS
C i b C1+C2
C b 0 C3
R VD b R1
R VA c R3+R11*0
R e j R2
C e j C4
R j t PT*(1-lin(trim))+0.001
R t 0 R4
C j s C5
R s t ifgt(mode,1.5,0.001,ifgt(mode,0.5,R5,1000000))
R VA e2 R7
C VA e2 C8
R e2 z PC*alog(cut)
C VA z C9
R c2 0 R6
C c2 f C6
C f j C7
R f g R8
R g j PG*alog(gain)
C c2 q C10
R q y R9
R y 0 R10
L y 0 LM
R y out PL*(1-alog(vol))
R out 0 PL*alog(vol)
Q c b e N H
Q c2 c e2 GP HG LK
""")]
