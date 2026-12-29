# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Wah: Inductor wah. The inductor wah everyone knows, modeled part by part. Linked to the expression pedal; the toe switch changes between wah and volume.
the inductor wah. Position 0 is the heel, 100 the toe; put it on the expression pedal. Q k is the resistor across the inductor (the "vocal" mod), Sweep nF the capacitor that sets the range. Transistors: gain 10000
(MPSA13), 800 (MPSA18): typical. Runs without oversampling: the circuit is nearly linear at guitar level.
"""
NAME, ID, SLOT = "Wah", 0x135, "WAH"
from kit import *
PARTS = "R1 1k R2 1M R3 2M2 R4 10k R5 68k R6 22k R7 390R R8 470k R9 33k R10 1k5 R11 470k R16 82k R18 1k R19 10k C1 220n C2 10n C3 10n C6 22p C7 10n C8 220n C11 4.7u L1 0.5 RL 100R PW1 100k H 800"
KIT_UNUSED = ("R1", "R3", "C6")
KNOBS = [F("Position", "pos"), F("Volume", "vol", 100, 20), PK("Q k", "R9", 1, 5, 470), PK("Sweep nF", "C7", 1e-3, 1, 100, .5), PK("Induct mH", "L1", 1e-3, 100, 2000, 10), PK("In k", "R5", 1, 5, 220), PK("Mid ohm", "R10", 1e-3, 100, 10000, 100),
         PK("Gain ohm", "R7", 1e-3, 50, 2000, 10), PK("Bass nF", "C2", 1e-3, 1, 220), SUP()]
OS, GAINKEY, OUT, SMALL = 0, "pos", 1.0, True
TURN = "pos"         # the pedal under the foot: 5 % for a block in which it moves instead of 13
STAGES = [dict(what="filter", out="w", net="""
~C IN b0 C3
~R b0 0 680
~OA b0 e e
!C IN b0 C3
!R VA b0 R2
!R b0 0 R3
!C b0 0 C6
!R VA c0 R1
!Q c0 b0 e0 N 10000
!R e0 0 R4
!R e0 e 0.001
R e a R5
C a b C2
R b t R10
QA c b f N H
R VA c R6
R f 0 R7
R c m R8
R m 0 R16
C m 0 C11
L m l L1
R l t RL
R m t R9
C c v C1
R v x PW1*(1-alog(100-pos))
R x 0 PW1*alog(100-pos)
C x y C8
R y c R11
QA c3 y g N H
R VA c3 R18
R g 0 R19
C g t C7
R v w 100*(1-lin(vol))
R w 0 100*lin(vol)+10
""")]
