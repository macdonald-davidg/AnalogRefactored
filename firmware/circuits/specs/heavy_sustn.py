# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Heavy Sustn: Sustain, Bass and Treble. A sustaining fuzz with separate Bass and Treble instead of one Tone knob, and a hotter first stage: very heavy, but it can keep its mids.
left out, Smooth pF puts it in with the others. the JFET follower Q4 has gain 1 exactly.
"""
NAME, ID, DOC = "Heavy Sustn", 0x1CC, ""
from kit import *
from fuzz_stages import base, gain, load, last
PARTS = """R1 47k R2 100k R3 470k R4 130R R5 22k R6 1k R7 10k R8 470k R9 470k R10 130R R11 22k R12 10k R13 470k R14 470k R15 130R R16 22k R17 100k R18 2k2 R19 100k R20 2M R21 2M R23 470k R24 100k R25 22k R26 2k2
 C1 100n C2 0 C3 470n C4 100n C5 1n C6 100n C7 470p C8 100n C9 100n C10 470p C11 100n C12 470p C13 100n C14 470p C15 4n7 C16 470n C17 470n C18 100n PS 100k PB 500k PT 500k PV 100k ND 1 H 400 H2 200"""
KIT_UNUSED = ["R22"]
KNOBS = [F("Volume", "vol", 50, 20), F("Bass", "bass"), F("Treble", "treble"), F("Sustain", "sus", 50), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 1000), PK("Fat nF", "C3", 1e-3, 1, 2200), PK("Bright nF", "C5", 1e-3, .1, 47, .1), PK("Link nF", "C4 C6 C9", 1e-3, 1, 1000),
         PK("Clip nF", "C8 C11", 1e-3, 1, 1000), PK("Smooth pF", "C2 C7 C10", 1e-6, 10, 5000, 10), PK("Emit ohm", "R10 R15", 1e-3, 10, 2000, 10), PK("Bass nF", "C13", 1e-3, 5, 1000, 5), PK("Treb nF", "C15", 1e-3, .5, 100, .5), SUP()]
GAINKEY, OUT = "sus", 4.0
_eq = "R {i} u R17\nR u v PB*(1-alog(bass))\nC u v C12\nR v d PB*alog(bass)\nC v d C13\nR d 0 R18\nR v x R19\nC {i} p C14\nR p x PT*(1-lin(treble))\nR x r PT*lin(treble)\nC r 0 C15\n"
STAGES = [dict(what="booster, Sustain", out="w", net=gain("C1", "R1", "R2", "R3", "C2", "R5", "R4", "H", ce="C3", out="C c t C4\nR t w PS*(1-alog(sus))\nC t w C5\nR w 0 PS*alog(sus)+R6\n~C w z C6\n" + base("R7", "R8", "R9", "C7", "R11", "R10", "H"))),
          dict(what="first clipper", out="c", net=gain("C6", "R7", "R8", "R9", "C7", "R11", "R10", "H", clip=("C8", "$ND"), out=load("C9", base("R12", "R13", "R14", "C10", "R16", "R15", "H2")))),
          dict(what="second clipper", out="c", dc="va*0.5", net=gain("C9", "R12", "R13", "R14", "C10", "R16", "R15", "H2", clip=("C11", "$ND"), out="~R c 0 200\n~C c p C14\n~R p 0 60\n")),
          dict(what="Bass and Treble, follower, last stage", out="out", dc="va*0.5", net=_eq.format(i="IN") + "C x g C16\nR g 0 par(R20,R21)\nOA g s s\n" + last("C17", "R23", "R24", "R25", "R26", "C18", ("PV", "alog(vol)"), "H2", node="s"))]
