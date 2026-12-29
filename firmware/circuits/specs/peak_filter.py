# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Peak Filter: Parked resonant filter. A resonant peak you park anywhere from 115 Hz to 1.1 kHz: a vocal, half-open wah lead sound. Put a drive behind it. High Gain is loud: turn Volume down.
a state-variable band-pass that can be tuned anywhere from about 115 Hz to 1.1 kHz, made as sharp as wanted and boosted up to 34 dB: the parked-filter lead sound. 5: Sharp is the Bandwidth pot: up is a narrower peak. No
clipping parts: the last op-amp overloads by itself. In the PRE block, so that a drive can follow it. 2N5458 with 0.5 mA/V^2 and -3.5 V; op-amps ideal between their rails.
"""
NAME, ID, DOC, SLOT = "Peak Filter", 0x1CD, "", "PRE"
from kit import *
PARTS = """R1 1k R2 10M R3 22k R4 22k R5 27k R6 5k1 R7 10k R8 20k R9 510R R10 100k R11 2k2 R12 1k R13 1k C1 2n2 C2 1u C3 47n C4 10u C5 47n C6 10u C7 10u C8 10u C9 100n PB 5k PF 50k PG 50k PV 50k JB 0.5 JV -3.5 RL 1M"""
KNOBS = [F("Freq", "freq", 60), F("Sharp", "sharp", 60), F("Gain", "gain", 60), F("Volume", "vol", 70, 20), PK("In nF", "C1", 1e-3, .1, 47, .1), PK("Range nF", "C3 C5", 1e-3, 5, 470), PK("Wide k", "R5", 1, 1, 100), PK("Narrow k", "R6", 1, 1, 100), PK("Bass uF", "C8", 1, .1, 47, .1), SUP()]
GAINKEY, OUT = "gain", 3.0
STAGES = [dict(what="JFET follower, state-variable filter", out="y", net="""
R IN a R1
C a g C1
R g 0 R2
JN VA g s JB JV
R s 0 R3
R s d R4
C d m C2
OS VB m y
C m y C3
R m y R5
R m w R6
R y w PB*lin(sharp)
R w k PB*(1-lin(sharp))
C k 0 C4
R y n R7
OS VB n q
C n q C5
R q r R8
OS VB r v
R r f PF*alog(freq)+R9
C f z C6
C v z C7
R z 0 R10
R v m R11
"""), dict(what="Gain, Volume", out="out", dc="VB", net="""
OS IN m o
R m o PG*alog(gain)
R m k R12
C k 0 C8
R o p R13
C p q C9
R q out PV*(1-alog(vol))
R out 0 par(PV*alog(vol),RL)
""")]
