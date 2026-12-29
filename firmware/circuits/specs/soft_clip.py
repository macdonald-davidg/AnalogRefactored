# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Soft Clip: Soft, long-tailed clipping. An unusual tube-like circuit: soft, long-tailed clipping with one well-voiced Tone. Low to medium gain with a lot of feel.
complementary pair preamplifier into a long-tailed pair that clips softly, then a one-knob tone control. Shift: 0 as original (C5 + C6 = 43 nF), 1 without C6 or C7, 2 C5 + C7. gain 400 (BC549C), 250 (BC307B).
"""
NAME, ID, DOC = "Soft Clip", 0x11A, ""
from kit import *
PARTS = "R1 1k5 R2 1M R3 120k R4 1k2 R5 2k2 R6 150R R7 1k2 R8 10k R9 1k2 R10 10k R11 10k R12 22k C1 10n C2 47n C3 47n C4 3n3 C5 10n C6 33n C7 10n PD 100k PT 100k PV 100k H 400"
KNOBS = [F("Drive", "drive"), F("Tone", "tone"), F("Volume", "vol", 50, 20), SW("Shift", "shift", 2), PK("In nF", "C1", 1e-3, 1, 470), PK("Couple nF", "C2", 1e-3, 1, 470), PK("Gain ohm", "R6", 1e-3, 50, 2000, 50),
         PK("Tail k", "R8", 1, 2, 47, .5), PK("Load k", "R10", 1, 2, 47, .5), PK("Treble nF", "C4", 1e-3, .1, 47, .1), PK("Bass nF", "C5", 1e-3, 1, 220), PK("hFE", "H", 1, 50, 900, 10), SUP()]
OUT = 1.1
STAGES = [dict(what="preamplifier", out="n", net="""
R IN i R1
C i b C1
R VA b R2
R b 0 R3
Q c b e N H
R c n R4
R VA n R5
Q e c n P 250
R e 0 R6
~C n h C2
~R h 0 101
"""), dict(what="long-tailed pair and tone control", out="out", dc="VA-1", net="""
C IN a C2
R a b PD*(1-alog(drive))
R b VB R7+PD*alog(drive)
QA VA b e N H
Q d g e N H
R e 0 R8
R g VB R11
R d y R9
R VA y R10
C y u C3
C u t C4
R u l R12
R t w PT*(1-lin(tone))
R w l PT*lin(tone)
C l 0 C5+ifgt(shift,1.5,C7,ifgt(shift,0.5,0,C6))
R w out PV*(1-lin(vol))
R out 0 PV*lin(vol)
""")]
