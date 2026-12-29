# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Percussive: Dynamic harmonic fuzz. Strange and dynamic: more harmonics than fuzz, loud, and very sensitive to touch. Biting has more edge.
a germanium PNP and a silicon NPN joined at their emitters, asymmetric germanium clippers. The two transistors' loop makes its bias very sensitive: the module's single precision places it within some percent, more error
than in the other pedals but far less than between two real units.
"""
NAME, ID, DOC = "Percussive", 0x129, ""
from kit import *
PARTS = "R1 220k R2 20k R3 750k R4 91k R5 4k7 C1 100p C2 47n C3 47u C4 1u C5 1n C6 100n PH 100k PV 50k H1 40 LK 0.05 H2 200"
VERSIONS = {"Stock": "", "Biting": "R1 51k R2 91k R3 3M9 C4 2.2u C5 1n5"}
DOCNOT = {k: "the parts list has the values of the other version, the drawing the stock ones" for k in "R1 R2 R3 C4 C5".split()}
KNOBS = [F("Balance", "bal", 50, 20), F("Harmonics", "harm", 50, 20), PK("In nF", "C2", 1e-3, 1, 470), PK("Bias 1 k", "R1", 1, 20, 1000, 10), PK("Tail k", "R2", 1, 5, 220), PK("Bias 2 k", "R3", 1, 100, 5000, 50), PK("Load k", "R4", 1, 10, 470, 5),
         PK("Clip k", "R5", 1, .1, 47, .1), PK("Cut nF", "C5", 1e-3, .1, 47, .1), PK("hFE Ge", "H1", 1, 15, 250, 5), PK("hFE Si", "H2", 1, 50, 600, 10), SUP()]
GAINKEY, OUT = "harm", 4.0
EASE = 1.5
STAGES = [dict(what="the whole pedal", out="w", net="""
R IN a PH*(1-alog(harm))
R a 0 PH*alog(harm)
C a 0 C1
C a b C2
R b k R1
Q k b e GP H1 LK
R k 0 R2
C e 0 C3
Q c b2 e N H2
R VA c R4
R c b2 R3
C b2 k C4
C k 0 C5
C c d C6
D 0 d GE
R d q R5
D q 0 GE
R d w PV*(1-alog(bal))
R w 0 PV*alog(bal)
""")]
