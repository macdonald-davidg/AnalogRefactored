# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Octave Up: Octave fuzz, no transformer. The octave fuzz without the transformer, tighter, with a tone control in front of it and the octave on a switch.
a Darlington splits the phase, two diodes rectify, a Tone control sits before them. Each Darlington (KSP13) is two transistors here; in the output follower one with the gain of both; 220 kOhm across the second one's
junction stands for leakage.
"""
NAME, ID, DOC = "Octave Up", 0x16D, ""
from kit import *
PARTS = """R1 820k R2 180k R3 680k R4 100k R6 39k R7 220R R8 100R R9 47k R10 39k R11 470k R12 270k R13 10k R14 10k R15 2M2 R16 820k R18 1M R19 1M R20 10k R21 150k C1 10n C2 470p C3 22u C5 100n C6 22u
 C7 22u C8 10n C9 100n C10 22u C11 22u C13 100n C14 100n PD 10k PT 50k PO 100k PV 100k H 200 RB 220k ND 1 RS 1k"""
KNOBS = [F("Volume", "vol", 50, 20), F("Tone", "tone"), F("Drive", "drive"), SW("Octave", "oct", 1, 1), F("Oct Trim", "trim", 0), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 470), PK("Treble pF", "C2", 1e-6, 10, 5000, 10), PK("Tone nF", "C8", 1e-3, .5, 100, .5),
         PK("Bass nF", "C5", 1e-3, 1, 1000), PK("hFE", "H", 1, 50, 900, 10), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
SETTLE = 200
# the second transistor of the amplifier's Darlington saturates on loud notes (Q, not QA):
GAINKEY, OUT = "drive", 3.0
STAGES = [dict(what="PNP and Darlington amplifier, Tone", out="b3", net="""
R IN i RS
C i b C1
R VA q R2
C q 0 C3
R q b R1
R b 0 R3
C b 0 C2
R e k R7
R k c2 R9
C k j C6
R j 0 R8+PD*alog(100-drive)
R c1 0 R4
R VA c2 R10
R e2 0 R6
C e2 0 C5
C c2 t C7
R t u PT*alog(100-tone)
C u 0 C8
C u b3 C9
R VA b3 R11
R b3 0 R12+PO*(1-lin(trim))
~QA VA b3 z N H*50
~R z 0 R14
Q c1 b e P H
Q c2 c1 d2 N H
Q c2 d2 e2 N H
R d2 e2 RB
"""), dict(what="phase splitter, two diodes, Volume", out="v", dc="va*0.44", guess=("0.47", "0.6", "0.3", "0.3", "-0.29*va"), net="""
QA c IN d N H
Q c d e N H
R d e RB
R VA c R13
R e 0 R14
R c x R15
C c x C10
R e y R16
C e y C11
D x w $ND
D y z $ND
R x z ifgt(oct,0.5,1000000,0.002)
R z w ifgt(oct,0.5,0.002,1000000)
R w v PV*(1-alog(vol))
R v 0 PV*alog(vol)
~C v b C13
~R b 0 par(R18,R19)
"""), dict(what="output follower", low=True, out="out", net="""
C IN b C13
R VA b R18
R b 0 R19
QA VA b e N H*H
R e 0 R20
C e out C14
R out 0 R21
""")]
