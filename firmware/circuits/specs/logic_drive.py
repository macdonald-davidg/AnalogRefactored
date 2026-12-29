# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Logic Drive: Overdrive from logic chips. Two logic-chip inverters used as amplifiers. Open and sparkly when low, a woolly tweed amp on ten when high.
two CMOS inverters used as amplifiers. Boost: 0 100 kOhm as original, 1 10 MOhm || 2.2 MOhm, 2 10 MOhm. CD4049UBE: each inverter as two MOSFETs, square law; strengths 1.9 and 0.31 mA/V^2 from the data sheet's typical
output currents at 10 V (from general knowledge), threshold 1.5 V, output resistance 13 kOhm each for an open-loop gain near 30: OUR CHOICES. The supply behind R6 is the solution for both inverters at rest.
"""
NAME, ID, DOC = "Logic Drive", 0x120, ""
from kit import *
PARTS = "R1 100k R2 10M R3 2M2 R4 100k R5 1M R6 1k C1 68n C2 51p C3 33n C4 100p C5 10u PD 1M PV 10k BN 1.9 BP 0.31 VT 1.5 RO 13"
DOCNOT = {"C2": "51 pF in the drawing, 47 pF in the parts list"}
VERSIONS = {"Drive": "", "Fuzz": "R6 100R C1 100n C2 10p C3 47n C4 10p"}
_k = "(R6*BN/((1+sqrt(BN/BP))*(1+sqrt(BN/BP))))"
RAILS = {"VS": f"2*VT+(sqrt(1+8*{_k}*(va-2*VT))-1)/(4*{_k})"}
KNOBS = [F("Volume", "vol", 50, 20), F("Drive", "drive"), SW("Boost", "boost", 2), PK("In k", "R1", 1, 1, 470), PK("In nF", "C1", 1e-3, 1, 470), PK("Couple nF", "C3", 1e-3, 1, 470), PK("Cut 1 pF", "C2", 1e-6, 5, 1000, 5),
         PK("Cut 2 pF", "C4", 1e-6, 5, 1000, 5), PK("Feed 2 k", "R5", 1, 50, 5000, 50), PK("Sag k", "R6", 1, .1, 10, .1), SUP()]
GAINKEY, OUT = "drive", 0.65
_i = "JP o g VS BP VT\nJN o g 0 BN VT\nR o VS RO\nR o 0 RO\n"
STAGES = [dict(what="first inverter", out="o", net=f"""
R IN a R1
C a g C1
{_i}C g o C2
R g o par(R2,ifgt(boost,1.5,10000000,ifgt(boost,0.5,R3,R4)))+PD*lin(drive)
~C o h C3
~R h 0 200
"""), dict(what="second inverter, volume", out="w", dc="VS/2", net=f"""
C IN g C3
{_i}C g o C4
R g o R5
C o v C5
R v w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
