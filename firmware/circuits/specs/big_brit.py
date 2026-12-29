# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Big Brit: Large 1970s amp, in FETs. A big 1970s British-style amp built of transistors, two on top of each other like valves: open crunch that gets loud and wide. Voice changes the lows and the treble in front of Gain.
A big 1970s British amp made of six JFETs: two stages, each with a second JFET as its load, which gives a transistor the gain of a valve; no op-amps, no diodes. free for commercial use by its terms. 2N5457: square law,
cut-off -1.37 V, beta 1.125 mA/V^2 (typical figures of common models); output resistance 1/(.0033 per volt x current), .0033 from its data sheet's 10 uS at 3 mA (OUR CHOICE); Voice is the two-pole switch Rock/Rawk,
Bright its switch with three places. Our own: the shape of the pots' tapers. In the module the upper JFET of each pair is what it does to the sound: a steady current that follows the middle of the output slowly (a coil
and a resistor), and lets go near the supply; the reference has the JFET itself.
"""
NAME, ID = "Big Brit", 0x1A0
from kit import *
PARTS = """R1 1M R2 47k R3 10k R4 1M R5 1M R6 4k7 R7 470k R8 200k R9 22k R10 470k R11 1M R12 1M R13 1M R14 4k7 R15 22k R16 12k R17 200k
 C1 47n C2 100p C3 220n C4 4u7 C5 22n C6 47n C7 470p C8 200p C9 47p C10 220p C11 4n7 C12 47n C13 47p C14 10u C15 2u2 C16 33n C17 3n3
 PG 1M PT 100k PV 100k QB 1.125 QV -1.37 RL 2.5M RH 140k"""
KNOBS = [F("Volume", "vol", 60, 20), F("Tone", "tone"), F("Gain", "drive"), SW("Voice", "voice", 1), SW("Bright", "bright", 2), PK("Link nF", "C12", 1e-3, 1, 470), PK("Pad pF", "C7", 1e-6, 20, 5000, 10), PK("Tone nF", "C16", 1e-3, 1, 220),
         PK("Top nF", "C17", 1e-3, .1, 22, .1), PK("Source k", "R3", 1, 1, 47, .1), PK("Cut-off V", "QV", -1, .3, 3, .1, (.9, 1.8)), SUP(7)]
GAINKEY, OUT, VDROP, OS = "drive", 0.7, 0.3, 1
LET = """
V1 = (sqrt(1+4*QB*R3*abs(QV))-1)/(2*QB*R3)
I1 = QB*V1*V1
G1 = 1/(2*QB*V1)+0
E1 = min(max(va/2+abs(QV)-V1*0.5,0.5),va-0.5)
V2 = abs(QV)
I2 = QB*V2*V2
G2 = 1/(2*QB*V2)+0
E2 = min(max(va/2+abs(QV)-V2*0.5,0.5),va-0.5)
"""
STAGES = [dict(what="first pair", out="d", net="""
C IN a C1
R a 0 R1
R a g R2
C g 0 C2
JN d g s QB QV
~DI g s SI
!D g s SI
R s 0 R3
R d s RL
!JN VA h d QB QV
R VA d RL
!R VA h R4
!R h 0 R5
!C h d C3+ifgt(voice,0.5,0,C4)
~R VA e G1*va/E1
~R e 0 G1*va/(va-E1)
~L e d G1*500*(C3+ifgt(voice,0.5,0,C4))
~R d 0 500
~JS d d 0 QB va-V1-I1*0
"""), dict(what="follower, Voice, Gain", out="w", dc="va/2+1.064", net="""
JN VA IN s QB QV
R s 0 R6
C s p C6
R p q R7
C p q C7
R q 0 R8
C q 0 C8
C s r C5
R r t ifgt(voice,0.5,0.01,100000)
R q t ifgt(voice,0.5,100000,0.01)
R t w PG*(1-alog(drive))+0.01
R w b PG*alog(drive)+0.01
R b 0 R9
C t w C9+ifgt(bright,0.5,ifgt(bright,1.5,C11,C10),0)
~C w v C12
~R v g R10
~R g 0 R11
~C g 0 C13
"""), dict(what="second pair", out="d", net="""
C IN v C12
R v g R10
R g 0 R11
C g 0 C13
JN d g 0 QB QV
~DI g 0 SI
!D g 0 SI
R d 0 RH
!JN VA h d QB QV
R VA d RH
!R VA h R12
!R h 0 R13
!C h d C14
~R VA e G2*va/E2
~R e 0 G2*va/(va-E2)
~L e d G2*500*(C14)
~R d 0 500
~JS d d 0 QB va-V2-I2*0
"""), dict(what="follower, Tone, Volume", out="u", dc="va/2", net="""
JN VA IN s QB QV
R s 0 R14
C s a C15
R a b R15
C b m C16
R m 0 R16
R b x R17
R x m PT*(1-lin(tone))+0.01
R m 0 PT*lin(tone)+0.01
C x 0 C17
R x u PV*(1-lin(vol))
R u 0 PV*lin(vol)
""")]
