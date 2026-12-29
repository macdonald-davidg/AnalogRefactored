# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Clean Boost: One-knob booster. One knob, up to 26 dB, no color. For more level or to push the next pedal harder without changing its tone.
one op-amp, one knob, from no gain to 26 dB, flat. Clean until the op-amp meets its rails. The TL061 is ideal between its rails.
"""
NAME, ID, SLOT = "Clean Boost", 0x16C, "PRE"
from kit import *
PARTS = "R2 10M R3 1k R4 56k R6 2k7 R9 470R R10 10k C1 100n C2 47p C3 4.7u C5 15u PG 500k RS 1k"
KNOBS = [F("Gain", "gain"), PK("Range k", "R4", 1, 5, 500, 1), PK("Least k", "R6", 1, .3, 47, .1), PK("In nF", "C1", 1e-3, .1, 470, .1), PK("Bass uF", "C3", 1, .01, 47, .01), PK("Treble pF", "C2", 1e-6, 10, 5000, 10), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
KNOBS[4]["fmt"] = TWO
OUT = 1.0
STAGES = [dict(what="op-amp", out="out", net="""
R IN i RS
C i p0 C1
R p0 VB R2
R p0 p R3
OS p m o
R m o R4
C m o C2
R m k R6+PG*alog(100-gain)
C k 0 C3
C o q C5
R q out R9
R out 0 R10
""")]
