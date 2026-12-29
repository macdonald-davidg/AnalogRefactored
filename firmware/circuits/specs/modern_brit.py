# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Modern Brit: Modern high-gain preamp pedal. A modern high-gain amp sound in a box with Bass, Mid, Treble, Presence and Tight. Works alone into a clean amp.
amplifier-like distortion with three clipping stages and five tone controls. Trim is the pedal's inside trimmer (50 = as shipped). TL072: swings to 1.5 V from its rails.
"""
NAME, ID, DOC = "Modern Brit", 0x116, ""
from kit import *
PARTS = """R1 330k R2 10k R3 22k R4 39k R5 4k7 R6 10k R7 22k R8 22k R9 22k R10 220k R11 22k R12 27k R13 10k R14 2k2 R15 33k R16 33k R17 2k2 R18 470k R19 2k2 R20 2k2 R21 22k R22 100k R23 2k2
 C1 22n C2 47p C3 10n C4 1n C5 47p C6 100n C7 47n C8 120p C9 220p C10 10n C11 4n7 C12 22n C13 220n C14 2n2 C15 10n C16 220n PG 1M PTI 100k PTR 100k PP 10k PT 100k PB 100k PV 50k PM 100k
 NA 3 NB 6 NC 3"""
RAILS = {"VB": "va*0.5238"}
KNOBS = [F("Volume", "vol", 50, 20), F("Tight", "tight"), F("Gain", "gain"), F("Bass", "bass"), F("Mid", "mid"), F("Treble", "treble"), F("Presence", "pres"), F("Trim", "trim"), DK("Diodes 1", "NA"),
         DK("Diodes 2", "NB"), DK("Diodes 3", "NC"), PK("In nF", "C3", 1e-3, .5, 220, .5), PK("Smooth nF", "C4", 1e-3, .1, 22, .1), PK("Low nF", "C6", 1e-3, 1, 1000), SUP(7)]
GAINKEY, OUT = "gain", 0.5
_o = "va/2 va/2-1.5"
STAGES = [dict(what="input stage", out="o", net=f"""
C IN a C1
R VB a R1
R a p R2
C p 0 C2
R VB m R3
R m o R4
OS p m o {_o}
"""), dict(what="Tight, Gain stage with LEDs", out="o", dc="VB", net=f"""
C IN n C3
R VB n R5+PTI*alog(100-tight)
R n p R6
C p 0 C4
OS p m o {_o}
R m k R8
C k 0 C6
C m o C5
R m j R7
DP j o $NA
R j o PG*alog(gain)
"""), dict(what="second clipping stage", out="o", dc="VB", net=f"""
C IN a C7
R a m R9
OS VB m o {_o}
R m o R10
R m j R11
C j o C8
DP j o $NB
"""), dict(what="trimmer stage, Presence, hard clipping, Treble", out="w", dc="VB", net=f"""
R IN m R12
OS VB m o {_o}
R m j R13
C j o C9
R j o PTR*lin(trim)
R o x R14+PP*alog(100-pres)
C x 0 C10
DP x VB $NC
R x w PT*(1-lin(treble))
R w y PT*lin(treble)
C y 0 C11
"""), dict(what="Bass", out="o", dc="VB", net=f"""
OS IN m o {_o}
C m o C12
R m t R15
R t o R16
C t u C13
R u 0 PB*alog(100-bass)
"""), dict(what="Volume, Mid, output", out="out", dc="VB", net=f"""
R IN a R17
R a w PV*(1-alog(vol))
R w VB par(PV*alog(vol),R18)
R w p R19
OS p m o {_o}
C m o C14
R m k R20
R o k PM*rlog(mid)
R k h PM*(1-rlog(mid))+R21
C h 0 C15
C o z C16
R z out R23
R z 0 R22
""")]
