# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Bass Combo: Big bass amp, in FETs. A very large bass amp as a pedal: keeps the lows and growls when dug into. Mode Desert has far more gain, up to a fuzz. It never gets quite clean by its Gain alone: turn the instrument's volume down for that.
A large American bass amp made of six JFETs: three stages, each with a second JFET as its load, the amp's Bass and Treble between the second and the third. Keeps the lows and growls when pushed; Mode 1 has far more gain,
up to a fuzz. free for commercial use by its terms. MPF4393: square law, cut-off -1.2 V, beta 7 mA/V^2 (OUR CHOICE inside its data sheet: 5 to 30 mA at 0 V, cut-off -.5 to -3 V); output resistance 1/(.01 per volt x
current) (OUR CHOICE); Mode is the pedal's switch: Our own: the shape of the pots' tapers. In the module each pair is one JFET: what the 1k between the two makes the upper one add is the same current again, 1 + 2 beta V
x 1k times, V being how far it is open at rest; the rest of the upper JFET is a steady current that follows the middle of the output slowly (a coil and a resistor) and lets go near the supply. The reference has both.
"""
NAME, ID = "Bass Combo", 0x1A3
from kit import *
PARTS = """R2 100k R3 470k R4 10k R5 1k R6 1M R7 1M R8 22k R9 100k R10 4k7 R11 1k R12 1M R13 1M R14 100k R15 10k R16 120k R17 10k R18 1k8 R19 1k R20 1M R21 1M R22 3k9 R23 2k2 R25 1M
 C1 100n C2 4n7 C3 1u C4 68n C5 150p C6 1u C7 100n C8 680p C9 1n C10 4n7 C11 4n7 C12 1u C13 22u C14 47p C15 2u2 C16 4n7 C17 4n7 PG 1M PT 1M PB 1M PV 250k QB 7 QV -1.2 RA 900k RB 450k RC 200k"""
KNOBS = [F("Volume", "vol", 60, 20), F("Bass", "bass"), F("Treble", "treble"), F("Gain", "drive"), SW("Mode", "mode", 1), PK("Link nF", "C4 C7", 1e-3, .5, 470, .5), PK("Bright pF", "C5", 1e-6, 10, 5000, 10), PK("Treble pF", "C8", 1e-6, 50, 5000, 50), PK("Bass nF", "C10", 1e-3, .5, 100, .5),
         PK("Top nF", "C16 C17", 1e-3, .1, 47, .1), PK("Source 1 k", "R4", 1, 1, 47, .1), PK("Cut-off V", "QV", -1, .3, 3, .1, (.8, 1.8)), SUP(7)]
GAINKEY, OUT, VDROP, OS = "drive", 0.3, 0.3, 1
_pair = """
!JN d g s QB QV
~JN d g s QB*M{n} QV
~DI g s SI
!D g s SI
!R s 0 {rs}
~R s 0 {rs}/M{n}
!R d s {ro}
~R d s {ro}/M{n}
!R o d {r}
~R o d 0.01
!JN VA h o QB QV
!R VA o {ro}
~R VA d {ro}
!R VA h 1000
!R h 0 1000
!C h d {ch}
~R VA cc G{n}*va/E{n}
~R cc 0 G{n}*va/(va-E{n})
~L cc d G{n}*500*({ch})
~R d 0 500/M{n}
~JS d d 0 QB va-V{n}-I{n}*{r}
"""
LET = """
V1 = (sqrt(1+4*QB*R4*abs(QV))-1)/(2*QB*R4)
I1 = QB*V1*V1
M1 = 1+2*QB*V1*R5
G1 = 1/(2*QB*V1)
E1 = min(max(va/2+abs(QV)-V1-I1*R5+M1*V1*0.5,0.5),va-0.3)
V2 = (sqrt(1+4*QB*R10*abs(QV))-1)/(2*QB*R10)
I2 = QB*V2*V2
M2 = 1+2*QB*V2*R11
G2 = 1/(2*QB*V2)
E2 = min(max(va/2+abs(QV)-V2-I2*R11+M2*V2*0.5,0.5),va-0.3)
V3 = (sqrt(1+4*QB*R18*abs(QV))-1)/(2*QB*R18)
I3 = QB*V3*V3
M3 = 1+2*QB*V3*R19
G3 = 1/(2*QB*V3)
E3 = min(max(va/2+abs(QV)-V3-I3*R19+M3*V3*0.5,0.5),va-0.3)
"""
STAGES = [dict(what="first pair, Gain", out="w", net="C IN a C1\nR a g R2\nR g 0 R25\nR g f R3+ifgt(mode,0.5,0,100000)\nC f d C2\n" + _pair.format(n=1, rs="R4", r="R5", ch="C3", ro="RA") + """
C o t C4
R t w PG*(1-alog(drive))+0.01
R w b PG*alog(drive)+0.01
R b 0 R8
C t w C5
"""), dict(what="second pair, Bass and Treble", out="w", net="R IN g R9\nR g 0 1000000\n" + _pair.format(n=2, rs="R10", r="R11", ch="C6", ro="RB") + """
C o x C7
C x a C8
R a w PT*(1-alog(treble))+0.01
R w e PT*alog(treble)+0.01
C e 0 C11
R x y R14
R y m PB*(1-alog(bass))+0.01
R m z PB*alog(bass)+0.01
C y m C9
C m z C10
R z 0 R15
R m w R16
"""), dict(what="third pair, Volume", out="u", net="R IN g R17\nR g 0 1000000\n" + _pair.format(n=3, rs="R18", r="R19", ch="C12", ro="RC") + """
!R s k ifgt(mode,0.5,1000,0.01)
~R s k ifgt(mode,0.5,1000,0.01)/M3
!C k 0 C13
~C k 0 C13*M3
C o 0 C14
C o p C15
R p q R22
C q 0 C16
R q x R23
C x 0 C17
R x u PV*(1-alog(vol))
R u 0 PV*alog(vol)+0.001
""")]
