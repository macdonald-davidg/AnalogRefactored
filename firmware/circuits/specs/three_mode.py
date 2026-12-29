# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Three Mode: Overdrive, three modes. An open overdrive with three modes: Vintage, flat mids, and Comp-cut, which removes the clipping for a clear, loud boost.
Mode: 0 Vintage, 1 Flat Mids (feedback from the tone stage's output into the drive network), 2 Comp Cut (no diodes). As in the FD1, Comp Cut does not flatten the mids. The Tone pot is taken as linear (the pedal's has an
S-shaped law). The MOSFETs' gates are tied so that only their body diodes conduct, in series with germanium diodes.
"""
NAME, ID, DOC = "Three Mode", 0x10E, ""
from kit import *
PARTS = """R1 1k R2 510k R3 10k R4 10k R5 18k R6 4k7 R7 1k R8 10k R9 220R R10 1k R11 150k R12 1k R13 510k R14 10k R15 100R R16 10k
 C2 22n C3 1u C4 47p C5 68n C6 220n C7 220n C8 10n C9 1u C10 100n C11 1u C12 10u PD 500k PT 20k PV 100k NU 1 ND 8"""
DX = ["N4007"]
VERSIONS = {"First": "", "MOSFET": "NU 7 ND 7", "LED": "NU 3 ND 3"}
KNOBS = [F("Volume", "vol", 50, 20), F("Tone", "tone"), F("Drive", "drive"), SW("Mode", "mode", 2), DK("Diode up", "NU"), DK("Diode dn", "ND"), PK("Gain k", "R6", 1, .5, 47, .1),
         PK("Gain nF", "C5", 1e-3, 1, 1000), PK("Cut pF", "C4", 1e-6, 10, 2000, 10), PK("Drive k", "PD", 1, 50, 2000, 10), PK("Tone nF", "C6 C7", 1e-3, 10, 1000, 10), PK("Mids k", "R11", 1, 10, 1000, 10), SUP()]
GAINKEY, OUT = "drive", 4.5
LET = "on = ifgt(mode,1.5,1e30,1)"
STAGES = [dict(what="buffer, clipping stage, tone stage", out="o2", net="""
C IN a C2
R a b R1
R b VB R2
QA VA b e N 400
R e 0 R3
C e p C3
R p VB R4
OS p m o
C m o C4
C m g C5
R g VB R6
R m y R5
R y o PD*alog(drive)
C y z C8*ifgt(abs(mode-1),0.5,0,1)
R z o2 R11
D m o $NU/on
D o m $ND/on
R o p2 R7
C p2 0 C6
R p2 VB R8
R p2 w PT*lin(tone)
R w m2 PT*(1-lin(tone))
R w h R9
C h 0 C7
R m2 o2 R10
OA p2 m2 o2
"""), dict(what="volume and output buffer", out="out", dc="VB", net="""
C IN a C9
R a b R12
R b w PV*(1-alog(vol))
R w VB PV*alog(vol)
C w g C10
R g VB R13
~OA g e e
!Q VA g e N 400
R e 0 R14
R e q R15
C q out C11+C12
R out 0 R16
""")]
