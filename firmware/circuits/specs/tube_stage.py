# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Tube Stage: Tube stage behind an op-amp. A tube on low voltage behind an op-amp. Thick, long, singing leads with a wide tone control.
an op-amp that overdrives a real 12AX7 on some 33 volts. Amp-like, thick, loved for singing leads. The tube at so low a voltage: a square law with both regions, driven by 0.458 x grid + plate / 100.8 - 0.018 V, beta 5.38
mA/V^2, fitted to N. Koren's 12AX7 formula between 2 and 26 V (0.03 mA rms off); the grid conducts from about 0 V (OUR CHOICE), which clips half the wave and is a good part of the sound. All voltages count from the
negative supply. Supply V is the whole of both supplies. Bias k is the tube's grid resistor, as the later pedals' Bias knob.
"""
NAME, ID, VDROP = "Tube Stage", 0x1A4, 0
from kit import *
PARTS = """R1 10k R2 1M R4 1k5 R6 10k R7 10k R8 68k R9 10k R10 10k R11 68k R12 22k R14 220k R16 2k2 C1 33n C2 47p C4 4.7u C5 120p C6 10n C7 47n C8 330p C9 100n C10 47n C11 47n PD 500k PH 500k PL 100k PV 100k VH 33 TB 5.38 TV 0.0185"""
RAILS = {"VP": "VH", "VM": "VH/2"}
KNOBS = [F("Level", "vol", 50, 20), F("Hi", "hi"), F("Lo", "lo"), F("Drive", "drive"), PK("Bias k", "R7", 1, 1, 100, .5, (4, 40)), PK("In nF", "C1", 1e-3, 1, 470), PK("Tube nF", "C6", 1e-3, .5, 220, .5), PK("Smooth pF", "C5", 1e-6, 10, 2000, 10), PK("Gain ohm", "R4", 1e-3, 100, 10000, 100),
         PK("Plate 1 k", "R8", 1, 10, 330, 1), PK("Plate 2 k", "R11", 1, 10, 330, 1), PK("Supply V", "VH", 1, 15, 60, 1)]
GAINKEY, OUT, OS = "drive", 0.8, 1
STAGES = [dict(what="buffer and gain op-amp", out="o", net="""
R IN a R1
C a n C1
R n VM R2
C n VM C2
OA n f f
C f b C4
R b i R4
R i o PD*alog(drive)+0.05
C i o C5
OS VM i o VH/2 VH/2-1.5
"""), dict(what="first half of the tube", out="a", dc="VH/2", net="""
C IN p C6
R p g R6
R g 0 R7
D g 0 GRID
OA g f f
R f m 21.8
R a m 1008
R m 0 18.8
JN a m 0 TB TV
R VP a R8
~C a q C7
~R q g2 R9
~R g2 0 R10
~DI g2 0 GRID
"""), dict(what="second half of the tube, tone controls, Level", out="w", dc="VH*0.6", net="""
C IN p C7
R p g R9
R g 0 R10
D g 0 GRID
OA g f f
R f m 21.8
R a m 1008
R m 0 18.8
JN a m 0 TB TV
R VP a R11
C a h C8
R h t PH*(1-lin(hi))+0.05
R t j PH*lin(hi)+0.05
R t j R14
R a n R12
C n j C9
C n k C10
R j k PL*lin(lo)+0.05
C k 0 C11
R k 0 R16
R t w PV*(1-alog(vol))
R w 0 PV*alog(vol)+0.001
""")]
