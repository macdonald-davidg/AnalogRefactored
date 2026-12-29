# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Balance Fuzz: Germanium, long sustain. A germanium fuzz: thick, long, and shaped by Balance and Timbre together.
three germanium transistors, a Darlington pair before the last one, with Balance setting the last one's voltage and Timbre. about 10 kOhm). gains 75, 75, 105; leakage 0.05, 0.05, 0.2 mA;
"""
NAME, ID, DOC = "Balance Fuzz", 0x12E, ""
from kit import *
PARTS = "R1 100k R2 470k R3 1k R4 10k R5 3k3 R6 15k R7 27k R8 10k C1 100n C2 100p C3 4.7u C4 4.7u C5 100n C6 1n PQ 50k PS 100k PB 10k PT 100k PV 100k HA 75 HB 105 LA 0.05 LB 0.2 RS 1k"
RAILS = {"VN": "-va"}
KNOBS = [F("Level", "vol", 50, 20), F("Timbre", "timbre"), F("Balance", "bal"), F("Sustain", "sus", 70), F("Bias", "bias", 20), PK("In nF", "C1", 1e-3, 1, 470), PK("Emit uF", "C4", 1, .1, 47, .1), PK("Thin nF", "C6", 1e-3, .1, 47, .1), PK("Fat nF", "C5", 1e-3, 1, 470),
         PK("hFE 1-2", "HA", 1, 20, 300, 5), PK("hFE 3", "HB", 1, 20, 300, 5), PK("Leak 3 mA", "LB", 1, .02, .5, .02, (.06, .3)), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
KNOBS[11]["fmt"] = TWO
KNOBS[4]["test"] = (5, 60)
GAINKEY, OUT = "sus", 6
EASE = 1.5
STAGES = [dict(what="the whole pedal", out="w", net="""
R IN i RS
C i b C1
R b 0 R1
R VN b R2
C b c C2
R VN c R3+PQ*lin(bias)
R e 0 R4
Q c b e GPO HA LA
Q c e e2 GPO HA LA
R e2 0 R5
C e2 0 C4
C c x C3
R x b3 PS*(1-lin(sus))
R b3 0 PS*lin(sus)
D b3 0 GE
Q c3 b3 0 GP HB LB
R c3 y R6
R y z PB*(1-lin(bal))
R y 0 PB*lin(bal)
R z VN R7
C c3 t C5
C c3 u C6
R u 0 R8
R t v PT*(1-lin(timbre))
R v u PT*lin(timbre)
R v w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
