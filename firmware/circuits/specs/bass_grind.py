# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Bass Grind: Modern bass distortion. Modern bass distortion: grinding highs over a clean, solid low end that Blend keeps in place. Attack and Grunt set how much treble and bass are driven.
a bass drive with one CMOS inverter behind a JFET stage and an op-amp, steep low-passes, and a clean path to blend in. Era is the Vintage Microtubes' knob. Attack: 0 Boost, 1 Flat, 2 Cut; Grunt: 0 least, 1 middle, 2 most
bass (the Vintage version has them fixed at 0 and 2). J201 as in Glass Pre, with 400 kOhm output resistance each, which sets the first stage's gain; op-amps ideal between their limits.
"""
NAME, ID, DOC = "Bass Grind", 0x17C, ""
from kit import *
PARTS = """R1 10k R2 1M R3 100k R4 1M R5 3k3 R6 1M R7 1M R8 200k R9 6k8 R10 22k R11 470k R12 470k R13 1M R14 330k R15 3k3 R16 6k8 R17 470k R18 10k R19 1M R20 100k R21 33k R22 10k R23 22k R24 22k R25 47k R26 1k R27 100k R30 47R
 C1 100n C2 1n C3 220n C4 22n C5 22n C6 22n C7 22n C8 220p C9 100n C10 22p C11 4n7 C12 22n C13 220n C14 22p C15 1u C16 680p C17 22n C18 2n2 C19 2n2 C20 2n2 C21 1n C22 1u CX 100000u
 PD 100k PE 100k PV 100k PB 100k JB 1.3 JV -0.64 RJ 400 BN 1.9 BP 0.31 VT 1.5 RO 13"""
VERSIONS = {"Modern": "", "Vintage": "R8 261k R9 6k65 R14 220k R16 6k65 R17 330k R21 10k R25 100k C2 22n C10 220p C14 220p C16 1n C17 4n7 C18 1n C19 1n CX 220n"}
_k = "(R30*BN/((1+sqrt(BN/BP))*(1+sqrt(BN/BP))))"
RAILS = {"VS": f"2*VT+(sqrt(1+8*{_k}*(va-2*VT))-1)/(4*{_k})"}
KNOBS = [F("Level", "vol", 50, 20), F("Drive", "drive"), F("Era", "era", 0), F("Blend", "blend", 100), SW("Attack", "attack", 2, 1), SW("Grunt", "grunt", 2, 1), PK("In nF", "C2", 1e-3, .5, 220, .5), PK("Gain k", "R14", 1, 47, 1000, 1),
         PK("CMOS k", "R17", 1, 47, 2000, 1), PK("Top pF", "C16", 1e-6, 50, 5000, 10), PK("Scoop nF", "C17", 1e-3, 1, 220), PK("Cut nF", "C18 C19", 1e-3, .5, 22, .1), SUP(7)]
GAINKEY, OUT, OS = "drive", 1.8, 1
_jf = """R g 0 R4
JN d g s JB JV
R s 0 R5
C s 0 C3
R d s RJ
JN VA k d JB JV
R VA d RJ
R VA k R6
R k 0 R7
C k d C4
R d e R8
C d t1 C5
R t1 0 R9
C t1 t2 C6
R t2 0 R10
C t2 e C7
R e h R11
R h 0 R12
C h e ifgt(attack,0.5,0,C8)
C h 0 ifgt(attack,1.5,C8,0)
C h p C9
R p VB R13
"""
_op = "R {m} dk R15\nC dk dv CX\nR dv VB PD*alog(100-drive)\nR {m} {o} R14\nC {m} {o} C10\n"
_inv = """R j ig R16
DI ig VA SI
DI 0 ig SI
JP io ig VS BP VT
JN io ig 0 BN VT
R io VS RO
R io 0 RO
R ig io R17
C ig io C14
C io y C15
R y n R18
R n VB R19
"""
_cj = "C11+ifgt(grunt,1.5,C13,ifgt(grunt,0.5,C12,0))"
_lp = """R {i} la R20
C la 0 C17
R la c R21+PE*lin(era)
C {i} c C16
R c q R22
C q f C18
R q lp R23
C lp 0 C19
OA lp f f
R f u R24
C u z C20
R u w R25
C w 0 C21
OA w z z
"""
STAGES = [dict(what="input buffer; its output is also the clean path", out="b", net="C IN a C1\nR a b R1\nR b 0 R2\n"), dict(what="JFET stage with a JFET as its load, notch, Attack", out="p", dc="VB", net="C IN a C2\nR a g R3\n" + _jf),
          dict(what="op-amp, Drive", out="o", dc="VB", net="OS IN m o\n" + _op.format(m="m", o="o")), dict(what="CMOS inverter, Grunt", out="n", dc="VB", net=f"C IN j {_cj}\n" + _inv),
          dict(what="Era and the low-passes", out="z", dc="VB", net=_lp.format(i="IN")), dict(what="output", out="out", net="C IN o C22\nR o out R26\nR out 0 R27\n")]
STATE = "static struct { float dry, wet; } Y;"
DESIGN = """
    float a = k_alog(p[P_VOL]), b = k_lin(p[P_BLEND]), rv = r[M_PV] * a * (1.0f - a), t = 1.0f / (rv + r[M_PB]);      /* the Blend pot between the clean path and the Level pot's wiper */
    Y.dry = (rv + r[M_PB] * (1.0f - b)) * t;
    Y.wet = a * r[M_PB] * b * t;"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    for (int i = 0; i < n; i++) {
        float d = STEP0(x[i]), w = STEP1(d);
        w = STEP2(w);
        w = STEP3(w);
        w = STEP4(w);
        x[i] = STEP5(Y.dry * d + Y.wet * w);
    }
}
"""
REFNET = "C IN a0 C1\nR a0 b0 R1\nR b0 VB R2\nOA b0 b b\nC b a C2\nR a g R3\n" + _jf + "OS p m o\n" + _op.format(m="m", o="o") + f"C o j {_cj}\n" + _inv + "OA n nb nb\n" + _lp.format(i="nb") + """R z v PV*(1-alog(vol))
R v VB PV*alog(vol)
R v x PB*(1-lin(blend))
R x b PB*lin(blend)
OA x xb xb
C xb oo C22
R oo out R26
R out 0 R27
"""
