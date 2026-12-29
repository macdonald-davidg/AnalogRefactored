# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Flat Sustain: Sustain without mid scoop. Sustaining fuzz with a plain treble cut in place of the scoop, so the mids stay and leads cut through. The Raw builds have much less gain.
the two class-A buffers in front are left out (gain 1, nothing audible lost; their input capacitors are far below the guitar); BAT81S as BAT41; transistors of gain 500.
"""
NAME, ID, DOC = "Flat Sustain", 0x1C8, ""
from kit import *
from fuzz_stages import base, gain, pot, load, last
PARTS = """R15 39k R16 100k R17 470k R18 15k R19 100R R20 100R R21 8k2 R22 100k R23 470k R24 15k R25 100R R26 8k2 R27 100k R28 470k R29 15k R30 100R R31 100k R32 390k R33 100k R34 10k R35 2k2 R36 1k2 R37 39k
 C8 47n C9 470p C10 47n C11 47n C12 470p C13 220n C14 2.2u C15 470p C16 220n C17 2.2u C18 10n C19 220n C20 0 C21 22u C26 10n PS 100k PT 25k PV 10k ND 1 NE 1 H 500"""
KIT_UNUSED = "R1 R2 R3 R4 R5 R6 R7 R8 R9 R10 R11 R12 R13 R14 R38 R39 R40 R41 R42 C1 C2 C3 C4 C5 C6 C7 C22 C23 C24 C25".split()
VERSIONS = {"Long": "", "Raw 1": "R19 680R R20 1k R25 680R R34 8k2 R36 620R C14 4.7u C20 22u C26 0 PS 50k ND 2 NE 2", "Raw 2": "R20 2k R26 3k3 R36 1k8 C9 100p C14 220n C20 22u C26 0 ND 2 NE 8"}
DX = ["BAT41"]
KNOBS = [F("Volume", "vol", 50, 20), F("Tone", "tone"), F("Sustain", "sus", 60), DK("Diodes 1", "ND"), DK("Diodes 2", "NE"), PK("In nF", "C8", 1e-3, 1, 1000), PK("Link nF", "C11", 1e-3, 1, 1000), PK("Clip nF", "C13 C16", 1e-3, 1, 1000),
         PK("Smooth pF", "C9 C12 C15", 1e-6, 10, 5000, 10), PK("Emit ohm", "R25 R30", 1e-3, 10, 2000, 10), PK("Tone nF", "C18", 1e-3, 1, 220), PK("Fat ohm", "R36", 1e-3, 100, 10000, 100), SUP()]
LET = "RA = ifgt(abs(ND-2),0.5,ifgt(abs(ND-8),0.5,10000,34),84)\nRE = ifgt(abs(NE-2),0.5,ifgt(abs(NE-8),0.5,10000,34),84)"          # what a resting pair of diodes lets through
GAINKEY, OUT = "sus", 2.0
STAGES = [dict(what="booster, Sustain", out="w", net=gain("C8", "R15", "R16", "R17", "C9", "R18", "R19", "H", out=pot("C10", "PS", "alog(sus)", "R20", "C11", base("R21", "R22", "par(R23,RA)", "C12", "R24", "R25", "H")))),
          dict(what="first clipper", out="c", net=gain("C11", "R21", "R22", "R23", "C12", "R24", "R25", "H", clip=("C13", "$ND"), out=load("C14", base("R26", "R27", "par(R28,RE)", "C15", "R29", "R30", "H")))),
          dict(what="second clipper", out="c", dc="va*0.5", net=gain("C14", "R26", "R27", "R28", "C15", "R29", "R30", "H", clip=("C16", "$NE"), out="~C c z C17\n~R z 0 par(R31,60)\n~R z y PT\n~C y 0 C18\n")),
          dict(what="treble cut, last stage", out="out", dc="va*0.5", net="C IN t C17\nR t 0 R31\nR t x PT*(1-lin(tone))\nR x y PT*lin(tone)\nC y 0 C18\n" + last("C19", "R32", "R33", "R34", "R35", "C21", ("PV", "alog(vol)"), "H", ce="C e k C20+C26\nR k 0 R36\nR o 0 R37\n"))]
