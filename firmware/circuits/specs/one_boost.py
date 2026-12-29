# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""One Boost: One-transistor booster. One transistor and a few parts: loud and slightly gritty. High lifts only the highs, Low the lows.
the one-transistor booster of 1969, a treble version of our own and the Mole (bass). compared 2026-12-28). all of the boost from 3 kHz up, 9 dB less at 600 Hz, 28 dB less at the lowest string. 2N5133 as a silicon
transistor of gain 200 (OUR CHOICE). RS is what drives it, 10 kOhm: a guitar's volume pot most of the way up; the Mole has its 27k and its pot in front, so its Boost sits before the transistor; it is made five times
louder than drawn, to be of use beside the others.
"""
NAME, ID, SLOT = "One Boost", 0x19F, "PRE"
from kit import *
PARTS = "R1 430k R2 43k R3 10k R4 390R C1 100n C2 100n CB 1p CC 1p PV 100k H 200 RS 10k MO 0 RL 1M OG 1"
VERSIONS = {"Full": "", "Treble": "C1 3n3 C2 10n", "Low": "C1 3u3 C2 3u3 CB 100n CC 100n MO 1 OG 5"}
KNOBS = [F("Boost", "vol", 70, 20), PK("In nF", "C1", 1e-3, .5, 5000, .5), PK("Out nF", "C2", 1e-3, .5, 5000, .5), PK("Emitter R", "R4", 1e-3, 10, 2000, 10), PK("Bias k", "R1", 1, 100, 1000, 10, (300, 700)), PK("Base nF", "CB", 1e-3, .1, 470, .1), PK("Dark nF", "CC", 1e-3, .1, 470, .1),
         PK("Source k", "RS", 1, .1, 200, .1), PK("hFE", "H", 1, 30, 800, 10), SUP()]
GAINKEY, OUT, OS, OUTGAIN = "vol", 0.3, 2, "OG"
STAGES = [dict(what="the transistor", out="w", net="""
R IN i RS
R i p ifgt(MO,0.5,27+10*(1-alog(vol)),0.001)
R p 0 ifgt(MO,0.5,10*alog(vol)+0.01,1500)
C p b C1
R VA b R1
R b 0 R2
C b 0 CB
Q c b e N H
R VA c R3
C VA c CC
R e 0 R4
C c v C2
R v w ifgt(MO,0.5,0.001,PV*(1-alog(vol))+0.001)
R w 0 ifgt(MO,0.5,RL,PV*alog(vol)+0.001)
""")]
