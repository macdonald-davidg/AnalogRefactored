# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Doom Sustain: Sustaining fuzz with more bass. A sustaining fuzz for doom: far more bass into the fuzz. High opens the top on the bass side of Tone, Lo input leaves more headroom, germanium squashes more.
input switch, silicon or lopsided germanium in the second clipper, and a High knob that gives the bass side of the tone control its top back. Input: 0 Hi (39 k), 1 Lo (390 k: less into the first stage). Clip 2: 0
silicon, 1 germanium, one against two.
"""
NAME, ID, DOC = "Doom Sustain", 0x1C9, ""
from kit import *
from fuzz_stages import base, gain, pot, load, last
PARTS = """R1 39k R2 390k R3 100k R4 470k R5 1k R6 10k R7 1k R8 6k2 R9 100k R10 470k R11 100R R12 10k R13 6k2 R14 100k R15 470k R16 100R R17 10k R18 470k R19 470k R20 100k R21 10k R22 2k2
 C1 1u C2 470p C3 470n C4 470n C5 470p C6 470n C7 470n C8 470p C9 470n C10 10n C11 22n C12 470n C13 1u PS 100k PH 25k PT 250k PV 100k ND 1 H 450"""
KNOBS = [F("Volume", "vol", 50, 20), F("Tone", "tone"), F("Fuzz", "fuzz", 60), F("High", "high"), SW("Input", "inp", 1), SW("Clip 2", "ge", 1), DK("Diodes 1", "ND"), PK("In nF", "C1", 1e-3, 1, 1000), PK("Link nF", "C3 C4 C7", 1e-3, 1, 1000),
         PK("Clip nF", "C6 C9", 1e-3, 1, 1000), PK("Smooth pF", "C2 C5 C8", 1e-6, 10, 5000, 10), PK("Emit ohm", "R11 R16", 1e-3, 10, 2000, 10), PK("Low nF", "C11", 1e-3, 1, 220), PK("High nF", "C10", 1e-3, .5, 100, .5), SUP()]
DX = ["2*GE"]
LET = "NA = ifgt(ge,0.5,2,1)\nNB = ifgt(ge,0.5,8,1)"
GAINKEY, OUT = "fuzz", 2.0
STAGES = [dict(what="booster, Fuzz", out="w", net=gain("C1", "ifgt(inp,0.5,R2,R1)", "R3", "R4", "C2", "R6", "R5", "H", out=pot("C3", "PS", "lin(fuzz)", "R7", "C4", base("R8", "R9", "R10", "C5", "R12", "R11", "H")))),
          dict(what="first clipper", out="c", net=gain("C4", "R8", "R9", "R10", "C5", "R12", "R11", "H", clip=("C6", "$ND"), out=load("C7", base("R13", "R14", "R15", "C8", "R17", "R16", "H")))),
          dict(what="second clipper", out="c", dc="va*0.5", net=gain("C7", "R13", "R14", "R15", "C8", "R17", "R16", "H", clip=("C9", "$NA", "$NB"), out="~C c q C10\n~R q 0 par(R18,PT)\n~R c l PH*(1-lin(high))\n~C l 0 C11\n~R l 0 PT\n")),
          dict(what="tone control with High, last stage", out="out", dc="va*0.5", net="C IN q C10\nR q 0 R18\nR IN l PH*(1-lin(high))\nC l 0 C11\nR q x PT*(1-lin(tone))\nR x l PT*lin(tone)\n" + last("C12", "R19", "R20", "R21", "R22", "C13", ("PV", "alog(vol)"), "H"))]
