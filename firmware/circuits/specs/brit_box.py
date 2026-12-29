# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Brit Box: Crunch pedal with a tone stack. An amp-like crunch pedal with a full tone stack: rhythm and lead.
two op-amp stages sharing the Gain pot, LEDs to ground, then a full amplifier-style tone stack. Diodes 3 (LEDs) is the original;
"""
NAME, ID, DOC = "Brit Box", 0x123, ""
from kit import *
PARTS = """R1 1M R2 2k2 R3 10k R4 680k R5 1k R6 1k5 R7 680R R8 680R R9 100R R10 22k R11 1M C1 10n C2 100p C3 100n C4 68n C5 220p C6 220n C7 100n C8 220n C9 4n7 C10 10n C11 68n C12 470p
 PG 100k PB 10k PM 10k PT 10k PV 100k ND 3"""
KNOBS = [F("Gain", "gain"), F("Bass", "bass"), F("Mid", "mid"), F("Treble", "treble"), F("Level", "vol", 50, 20), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 470), PK("Gain nF", "C3", 1e-3, 1, 1000), PK("Link nF", "C4", 1e-3, 1, 1000),
         PK("Cut pF", "C5", 1e-6, 10, 3000, 10), PK("Clip ohm", "R5", 1e-3, 100, 20000, 100), PK("Treble nF", "C9", 1e-3, .5, 47, .1), PK("Bass nF", "C7", 1e-3, 5, 1000, 5), SUP(6)]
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
"""), dict(what="LEDs, tone stack, level", out="out", dc="VB", net="""
C IN x C6
R x d R5
DP d 0 $ND
C d t C9
R d a R6
C t h C10
R h n R9
R n q PM*(1-alog(mid))
R q 0 PM*alog(mid)
C a q C8
C a b C7
R b 0 R7
R a e R8
R e b PB*alog(bass)
R b 0 PB*(1-alog(bass))
C e 0 C11
R t w PT*(1-lin(treble))
R w e PT*lin(treble)
R w v PV*(1-lin(vol))
R v 0 PV*lin(vol)
R v out R10
C out 0 C12
R out 0 R11
""")]
