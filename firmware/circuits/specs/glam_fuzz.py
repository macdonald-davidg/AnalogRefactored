# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Glam Fuzz: 1970s style, one stage fewer. A 1970s sustaining fuzz with one clipping stage fewer: rawer, more open and less smooth. The Bass build is the dark one.
rawer, more open, quieter. Versions: the 1976 unit; the other values its notes give for many units; the B&M's first stage and tone capacitor; the Bass Fuzz with its larger capacitors.
"""
NAME, ID, DOC = "Glam Fuzz", 0x1CA, ""
from kit import *
from fuzz_stages import base, gain, pot, load, joined
PARTS = """R1 39k R2 100k R3 470k R4 100R R5 15k R7 1k R8 10k R9 100k R10 470k R11 100R R12 10k R13 10k R14 100k R15 470k R16 15k R17 100R R18 39k R19 39k
 C1 100n C2 470p C3 100n C4 100n C5 470p C6 100n C7 470p C8 100n C9 100n C10 3n3 C11 1n5 C12 10n PS 100k PT 100k PV 100k ND 1 H 220 RL 1M"""
KIT_UNUSED = ["R6"]
VERSIONS = {"1976": "", "Second": "R1 33k R8 8k2 R13 8k2 R18 33k R19 33k", "Third": "R5 10k C11 0", "Bass": "C1 220n C2 1n C3 220n C4 220n C5 1n C6 220n C7 1n C8 220n C9 220n"}
KNOBS = [F("Volume", "vol", 60, 20), F("Tone", "tone"), F("Fuzz", "fuzz", 70), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 1000), PK("Link nF", "C3 C4 C6", 1e-3, 1, 1000), PK("Clip nF", "C8", 1e-3, 1, 1000), PK("Smooth pF", "C2 C5 C7", 1e-6, 10, 5000, 10),
         PK("Load k", "R5", 1, 2, 47, 1), PK("Emit ohm", "R11 R17", 1e-3, 10, 2000, 10), PK("Low nF", "C12", 1e-3, 1, 220), PK("High nF", "C10", 1e-3, .5, 100, .5), PK("hFE", "H", 1, 50, 900, 10), SUP()]
GAINKEY, OUT = "fuzz", 6.0
STAGES = [dict(what="booster, Fuzz", out="w", net=gain("C1", "R1", "R2", "R3", "C2", "R5", "R4", "H", out=pot("C3", "PS", "alog(fuzz)", "R7", "C4", base("R8", "R9", "R10", "C5", "R12", "R11", "H")))),
          dict(what="second stage, no diodes", out="c", net=gain("C4", "R8", "R9", "R10", "C5", "R12", "R11", "H", out=load("C6", base("R13", "R14", "R15", "C7", "R16", "R17", "H")))),
          dict(what="clipper, tone control, Volume", out="out", dc="va*0.5", net=gain("C6", "R13", "R14", "R15", "C7", "R16", "R17", "H", clip=("C8", "$ND"), out="C c t C9\nC t q C10+C11\nR q 0 R18\nR t l R19\nC l 0 C12\nR q x PT*(1-lin(tone))\nR x l PT*lin(tone)\nR x out PV*(1-alog(vol))\nR out 0 par(PV*alog(vol),RL)\n"))]
STAGES = joined(STAGES)                     # stage by stage the second harmonic was 4 to 7 dB off where the stages load each other; a third dearer
