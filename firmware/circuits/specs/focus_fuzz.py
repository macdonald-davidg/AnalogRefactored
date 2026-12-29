# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Focus Fuzz: Sustain with Focus and Mids. A sustaining fuzz you can shape: Pre drives it, Focus tightens the bass before the fuzz, Mids fills the scoop.
Focus up is tighter, Mids up is fuller.
"""
NAME, ID, DOC = "Focus Fuzz", 0x1CB, ""
from kit import *
from fuzz_stages import base, gain, pot, load, last, joined
PARTS = """R1 1M R2 470k R3 47k R4 10k R5 390R R6 10k R7 10k R8 100k R9 470k R10 12k R11 100R R12 1k R13 10k R14 100k R15 470k R16 12k R17 390R R18 10k R19 100k R20 470k R21 12k R22 390R R23 10k R24 56k R25 470k R26 100k R27 10k R28 2k7
 C1 100n C2 100n C3 100n C4 10n C5 1u C6 470p C7 100n C8 100n C9 470p C10 100n C11 100n C12 470p C13 100n C14 3n3 C15 47n C16 47n C17 100n C18 100n PP 100k PF 250k PS 100k PM 100k PT 250k PV 100k ND 1 H 450"""
KNOBS = [F("Volume", "vol", 50, 20), F("Tone", "tone"), F("Sustain", "sus", 60), F("Pre", "pre", 40), F("Focus", "focus", 30), F("Mids", "mids"), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 1000), PK("Clip nF", "C10 C13", 1e-3, 1, 1000),
         PK("Smooth pF", "C6 C9 C12", 1e-6, 10, 5000, 10), PK("Emit ohm", "R17 R22", 1e-3, 10, 2000, 10), PK("Low nF", "C16", 1e-3, 1, 220), PK("High nF", "C14", 1e-3, .5, 100, .5), SUP()]
GAINKEY, OUT = "sus", 2.0
_foc = "R {a} f R7\nC f b C4\nR f g PF*lin(focus)\nC g b C5\n"
STAGES = [dict(what="Pre, Focus, booster, Sustain", out="w", net="C IN b0 C1\nR IN 0 R1\nR VA b0 R2\nR b0 0 R3\nR VA c0 R4\nR e0 0 R5\nQ c0 b0 e0 N H\nC c0 t0 C2\nR t0 a0 PP*(1-alog(pre))\nR a0 0 PP*alog(pre)+R6\nC a0 a C3\n" + _foc.format(a="a") + "R b 0 R8\nR c b R9\nC c b C6\nR VA c R10\nR e 0 R11\nQ c b e N H\n" + pot("C7", "PS", "alog(sus)", "R12", "C8", base("R13", "R14", "R15", "C9", "R16", "R17", "H"))),
          dict(what="first clipper", out="c", net=gain("C8", "R13", "R14", "R15", "C9", "R16", "R17", "H", clip=("C10", "$ND"), out=load("C11", base("R18", "R19", "R20", "C12", "R21", "R22", "H")))),
          dict(what="second clipper", out="c", dc="va*0.5", net=gain("C11", "R18", "R19", "R20", "C12", "R21", "R22", "H", clip=("C13", "$ND"), out="~C c q C14\n~R c m PM*(1-alog(mids))\n~C m q C15\n~R q 0 par(R24,PT)\n~R c l R23\n~C l 0 C16\n~R l 0 PT\n")),
          dict(what="tone control with Mids, last stage", out="out", dc="va*0.5", net="C IN q C14\nR IN m PM*(1-alog(mids))\nC m q C15\nR q 0 R24\nR IN l R23\nC l 0 C16\nR q x PT*(1-lin(tone))\nR x l PT*lin(tone)\n" + last("C17", "R25", "R26", "R27", "R28", "C18", ("PV", "alog(vol)"), "H"))]
STAGES = [{**STAGES[1], **joined(STAGES[:2])[0]}, {**STAGES[3], **joined(STAGES[2:])[0]}]      # pairs solved together: one by one the harmonics were 1.6 dB off, now .7
