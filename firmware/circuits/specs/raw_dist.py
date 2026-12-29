# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Raw Dist: One op-amp and two diodes. One op-amp and two diodes: raw, simple hard rock. Bright is cleaner and good as a boost into a loud amp.
one op-amp stage into diodes to ground. 3-4, notes p. Treble nF is the capacitor across the input (1 nF, 2.2 nF); The LM741 is ideal between its rails: its slow slew rate is not modelled.
"""
NAME, ID, DOC = "Raw Dist", 0x11E, ""
from kit import *
PARTS = "R1 10k R2 1M R3 1M R4 4k7 R5 10k C1 1n C4 10n C5 10p C6 47n C7 1u C8 1n PD 500k PV 50k ND 2 RS 1k"
VERSIONS = {"Raw": "", "Bright": "R2 470k C1 2n2 C7 4.7u ND 1"}
KNOBS = [F("Output", "vol", 50, 20), F("Dist", "dist"), DK("Diodes", "ND"), PK("In nF", "C4", 1e-3, 1, 470), PK("Gain k", "R4", 1, .5, 47, .1), PK("Gain nF", "C6", 1e-3, 1, 1000), PK("Cut pF", "C5", 1e-6, 5, 1000, 5),
         PK("Clip k", "R5", 1, .5, 47, .5), PK("Smooth nF", "C8", 1e-3, .1, 100, .1), PK("Treble nF", "C1", 1e-3, .1, 220, .1), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
GAINKEY, OUT = "dist", 5.0
STAGES = [dict(what="op-amp stage", out="o", net="""
R IN i RS
C i 0 C1
C i a C4
R a p R1
R VB p R2
OS p m o
R m o R3
C m o C5
C m k C6
R k 0 R4+PD*alog(100-dist)
"""), dict(what="diodes, output pot", out="w", dc="VB", net="""
C IN a C7
R a d R5
C d 0 C8
DP d 0 $ND
R d w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
