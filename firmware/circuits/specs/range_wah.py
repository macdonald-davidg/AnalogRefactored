# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Range Wah: Wah: six ranges, Q, boost. A wah with six ranges, a knob for sharpness and a boost behind it, our own design. Find your range first, then set Q so that it cuts without screaming.
A wah with six ranges, a pot for its sharpness and a boost behind it. Position 0 is the heel, 100 the toe. On 9 V, or on 18 V with more room. the capacitor that sets the range is one of six, 33 nF down to 4.7 nF along
the E6 row, each a quarter octave above the one before; the fourth is the usual wah; Q puts up to 820 ohm in series with the coil; the boost is an amplifier of 1 to 5 times. For 18 V the bias resistor is doubled, so the
first transistor stays near the middle. The boost is a plain factor here (its limits are left out); transistors of gain 800; 100 ohm in the coil.
"""
NAME, ID, SLOT, VDROP = "Range Wah", 0x1DE, "WAH", 0.0
from kit import *
PARTS = "R5 68k C2 10n R6 22k R7 390R R8 470k R9 33k R10 1k5 R16 82k C11 4.7u L1 0.5 RL 100R QP 820R PW1 100k C1 220n C8 220n R11 470k R18 1k R19 10k CA 33n CB 22n CC 15n CD 10n CE 6.8n CG 4.7n VS 9 H 800"
VERSIONS = {"9 V": "", "18 V": "R8 1M VS 18"}
RAILS = {"VQ": "VS"}
KNOBS = [F("Position", "pos"), SW("Range", "rng", 5, 3), F("Q", "q", 70), F("Boost", "boost", 0), F("Volume", "vol", 80, 20), PK("Damp k", "R9", 1, 5, 470), PK("Induct mH", "L1", 1e-3, 100, 2000, 10), PK("In k", "R5", 1, 5, 220), PK("Mid ohm", "R10", 1e-3, 100, 10000, 100),
         PK("Gain ohm", "R7", 1e-3, 50, 2000, 10), PK("Bass nF", "C2", 1e-3, 1, 220)]
LET = """cs = ifgt(rng,4.5,CG,ifgt(rng,3.5,CE,ifgt(rng,2.5,CD,ifgt(rng,1.5,CC,ifgt(rng,0.5,CB,CA)))))"""
OS, GAINKEY, OUT, SMALL = 0, "pos", 1.0, True
TURN = "pos"
STAGES = [dict(what="wah", out="v", net="""
R IN a R5
C a b C2
R b t R10
QA c b f N H
R VQ c R6
R f 0 R7
R c m R8
R m 0 R16
C m 0 C11
L m l L1
R l t RL+QP*(1-lin(q))
R m t R9
C c x C8
R x w PW1*(1-alog(100-pos))
R w 0 PW1*alog(100-pos)
C w y C1
R c y R11
~QA VQ y g N H
!QA c3 y g N H
!R VQ c3 R18
R g 0 R19
C g t cs
C c v C8
R v 0 1000
""")]
OUTGAIN = "(1+4*lin(boost))*lin(vol)"
