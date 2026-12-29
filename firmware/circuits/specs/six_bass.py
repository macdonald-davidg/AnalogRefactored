# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Six Bass: Bass preamp and fuzz, 1960s. The preamp of a big transistor bass amp of the late 1960s: a warm, slightly hollow middle, a tone control with a coil at six frequencies, and a fuzz in front with a germanium transistor. With Fuzz off it is a clean bass preamp.
Acoustic Control Corporation 360 (1967), the preamplifier of Jaco Pastorius and John Paul Jones: a fuzz of one silicon and one germanium transistor in front, then Volume in the feedback of a transistor, a passive Bass
and Treble, and Effect, which boosts or cuts at one of six frequencies with a coil. 4-7, notes pp. free for commercial use by its terms. Freq 0 to 5: 65, 100, 136, 250, 400, 800 Hz. gains of 400 (2N5088) and 130 (2N1306,
whose leakage is small: with more it would stand still), 400 ohm in the coil. The four transistors that only follow are ideal followers. Supplies 24 V and 7.5 V as there.
"""
NAME, ID = "Six Bass", 0x1FC
from kit import *
PARTS = """R6 22k R7 100k R8 470k R9 680k R10 22k R11 1M R12 47k R13 100k R14 22k R15 1M R19 2k2 R20 8k2 R21 2M7 R22 680R R23 10k R25 270k R26 680R R27 3k9 R28 10k R29 680R R30 1M R31 4k7 R32 2k2 R33 680R R34 100k R36 8k2
 C3 1u C4 100n C5 100n C6 150p C7 1n C8 6n8 C9 1u C10 100n C11 2n53 C13 5n6 C14 1u C17 10n C18 1u C19 1u C20 1u C21 2n53 C23 1u C24 470n C25 1u C26 6u8 C27 6u8 C28 2u2 C29 470n C31 270n C32 100n C33 27n C34 1u CX 1000u
 LV 1.5 RL 400R PA 500k PG 500k PV 50k PT 25k PB 25k PE 50k H 400 HG 130 IL 0.003"""
VERSIONS = {"Bass": "", "Guitar": "C9 100n C26 2u2 C27 2u2 C28 180n C29 100n C31 47n C32 12n C33 2n7"}
RAILS = {"VH": "24", "VC": "7.5"}
KNOBS = [F("Volume", "vol", 50, 20), F("Bass", "bass"), F("Treble", "treb"), F("Effect", "eff"), SW("Freq", "freq", 5, 3), SW("Fuzz", "fuzz", 1, 1), F("Attack", "drive", 60), F("Fuzz Vol", "gain", 20, 5), SW("Mode", "mode", 1, 0), SW("Bright", "bright", 1, 0),
         PK("Coil H", "LV", 1, .2, 10, .1), PK("hFE Ge", "HG", 1, 30, 400, 1), PK("Couple nF", "C9", 1e-3, 1, 2200, 1), PK("Scoop nF", "C24", 1e-3, 10, 2200, 10)]
GAINKEY, OUT = "drive", 1.8
STAGES = [dict(what="fuzz: two transistors, Attack between them, Fuzz Vol", out="f", net="""
C IN i C3
R i a R6
R a 0 R7
C a b2 C4
R b2 k R8
C k 0 C5
R k c2 R9
C b2 c2 C6
Q c2 b2 0 N H
R VC c2 R10
C c2 b3 C9
R b3 c3 R11
Q c3 b3 0 GN HG IL
R c3 j R12
C j 0 C10
R VC j R13
C c3 t C11+ifgt(mode,0.5,C13,0)
R t 0 R14
C c2 u C7+ifgt(mode,0.5,C8,0)
R t w PA*(1-lin(drive))+0.01
R w u PA*lin(drive)+0.01
R w g PG*(1-lin(gain))+0.01
R g 0 PG*lin(gain)+0.01
C g q C14
R q 0 R15
R q s ifgt(fuzz,0.5,1,100000000)
R i s ifgt(fuzz,0.5,100000000,1)
R s 0 100000
OA s f f
"""), dict(what="Volume, first amplifier", out="e6", net="""
R IN w PV*(1-lin(vol))+0.05
R IN bb ifgt(bright,0.5,R19,10000000)
C bb w C17
R w z PV*lin(vol)+R20
C z c5 C19
C w b5 C18
R b5 c5 R21
Q c5 b5 e5 N H
R e5 0 R22
R VH c5 R23
OA c5 e6 e6
"""), dict(what="second amplifier, Treble, Bass", out="tw", dc="12", net="""
C IN b7 C20
R b7 c7 R25
Q c7 b7 e7 N H
R e7 0 R26
R VH c7 R27
C c7 tt C21
R tt tw PT*(1-lin(treb))+0.01
R tw tb PT*lin(treb)+0.01
R c7 r R28
C r tb C23
R tb gb PB*lin(bass)+0.01
C r gb C24
R gb 0 R29
~C tw v C25
~R v 0 500
"""), dict(what="third amplifier with coil and Effect", out="out", net="""
C IN b8 C25
R b8 c8 R30
Q c8 b8 e8 N H
R VH c8 R31
R e8 0 R32
C c8 x C27
R x v PE*lin(eff)+0.01
R v y PE*(1-lin(eff))+R33
C y e8 C26
R v 0 R34
R v l RL
L l m LV
C m 0 ifgt(freq,4.5,C33,ifgt(freq,3.5,C32,ifgt(freq,2.5,C31,ifgt(freq,1.5,C29,ifgt(freq,0.5,C28,CX)))))
OA c8 o9 o9
C o9 p C34
R p out R36
R out 0 PV*lin(vol)+0.001
""")]
