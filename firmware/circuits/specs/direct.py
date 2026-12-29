# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Direct: Amp, speaker, microphone. Amp, speaker and microphone in one small box, for playing straight into a mixer or headphones. Leave the amp and cabinet blocks off, or set Speaker to off and play into a real amp.
a whole amplifier, speaker and microphone in one box, for a mixer, headphones or a full-range speaker (no amplifier and no cabinet block after it). Amp: Tweed, British, California; Mod: Clean, High Gain, Hot Wired; Mic:
Classic, Center, Off Axis. Speaker 0 is ours too: the speaker filter moved out of hearing, for use into a real amplifier or a cabinet block.
"""
NAME, ID, DOC, VDROP = "Direct", 0x17B, "", 0.0
from kit import *
PARTS = """R1 1M R2 10k R3 1M R4 22k R5 100k R6 2k2 R7 22k R8 100k R9 3k3 R10 22k R11 22k R12 330k R13 1k R14 10k R15 1k R16 330k R17 10k R18 22k R19 22k R20 10k R21 22k R22 33k R23 33k R24 10k R25 22k R26 22k R27 22k R28 6k2 R29 100k R30 330k
 R31 10k R32 10k R33 3k3 R34 10k R35 1k R36 10k R37 100k
 C1 22n C2 47n C3 10n C4 2n2 C5 22n C6 22n C7 22n C8 22n C9 22n C10 220p C11 2u2 C12 220p C13 47n C14 10n C15 560p C16 2n2 C17 1n C18 10n C19 22n C20 4n7 C21 4n7 C22 10n C23 100n C24 10n C25 22n C26 22n C27 10n C28 2u2 PD 100k PV 100k PL 100k PH 100k"""
KIT_UNUSED = "R1 R35 R36".split()
KNOBS = [F("Drive", "drive", 45), F("Low", "low"), F("High", "high"), F("Level", "vol", 50, 20), SW("Amp", "amp", 2, 1), SW("Mod", "mod", 2), SW("Mic", "mic", 2), SW("Speaker", "spk", 1, 1), PK("Speaker nF", "C17", 1e-3, .1, 10, .1), PK("Scoop nF", "C19", 1e-3, 1, 220, 1), PK("Drive pF", "C10 C12", 1e-6, 10, 5000, 10),
         PK("Push k", "R13 R15", 1, .1, 22, .1), PK("In nF", "C1", 1e-3, 1, 220)]
GAINKEY, OUT = "drive", 0.5
LET = "f = ifgt(spk,0.5,1,0.02)"
STAGES = [dict(what="input, the three amplifiers' first filters, Drive", out="w", net="""
C IN a C1
R a p R2
R p VB R3
R m g R4
C g VB C2
R m o R5
OS p m o VB va/2-0.05
C o t C3*ifgt(amp,1.5,1,0.00001)
C o t C4*ifgt(amp,1.5,0.00001,ifgt(amp,0.5,1,0.00001))
OA p q q
C q u C5
R u VB R6
C u y C6
R y VB R7
C y z C7
R q z R8
C z t C8*ifgt(amp,0.5,0.00001,1)
R t w PD*(1-lin(drive))
R w VB PD*lin(drive)+R9
"""), dict(what="first gain stage", out="o", dc="VB", net="""
R h VB par(R10,ifgt(amp,1.5,100000,R11))
C h m C9
R m o R12
C m o C10
OS IN m o VB va/2-0.05
"""), dict(what="second gain stage", out="o", dc="VB", net="""
R h VB ifgt(mod,0.5,par(R14,R13),R14)
C h k C11
R k m R15
R m o R16
C m o C12
OS IN m o VB va/2-0.05
"""), dict(what="speaker filter, microphone, Level", out="o", dc="VB", net="""
R IN a R17
R a VB R18
R a b R19
R b c R20
C c VB C13
C b f C14*f
R b d R21
C d VB C15*f
OA d f f
R f h R22
C h q C16*f
R h i R23
C i VB C17*f
OA i q q
R q s ifgt(mod,1.5,100000,ifgt(mod,0.5,R24,0.01))
C q s C18*ifgt(mod,1.5,1,0.00001)
R s VB R25
R s v R26
R v VB ifgt(mic,0.5,1000000,R27)
C v x C19*ifgt(mic,0.5,1,0.00001)
R x VB R28
C x s C20+ifgt(mic,1.5,0,ifgt(mic,0.5,C21,0))
R v y PV*(1-lin(vol))
R y VB PV*lin(vol)
C y z C22
R z m R29
R m o R30
OS VB m o VB va/2-0.05
"""), dict(what="Low, High, output", out="out", dc="VB", net="""
C IN n C23
C n h3 C24
R h3 hw PH*(1-lin(high))
R hw h1 PH*lin(high)
C h1 o C27
R hw m R33
R n l3 R31
R l3 lw PL*(1-lin(low))
R lw l1 PL*lin(low)
C l3 lw C25
C lw l1 C26
R l1 o R32
R lw m R34
OS VB m o VB va/2-0.05
C o b C28
R b 0 R37+10
OA b out out
""")]
