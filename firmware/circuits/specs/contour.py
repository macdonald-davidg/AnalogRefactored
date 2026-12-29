# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Contour: High gain with a mid scoop. Tight bass, a lot of gain, and a Contour that scoops the mids. A 1990s alternative sound.
Diodes 1 (one silicon each way) taken as the original's;
"""
NAME, ID, DOC = "Contour", 0x131, ""
from kit import *
PARTS = """R1 1M R2 3k3 R3 9k1 R4 680k R5 10k R6 6k8 R7 1k R8 47k R9 220k R10 100R R11 33k R12 33k R13 100k R14 100k R15 1M
 C1 10n C2 100p C3 47n C4 68n C5 47p C6 100n C7 22n C8 220n C9 22n C10 220n C11 2n2 C12 100n C13 47n C14 1n C15 220n C16 1n C17 220n PG 100k PT 25k PB 100k PC 100k PV 100k ND 1"""
KNOBS = [F("Gain", "gain"), F("Bass", "bass"), F("Contour", "cont"), F("Treble", "treble"), F("Volume", "vol", 50, 20), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 470), PK("Gain nF", "C3", 1e-3, 1, 1000), PK("Link nF", "C4", 1e-3, 1, 1000),
         PK("Cut pF", "C5", 1e-6, 10, 3000, 10), PK("Treble nF", "C7", 1e-3, 1, 220), PK("Bass nF", "C9", 1e-3, 1, 470), PK("Fizz pF", "C16", 1e-6, 50, 5000, 50), SUP(6)]
OUT = 3.0
_o = "va/2 va/2-1.5"
STAGES = [dict(what="first stage", out="o", net=f"""
C IN p C1
R VB p R1
OS p m o {_o}
C m o C2
R m o PG*lin(gain)
R m k R2
C k 0 C3
"""), dict(what="second stage", out="o", dc="VB", net=f"""
R IN a PG*(1-lin(gain))
C a b C4
R b m R3
OS VB m o {_o}
R m o R4
C m o C5
"""), dict(what="diodes, bass and treble, recovery stage", out="o", dc="VB", net=f"""
C IN x C6
R x d R5
DP d VB $ND
C d t C7
R d b R6
R t p PT*(1-lin(treble))
R p s PT*lin(treble)
C b s C8
R s u PB*alog(bass)
C b u C9
R u VB R7
OS p m o {_o}
R m o R9
C m o C11
R m k R8
C k VB C10
"""), dict(what="Contour, output stage, volume", out="out", dc="VB", net=f"""
R IN a R10
R a b R11
R b c R12
C a c C14
C a k1 C12
C b k2 C13
R k1 VB PC*lin(cont)
R k2 VB PC*(1-lin(cont))
C c d C15
R d m R13
OS VB m o {_o}
R m o R14
C m o C16
R o w PV*(1-alog(vol))
R w VB PV*alog(vol)
C w out C17
R out 0 R15
""")]
