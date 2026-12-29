# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Bias Fuzz: Every bias on a knob. Every bias point on a knob: squeals, gated velcro, broken-radio noises, and good fuzz in between. Small turns matter. Mind the volume.
a silicon input transistor and two germanium ones with every bias point on a knob. It squeals, gates and oscillates on purpose. Silicon version: germanium gains 80 and 120, leakage 0.1 mA, collector-base capacitance 100
pF; with a guitar straight into it, choose 7 to 10.
"""
NAME, ID, DOC = "Bias Fuzz", 0x112, ""
from kit import *
PARTS = "R1 120k R2 10k R3 47k R4 470R R5 5k1 R6 220k C1 10u C2 10n C3 10u C4 10u C5 10u C6 18n PD 10k PG 10k PV 5k PB 100k PC 10k PS 10k PF 100k PT 10k H1 250 H2 80 H3 120 LK 0.1 RS 1k CQ 100p"
KNOBS = [F("Volume", "vol", 40, 20), F("Gate", "gate", 5), F("Comp", "comp", 15), F("Drive", "drive"), F("Stab", "stab", 100), F("Soft", "soft", 0), F("Body", "body", 10), F("Tone", "tone", 100),
         PK("In uF", "C1", 1, .01, 10, .01), PK("Couple nF", "C2", 1e-3, 1, 470), PK("Leak mA", "LK", 1, .01, .5, .01, (.05, .3)), PK("hFE 2", "H2", 1, 20, 300, 5, (50, 150)), PK("hFE 3", "H3", 1, 20, 300, 5, (60, 200)),
         PK("Source k", "RS", 1, .1, 50, .1), SUP()]
KNOBS[8]["fmt"] = KNOBS[10]["fmt"] = TWO
KNOBS[4]["test"] = (60, 100); KNOBS[1]["test"] = (0, 60); KNOBS[2]["test"] = (0, 70)
GAINKEY, AMP, OS, OUT = "drive", 100, 1, 0.4
EASE = 1.5
WORK, EXTRA, LAST = 8, 120, 60          # it oscillates and snaps on purpose: with some settings most samples have no solution near the last one. Tight limits keep the worst block under a half (195 % at first, 90 % until 0.9.3); when they are used up a sample gets one step and the search goes on in the next one (net_cur.h). As near to an exact solution as with 12, 180, 120 (203 settings, 2026-12-27)
SKIP = 1            # a step without a solution is left out: with the last one's currents instead it made spikes of a few samples up to the safety limit (Stab below about 90; found 2026-12-25)
CTOL = 0.8          # a step below 0.8 Vt is good enough: null against a near-exact solution unchanged within 4 dB, bands within 0.04 dB; a third less work on average, half in the worst block (2026-12-24)
STAGES = [dict(what="the whole pedal", out="out", net="""
R VA S PS*(1-lin(stab))
R IN i RS
C i b C1
Q c b 0 N H1
R S c R2
R c b R1+PF*(1-lin(soft))
C c b2 C2
R c h PB*lin(body)
C h b2 C3
Q c2 b2 S GP H2 LK
R c2 0 R4+PG*(1-lin(gate))
R b2 e3 R3
Q c3 c2 e3 GP H3 LK
C c2 b2 CQ
C c3 c2 CQ
C c b CQ/20
R S e3 PC*(1-lin(comp))
R S dw PD*lin(drive)
R dw e3 PD*(1-lin(drive))
C S dw C4
R c3 v R5+PV*(1-lin(vol))
R v 0 PV*lin(vol)
C v q C5
R q 0 R6
R q tw PT*(1-lin(tone))
C tw 0 C6
R tw out PT*lin(tone)
R out 0 1000
""")]
