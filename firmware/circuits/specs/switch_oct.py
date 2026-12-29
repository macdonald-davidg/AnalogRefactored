# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Switch Oct: Fuzz with a switched octave. Octave fuzz with a switch: plain it is a thick fuzz, with Octave on a screaming upper octave above the 12th fret.
octave fuzz: two-transistor preamplifier that also splits the phase, two diodes that rectify, a clipping stage and a tone control. 0 as original, 1 adds 5.6 nF, 2 adds 15 nF. The octave's diodes: germanium here. D2 and
D3 always sit in the circuit; the switch takes them in or out.
"""
NAME, ID, DOC = "Switch Oct", 0x114, ""
from kit import *
PARTS = """R1 1M R2 47k R3 1k R4 47k R5 100k R6 100k R7 4k7 R8 4k7 R9 12k R10 100k R11 100k R12 220R R13 150k R14 15k R15 1k R16 10k R17 22k R18 4k7 R19 470k R20 47k R21 10k R22 1k5 R23 100k
 R24 100k C1 100n C2 1n C3 100n C4 1u C5 1u C6 1u C7 1u C8 22u C9 1u C10 3n3 CM1 5n6 CM2 15n C13 47n C14 1u C15 1u PS 50k PT 50k PV 50k ND 2 H 478 RS 1k"""
VERSIONS = {"Late red": "C10 2n7", "Early blue": "R9 2R H 236"}
DOCNOT = {"C10": "the document's parts list splits it (1 nF + 2.2 nF, C10 + C11) for its switch; original 3.3 nF early, 2.7 nF late"}
KNOBS = [F("Volume", "vol", 50, 20), F("Tone", "tone"), F("Sustain", "sus"), SW("Octave", "oct", 1, 1), SW("Mid", "mid", 2), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 1000),
         PK("Treble nF", "C10", 1e-3, .5, 47, .1), PK("Bass nF", "C13", 1e-3, 1, 470), PK("hFE", "H", 1, 50, 900, 10), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
GAINKEY, OS = "sus", 1
EASE = 1.5
CTOL = 0.6          # good enough at 0.6 Vt: third-octave bands within 0.4 dB of the 0.15 before in every setting tried, a quarter less work in the worst block (2026-12-24)
STAGES = [dict(what="preamplifier, rectifier, Sustain", out="w", net="""
R IN i RS
C i b C1
R i 0 R1
R VA c R2
R e 0 R3
Q c2 c e2 N H
R VA c2 R8
R e2 0 R7
C b e2 C2
R b k R4
R k e2 R6
R k 0 R5
C k 0 C3
C c2 p C4
R p 0 R24
D q p GE
C e2 r C5
R r 0 R11
D s r GE
R VA s R23
R VA q R10
R q p ifgt(oct,0.5,1000000,0.002)
R q s ifgt(oct,0.5,0.002,1000000)
C q f C6
R f w R9+PS*(1-lin(sus))
R w 0 R12+PS*lin(sus)
~C w y C7
~R VA y R13
~R y 0 R14
~QA VA y z N H
~R z 0 R15
~C z 0 C8
Q c b e N H
"""), dict(what="clipping stage and tone control", out="w", net="""
C IN b C7
R VA b R13
R b 0 R14
Q c b e N H
R VA c R16
R e 0 R15
C e 0 C8
C c d C9
DP d 0 $ND
C d t C10+ifgt(mid,1.5,CM2,ifgt(mid,0.5,CM1,0))
R t w PT*(1-lin(tone))
R w h PT*lin(tone)+R18
R d h R17
C h 0 C13
~C w a C14
~R a 0 par(par(R19,R20),H*1.7)
"""), dict(what="output stage", low=True, out="out", net="""
C IN b C14
R VA b R19
R b 0 R20
Q c b e N H
R VA c R21
R e 0 R22
C c v C15
R v out PV*(1-lin(vol))
R out 0 PV*lin(vol)
""")]
