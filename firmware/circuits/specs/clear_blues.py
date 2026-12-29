# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Clear Blues: Transparent overdrive. A transparent overdrive for dynamic players: bass is cut before the drive and treble after it, so the core stays. Edge and Mid are its tone switches.
bass cut before the clipping, treble cut after it, second stage with gain 2. Edge: 0 Stock, 1 Glass, 2 Edge = the toggle's centre (C3 alone), C3 + C5, C3 + C4; which end the maker calls Edge and which Glass is not
certain. Mid: which of the two DIP switches is closed: 0 none, 1 A (22 nF), 2 B (18 nF), 3 both. The transistor with three grounded legs does nothing and is left out.
"""
NAME, ID, DOC = "Clear Blues", 0x10F, ""
from kit import *
PARTS = """R1 1M R2 10k R3 1k2 R4 3k3 R5 680R R6 4k7 R7 4k7 C1 100n C2 47p C3 3n3 C4 47n C5 15n C6 18n C7 22n C8 1.5u C9 68n C10 100p C11 1.5u
 PD 1M PB 50k PT 10k PL 10k ND 6 NB 6"""
KNOBS = [F("Drive", "drive"), F("Bass", "bass"), F("Treble", "treble"), F("Volume", "vol", 50, 20), SW("Edge", "edge", 2), SW("Mid", "mid", 3, 3), DK("Diodes 1", "ND"), DK("Diodes 2", "NB"),
         PK("Edge k", "R3", 1, .1, 22, .1), PK("Body k", "R4", 1, .1, 47, .1), PK("Cut pF", "C2", 1e-6, 10, 2000, 10), PK("Treble nF", "C9", 1e-3, 1, 470), PK("Bass uF", "C8", 1, .01, 10, .01), SUP()]
KNOBS[-2]["fmt"] = TWO
OUT = 1.2
LET = "ce = C3+ifgt(edge,1.5,C4,ifgt(edge,0.5,C5,0))\ncm = ifgt(mid,1.5,C6,0)+ifgt(abs(mid-2),0.5,ifgt(mid,0.5,C7,0),0)"
STAGES = [dict(what="clipping stage", out="o", net="""
C IN p C1
R p VB R1
OS p m o
C m o C2
DP m o $ND
R m o R2+PD*alog(drive)
R m e R3
C e VB ce
R m b R4
C b VB cm
R b h PB*alog(100-bass)
C h VB C8
"""), dict(what="treble cut, second stage", out="o", dc="VB", net="""
R IN p R5+PT*alog(100-treble)
C p 0 C9
OS p m o
DP m o $NB
C m o C10
R m o R6
R m VB R7
"""), dict(what="volume", out="w", dc="VB", net="""
C IN a C11
R a w PL*(1-alog(vol))
R w 0 PL*alog(vol)
""")]
