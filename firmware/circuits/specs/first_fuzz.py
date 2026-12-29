# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""First Fuzz: Early-1960s fuzz. In the manner of the earliest fuzz boxes: thin, brassy, dying away in splutters.
three germanium transistors on two small batteries; thin, brassy, dies away in splutters. "Satisfaction". part values, resting voltages and waveforms. PNP circuit, computed as NPN with the signal turned over. Volume pot
of 500 kOhm: OUR CHOICE, ten times the 56 kOhm in front of it.
"""
NAME, ID, VDROP = "First Fuzz", 0x1A5, 0
from kit import *
PARTS = "R14 100k R20 1M R19 10k R29 2k2 R30 22k R261 470k R26 1k5 R33 10k R35 10k R38 56k C15 10n C24 20u C31 20u C37 3n3 PA 50k PV 500k H1 70 L1 0.25 H2 70 L2 0.03 H3 70 L3 0.47 VH 3.1 CQ 30p"
RAILS = {"VL": "VH"}
KNOBS = [F("Attack", "fuzz", 80), F("Volume", "vol", 70, 20), PK("In k", "R14", 1, 1, 470), PK("Bias 2 k", "R26", 1, .5, 47, .1, (1, 15)), PK("Bias 3 k", "R35", 1, 1, 100, .5), PK("Out nF", "C37", 1e-3, .5, 220, .5), PK("hFE", "H1 H2 H3", 1, 20, 300, 5, (40, 150)), PK("Leak 1 uA", "L1", 1e-3, 10, 500, 10, (50, 250)),
         PK("Leak 2 uA", "L2", 1e-3, 10, 500, 10, (20, 150)), PK("Leak 3 uA", "L3", 1e-3, 10, 1000, 10, (200, 600)), PK("Battery V", "VH", 1, 1.5, 9, .1, (2, 6))]
GAINKEY, INGAIN, OUTGAIN, OUT, OS = "fuzz", "-1", "-1", 0.5, 1
STAGES = [dict(what="the whole pedal", out="w", net="""
R IN a R14
C a b C15
R b 0 R20
Q VL b e GNO H1 L1
R e 0 R19
C e b2 C24
R VL b2 R261
R b2 n R29
R n 0 par(R30,PA*lin(fuzz)+0.01)
Q c2 b2 0 GN H2 L2
C c2 b2 CQ
R VL c2 R26
C c2 b3 C31
R b3 0 R33
Q c3 b3 0 GN H3 L3
C c3 b3 CQ
R VL c3 R35
C c3 o C37
R o 0 R38
R o w PV*(1-alog(vol))+0.001
R w 0 PV*alog(vol)+0.001
""")]
