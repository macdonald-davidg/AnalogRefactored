# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Console: Console channel with EQ. The console channel on countless records: a full, solid amplifier with broad, musical bands. Turn Gain up on Mic and it clips like a guitar plugged straight into the desk. Works before a drive or after the cabinet.
three transistors that make the gain and round off one side of the wave, three bands of equalizer around two more amplifiers, a high-pass filter with a coil, and the output stage with its big transistor and transformer.
Input: 0 Line, 1 Mic (20 dB more: its transformer and the first of the two amplifiers). High shelf at 12 kHz. Mid Freq: .36, .7, 1.6, 3.2, 4.8, 7.2 kHz. Low Freq: 35, 60, 110, 220 Hz. HP Freq: off, 50, 80, 160, 300 Hz.
Gain is one pot over the range of the switch's resistors, 16 to 31 dB; the coils of the Mid band .2 H (T1280) and .45, 1, 2 H (T1530) by the table of Carnhill's replacements, 100 Ohm; RV1 set for 70 mA; transistors of
gain 450, the 2N3055 60; the equalizer's two amplifiers ideal up to 9 V. Output transformer LO1166: .38 H as measured by a builder (.305 H by its sheet), 1 to 1.68, so 600 Ohm behind it are 213 Ohm at the collector
(groupdiy.com topic 66523, seen in search results only). Electrolytics that work far below 20 Hz are smaller than drawn (C1, C4, CK): single precision could not hold them. Fader is the desk's, before the output stage:
with it up the output stage clips too.
"""
NAME, ID, DOC, VDROP = "Console", 0x1DB, "", 0.0
from kit import *
RAILS = {"VH": "24.0"}
PARTS = """R10 68k R11 33k R12 47k R13 5k1 R14 470R R15 1k5 R17 2k2 R18 390R R19 1k8 RG 91R C8 10u C9 100p C10 1500p C11 680p C12 22u C13 125u C17 400u CO 22u
 R62 620R C22 22n C15 15n R68 6k8 R12K 12k C10N 10n RP1 10k RP2 50k RP3 10k R8K 8k2 R2K 2k7 R37 1k2 RLD 4k4 PF 10k
 R1 2k2 R2 56k R3 68k R4 1k2 R5 3k3 R6 18k R7 47R R44 1k5 RV1 4k7 C1 1u C2 220p C3 4700p C4 8u C5 330p C6 80u CK 22u RL 213R LP 0.38 RW 30R H 450 H3 60"""
KNOBS = [F("Level", "vol", 50, 20), F("Gain", "gain", 50), SW("Mic", "mic", 1), F("High", "high"), F("Mid", "mid"), SW("Mid Freq", "mf", 5, 2), F("Low", "low"), SW("Low Freq", "lf", 3, 2), SW("HP Freq", "hp", 4), F("Fader", "fader", 50, 5), PK("High nF", "C22 C15", 1e-3, 1, 220, 1)]
LET = """
cl = ifgt(lf,2.5,0.015,ifgt(lf,1.5,0.047,ifgt(lf,0.5,0.1,0.2)))
lm = ifgt(mf,2.5,0.2,ifgt(mf,1.5,0.45,ifgt(mf,0.5,1,2)))
cm = ifgt(mf,4.5,0.00242,ifgt(mf,3.5,0.0047,ifgt(mf,2.5,0.0122,ifgt(mf,1.5,0.022,ifgt(mf,0.5,0.047,0.1)))))
ch = ifgt(hp,3.5,0.122,ifgt(hp,2.5,0.22,ifgt(hp,1.5,0.47,ifgt(hp,0.5,1,100))))
lh = ifgt(hp,3.5,1.3,ifgt(hp,2.5,3,ifgt(hp,1.5,7,ifgt(hp,0.5,10,100))))
"""
GAINKEY, OUT, SETTLE = "gain", 2.0, 300
INGAIN = "ifgt(mic,0.5,10,1)"
_pre = """
C IN b1 C8
C b1 c1 C9
C b1 e1 C10
R b1 t R10
R VH d R11
C d 0 C12
R d c1 R12
C c1 0 C11
Q c1 b1 e1 N H
R VH c2 R13
R e2 t R14
R t 0 R15
C t 0 C13
Q c2 c1 e2 N H
QA VH c2 e3 N H
R e3 e1 R17
R e1 0 R18
C e1 g C17
C e3 eo CO
R eo 0 51
R g 0 par(R19,RG+3*alog(100-gain))
"""
_hl = """
R {a} p1 R62
C p1 p2 C22
R p2 j RP1*(1-lin(high))
R j n2 RP1*lin(high)
C n2 n1 C22
R n1 o R62
C j m C15
R {a} la R68
R la w RP2*(1-lin(low))
R w lv RP2*lin(low)
R lv o R68
C la k cl
C k lv cl
C k w C10N
R k 0 R12K
R w m R12K
OS 0 m o 0 9
"""
_mid = """
R {a} t3 R68
R t3 o5 R68
R t3 m5 R8K
R m5 y5 R2K
L y5 z5 lm
R z5 q5 0.1
C q5 w5 cm
R {a} w5 RP3*(1-lin(mid))
R w5 o5 RP3*lin(mid)
OS 0 m5 o5 0 9
"""
_hp = "R {a} h1 R37\nC h1 h2 ch\nL h2 0 lh\nC h2 h3 ch\nR h3 f PF*(1-alog(fader))\nR f 0 PF*alog(fader)\nR h3 0 RLD*10/(10-RLD)\n"
_out = """
R {a} i1 R1
C i1 b6 C1
C b6 c6 C2
C b6 e6 C3
R b6 v6 R2
R d6 v6 RV1*0.7
R v6 0 RV1*0.3
R VH c6 R3
Q c6 b6 e6 N H
R e6 0 R4
C e6 k6 CK
R k6 0 R44
R e6 f6 R5
C e6 f6 C5
C f6 B C4
Q B c6 x6 N H
R x6 0 R6
QA B x6 d6 N H3
R d6 0 R7
C d6 0 C6
R VH vh RW
L vh B LP
R VH B RL
C B s6 2
R s6 out PF*(1-alog(vol))
R out 0 PF*alog(vol)
"""
STAGES = [dict(what="gain", out="eo", net=_pre), dict(what="High and Low", out="o", net=_hl.format(a="IN")), dict(what="Mid", out="o5", net=_mid.format(a="IN")), dict(what="high-pass filter, Fader", out="f", net=_hp.format(a="IN") + "~R f 0 56\n"), dict(what="output stage and transformer, Level", out="out", net=_out.format(a="IN"))]
