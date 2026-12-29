# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Bass Fuzz: Giant fuzz made for bass. A giant bass fuzz made for bass, wild on guitar. Pinch starves it until it gates and splutters.
two-transistor bass fuzz with a very large bottom end and the Pinch bias control. Low: 0 the 100 uF output capacitor, 1 adds 68 nF to 33 nF, 2 33 nF alone.
"""
NAME, ID, DOC = "Bass Fuzz", 0x115, ""
NAME = "Bass Fuzz"
from kit import *
PARTS = "R5 56k R6 100k R7 2k2 R8 22k R9 10k R10 5k1 C3 220n C4 10n C5 100u C6 100u C7 10n C8 220n C9 33n C10 68n C11 100u PP 500k PF 5k PT 10k PV 10k H 200 RS 1k"
KNOBS = [F("Output", "vol", 50, 20), F("EQ", "tone"), F("Pinch", "pinch"), F("Wool", "wool"), SW("Low", "low", 2), PK("In nF", "C3", 1e-3, 1, 2200), PK("Shunt nF", "C4", 1e-3, .1, 100, .1),
         PK("Emit uF", "C5", 1, .1, 100, .1), PK("Treble nF", "C7", 1e-3, 1, 220), PK("Bass nF", "C8", 1e-3, 10, 2200, 10), PK("hFE", "H", 1, 50, 800, 10), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
GAINKEY, OS, OUT = "wool", 2, 1.4
STAGES = [dict(what="the whole pedal", out="out", net="""
R IN i RS
C i b C3
C b 0 C4
R b e2 R6+PP*(1-lin(pinch))
Q c b 0 N H
R VA c R5
Q c2 c e2 N H
R VA c2 R8
R e2 0 R7
C e2 g C5
R g 0 PF*alog(100-wool)
C c2 h C6
R h t R9
C c2 t C7
R h u R10
C u 0 C8
R t v PT*(1-lin(tone))
R v u PT*lin(tone)
C v x C9+ifgt(low,1.5,0,ifgt(low,0.5,C10,C11))
R x out PV*(1-lin(vol))
R out 0 PV*lin(vol)
""")]
