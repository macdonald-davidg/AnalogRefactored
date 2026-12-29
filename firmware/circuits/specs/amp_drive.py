# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Amp Drive: Big, open overdrive. Big, open and amp-like, between overdrive and distortion. HP gives more bite and lows, LP stays closer to the amp. Six builds.
op-amp stage into MOSFET clippers to the bias voltage, second stage with gain, one-knob tone control. The MOSFETs' body diodes do the clipping; from v1.4 on some have a germanium diode in series. HP/LP is the pedal's
switch. LED clippers (always there) only matter when Diode up/dn select something higher.
"""
NAME, ID, DOC = "Amp Drive", 0x122, ""
from kit import *
PARTS = "R1 10k R2 470k R3 18k R4 2k2 R5 10k R6 10k R7 150k R8 39k R9 33k R10 22k R11 1k C1 22n C2 220p C3 68n C4 1n C5 220p C6 100n C7 1u C8 47n PD 1M PT 10k PV 100k NU 8 ND 8"
DX = ["BODY"]
VERSIONS = {"Type 1": "", "Type 2": "C4 11n", "Type 3": "NU 7", "Type 4": "C3 101n C2 330p C5 330p PV 500k", "Type 5": "C3 101n C8 94n PD 500k PT 25k", "Type 6 Ge": "C8 23.5n NU 7 ND 7"}
KNOBS = [F("Volume", "vol", 50, 20), F("Drive", "drive"), F("Tone", "tone"), SW("HP / LP", "lp", 1), DK("Diode up", "NU"), DK("Diode dn", "ND"), PK("In nF", "C1", 1e-3, 1, 470), PK("Gain k", "R4", 1, .5, 47, .1), PK("Gain nF", "C3", 1e-3, 1, 1000),
         PK("Hi cut nF", "C4", 1e-3, .1, 100, .1), PK("Low 2 nF", "C6", 1e-3, 1, 1000), PK("Tone nF", "C8", 1e-3, 1, 470), SUP(6)]
GAINKEY, OUT = "drive", 0.3
_o = "va/2 va/2-1.5"
STAGES = [dict(what="first stage", out="o", net=f"""
C IN a C1
R a p R1
R VB p R2
OS p m o {_o}
C m o C2
R m o R3+PD*alog(drive)
R m k R4
C k 0 C3
"""), dict(what="clippers", out="x", dc="VB", net="""
R IN x R5
C x VB C4
D x VB $NU
D VB x $ND
"""), dict(what="second stage, tone, volume", out="w", dc="VB", net=f"""
OS IN m o {_o}
C m o C5
R m o R7
C m k C6
R k 0 R8
C o a C7
R a y par(R9,ifgt(lp,0.5,1000000,R10))
C y t C8
R t 0 PT*lin(tone)+R11
R y w PV*(1-lin(vol))
R w 0 PV*lin(vol)
""")]
KIT_UNUSED = ("R6",)
