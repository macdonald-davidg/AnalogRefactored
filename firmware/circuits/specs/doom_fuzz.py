# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Doom Fuzz: Two octave fuzzes, a booster. Two octave-fuzz voices plus a clean booster, with strong Bass and Treble. For doom and stoner rock.
Loved by doom and stoner bands. Mode 0 Fuzz I (scooped), 1 Fuzz II (fuller), 2 Gain Boost. JFETs as in Round Drive (the original's 2SK184-GR). The output follower is ideal and left out (it was one reason why the module did
not fit).
"""
NAME, ID, DOC = "Doom Fuzz", 0x176, ""
from kit import *
PARTS = """R1 10k R2 1M R3 10k R4 22k R5 4k7 R6 2k2 R7 1k5 R8 2k2 R9 1k R10 10k R11 220k R12 100k R13 4k7 R14 10k R15 1k R16 100k R17 27k R18 1k R19 100k R20 27k R21 1k8 R22 10k R23 10k R24 47k R25 10k R26 10k R27 120k
 R28 1k R29 10k R30 10k R31 27k R32 1k R33 100k R34 10k R35 3k3 R36 3k3 R37 100k R38 10k R39 100k R40 10k R41 100k R42 1k C1 47n C2 1u C3 2.2u C4 47p C5 33n C6 1u C7 1u C8 1u C9 47u C10 1u C11 1n C12 47n C13 4n7 C14 1u
 C15 47p C16 15n C17 1u C18 47p C19 15n C20 150n C21 47n C22 47p C23 1u C24 1u C25 10u PG 50k PT 50k PB 50k PV 50k JB 14 JV -0.53 ND 1 HB 400"""
KIT_UNUSED = ("R3", "R40", "R41", "R42", "C25")
KNOBS = [F("Level", "vol", 50, 20), F("Bass", "bass"), F("Treble", "treble"), F("Gain", "gain"), SW("Mode", "mode", 2), DK("Diodes", "ND"), PK("In nF", "C2", 1e-3, 1, 1000), PK("Dark nF", "C5", 1e-3, 1, 470), PK("Scoop nF", "C12", 1e-3, 1, 470), PK("Fuzz2 nF", "C16", 1e-3, 1, 470),
         PK("Bass nF", "C20", 1e-3, 10, 1000, 10), PK("Treble nF", "C19", 1e-3, 1, 220), SUP(7)]
GAINKEY, OUT, OS = "gain", 2.9, 1
EASE = 1.5
STAGES = [dict(what="discrete op-amp", out="o", guess=("-0.34", "-0.34", "0.6", "0.6-va/2"), net="""
R IN a R1
C a b C1
R b VB R2
OA b f f
C f g C2
R g VB R4
JS d g s JB JV
JS VA m s JB JV
R s 0 R5
R VA d R6
Q o d VA P 200
R o 0 R9
C m o C4
R m o R8+PG*alog(gain)
R m k R7
C k 0 C3
"""), dict(what="phase splitter, octave pair, clippers", out="z2", dc="VB", net="""
R IN x R10
C x 0 C5
C x b C6
R VA b R11
R b 0 R12
~QA c b e N HB
!Q c b e N HB
R VA c R13
R e 0 R14
C c f C7
R f b4 R15
C e g C8
R g b5 R18
R VA b4 R16
R b4 0 R17
R VA b5 R19
R b5 0 R20
Q s b4 q N HB
Q s b5 q N HB
R q 0 R21
C q 0 C9
R VA s R22
C s d C10
DP d 0 $ND
R d j R24
C j 0 C12
R j n R25
C n 0 C13
C d h C11
R h n R23
C n p C14
R p p0 R26+ifgt(mode,0.5,1000000,0)
R d u R29
C u 0 C16
C u v C17
R v p0 R30+ifgt(mode,0.5,0,1000000)
~OA VB p0 z
!OS VB p0 z
R p0 z ifgt(mode,0.5,R31,R27)
C p0 z ifgt(mode,0.5,C18,C15)
R z z2 ifgt(mode,1.5,10000000,ifgt(mode,0.5,R32,R28))
R IN z2 ifgt(mode,1.5,0.002,10000000)
~R z2 VB R33
""", clip=(-3.2, 3.2)), dict(what="Treble, Bass", low=True, clip=(-3.17, 3.17), out="o", dc="VB", net="""
R IN VB R33
R IN y R34
~OA y m o
!OS y m o
R m o R38
C m o C22
R y wt PT*(1-lin(treble))
R wt m PT*lin(treble)
C wt t C19
R t 0 R35
R y wb PB*(1-lin(bass))
R wb m PB*lin(bass)
C wb x C20
C x h C21
R h VB R37
OA h l l
R l x R36
"""), dict(what="Level", out="out", dc="VB", net="""
C IN k C23
R k w PV*(1-alog(vol))
R w 0 PV*alog(vol)
C w out C24
R out 0 R39
""")]
