# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Glass Pre: Clean, much headroom. Not a drive but a preamp with lots of headroom: glassy, fast and big, breaking up only when pushed hard.
two cascoded JFET pairs that keep high headroom, bright gain pot, passive tone. J201: square law, cut-off -0.64 V, beta 1.3 mA/V^2 (typical figures of common models), output resistance 500 kOhm each (OUR CHOICE).
"""
NAME, ID, DOC = "Glass Pre", 0x133, ""
from kit import *
PARTS = "R1 1M R3 10k R4 1M R5 10k R6 10k R7 10k R9 10k R10 1M R11 10k R12 10k R13 10k R14 22k R15 10k C1 10n C2 68n C4 1u C5 2n2 C6 68n C8 1u C9 22n C10 2n2 PG 500k PT 100k PV 100k JB 1.304 JV -0.637 RO 500"
KNOBS = [F("Volume", "vol", 50, 20), F("Tone", "tone"), F("Gain", "gain"), PK("In nF", "C1", 1e-3, 1, 470), PK("Source 1 k", "R3", 1, .5, 47, .1), PK("Source 2 k", "R9", 1, .5, 47, .1), PK("Bright nF", "C5", 1e-3, .1, 47, .1), PK("Treble nF", "C9", 1e-3, 1, 220),
         PK("Bass nF", "C10", 1e-3, .1, 100, .1), PK("Boot nF", "C2 C6", 1e-3, 1, 1000), SUP(6)]
GAINKEY, OUT = "gain", 1.0
STAGES = [dict(what="first pair, Gain", out="w", net="""
C IN g C1
R g 0 R1
JN o g s JB JV
R s 0 R3
R o s RO
JN VA k o JB JV
R VA o RO
R k h R4
R VA h R5
R h 0 R6
C o k C2
C o x C4
R x w PG*(1-alog(gain))
C x w C5
R w 0 PG*alog(gain)+R7
"""), dict(what="second pair, tone, volume", out="v", net="""
JN o IN s JB JV
R s 0 R9
R o s RO
JN VA k o JB JV
R VA o RO
R k h R10
R VA h R11
R h 0 R12
C o k C6
C o x C8
C x t C9
R t 0 R14
R x b R13
C b 0 C10
R t w PT*(1-lin(tone))
R w b PT*lin(tone)
R w u R15
R u v PV*(1-lin(vol))
R v 0 PV*lin(vol)
""")]
