# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Clear Drive: Transparent overdrive. The transparent overdrive: Bass works before the clipping, Treble after it, both as cuts, so your guitar and amp stay what they are. Sweeter is the softer version.
transparent overdrive with bass cut before and treble cut after the clipping. Clip: 0 two silicon diodes each way, 1 one each way, 2 one and two (asymmetric). Bass and Treble are cuts in the pedal; here up = more.
"""
NAME, ID, DOC = "Clear Drive", 0x121, ""
from kit import *
PARTS = "R1 510k R2 3k3 R3 3k3 R5 1k R6 10k R7 10k R8 18k R9 8k2 R10 10k C1 39n C2 47p C3 100p C4 39n C5 1u C6 10n C7 2n2 C8 1u PG 1M PB 50k PT 50k PV 25k"
VERSIONS = {"Standard": "", "Sweeter": "R1 1M R2 33k R5 1k2 R6 3k3 R7 3k3 R8 0 R9 9k1 R10 7k5 C1 47n C2 22p C3 47p C4 33n C6 47n C7 150p PG 500k PT 10k PV 10k"}
DOCNOT = {"R3": "9.1 kOhm beside the bass trimmer; 3.3 kOhm is the document's value without it (the original)"}
RAILS = {"VB": "va*R10/(R9+R10)"}
KNOBS = [F("Volume", "vol", 50, 20), F("Bass", "bass"), F("Treble", "treble"), F("Gain", "gain"), SW("Clip", "clip", 2), PK("In nF", "C1", 1e-3, 1, 470), PK("Gain k", "R3", 1, .5, 47, .1), PK("Mid nF", "C4", 1e-3, 1, 470),
         PK("Cut pF", "C3", 1e-6, 10, 2000, 10), PK("Treble nF", "C6", 1e-3, 1, 220), PK("Smooth nF", "C7", 1e-3, .1, 47, .1), SUP()]
GAINKEY, OUT = "gain", 0.85
LET = "up = ifgt(clip,0.5,1,6)\ndn = ifgt(abs(clip-1),0.5,6,1)"
STAGES = [dict(what="clipping stage", out="o", net="""
C IN p C1
R p VB R1
OS p m o
C m o C3
D m o $up
D o m $dn
R m o par(PG*(1-alog(gain)),R2)+PG*alog(gain)
R m b R3
C b VB C4
R b h PB*alog(100-bass)
C h VB C5
"""), dict(what="treble cut, second stage, volume", out="w", dc="VB", net="""
R IN p R5+PT*(1-lin(treble))
C p 0 C6
OS p m o
C m o C7
R m o R6
R m VB R7
C o a C8
R a w PV*(1-alog(vol))
R a w R8
R w 0 PV*alog(vol)
""")]
KIT_UNUSED = ("C2",)
