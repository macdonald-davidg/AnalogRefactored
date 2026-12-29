# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Hot Brit: Dense lead distortion. Dense, saturated lead sound with one Tone and a Presence.
Dr. Lead relative. LEDs (Diodes 3) taken as the original's. Its charge pump: turn Supply V to 17.
"""
NAME, ID, DOC = "Hot Brit", 0x124, ""
from kit import *
PARTS = "R1 1k R2 1M R3 1k R4 10k R5 1M R6 470R R7 1M C1 22n C2 1n C3 100p C4 220n C5 100n C6 100p C7 1u C8 22n C9 22n PD 100k PT 10k PP 25k PV 100k ND 3"
KNOBS = [F("Volume", "vol", 50, 20), F("Tone", "tone"), F("Gain", "gain"), F("Presence", "pres"), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 470), PK("Gain k", "R3", 1, .2, 22, .1), PK("Gain nF", "C4", 1e-3, 1, 1000),
         PK("Link nF", "C5", 1e-3, 1, 1000), PK("Cut pF", "C6", 1e-6, 10, 3000, 10), PK("Tone nF", "C8", 1e-3, 1, 220), SUP(6)]
GAINKEY, OUT = "gain", 0.3
_o = "va/2 va/2-1.5"
STAGES = [dict(what="first stage", out="o", net=f"""
C IN a C1
R a p R1
R VB p R2
C p 0 C2
OS p m o {_o}
C m o C3
R m o PD*lin(gain)
R m k R3
C k 0 C4
"""), dict(what="second stage", out="o", dc="VB", net=f"""
R IN a PD*(1-lin(gain))
C a b C5
R b m R4
OS VB m o {_o}
R m o R5
C m o C6
"""), dict(what="LEDs, tone, presence, volume", out="w", dc="VB", net="""
C IN x C7
R x d R6
DP d 0 $ND
R d t PT*alog(100-tone)
C t 0 C8
R t u PP*(1-lin(pres))
R u s PP*lin(pres)
C s 0 C9
R u w PV*(1-lin(vol))
R w 0 par(PV*lin(vol),R7)
""")]
