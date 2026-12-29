# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""True Drive: Keeps the amp's own sound. The amp's own sound, only more of it, with Presence for bite. The Squeezed mode compresses sooner.
one op-amp that overloads against its rails with a feedback path after a resistor, and the Presence blend. Mode 1 is Bluesberry: a 2.7 V zener lowers the point where the transistor holds the output, taken here as a lower
upper rail (supply - 2.1 V instead of - 1.5 V), and the bias moves with it.
"""
NAME, ID, DOC = "True Drive", 0x11D, ""
from kit import *
PARTS = "R1 1M R2 10k R3 100k R4 220R R5 10k R6 10k R7 1k R8 1k C1 10n C2 10u C4 0 C6 22n C7 82n C8 47n C9 100n PG 50k PP 50k PL 50k"
VERSIONS = {"Open": "", "Modified": "R4 2k2 C2 100n C4 220p C7 39n"}
RAILS = {"VB": "va*0.5495", "VX": "(va-2.7)*0.6262"}
KNOBS = [F("Level", "vol", 50, 20), F("Presence", "pres"), F("Drive", "drive"), SW("Mode", "mode", 1), SW("XLF", "xlf", 1), PK("In nF", "C1", 1e-3, 1, 470), PK("Gain ohm", "R4", 1e-3, 50, 10000, 50),
         PK("Low uF", "C2", 1, .01, 22, .01, (.05, 22)), PK("Cut pF", "C4", 1e-6, 10, 2000, 10), PK("Presnc nF", "C7", 1e-3, 1, 470), PK("Smooth nF", "C6", 1e-3, 1, 220), SUP(6)]
KNOBS[7]["fmt"] = TWO
GAINKEY, OUT = "drive", 1.4
LET = "mid = va/2-ifgt(mode,0.5,0.3,0)\nsw = va/2-1.5-ifgt(mode,0.5,0.3,0)"
STAGES = [dict(what="the whole pedal", out="out", net="""
C IN a C1
R b0 a R1
R b1 b0 0.001
R b1 VB ifgt(mode,0.5,1000000,0.001)
R b1 VX ifgt(mode,0.5,0.001,1000000)
R a p R2
OS p m o mid sw
R m j R3
C m j C4
R o j R5
C m k C2
R k 0 R4+PG*alog(100-drive)
C j n C7
R n 0 R7
R o q R6
C q 0 C6
R q w PP*(1-lin(pres))
R w j PP*lin(pres)
C w x C8+ifgt(xlf,0.5,C9,0)
R x y PL*(1-alog(vol))
R y 0 PL*alog(vol)
R y out R8
R out 0 1000
""")]
