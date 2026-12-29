# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""70s Drive: Transistor drive, tone knobs. A 1970s-style transistor overdrive: from sparkling preamp to a fuzzy, open roar, with active Bass and Treble.
transistor preamplifier with feedback, then a one-transistor Baxandall tone stage; the 9 V relative of the Power Boost. Transistors as 2N5088, gain 400 (our choice). whether one unit had all three is not known.
"""
NAME, ID, DOC = "70s Drive", 0x111, ""
from kit import *
PARTS = """R1 120k R2 150k R3 6k8 R4 1k8 R5 470R R6 12k R7 4k7 R8 4k7 R9 39k R10 5k6 R11 150k R12 33k R13 1k8 R14 470R C1 220n C2 22u C3 220p C4 10u C5 22u
 C6 100n C7 10n C8 10n C9 100n C10 10u C11 100p C12 22u C13 220n PG 1k PB 100k PT 100k PV 100k H 400 RS 1k"""
VERSIONS = {"Standard": "", "Other units": "R1 100k C2 10u C3 470p"}
KNOBS = [F("Drive", "drive"), F("Treble", "treble"), F("Bass", "bass"), F("Volume", "vol", 50, 20), PK("In nF", "C1", 1e-3, 1, 1000), PK("Gain uF", "C2", 1, .1, 100, .1), PK("Feed k", "R6", 1, 1, 100, .1),
         PK("Cut pF", "C3", 1e-6, 10, 2000, 10), PK("Treble nF", "C7 C8", 1e-3, 1, 47, .1), PK("Bass nF", "C6", 1e-3, 10, 470, 10), PK("hFE", "H", 1, 50, 1000, 10), PK("Source k", "RS", 1, .1, 50, .1), SUP()]
OUT = 0.68
EASE = 1.5
STAGES = [dict(what="two-transistor preamplifier and tone stage", out="c3", net="""
R IN i RS
C i b C1
Q c b e N H
R VA c R1
R b e2 R2
R e 0 R3
R e g PG*alog(100-drive)
C g 0 C2
Q c2 c e2 N H
C c c2 C3
R VA c2 R4
R e2 0 R5
C e2 0 C5
C c2 n C4
R n e R6
R n b1 R7
R b1 bw PB*(1-lin(bass))
R bw b2 PB*lin(bass)
C b1 b2 C6
R b2 f R8
R bw s R9
C n t1 C7
R t1 tw PT*(1-lin(treble))
R tw t2 PT*lin(treble)
C t2 f C8
R tw s R10
C s d C9
R VA d R11
R d 0 R12
Q c3 d e3 N H
R VA c3 R13
R e3 0 R14
C e3 0 C12
C d c3 C11
C c3 f C10
"""), dict(what="volume", out="w", dc="VA-3", net="""
C IN v C13
R v w PV*(1-alog(vol))
R w 0 PV*alog(vol)
""")]
