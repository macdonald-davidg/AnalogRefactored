# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Trafo Octave: Octave fuzz with a transformer. Octave-up fuzz with a transformer, as on late-1960s records. Neck pickup, high up the neck, tone rolled off: the octave sings.
three transistors, a small transformer and two diodes that rectify. The transformer (42TM022, driven on its 600 Ohm side) is ideal but for its magnetising inductance and winding resistance: 0.195 H and 45 Ohm, ratio
1.725 to 1, a dealer's measurement (electrokit.com; Trafo H turns it: bass). Mode:
"""
NAME, ID, DOC = "Trafo Octave", 0x16B, ""
from kit import *
PARTS = "R1 820k R2 180k R3 680k R4 220k R5 220R R6 22k R7 470R R8 1k R9 47k R10 1k2 C1 100n C2 150p C3 33u C4 1n C5 220u C6 100u C7 33u PD 1k PV 500k LM 0.195 RW 45R RS2 1k NR 0.8625 H 200 ND 2 RS 1k"
KNOBS = [F("Volume", "vol", 50, 20), F("Sustain", "sus"), SW("Mode", "mode", 2), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 1000), PK("Treble pF", "C2", 1e-6, 10, 5000, 10), PK("Cut nF", "C4", 1e-3, .1, 47, .1), PK("Bass uF", "C6", 1, 1, 470),
         PK("Trafo H", "LM", 1, .05, 10, .05), PK("hFE", "H", 1, 50, 900, 10), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
GAINKEY, OUT = "sus", 0.66
CTOL = 0.15          # as strict as before 2026-12-25: with the wider 0.3 quiet notes were off by a dB more
STAGES = [dict(what="three transistors into the transformer", out="t", net="""
R IN i RS
C i b C1
R VA q R2
C q 0 C3
R q b R1
R b 0 R3
C b 0 C2
R e k R8
R k c3 R9
C k j C6
R j 0 PD*alog(100-sus)
R c1 0 R4
R c1 y R5
C y 0 C4
R e2 0 R6
R VA c3 R10
R e3 0 R7
C e3 0 C5
C c3 z C7
R z t RW
L t 0 LM
Q c1 b e P H
QA VA c1 e2 N H
Q c3 e2 e3 N H
"""), dict(what="transformer halves, two diodes, Volume", out="out", net="""
OA IN f f
R f x (1-NR)*RS2/(NR*(1-NR))
R x 0 NR*RS2/(NR*(1-NR))
R f m RS2
R m y RS2*NR
OA 0 m y
R y z ifgt(mode,0.5,1000000,1)*RS2
D x w $ND
D z w $ND
R x w ifgt(mode,1.5,0.01,1000000)
R w out PV*(1-alog(vol))
R out 0 PV*alog(vol)
""")]
