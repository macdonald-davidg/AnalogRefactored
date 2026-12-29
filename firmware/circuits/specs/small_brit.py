# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Small Brit: Small early amp, in FETs. A small early British amp as a pedal: early, sweet breakup that shifts with the pick.
A small early British-style amp made of three JFETs: our own design of 2026-12-28. It breaks up late and answers the picking. J201: square law, cut-off -0.8 V, beta 0.94 mA/V^2 (OUR CHOICE from its data sheet: 0.6 mA at
0 V); Every part value is ours: the drains rest at half the supply, the couplings begin at 30 Hz, two poles at 7 kHz stand for the speaker.
"""
NAME, ID = "Small Brit", 0x1A1
from kit import *
PARTS = """RI 1M RG 22k RSA 1k5 RSB 1k8 RSU 3k9 RSC 1k2 RGB 1M RGC 680k RSB2 47k RSC2 68k RF 10k CI 22n CSA 22u CT 1n5 CJ 15n CK 22n CSC 10u CO 47n CF1 2n2 CF2 2n2 CB 47p RD1 15k RD2 18k RD3 13k PG 1M PT 500k PV 100k JB 0.94 JV -0.8"""
KNOBS = [F("Master", "vol", 60, 20), F("Tone", "tone"), F("Volume", "drive", 65), PK("Bass uF", "CSA CSC", 1, .1, 100, .1), PK("Bright pF", "CB", 1e-6, 10, 2000, 10), PK("Link nF", "CJ CK", 1e-3, .5, 220, .5), PK("Tone nF", "CT", 1e-3, .1, 22, .1),
         PK("Cab nF", "CF1 CF2", 1e-3, .1, 22, .1), PK("Drain 1 k", "RD1", 1, 2, 50, 1, (8, 22)), PK("Drain 3 k", "RD3", 1, 2, 50, 1, (7, 18)), PK("Cut-off V", "JV", -1, .3, 2, .1, (.6, 1.1)), SUP(7)]
GAINKEY, OUT, VDROP, OS = "drive", 0.45, 0, 1
STAGES = [dict(what="first JFET, Volume and Tone", out="w", net="""
C IN a CI
R a 0 RI
R a g RG
JN d g s JB JV
R VA d RD1
R s 0 RSA
C s 0 CSA
C d t CJ
R t w PG*(1-alog(drive))+0.01
R w 0 PG*alog(drive)+0.01
C t w CB
C w c CT
R c 0 PT*alog(tone)+4.7
~R w 0 RSB2+RGB
"""), dict(what="second JFET", out="d", net="""
R IN g RSB2
R g 0 RGB
JN d g s JB JV
D g s SI
R VA d RD2
R s y RSB
R y 0 RSU
C y 0 CSC
~C d h CK
~R h 0 RGC
"""), dict(what="third JFET in the place of the output valves, speaker, Master", out="u", dc="va*0.5", net="""
C IN p CK
R p 0 RGC
R p g RSC2
JN d g s JB JV
D g s SI
R VA d RD3
R s 0 RSC
C s 0 CSC
C d o CO
R o a RF
C a 0 CF1
R a b RF
C b 0 CF2
R b u PV*(1-alog(vol))
R u 0 PV*alog(vol)+0.001
""")]
