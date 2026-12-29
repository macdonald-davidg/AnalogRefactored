# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Halo Fuzz: Octave fuzz with a clean blend. A nasty octave fuzz with a Balance that keeps your clean guitar underneath.
octave fuzz with two controls, how much clean guitar (Balance) and Texture; the rectifier is a pair of Darlingtons on one shared resistor. D2, D5 and D6 are absent as in the original units. Darlingtons: two transistors
each, the first one ideal.
"""
NAME, ID, DOC = "Halo Fuzz", 0x16E, ""
from kit import *
PARTS = """R1 1M R2 1M R3 4k7 R4 2k2 R5 470k R6 4k7 R7 220R R8 8k2 R9 220k R10 220k R11 1k R12 470R R13 47k R14 47k R15 100k R16 15k R17 1k R18 10k C1 10n C2 4.7u C3 100u C4 22u C5 4.7u C6 4.7u C7 1u C8 1u C9 1u
 C10 1u PT 10k PO 10k PB 50k PV 50k H 300 HD 10000 ND 1 RS 1k"""
KNOBS = [F("Volume", "vol", 50, 20), F("Balance", "bal", 70), F("Texture", "tex"), F("Octave", "oct", 0), SW("Boost", "boost", 1, 1), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 470), PK("Drive uF", "C2", 1, .01, 10, .01), PK("hFE", "H", 1, 50, 900, 10),
         PK("Source k", "RS", 1, .1, 50, .1), SUP()]
KNOBS[7]["fmt"] = TWO
GAINKEY, OUT = "tex", 1.5
STAGES = [dict(what="whole fuzz", out="w", net="""
R IN i RS
C i b1 C1
R VA b1 R1
R b1 0 R2
QA VA b1 e1 N HD
R e1 0 R3
C e1 p C2
R p b R4
R c b R5
R VA c R6
R e 0 R7
C e 0 C3+C4
C c x C5
D x t $ND
D l x $ND
R t f PT*lin(tex)
R f l R8
C f b C6
R VA f R9
R f 0 R10
QA VA t s N HD
QA o l s N HD
R s 0 R12+PO*(1-lin(oct))
R VA o R11
C o q C7
C e1 r C8
R r 0 R14
R q 0 R13
R r w PB*lin(bal)
R w q PB*(1-lin(bal))
~R w 0 ifgt(boost,0.5,12.4,PV)
Q c b e N H
"""), dict(what="booster, Volume", out="v", net="""
C IN b C9
R VA b R15
R b 0 R16
Q c b e N H
R VA c R18
R e 0 R17
C c k C10*ifgt(boost,0.5,1,0)
R IN k ifgt(boost,0.5,10000000,0.01)
R k v PV*ifgt(boost,0.5,1-lin(vol),0)+0.001
R v 0 PV*ifgt(boost,0.5,lin(vol),1)
""")]
