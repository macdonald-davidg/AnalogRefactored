# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Swarm Fuzz: 1970s style, three modes. Buzz scoops the mids for a buzzing wall of sound, Warm is fuller, Boost is its first transistor alone as a treble booster. Mids fills the scoop.
three transistor stages, a deep notch or a flatter tone network, and a treble boost that is the first stage alone. Mode 0 Bee (notch), 1 Baa, 2 Boost; Sustain is the Boost Level pot in mode 2. Boost is made 9 dB quieter
than drawn, to stay near the fuzz. The other version has the capacitors some old units have. The first stage's supply behind R25 is worked out as a steady voltage.
"""
NAME, ID, DOC = "Swarm Fuzz", 0x1BF, ""
from kit import *
PARTS = """R1 10k R2 1k R3 1k R4 100k R5 18k R6 1k8 R7 10k R8 220k R9 10k R10 100k R11 15k R12 1k5 R13 10k R14 100k R15 15k R16 1k5 R17 10k R18 33k R19 47k R20 10k R21 47k R22 22k R23 68k R24 47k R25 1k
 C1 1u C2 100p C3 10u C4 1u C5 6n8 C6 1u C7 4n7 C8 10u C9 1u C10 0 C11 10u C12 1u C13 2n2 C14 100n C15 2n2 C16 22n PM 25k PS 100k PT 100k PV 100k RL 1M H 400"""
VERSIONS = {"Standard": "", "Dark caps": "C10 4n7 C13 4n7"}
RAILS = {"VC": "(va+R25*0.6/R6)/(1+R25/(R4+R5)+R25*R5/((R4+R5)*R6))"}
KNOBS = [F("Sustain", "sus", 70), F("Tone", "tone", 70), F("Volume", "vol", 60, 20), F("Mids", "mids", 0), SW("Mode", "mode", 2), PK("In nF", "C1", 1e-3, 1, 1000), PK("Dark nF", "C7", 1e-3, .1, 47, .1), PK("Dark 2 nF", "C10", 1e-3, .1, 47, .1),
         PK("Link nF", "C6 C9", 1e-3, 5, 1000, 5), PK("Notch nF", "C14", 1e-3, 5, 1000, 5), PK("Bee nF", "C15", 1e-3, .1, 47, .1), PK("Boost nF", "C5", 1e-3, .5, 220, .5), PK("Load k", "R13 R17", 1, 2, 47, 1), SUP()]
GAINKEY, OUT, OS, OUTGAIN = "sus", 2.0, 1, "ifgt(mode,1.5,0.35,1)"
STAGES = [dict(what="three transistors", out="y0", net="""
R IN i PS*(1-alog(sus))
R i 0 PS*alog(sus)+ifgt(mode,1.5,R1,R2)
R i j R3
C j b C1
R VC b R4
R b 0 R5
C c b C2
Q c b e N H
R VC c R7
R e 0 R6
C e 0 C3
C c p C4
R p f ifgt(mode,1.5,1000000,0.002)
C f b2 C6
R VA b2 R10
R b2 0 R11
C c2 b2 C7
Q c2 b2 e2 N H
R VA c2 R13
R e2 0 R12
C e2 0 C8
C c2 b3 C9
R VA b3 R14
R b3 0 R15
C c3 b3 C10
Q c3 b3 e3 N H
R VA c3 R17
R e3 0 R16
C e3 0 C11
C c3 t C12
~R t 0 par(R18+R20,R21+PM*lin(mids))
~C t h C15
~R h 0 par(R22,ifgt(mode,0.5,1000000,PT*alog(tone)+0.3))
~R p 0 ifgt(mode,1.5,par(R8,R9+R24+10),1000000)
R t y0 ifgt(mode,1.5,1000000,0.002)
R p y0 ifgt(mode,1.5,0.002,1000000)
"""), dict(what="tone network or the boost's way out", out="out", net="""
R IN t2 ifgt(mode,1.5,1000000,0.002)
C t2 t1 C13
R t1 u R19
R t2 u R18
R u 0 R20
R t2 v R21
R v n PM*lin(mids)
C n 0 C14
C t2 y C15
R y v R22
R u s ifgt(mode,0.5,0.002,1000000)
R y s ifgt(mode,0.5,1000000,0.002)
R s w PT*(1-alog(tone))
C s w C16
R w 0 PT*alog(tone)
R s x R23
R x z PV*(1-alog(vol))
R z 0 PV*alog(vol)
R z out R24
R IN q ifgt(mode,1.5,0.002,1000000)
R q 0 R8
C q r C5
R r out R9
R out 0 RL
""")]
