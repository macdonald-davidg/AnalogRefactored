# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""One Trans.: One-transistor distortion. One transistor and a few diodes. Round is warm and even; Open is brighter and opens like a cranked British amp; Heavy is thicker and louder. Load, Emitter and the two Diode knobs are the parts builders change.
One transistor, two sets of diodes: the textbook drive, in three voicings of our own. The transistor takes its bias from its own collector, the diodes to ground round what it gives. OUR OWN DESIGN, 2026-12-28: a common
emitter stage as every textbook has it; values worked out here for about 4.5 V at the collector. Round: gain of 30, silicon against silicon, Drive is a resistor in front. Open: lean lows, germanium, Drive opens the
emitter with a capacitor on the pot's wiper. Heavy: a large load, more bass, one silicon diode against two, the same Drive with a wider range. 2N3904 of gain 200, 2N5088 of 400 (typical).
"""
NAME, ID = "One Trans.", 0x1BE
from kit import *
PARTS = "R1 910k R2 150R R3 5k6 RX 0 C1 68n C2 150n C3 0 CX 0 CW 0 RP 0 RS 33k RG 2k PV 100k H 200 ND 2 NE 2"
DX = ["2*GE"]
VERSIONS = {"Round": "", "Open": "R1 680k R2 82R R3 3k9 C1 12n C2 100n CW 22u RP 1k5 RS 0 H 400 ND 3 NE 3", "Heavy": "R1 1M2 R2 180R R3 8k2 C1 150n C2 82n CW 47u RP 3k3 RS 0 H 400 NE 7"}
KNOBS = [F("Drive", "drive", 70), F("Volume", "vol", 70, 20), PK("In nF", "C1", 1e-3, .5, 5000, .5), PK("Load k", "R3", 1, 1, 47, .1), PK("Emitter R", "R2", 1e-3, 10, 2000, 10), PK("Bias k", "R1", 1, 200, 5000, 50, (1000, 4000)), PK("Out nF", "C2", 1e-3, .5, 1000, .5),
         PK("Dark nF", "C3", 1e-3, .1, 220, .1), PK("Source k", "RG", 1, .1, 200, .1), DK("Diode up", "ND"), DK("Diode down", "NE"), PK("hFE", "H", 1, 30, 800, 10), SUP()]
OUT, OS = 2.0, 1
STAGES = [dict(what="the transistor and the diodes", out="w", net="""
R IN i RG+RS*(1-lin(drive))
C i b C1
R b c R1
Q c b e N H
R VA c R3
R e x R2+0.002
C x 0 CX
R x y RX+0.002
R y z RP*(1-lin(drive))+0.002
C z 0 CW
R z 0 ifgt(CW,0,RP*lin(drive),0)+0.002
C c o C2
D o 0 $ND
D 0 o $NE
C o 0 C3
R o w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
