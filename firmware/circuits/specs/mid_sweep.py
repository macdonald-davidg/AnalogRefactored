# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Mid Sweep: High gain, sweepable mids. Massive gain with a sweepable, very strong mid control. Use its EQ in small steps.
a mid hump before the clipping, op-amp then diodes, two resonant peaks after it, then High, Low and a sweepable Middle. part numbers without their leading zeros. The bypass transistors are left out. High, Low, Middle:
law G, taken as linear. Mid Freq: law C, about 240 Hz to 5 kHz. The input JFET and the last transistor are ideal followers.
"""
NAME, ID = "Mid Sweep", 0x16A
from kit import *
PARTS = """R59 10k R58 1M R52 100k R47 1M R43 100k R46 2k2 R53 47k R54 10k R44 220k R45 10k R42 10k R40 100k R41 1k R51 1k R33 2k2 R32 10k R31 4k7 R29 100k R34 1k R36 47k R37 10k R27 470R R25 470k
 R24 10k R30 3k3 R28 22k R26 22k R14 22k R15 22k R61 2k2 R12 2k2 R13 100k R38 47k R35 47k R50 330R R49 330R R39 1M R48 2k2 R62 2k2 R4 100k R1 1k R3 100k
 C42 47n C39 1u C33 15n C34 27n C35 10n C32 100p C31 47n C29 33n C30 10u C28 47p C27 10u C23 15n C21 1u C24 15n C25 1n5 C20 220n C17 47n C22 47p C18 10p C10 10p C44 10n C8 220n C9 47n
 C11 1u C26 100p C37 1u C38 100n C36 22n C43 8n2 C5 10u C4 1u C2 10u C1 10u PD 250k PH 100k PL 100k PM 100k PF 50k PV 50k ND 1"""
KNOBS = [F("Level", "vol", 50, 20), F("Low", "low"), F("High", "high"), F("Middle", "mid"), F("Mid Freq", "mfreq"), F("Dist", "dist"), DK("Diodes", "ND"), PK("In nF", "C33", 1e-3, 1, 470), PK("Hump k", "R46", 1, .5, 100, .5),
         PK("Hump nF", "C34", 1e-3, 1, 470), PK("Tight nF", "C29", 1e-3, 1, 470), PK("Scoop k", "R30", 1, .1, 22, .1), PK("Low nF", "C20", 1e-3, 10, 1000, 10), PK("High nF", "C24", 1e-3, 1, 220), SUP()]
GAINKEY, OUT = "dist", 2.9
STAGES = [dict(what="mid hump before the clipping", out="t", net="""
R IN a R59
C a b C42
R b VB R58
OA b f f
C f g C39
R g VB par(R52,R47)
C g p C33
R p VB R43
OS p m o
R m o R44
C m o C32
C m x C34
R x e R46
C x h C35
R h VB R53
R e 0 R54
QA VA h e N 300
R o n R45
R n VB R42
C n VB C31
C n t C29
R t VB R40
"""), dict(what="Dist stage", out="o", dc="VB", net="""
OS IN m o
R m k R41
C k 0 C30
R m o R51+PD*alog(dist)
C m o C28
"""), dict(what="diodes to ground", out="n", dc="VB", net="""
C IN a C27
R a d R33
DP d 0 $ND
R d s R32
R s y R31
C y 0 C23
C s n C21
R n VB R29
"""), dict(what="two resonant peaks", low=True, out="o", dc="VB", net="""
OS IN m o
R m o R30
C m o C22
C m x C24
R x e R34
C x h C25
R h VB R36
R e 0 R37
QA VA h e N 300
C m x2 C20
R x2 e2 R27
C x2 h2 C17
R h2 VB R25
R e2 0 R24
QA VA h2 e2 N 300
"""), dict(what="High and Low", low=True, out="o", dc="VB", net="""
R IN i R28
R i j R26
C i j C18
OA VB i j
R j p R14
OS p m o
R m o R15
C m o C10
R p wh PH*(1-lin(high))
R wh m PH*lin(high)
R wh y R61
C y 0 C44
R p wl PL*(1-lin(low))
R wl m PL*lin(low)
C wl x C8
C x h C9
R h VB R13
OA h l l
R l x R12
"""), dict(what="Middle and Mid Freq, Level", low=True, out="out", dc="VB", net="""
C IN q C11
R q m R38
R m o R35
C m o C26
R p VB R39
OS p m o
C p w C38
R q u R50
R u z PM*(1-lin(mid))
R z v PM*lin(mid)
R v v1 R49
C v1 o C37
OA z y y
C y y1 C36
R y1 w R48+PF*alog(100-mfreq)
C w 0 C43
R w 0 R62+PF*alog(100-mfreq)
C o l C5
R l k PV*(1-alog(vol))
R k 0 PV*alog(vol)
C k r C4*C2/(C4+C2)
R r VB R4
OA r s s
C s t C1
R t out R1
R out 0 R3
""")]
