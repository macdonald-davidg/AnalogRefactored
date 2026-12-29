# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Wide Fuzz: Octave-up fuzz with two voices. The big octave-up fuzz with two voices: full, or scooped and tearing. Two notes together growl against each other.
octave-up fuzz: preamplifier, phase splitter, two transistors working on opposite halves, germanium clippers. Tone 0 is the full signal, 1 the scooped filter. hFE 1-3 and 4-5 move the measured gains together.
"""
NAME, ID, DOC = "Wide Fuzz", 0x113, ""
from kit import *
PARTS = """R1 22k R2 100k R3 100k R4 1k8 R5 47k R6 470k R7 10k R8 47k R9 3k3 R10 220k R11 150k R12 10k R13 10k R14 470R R15 470R R16 100k R17 22k R18 10k R19 1k8 R20 22k R21 100k
 R22 47k R23 10k R24 22k R25 10k R26 100k R27 15k R28 10k R29 1k R30 100k C1 10u C2 2n2 C3 10u C4 100n C5 10u C6 10u C7 10u C8 10u C9 10u C10 10u C11 10u C12 1n C13 100n C14 10u C15 10u
 PE 50k PO 10k PB 50k ND 2 HA 120 HB 56 RS 1k"""
VERSIONS = {"Standard": "", "Later": "R1 100k C2 1n R9 2R R19 2k"}
KNOBS = [F("Balance", "bal", 50, 20), F("Expander", "exp"), SW("Tone", "tone", 1), F("Octave", "oct"), DK("Diodes", "ND"), PK("In uF", "C1", 1, .01, 10, .01), PK("Tame nF", "C2", 1e-3, .1, 47, .1),
         PK("Scoop nF", "C13", 1e-3, 1, 470), PK("Treble nF", "C12", 1e-3, .1, 22, .1), PK("hFE 1-3", "HA", 1, 50, 600, 10), PK("hFE 4-5", "HB", 1, 20, 400, 5), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
KNOBS[5]["fmt"] = TWO
GAINKEY, OS, OUT = "exp", 1, 1.9
EASE = 1.5
STAGES = [dict(what="preamplifier", out="e2", net="""
R IN i R1+RS
C i b C1
R b k R2
R b 0 R3
QA VA c e2 N HA
R e 0 R4
R VA c R5
C VA c C2
Q c b e N HA
R e2 0 R7
R e2 k R6
C e2 j C3
R j k R8
C k 0 C4
"""), dict(what="phase splitter, octave pair, clippers, tone switch", out="w", dc="1", net="""
C IN x C5
R x y PE*(1-lin(exp))
R y r PE*lin(exp)
R r 0 R9
C y b C6
R VA b R10
R b 0 R11
Q c b e N HA
R VA c R12
R e 0 R13
C c f C7
R f b4 R15
C e g C8
R g b5 R14
R VA b4 R16
R b4 0 R17+PO*lin(oct)
R VA b5 R21
R b5 0 R20+PO*(1-lin(oct))
Q s b4 q N HB*1.1
R q 0 R19
C q 0 C9
R VA s R18
C s d C10
DP d 0 $ND
C d t C11
R t u R22
R u 0 R23
R t m R24
C m 0 C13
R m v R25
C t v C12
R u z ifgt(tone,0.5,1000000,0.002)
R v z ifgt(tone,0.5,0.002,1000000)
R z w PB*(1-lin(bal))
R w 0 PB*lin(bal)
~C w a C14
~R a 0 10.5
Q s b5 q N HB*0.9
"""), dict(what="output stage", low=True, out="out", net="""
C IN b C14
R VA b R26
R b 0 R27
Q c b e N 52
R VA c R28
R e 0 R29
C c out C15
R out 0 R30
""")]
