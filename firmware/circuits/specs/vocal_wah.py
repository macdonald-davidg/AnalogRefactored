# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Vocal Wah: Three older wah voicings. Three wahs of the older kind: Bright, the smoother and more vocal one, and one for bass that keeps the lows.
Position 0 is the heel, 100 the toe; put it on the expression pedal. (github.com/dataforte-audio/why-cry, GPL-2.0-or-later), facts only, compared 2026-12-28. Transistor gains 800 (MPSA18) and 350 (BC109B): typical.
Inductor 0.5 H, 100 ohm.
"""
NAME, ID, SLOT = "Vocal Wah", 0x1A6, "WAH"
from kit import *
PARTS = "R1 68k R2 1k5 R3 22k R4 510R R5 470k R6 470k R7 33k R8 100k R9 1k R10 10k C1 10n C2 10n C3 4u7 C4 220n C5 220n L1 0.5 RL 100R PX 100k H 800"
VERSIONS = {"Bright": "", "Vocal": "R4 470R R7 100k C3 4u H 350", "Bass": "C2 47n"}
KNOBS = [F("Position", "pos"), F("Volume", "vol", 100, 20), PK("Q k", "R7", 1, 5, 470), PK("Sweep nF", "C2", 1e-3, 1, 220, .5), PK("Induct mH", "L1", 1e-3, 100, 2000, 10), PK("In k", "R1", 1, 5, 220), PK("Mid ohm", "R2", 1e-3, 100, 10000, 100), PK("Gain ohm", "R4", 1e-3, 50, 2000, 10),
         PK("Bass nF", "C1", 1e-3, 1, 220), PK("hFE", "H", 1, 100, 1000, 10), SUP()]
OS, GAINKEY, OUT, SMALL = 0, "pos", 1.0, True
TURN = "pos"         # the pedal under the foot: 5 % for a block in which it moves instead of 13
STAGES = [dict(what="filter", out="w", net="""
R IN a R1
C a b C1
R b t R2
QA c b f N H
R VA c R3
R f 0 R4
R c m R6
R m 0 R8
C m 0 C3
L m l L1
R l t RL
R m t R7
C c v C5
R v x PX*(1-alog(100-pos))
R x 0 PX*alog(100-pos)
C x y C4
R y c R5
QA c3 y g N H
R VA c3 R9
R g 0 R10
C g t C2
R v w 100*(1-lin(vol))
R w 0 100*lin(vol)+10
""")]
