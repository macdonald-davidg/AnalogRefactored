# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Modern Lead: Smooth, modern high gain. Smooth, modern high gain that stays clear on chords. Voice picks one of three sets of clippers.
two op-amp stages sharing the Gain pot, a three-way choice of clippers behind their own resistors, Tone and the inside Presence trimmer. Voice: 0 two germanium diodes each way behind 470 ohm, 1 two silicon one way and an
LED the other behind 220 ohm, 2 LEDs. Which toggle position is which is not checked. For the charge pump's voltage turn Supply V to 17.
"""
NAME, ID, DOC = "Modern Lead", 0x125, ""
from kit import *
PARTS = "R1 1M R2 1k R3 1k R4 10k R5 1M R6 470R R7 470R R8 220R R9 100k R10 100R C1 22n C2 33p C3 100p C4 220n C5 100n C6 100p C7 2.2u C8 22n C9 22n C10 1u C11 2.2u PD 100k PT 10k PP 20k PV 10k"
DX = ["2*GE"]
KNOBS = [F("Dist", "gain"), F("Tone", "tone"), F("Level", "vol", 50, 20), F("Presence", "pres"), SW("Voice", "voice", 2, 1), PK("In nF", "C1", 1e-3, 1, 470), PK("Gain k", "R3", 1, .2, 22, .1), PK("Gain nF", "C4", 1e-3, 1, 1000),
         PK("Link nF", "C5", 1e-3, 1, 1000), PK("Cut pF", "C6", 1e-6, 10, 3000, 10), PK("Tone nF", "C8", 1e-3, 1, 220), SUP(6)]
GAINKEY, OUT = "gain", 1.1
LET = "up = ifgt(voice,1.5,3,ifgt(voice,0.5,6,8))\ndn = ifgt(voice,1.5,3,ifgt(voice,0.5,3,8))"
_o = "va/2 va/2-1.5"
STAGES = [dict(what="first stage", out="o", net=f"""
C IN a C1
R VB a R1
R a p R2
C p 0 C2
OS p m o {_o}
C m o C3
R m o PD*lin(gain)
R m k R3
C k 0 C4
"""), dict(what="second stage", out="o", dc="VB", net=f"""
R IN a PD*(1-lin(gain))+R4
C a m C5
OS VB m o {_o}
R m o R5
C m o C6
"""), dict(what="clippers, tone, presence", out="u", dc="VB", net="""
C IN x C7
R x d R6
R d q ifgt(voice,1.5,0.002,ifgt(voice,0.5,R8,R7))
D 0 q $up
D q 0 $dn
R d t PT*alog(100-tone)
C t 0 C8
R t u PP*(1-lin(pres))
R u s PP*lin(pres)
C s 0 C9
~C u z C10
~R z 0 R9
"""), dict(what="buffer, level", out="w", low=True, net="""
!C IN z C10
!R z VB R9
!OA z f f
~C IN z C10
~R z 0 R9
~OA z f f
C f a C11
R a w PV*(1-alog(vol))+R10*0
R w 0 PV*alog(vol)
""")]
