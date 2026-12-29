# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Vocal Drive: Smooth, vocal overdrive. A smooth, vocal overdrive for singing leads. Voice sets how much low end is driven; lower is thicker.
op-amp drive whose feedback clips in MOSFETs with a Schottky or germanium diode in series. "1N34A": Voice is the resistor of the bass network, Tone a treble cut. The MOSFETs' gates are tied so that only their body diodes
ever conduct.
"""
NAME, ID, DOC = "Vocal Drive", 0x10B, ""
from kit import *
PARTS = "R1 470k R2 1k R3 1k R4 10k R5 1k C1 470n C2 100p C3 100n C4 3n3 C5 470n PG 500k PT 50k PV 10k PO 100k ND 8"
VERSIONS = {"Standard": "", "Germanium": "ND 9"}
KNOBS = [F("Volume", "vol", 50, 20), F("Gain", "gain"), F("Tone", "tone"), F("Voice", "voice"), PK("In nF", "C1", 1e-3, 1, 1000), PK("Voice nF", "C3", 1e-3, 1, 1000),
         PK("Cut pF", "C2", 1e-6, 10, 2000, 10), PK("Tone nF", "C4", 1e-3, .1, 47, .1), PK("Gain k", "PG", 1, 50, 2000, 10), PK("Voice k", "R3", 1, .1, 10, .1), DK("Diodes", "ND"), SUP()]
DX = ["2*BAT41+BODY", "BAT41+GE+BODY"]
GAINKEY, OUT = "gain", 3.4
STAGES = [dict(what="gain stage", out="o", net="""
C IN p C1
R p VB R1
OS p m o
R m v R3+PV*(1-lin(voice))
C v VB C3
C m o C2
D m o $ND
D o m BAT41+BODY
R m o par(PG*(1-alog(gain)),R2)+PG*alog(gain)
"""), dict(what="tone and volume", out="w", dc="VB", net="""
R IN t R4+PT*(1-lin(tone))
C t 0 C4
OA t f f
C f q C5
R q r R5
R r w PO*(1-alog(vol))
R w 0 PO*alog(vol)
""")]
