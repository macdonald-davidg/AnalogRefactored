# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Studio Pre: High-headroom preamp. The studio-clean booster of the 1980s: huge headroom, up to 40 dB, with active Bass and Treble. For a pristine lift or to shape the guitar before the amp.
the studio-clean booster of the 1980s: transistor and op-amp in one loop on a high supply, up to 40 dB of gain with Bass and Treble in the feedback. LM741 ideal between its rails.
"""
NAME, ID, SLOT, DOC = "Studio Pre", 0x171, "PRE", ""
from kit import *
PARTS = "R1 4k7 R2 6M8 R3 100k R4 220k R5 470R R6 4k7 R7 8k2 R8 220R R9 10k R10 100k R11 1M C1 47n C2 100p C3 1u C4 4.7u C5 4n7 C6 47n C7 22n C8 220n PT 50k PB 50k PL 50k H 500 VH 32"
RAILS = {"VB": "VH*R11/(R9+R10+R11)", "VS": "VH"}
KNOBS = [F("Level", "vol", 60, 20), F("Bass", "bass"), F("Treble", "treble"), PK("In nF", "C1", 1e-3, 1, 470), PK("Loop k", "R4", 1, 47, 1000, 1), PK("Bass nF", "C8", 1e-3, 10, 2200, 10), PK("Treble nF", "C6", 1e-3, 1, 470), PK("Smooth pF", "C2", 1e-6, 10, 5000, 10),
         PK("Supply V", "VH", 1, 9, 40, 1), PK("hFE", "H", 1, 50, 900, 10)]
OUT = 1.0
STAGES = [dict(what="transistor and op-amp, tone controls, Level", out="out", net="""
R IN a R1
C a b C1
R VB b R2
R VS c R3
OS VB c o VH/2 VH/2-1.5
C c o C2
R e o R4
C e j C3
C o q C4
C q t1 C5
R t1 j PT*(1-alog(100-treble))
R j t2 PT*alog(100-treble)
R t2 t3 R5
C t3 0 C6
R q b1 R6
C b1 b2 C7
R b1 b2 PB*(1-alog(100-bass))
R b2 0 PB*alog(100-bass)
C b2 0 C8
R b2 j R7
R q l R8
R l out PL*(1-alog(vol))
R out 0 PL*alog(vol)
Q c b e N H
""")]
