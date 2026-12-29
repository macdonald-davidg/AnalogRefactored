# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Turbo Drive: Two overdrive stages in a row. Two stages driven one after the other, more gain than most overdrives and slightly compressed. Its turbo channel.
two discrete op-amps made of JFETs that overdrive one after the other, a passive Tone and a two-transistor recovery stage. JFETs 2SK117/209-GR as in Round Drive and Glassy Drive (square law, cut-off -0.53 V, beta 14 mA/V^2).
The first two stages run on their own 5.6 V supply, as in the pedal.
"""
NAME, ID, DOC = "Turbo Drive", 0x175, ""
from kit import *
PARTS = """R1 10k R2 1M R3 10k R4 100k R5 4k7 R6 2k2 R7 4k7 R8 4k7 R9 2k2 R10 100k R11 10k R12 100k R13 4k7 R14 2k2 R15 4k7 R16 270k R17 1k8 R18 820R R19 10k R20 4k7 R21 100k R22 4k7 R23 4k7 R24 4k7 R25 4k7 R26 680R
 R27 47k R28 470k R29 10k R30 100k R31 1k C1 22n C2 18n C3 100n C4 100p C5 22n C6 6n8 C7 10n C8 150n C9 100p C10 10n C11 18n C12 27n C13 1u C14 10u C15 1u C16 22n C17 1u PD 250k PT 10k PV 50k JB 14 JV -0.53 VZ 5.6"""
RAILS = {"VC": "min(VZ,va-0.6)", "VD": "min(VZ,va-0.6)/2"}
KIT_UNUSED = ("R3",)
KNOBS = [F("Level", "vol", 50, 20), F("Tone", "tone"), F("Drive", "drive"), PK("In nF", "C2", 1e-3, 1, 470), PK("Gain k", "R7", 1, .5, 47, .1), PK("Low nF", "C3", 1e-3, 1, 1000), PK("Tight nF", "C7", 1e-3, 1, 470), PK("Second k", "R16", 1, 10, 1000, 10),
         PK("Low 2 nF", "C8", 1e-3, 1, 1000), PK("Smooth nF", "C6", 1e-3, .5, 100, .5), PK("Drive V", "VZ", 1, 3.5, 12, .1), SUP(7)]
GAINKEY, OUT = "drive", 1.0
G = ("-0.34", "-0.34", "0.6", "0.6-VZ/2")
STAGES = [dict(what="first discrete op-amp", out="o", guess=G, net="""
R IN a R1
C a b C1
R b 0 R2
OA b f f
C f g C2
R g VD R4
JS d g s JB JV
JS VC m s JB JV
R s 0 R5
R VC d R6
Q o d VC P 200
R o 0 R9
C m o C4
R m o R8+PD*alog(drive)
R m k R7
C k 0 C3
"""), dict(what="second discrete op-amp", out="x", dc="VD", guess=G, net="""
C IN a C5
R a 0 R10
R a h R11
C h 0 C6
C h g C7
R g VD R12
JS d g s JB JV
JS VC m s JB JV
R s 0 R13
R VC d R14
Q o d VC P 200
R o x R17
R x 0 R18
C m o C9
R m o R16
R m k R15
C k 0 C8
"""), dict(what="Tone, recovery stage, Level, buffer", low=True, out="out", dc="VD*0.313", net="""
R IN y R19
R y z R20
C z 0 C10
C y t C11
R t w PT*(1-lin(tone))
R w u PT*lin(tone)
C u 0 C12
C w b C13
R b VB R21
QA c b e N 400
R e 0 R22
R VA c R23
Q o c e2 P 300
R VA e2 R25
C e2 n C14
R VA n R26
R o 0 R24
C o v C15
R v l PV*(1-alog(vol))
R l 0 PV*alog(vol)
R l r R27
C r b3 C16
R b3 VB R28
~OA b3 q q
!Q VA b3 q N 400
R q 0 R29
C q j C17
R j 0 R30
R j out R31
""")]
