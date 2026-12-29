# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Heavy Dist: Strong low and high mids. All knobs at full it is the "chainsaw" of early death metal; at less it is a solid 1980s hard-rock distortion.
two transistor stages, asymmetric and symmetric clipping with a germanium pair in series, then three gyrator filters. As in the original one High knob moves two of the filters. Dist and the EQ pots: an S-shaped law,
finer around the middle).
"""
NAME, ID, DOC = "Heavy Dist", 0x11C, ""
from kit import *
PARTS = """R1 10k R2 1M R4 22k R5 100k R6 470k R7 10k R8 22R R9 150R R10 22k R11 100k R12 470k R13 120R R14 1k R15 10k R16 68k R17 220k R18 47k R19 10k R20 10k R21 68k R22 3k3 R23 3k3 R24 10k
 R25 100k R26 330R R27 82k R28 330R R29 100k R30 330R R33 470k R34 10k R35 1k R36 100k
 C1 47n C2 47n C3 100p C4 47u C5 10u C6 47n C7 100p C8 100p C9 47n C10 1u C11 1n C12 1u C13 470p C14 10u C15 1.5u C16 68n C17 150n C18 6n8 C19 100n C20 4n7 C21 47n C22 1u
 PD 250k PL 10k PH 10k PV 10k NU 1 ND 6"""
KNOBS = [F("Level", "vol", 50, 20), F("Low", "low"), F("High", "high"), F("Dist", "dist"), DK("Diode up", "NU"), DK("Diode dn", "ND"), PK("In nF", "C2", 1e-3, 1, 470), PK("Tight nF", "C9", 1e-3, 1, 470),
         PK("Mid nF", "C17", 1e-3, 10, 1000, 10), PK("High nF", "C19", 1e-3, 10, 1000, 10), SUP()]
GAINKEY, OUT = "dist", 6.5
STAGES = [dict(what="input and two transistor stages", out="c3", net="""
C IN a C1
R a VB R1+R2
OA a f f
C f g C2
R g b R4
R b 0 R5
R b c R6
C b c C3
R s c R7
R e 0 R8
R VA s R14
C s 0 C4
R c h R9
C h j C5
R j 0 PD*lin(dist)
C c k C6
R k b3 R10
R s b3 R11
R b3 c3 R12
C b3 c3 C7
R s e3 R13
R c3 0 R15
R VA c3 R16
Q c b e N 400
Q c3 b3 e3 P 300
"""), dict(what="asymmetric clipping stage", out="o", dc="va*0.444", net="""
OS IN m o
R m o R17
C m o C8
D m o $NU
D o m $ND
C m k C9
R k 0 R18+PD*(1-lin(dist))
"""), dict(what="germanium pair in series, second clipper", out="n", net="""
C IN a C10
R a x R19
DP x y GE
R y d R20
DP d 0 SI
C d 0 C11
C d n C12
R n VB R21
"""), dict(what="gyrator filters", low=True, clip=(-3.17, 3.17), out="o", dc="VB", net="""
OA IN f f
R f a R22
~OA a b o
!OS a b o
R b o R23
C b o C13
R a wl PL*lin(low)
R wl b PL*(1-lin(low))
C wl g1 C15
C g1 h1 C16
R h1 VB R25
OA h1 k1 k1
R k1 g1 R26
R a wh PH*lin(high)
R wh b PH*(1-lin(high))
C wh g2 C17
C g2 h2 C18
R h2 VB R27
OA h2 k2 k2
R k2 g2 R28
C wh g3 C19
C g3 h3 C20
R h3 VB R29
OA h3 k3 k3
R k3 g3 R30
"""), dict(what="level, output buffer", out="out", dc="VB", net="""
C IN a C14
R a b R24
R b w PV*(1-alog(vol))
R w 0 PV*alog(vol)
C w g C21
R VB g R33
~OA g e e
!Q VA g e N 400
R e 0 R34
R e f R35
C f out C22
R out 0 R36
""")]
