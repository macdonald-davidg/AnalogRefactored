# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Wall Fuzz: Sustaining fuzz with op-amps. A sustaining fuzz made with op-amps, loud in the mids and brutal: the wall of guitars of the early 1990s.
one op-amp that clips against its rails, then one with strings of three diodes. Tone Byp 1 is its added switch: the tone control out, the mids stay. Op-amps ideal between their rails. Gain k ends at 680: C3 feeds the
gain op-amp back into its own filter, and from about 800 k (14 times) that rings by itself at 0.5 to 1 kHz.
"""
NAME, ID, DOC = "Wall Fuzz", 0x16F, ""
from kit import *
PARTS = """R1 56k R2 330k R3 10k R4 47k R5 560k R6 62k R7 47R R9 8k2 R10 470k R11 5k6 R12 1k2 R13 47k R14 47k R15 100k R16 220k R17 220k R18 820k R19 1M C1 150n C2 10n C3 4n7 C4 10u C5 10u C6 1u C7 330p C8 1u C9 100n
 C10 120n C11 150n PS 10k PT 10k PV 100k ND 8 RS 1k"""
DX = ["3*SI"]
RAILS = {"VB": "va*R17/(R16+R17)", "VC": "va*R19/(R18+R19)"}
KNOBS = [F("Volume", "vol", 50, 20), F("Tone", "tone"), F("Sustain", "sus"), SW("Tone Byp", "byp", 1), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 1000), PK("Gain k", "R5", 1, 47, 680, 1), PK("Smooth pF", "C7", 1e-6, 10, 5000, 10),
         PK("Low nF", "C10", 1e-3, 1, 1000), PK("High nF", "C9", 1e-3, 1, 1000), PK("Scoop k", "R12", 1, .1, 47, .1), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
GAINKEY, OUT = "sus", 4.1
STAGES = [dict(what="input op-amp, filter, gain op-amp, Sustain", out="w", net="""
R IN i RS
C i a C1
R a m1 R1
OS VB m1 o1
R m1 o1 R2
R o1 x R3
C x o C3
R x p R4
C p 0 C2
OS p m o
R m o R5
R m k R6
C k 0 C4
C o s C5
R s w PS*(1-lin(sus))
R w k2 PS*lin(sus)
R k2 k R7
~C w z C6
~R z VC R9
"""), dict(what="diode op-amp", out="o", dc="va*0.5", net="""
C IN a C6
R a m R9
OS VC m o
C m o C7
R m o R10
DP m o $ND
"""), dict(what="tone control, Volume", low=True, out="out", dc="VC", net="""
C IN h C9
R h 0 R12
C IN y C8
R y l R11
C l 0 C10
R h t PT*(1-lin(tone))
R t l PT*lin(tone)
C IN g C11
R g n R13
R n 0 R14
R t v ifgt(byp,0.5,10000000,0.002)
R n v ifgt(byp,0.5,0.002,10000000)
R v out PV*(1-alog(vol))
R out 0 par(PV*alog(vol),R15)
""")]
