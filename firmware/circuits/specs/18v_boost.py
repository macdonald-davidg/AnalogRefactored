# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""18V Boost: Loud booster on 18 volts. A louder relative of 70s Drive on 18 volts. Clean it is a gorgeous preamp; turned up, a wide fuzz-like overdrive.
the same three transistors on 18 V, two production versions. The supply is twice the battery less the pump's diodes. Transistors as 2N5088, gain 400 (our choice).
"""
NAME, ID, DOC = "18V Boost", 0x12F, ""

from kit import *
PARTS = """R1 120k R2 150k R3 4k7 R4 1k8 R5 470R R6 1k2 R7 12k R8 4k7 R9 4k7 R10 39k R11 5k6 R12 180k R13 33k R14 3k9 R15 1k C1 220n C2 22u C3 220p C4 10u C5 22u C6 100n C7 10n C8 10n C9 100n C10 22u
 C11 100p C12 10u C13 220n PG 1k PB 100k PT 100k PV 100k H 400 RS 1k"""
NAME = "18V Boost"
VERSIONS = {"Later": "", "Early": "C4 4.7u C12 4.7u C13 4.7u"}
RAILS = {"VH": "2*va-0.7"}
KNOBS = [F("Drive", "drive"), F("Treble", "treble"), F("Bass", "bass"), F("Volume", "vol", 50, 20), PK("In nF", "C1", 1e-3, 1, 1000), PK("Gain uF", "C2", 1, .1, 100, .1), PK("Feed k", "R7", 1, 1, 100, .1),
         PK("Cut pF", "C3", 1e-6, 10, 2000, 10), PK("Treble nF", "C7 C8", 1e-3, 1, 47, .1), PK("Bass nF", "C6", 1e-3, 10, 470, 10), PK("hFE", "H", 1, 50, 1000, 10), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
OUT = 0.5
EASE = 1.5
STAGES = [dict(what="preamplifier and tone stage", out="c3", net="""
R IN i RS
C i b C1
Q c b e N H
R VH c R1
R b k R2
R e 0 R3
R e g PG*alog(100-drive)
C g 0 C2
Q c2 c e2 N H
C c c2 C3
R VH c2 R4
R e2 k R5
R k 0 R6
C k 0 C5
R c2 e R7
C c2 n C4
R n b1 R8
R b1 bw PB*(1-lin(bass))
R bw b2 PB*lin(bass)
C b1 b2 C6
R b2 f R9
R bw s R10
C n t1 C7
R t1 tw PT*(1-lin(treble))
R tw t2 PT*lin(treble)
C t2 f C8
R tw s R11
C s d C9
R VH d R12
R d 0 R13
Q c3 d e3 N H
R VH c3 R14
R e3 0 R15
C e3 0 C12
C d c3 C11
C c3 f C10
"""), dict(what="volume", out="w", dc="VA", low=True, net="""
C IN v C13
R v w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
