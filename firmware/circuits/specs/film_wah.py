# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Film Wah: Thick, low wah. A wah an octave below the usual one, thick and low, for soul and film scores. Our own design.
A slow, thick wah of our own: it lies an octave below the usual one, keeps the lows of the guitar and is broad enough not to quack. Mode 0 wah, 1 volume: the filter rests and the pedal turns the level. Wanted: the peak
from about 190 to 1070 Hz, 12 to 15 dB of it, broad, the lowest string no more than 8 dB down; found by trying values: a coil of 820 mH damped by 15k, 27 nF for the sweep, 33 nF and 33k at the input, 270 ohm under the
first transistor for what the damping takes away. In Mode 1 the filter's top is tied to ground through 100 ohm. Transistors of gain 400; 150 ohm in the coil.
"""
NAME, ID, SLOT = "Film Wah", 0x1DF, "WAH"
from kit import *
PARTS = "R1 33k R2 1k5 R3 470R R4 15k R5 330k R6 15k R7 100k R8 330k R9 10k RC 1k C1 33n C2 10u C3 220n C4 39n C5 220n L1 0.82 RL 150R PW1 100k H 400"
KNOBS = [F("Position", "pos"), SW("Mode", "mode", 1), F("Volume", "vol", 60, 20), PK("Q k", "R6", 1, 5, 470), PK("Sweep nF", "C4", 1e-3, 1, 100, .5), PK("Induct mH", "L1", 1e-3, 100, 2000, 10), PK("In k", "R1", 1, 5, 220), PK("Mid ohm", "R2", 1e-3, 100, 10000, 100),
         PK("Gain ohm", "R3", 1e-3, 50, 2000, 10), PK("Bass nF", "C1", 1e-3, 1, 470), SUP()]
OS, GAINKEY, OUT, SMALL = 0, "pos", 1.8, True
TURN = "pos"
STAGES = [dict(what="wah", out="v", net="""
R IN a R1
C a b C1
R b t R2
QA c b f N H
R VA c R4
R f 0 R3
R c m R5
R m 0 R7
C m 0 C2
L m l L1
R l t RL
R m t ifgt(mode,0.5,0.1,R6)
C c x C5
R x w PW1*(1-alog(100-pos))
R w 0 PW1*alog(100-pos)
C w y C3
R c y R8
QA c3 y g N H
R VA c3 RC
R g 0 R9
C g t ifgt(mode,0.5,0.000001,C4)
C c v C5
R v 0 1000
""")]
OUTGAIN = "lin(vol)*ifgt(mode,0.5,lin(pos),1)"
