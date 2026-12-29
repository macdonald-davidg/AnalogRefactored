# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Light Drive: Clear low-gain overdrive. Clear, airy low-gain drive with hardly any mid hump. For players who want their rig to bloom a little.
transparent op-amp overdrive with three diodes one way and two the other, two bass networks and a treble shunt for a tone control. OPA2134: swings to 1 V from its rails.
"""
NAME, ID, DOC = "Light Drive", 0x12A, ""
from kit import *
PARTS = "R1 430k R2 5k6 R3 3k3 R4 12k R5 5k6 R6 4k7 R7 3k9 R8 3k3 R9 4k7 R10 5k6 C1 47n C2 100p C3 470n C4 47n C5 10n C6 1u C7 220n PD 500k PT 10k PV 100k NU 8 ND 6"
DX = ["3*SI"]
RAILS = {"VB": "va*R10/(R9+R10)"}
KNOBS = [F("Loudness", "vol", 50, 20), F("Drive", "drive"), F("Freq", "tone"), DK("Diode up", "NU"), DK("Diode dn", "ND"), PK("In nF", "C1", 1e-3, 1, 470), PK("Gain k", "R3", 1, .5, 47, .1), PK("Mid nF", "C4", 1e-3, 1, 470),
         PK("Bass nF", "C3", 1e-3, 10, 2200, 10), PK("Cut pF", "C2", 1e-6, 10, 2000, 10), PK("Smooth nF", "C5", 1e-3, 1, 100), PK("Tone nF", "C7", 1e-3, 5, 1000, 5), SUP()]
GAINKEY, OUT = "drive", 2.8
_o = "va/2 va/2-1"
STAGES = [dict(what="clipping stage", out="o", net=f"""
C IN p C1
R VB p R1
OS p m o {_o}
C m o C2
D m o $NU
D o m $ND
R m o R2+PD*alog(drive)
R m n R3
C n 0 C4
R n h R4
C h 0 C3
"""), dict(what="second stage, tone, volume", out="w", dc="VB", net=f"""
R IN p R5
C p 0 C5
OS p m o {_o}
R m o R6
R m VB R7
C o a C6
R a t R8
R t s PT*alog(tone)
C s 0 C7
R t w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
