# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Tight Gain: High gain with cut lows. High gain with the lows cut before the distortion, so palm mutes stay tight. Turn Tight down for a fatter, looser sound.
op-amp overdrive with the Tight low cut before two one-sided zener clipping stages. Each 5.1 V zener only ever conducts forward, one half of the wave; the other half runs into the op-amp's rail (TL072, 1.5 V from the
supply), as the reference voltage sits low on purpose. C1, D2, C17, C19 have no effect here.
"""
NAME, ID, DOC = "Tight Gain", 0x117, ""
from kit import *
PARTS = """R1 470k R2 47k R3 15k R4 3k3 R5 22k R6 100k R7 15k R8 2k7 R9 10k R10 100k R11 10k R12 4k7 R13 1k5 R14 10k R15 47k R16 47k R17 1k R18 47k
 C2 100n C3 100p C4 22n C5 33n C6 100n C7 47p C8 220n C9 220n C10 33n C11 100p C12 100n C13 22u C14 100n C15 220n C16 33n C18 100n C20 220n PI 50k PD 500k PT 10k PV 10k N1 8 N2 8"""
DX = ["N4007"]
RAILS = {"VB": "va*0.396", "VD": "va*0.477"}
KNOBS = [F("Volume", "vol", 50, 20), F("Tone", "tone"), F("Gain", "gain"), F("Tight", "tight"), DK("Diode 1", "N1"), DK("Diode 2", "N2"), PK("Tight nF", "C5", 1e-3, 1, 470), PK("Bite nF", "C4", 1e-3, 1, 470),
         PK("Cut 1 pF", "C7", 1e-6, 10, 2000, 10), PK("Cut 2 pF", "C11", 1e-6, 10, 3000, 10), PK("Smooth nF", "C10", 1e-3, 1, 220), PK("Bright nF", "C12", 1e-3, 1, 470), PK("Scoop nF", "C14", 1e-3, 1, 470), SUP(7)]
GAINKEY, OUT = "gain", 0.65
_o = "va/2 va/2-1.5"
STAGES = [dict(what="input stage", out="o", net=f"""
C IN p C2
R VD p R1
OS p m o {_o}
C m k C4
R k 0 R3
C m o C3
R m o R2
"""), dict(what="Tight, first clipping stage", out="o", dc="VD", net=f"""
C IN n C5
R n 0 R4+PI*alog(100-tight)
C n q C6
R q m R5
OS VB m o {_o}
C m o C7
D o m $N1
R m o R6+PD*alog(gain)
"""), dict(what="second clipping stage", out="o", dc="VB", net=f"""
C IN a C8
C a b C9
R a b R7
R b c R8
C c 0 C10
R c m R9
OS VB m o {_o}
C m o C11
D o m $N2
R m o R10
"""), dict(what="tone control, volume, output", out="out", dc="VB", net=f"""
C IN x C12
R IN x R11
R x y R12
C y 0 C13
R x w R13+PT*(1-alog(tone))
R w z PT*alog(tone)
R IN z R14
C z 0 C14
C w v C15
C v 0 C16
R v p PV*(1-lin(vol))
R p VD PV*lin(vol)
OS p m o {_o}
C m k C18
R k 0 R16
R m o R15
R o u R17
C u out C20
R out 0 R18
""")]
