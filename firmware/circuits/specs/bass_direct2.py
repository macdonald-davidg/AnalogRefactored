# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Bass Direct2: Bass preamp with a Mid control. Darker than Bass Direct, with a Mid control and a choice of frequencies for Mid and Bass. Drive goes from clean to a soft, thick clip.
A bass preamplifier for the mixer with a Mid control and two switches: our own design of 2026-12-28 around Bass Direct (bassdi.py), whose circuit is in the public domain. Ours: a string of diodes that rounds Drive before
the supply clips it, a speaker filter that closes a third of an octave earlier and has no dip, an active Mid at 500 or 1000 Hz, and Bass an octave lower at a switch.
"""
NAME, ID, VDROP = "Bass Direct2", 0x1D8, 0.6
from kit import *
PARTS = """R10 10k R2 1M R16 100k R3 2k2 R11 22k R22 100k R24 3k3 R26 330k R23 3k3 R25 330k R17 10k R12 22k R48 22k R18 10k R49 22k R35 33k R34 33k R50 1k R4 10k R30 22k R51 10k R14 3k3 R28 1M R53 10k R52 10k R54 10k RA 22k RE 2k2 RJ 2k2 PM 100k
 C4 47n C19 22n C18 22n C17 22n C26 22n C31 10n C32 100p C28 68p C23 56n C14 12n C13 560p C33 2n7 C34 1n2 C12 47n C1 2u2 C22 22p C21 10n C20 10n C29 22p C16 22n C15 22n CL 56n CA 18n CB 82n PP 100k PD 100k PB 100k PL 100k PT 100k PS 100k ND 6"""
KNOBS = [F("Level", "vol", 50, 20), F("Blend", "blend", 100), F("Presence", "pres", 40), F("Drive", "drive", 45), F("Bass", "bass"), F("Mid", "mid"), F("Treble", "treb"), SW("Bass 40Hz", "bsh", 1), SW("Mid 1kHz", "msh", 1), DK("Diodes", "ND"), PK("In nF", "C4", 1e-3, 1, 220),
         PK("Scoop nF", "C19 C18 C17", 1e-3, 1, 220, 1), PK("Drive pF", "C28", 1e-6, 10, 5000, 10), PK("Cab nF", "C33", 1e-3, .1, 22, .1), SUP()]
GAINKEY, OUT = "drive", 6.0
_in = "C IN a C4\nR a p R10\nR p VB R2\n"
_pre = """
C {a} m C19
R m VB R3
C m q C18
R q VB R11
C n q C17
R {a} n R16
C n r C26
R r VB R22
OS r f o VB va/2-0.05
R f o R26
C f o C32
C f g C31
R g h R24
R h VB PP*(1-lin(pres))
"""
_drv = "OS {a} f1 o1 VB va/2-0.05\nR f1 o1 R25\nC f1 o1 C28\nDP f1 o1 $ND\nR f1 g1 R23\nR g1 VB PD*(1-lin(drive))\n"
_cab = """
R {a} x R17
R x VB R12
R x y R48
R y v R18
C v VB C23
R y z R49
C z VB C13*{t}
OA z o2 o2
C y o2 C14*{t}
"""
_cab2 = """
R {a} u R35
R u w R34
C w VB C34*{t}
OA w o3 o3
C u o3 C33*{t}
"""
_mix = "C {w} bw C12\nR bw j PB*(1-lin(blend))\nR j bd PB*lin(blend)\nC bd {d} C1\nR j l PL*(1-alog(vol))\nR l VB PL*alog(vol)+R50\n"
_amp = "R {a} f4 R4\nR f4 o4 R30\nC f4 o4 C22\nOS VB f4 o4 VB va/2-0.05\n"
_mid = """
R {a} f6 RA
R f6 o6 RA
R {a} ma RE
R ma mw PM*(1-lin(mid))
R mw mb PM*lin(mid)
R mb o6 RE
C ma mb ifgt(msh,0.5,CA*0.45,CA)
C mw mj ifgt(msh,0.5,CB*0.45,CB)
R mj f6 RJ
OS VB f6 o6 VB va/2-0.05
"""
_tone = """
C {a} ta C21
R ta tb R51
R tb tw PT*(1-lin(treb))
R tw tc PT*lin(treb)
C tc out C20
R tw f5 R14
R {a} ba R52
R ba bw5 PS*(1-lin(bass))
R bw5 bc PS*lin(bass)
R bc out R54
C ba bw5 ifgt(bsh,0.5,CL,C16)
C bw5 bc ifgt(bsh,0.5,CL,C15)
R bw5 f5 R53
R f5 out R28
C f5 out C29
OS VB f5 out VB va/2-0.05
"""
# .978: the bilinear rule bends the top of these steep filters down by that much at 7 kHz
STAGES = [dict(what="input; also the clean way to Blend", out="p", net=_in), dict(what="scoop, Presence", out="o", dc="VB", net=_pre.format(a="IN")), dict(what="Drive", out="o1", dc="VB", net=_drv.format(a="IN")),
          dict(what="speaker filter", out="o2", dc="VB", net=_cab.format(a="IN", t=0.978)), dict(what="speaker filter, second half", out="o3", dc="VB", net=_cab2.format(a="IN", t=0.978)),
          dict(what="Blend and Level, from the effect", out="l", dc="VB", net=_mix.format(w="IN", d="VB")), dict(what="Blend and Level, from the clean bass", out="l", dc="VB", net=_mix.format(w="VB", d="IN")),
          dict(what="amplifier behind Level", out="o4", dc="VB", net=_amp.format(a="IN")), dict(what="Mid", out="o6", dc="VB", net=_mid.format(a="IN")), dict(what="Bass, Treble", out="out", dc="VB", net=_tone.format(a="IN"))]
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    for (int i = 0; i < n; i++) {
        float p = STEP0(x[i]);
        x[i] = STEP9(STEP8(STEP7(STEP5(STEP4(STEP3(STEP2(STEP1(p))))) + STEP6(p))));
    }
}
"""
REFNET = (_in + "OA p p1 p1\n" + _pre.format(a="p1") + _drv.format(a="o") + _cab.format(a="o1", t=1) + _cab2.format(a="o2", t=1) + _mix.format(w="o3", d="p1") + "OA l l1 l1\n" + _amp.format(a="l1") + _mid.format(a="o4") + _tone.format(a="o6")).replace("*1\n", "\n")
