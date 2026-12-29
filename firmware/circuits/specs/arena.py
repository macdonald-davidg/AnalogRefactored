# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Arena: 1980s headphone-amp sound. The sound of 1980s arena rock through headphones: compressed, smooth, endless sustain with a hollow middle, and sparkling cleans. No amp and no cabinet block after it; a chorus and an echo suit it.
the 1980s in a box for headphones or a mixer, no amplifier and no cabinet block after it. A compressor with a field-effect transistor that holds every note at the same height, two red LEDs that clip, and op-amp filters
for the speaker. Mode: 0 Dist, 1 Edge (thinner), 2 Clean 1, 3 Clean 2 (another filter). Its chorus and echo are left out: they are blocks of their own here. It warns that units differ from it: the 2N4339 of .8 mA and -.9
V; op-amps that stop 1.3 V before the supply of 6 V. D101, D113 and D114 only light a lamp beside D117 and are left out.
"""
NAME, ID, DOC, VDROP = "Arena", 0x1D9, "", 0.0
from kit import *
PARTS = """R102 2k2 R104 160k R105 56k R106 6M8 R107 5M1 R177 1k R112A 560R R112 3k3 R113 33k R114 1M R173 1k R168 22k R111 18k R115 2k7 R116 82k R117 8k2 R118 100k R119 100k R120 100k R121 47k R122 100k R123 100k
 R125 13k R126 13k R127 3k9 R130 120k R131 100k R132 560k RV 10k C103 1n C103A 15n C137 15n C104 10u C106 82n C108A 82n C108 15n C109 10n C136 220p C134 5n C133 47n C107 10n
 C110 33n C111 1n C112 12n C113 82p C114 2700p C115 47n C116 1n C117 4700p ND 3 BE 1 VT 1.0"""
VERSIONS = {"Drawing": "", "As found": "C109 4700p R114 4M7"}
KNOBS = [F("Volume", "vol", 50, 20), SW("Mode", "mode", 3), F("Sens", "sens", 70), F("Comp", "comp", 100), DK("Clip D", "ND"), PK("In nF", "C103", 1e-3, .1, 47, .1), PK("Body nF", "C103A C137", 1e-3, .5, 100, .5), PK("Hold nF", "C106", 1e-3, 5, 1000, 5),
         PK("Dist k", "R114", 1, 47, 4700, 1), PK("Dist nF", "C109", 1e-3, .5, 100, .5), PK("Low nF", "C112", 1e-3, 1, 100, 1), PK("Notch nF", "C114", 1e-3, .1, 22, .1), PK("Top nF", "C115", 1e-3, 1, 220, 1)]
GAINKEY, OUT, SETTLE = "sens", 5.0, 200
_comp = """
C IN i C103
C IN h C103A
R h 0 R177
C h i ifgt(mode,0.5,0.0000001,C137)
R i 0 R102+RV*lin(sens)
OS i f o 0 4.7
R f o R104
R f 0 R105
C f d C104
R d g R106
R g k R107
JN d g 0 BE 0-VT
C k 0 C106
D k ko SI
R ko o ifgt(comp,99.5,0.001,alog(100-comp)*1000)
"""
_dist = """
R {a} a R112A
C a 0 C108A
R a b R112
C b 0 C108
R b c R113
C c m C109
R m p R114
C m p C136
OS 0 m p 0 4.7
R p l R173
DP l 0 $ND
R l e R168
C e 0 C134
C e {o} C133
"""
_load = "R {o} 0 R115\nR {o} q R116\nR q s R117\nC s 0 C110\n"
_eqa = """
OA q n o1
R n 0 R118
C n o1 C111
R n t R119
R t o1 R120
C t 0 C112
"""
_eqb = """
R {a} n2 R121
C n2 o2 C113
R n2 t2 R122
R t2 o2 R123
C t2 0 C114
OA 0 n2 o2
"""
_eqc = """
R {a} u R125
C u 0 C115*{t}
R u o3 R126
R u n3 R127
C n3 o3 C116*{t}
OA 0 n3 o3
"""
_eq2 = """
R {a} e2 R111
C {a} e2 C107
R e2 n4 R130
R n4 v4 R131
R v4 o4 R132
C v4 o4 C117
OA 0 n4 o4
"""
# .975:
STAGES = [dict(what="input, Sens, compressor", out="o", net=_comp), dict(what="Dist and Edge: filter, amplifier, LEDs", out="z", net=_dist.format(a="IN", o="z") + _load.format(o="z")),
          dict(what="speaker filter 1", out="o1", net="R IN q R116\nR q s R117\nC s 0 C110\n" + _eqa), dict(what="speaker filter 2", out="o2", net=_eqb.format(a="IN")), dict(what="speaker filter 3", out="o3", net=_eqc.format(a="IN", t=0.975)),
          dict(what="Clean 1", out="z", net="R IN z R111\nC IN z C107\nR z 0 R115\n~R z 0 R116\n"), dict(what="Clean 2 and its filter", out="o4", net=_eq2.format(a="IN"))]
STATE = "static struct { float v; int mode; } Y;"
DESIGN = """
    Y.v = 0.5f * k_alog(p[P_VOL]);                                /* the other filter's 2.2 k halves it */
    Y.mode = pick(p[P_MODE], 4);"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    for (int i = 0; i < n; i++) {
        float o = STEP0(x[i]);
        o = Y.mode == 3 ? STEP6(o) : STEP4(STEP3(STEP2(Y.mode == 2 ? STEP5(o) : STEP1(o))));
        x[i] = Y.v * o * (Y.mode == 3 ? 1.0f : 5.0f);
    }
}
"""
REFNET = (_comp + _dist.format(a="o", o="z0") + "R z0 z ifgt(mode,1.5,1e9,0.0001)\nR z0 0 ifgt(mode,1.5,R115,1e9)\nR o y R111\nC o y C107\nR y z ifgt(mode,2.5,1e9,ifgt(mode,1.5,0.0001,1e9))\nR y w ifgt(mode,2.5,0.0001,1e9)\nR w n4 R130\nR n4 v4 R131\nR v4 o4 R132\nC v4 o4 C117\nOA 0 n4 o4\n" + _load.format(o="z") + _eqa + _eqb.format(a="o1") + _eqc.format(a="o2", t=1) + \
    "R o3 r ifgt(mode,2.5,1e9,2.2)\nR o3 0 100\nR o4 r ifgt(mode,2.5,2.2,1e9)\nR r 0 2.2\nOA r r1 r1\nR r1 out 100*(1-alog(vol))+0.001\nR out 0 100*alog(vol)\n").replace("*1\n", "\n")
