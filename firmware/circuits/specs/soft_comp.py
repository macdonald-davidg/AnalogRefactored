# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Soft Comp: One-FET compressor. The soft, chewy compressor of 1970s country rock and slinky rhythm parts: one JFET turns loud notes down and lets them bloom back. It lifts quiet playing a lot. More Squeeze starts earlier; Release sets how slowly it lets go.
a JFET as the lower half of a voltage divider, opened by the rectified output of the one op-amp behind it. The original has two trimmers inside: The WD reissue has a silicon diode (forum comparison; its other JFETs and
op-amp are not modelled). 2N5457: square law, cut-off -1.37 V, beta 1.125 mA/V^2 as in Sweet Drive. The second JFET only feeds a steady current to the bias trimmer: the module has its value worked out, the reference has the
transistor. Range of the trimmer: OUR CHOICE, 8 kOhm (hardly any compression) to 3.9 kOhm of its 10, where the JFET already conducts at rest.
"""
NAME, ID, SLOT = "Soft Comp", 0x1BD, "PRE"
from kit import *
PARTS = """R2 82k R3 470k R4 390k R5 2k4 R6 470k R8 470k R9 220k R10 10k R11 1k5 R12 100k C1 47n C2 2n2 C3 4u7 C4 47n C5 4u7 C6 4u7 C7 4u7 PB 10k PV 10k JB 1.125 JV -1.372 ND 2"""
VERSIONS = {"Early": "", "Later": "ND 1"}
RAILS = {"VS": "PB*(0.8-0.0041*squeeze)*(0-JV-(sqrt(1-4*JB*R5*JV)-1)/(2*JB*R5))/R5"}
KNOBS = [F("Volume", "vol", 50, 20), F("Squeeze", "squeeze", 60), PK("Attack k", "R11", 1, .1, 47, .1), PK("Release k", "R12", 1, 10, 1000, 10, (30, 1000)), PK("Input k", "R2", 1, 10, 500, 5), PK("Gain k", "R9", 1, 22, 1000, 1), PK("In nF", "C1", 1e-3, 1, 470),
         PK("Link nF", "C4", 1e-3, 1, 470), PK("Hold uF", "C7", 1, .2, 47, .1), PK("Linear nF", "C2", 1e-3, .1, 47, .1), PK("Cut-off V", "JV", -1, .6, 3, .1, (1, 2)), DK("Diode", "ND"), SUP(7)]
GAINKEY, OUT, SETTLE, OS = "squeeze", 3.0, 400, 0
CFTOL = 0.02          # V: worst setting 22 dB nearer to the exact solution than with the usual .05 (2026-12-25)
STAGES = [dict(what="JFET divider, op-amp, rectifier", out="w", net="""
C IN a C1
R a d R2
JN d g s JB JV
~R VS s PB*(0.8-0.0041*squeeze)
!JS VA s x JB JV
!R x s R5
!R s 0 PB*(0.8-0.0041*squeeze)
C s 0 C3
C d f C2
R f g R3
R g h R6
C d p C4
R VA p R4
R p 0 R8
OS p m o
R m o R9
R m k R10
C k 0 C5
C o q C6
R q r R11
D r h $ND
R h 0 R12
C h 0 C7
R q w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
