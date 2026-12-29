# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Chime: Bright combo amp, in FETs. A bright, chiming combo amp as a pedal: lean lows in front of a lot of gain, so it chimes when Gain is low and sings when it is up. It never gets quite clean by its Gain alone: turn the instrument's volume down for that.
A chiming British combo amp made of a transistor and five JFETs: Gain in the emitter of the first, then two stages, each with a second JFET as its load, the amp's tone network with one knob, and a follower. free for
commercial use by its terms. MPF4393: square law, cut-off -1.2 V, beta 7 mA/V^2 (OUR CHOICE inside its data sheet: 5 to 30 mA at 0 V, cut-off -.5 to -3 V); output resistance 1/(.01 per volt x current) (OUR CHOICE);
PN2222A of gain 200 (typical). Our own: the shape of the pots' tapers. In the module each pair is one JFET: what the 1k between the two makes the upper one add is the same current again, 1 + 2 beta V x 1k times, V being
how far it is open at rest; the rest of the upper JFET is a steady current that follows the middle of the output slowly (a coil and a resistor) and lets go near the supply; the last follower is an ideal one with its
resistance. The reference has all of them.
"""
NAME, ID = "Chime", 0x1AE
from kit import *
PARTS = """R1 220k R2 68k R3 10k R4 8k2 R5 100k R6 470k R7 680k R8 1k R9 1k R12 56k R13 470k R14 1k R15 1k R18 10k R19 100k R20 62k R21 12k R22 1k R23 2M2 R24 2M2 R25 4k7 R26 8k2
 C1 4n7 C2 47p C3 47u C4 10n C5 100n C6 2u2 C7 100n C8 470p C9 22u C10 220n C11 47p C12 22n C13 22n C14 1u C15 1u C16 1n PG 5k PT 1M PV 250k QB 7 QV -1.2 RO 160k"""
KNOBS = [F("Volume", "vol", 60, 20), F("Tone", "tone"), F("Gain", "drive", 25), PK("In nF", "C1", 1e-3, .5, 220, .5), PK("Link pF", "C8", 1e-6, 50, 9900, 50), PK("Treble pF", "C11", 1e-6, 10, 2000, 10), PK("Bass nF", "C12 C13", 1e-3, 1, 220), PK("Top nF", "C16", 1e-3, .1, 47, .1),
         PK("Cut-off V", "QV", -1, .3, 3, .1, (.8, 1.8)), SUP(7)]
GAINKEY, OUT, VDROP, OS = "drive", 0.5, 0.3, 1
LET = """
V1 = (sqrt(1+4*QB*R8*abs(QV))-1)/(2*QB*R8)
I1 = QB*V1*V1
M1 = 1+2*QB*V1*R9
G1 = 1/(2*QB*V1)
E1 = min(max(va/2+abs(QV)-V1-I1*R9+M1*V1*0.5,0.5),va-0.3)
V2 = (sqrt(1+4*QB*R14*abs(QV))-1)/(2*QB*R14)
I2 = QB*V2*V2
M2 = 1+2*QB*V2*R15
G2 = 1/(2*QB*V2)
E2 = min(max(va/2+abs(QV)-V2-I2*R15+M2*V2*0.5,0.5),va-0.3)
"""
_pair = """
!JN d g s QB QV
~JN d g s QB*M{n} QV
~DI g s SI
!D g s SI
!R s 0 {rs}
~R s 0 {rs}/M{n}
!C s 0 {cs}
~C s 0 {cs}*M{n}
!R d s RO
~R d s RO/M{n}
!R o d {r}
~R o d 0.01
!JN VA h o QB QV
!R VA o RO
~R VA d RO
!R VA h 1000
!R h 0 1000
!C h d {ch}
~R VA cc G{n}*va/E{n}
~R cc 0 G{n}*va/(va-E{n})
~L cc d G{n}*500*({ch})
~R d 0 500/M{n}
~JS d d 0 QB va-V{n}-I{n}*{r}
"""
STAGES = [dict(what="transistor, Gain", out="c", net="""
C IN b C1
R VA b R1
R b 0 R2
C c b C2
Q c b x N 200
R VA c R3
R x 0 R4
C x y C3
R y 0 PG*(1-rlog(drive))+0.01
~C c v C4
~R v 0 R5+10
"""), dict(what="first pair", out="o", net="C IN v C4\nR v g R5\nR g 0 R6\nR g f R7\nC f d C5\n" + _pair.format(n=1, rs="R8", cs="C6", r="R9", ch="C7") + "~C o w C8\n~R w 0 R12+R13\n"),
 dict(what="second pair, Tone, follower, Volume", out="u", net="C IN w C8\nR w g R12\nR g 0 R13\n" + _pair.format(n=2, rs="R14", cs="C9", r="R15", ch="C10") + """
R o p R18
C p t C11
R t m PT*(1-alog(tone))+0.01
R m k PT*alog(tone)+0.01
R p q R19
C q k C12
R k z R20
C q z C13
R z 0 R21
C m n C14
R n gf R22
R gf 0 R23
R VA gf R24
!JN VA gf sf QB QV
!R sf 0 R25
~OA gf i i
~R i sf 0.18
~R sf 0 R25
C sf a C15
R a j R26
C j 0 C16
R j u PV*(1-lin(vol))
R u 0 PV*lin(vol)
""")]
