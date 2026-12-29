# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Double Grind: Two bass distortions in one. Two bass distortions side by side: one tight and biting, one raw and thick. Mod goes from one to the other, Blend brings back the clean bass, and Bass, Mid and Treble shape both.
a bass drive with two distortions side by side, Alpha tight and filtered, Omega raw, Mod between them; a clean path to blend in, then Bass, Mid and Treble for both. free for commercial use by its terms. The distortion is
that of op-amps driven into their supply; here the first three and the two of the tone controls stop at their rails, the followers of the filters do not (they never get more than the ones before them give). 1 V lost at
each end of the supply. Op-amps that are followers by their parts (IC5A, IC7A: 10k and 20k that carry nothing) are followers here.
"""
NAME, ID = "Double Grind", 0x1FB
from kit import *
PARTS = """R1 10k R2 1M R3 10k R4 100k R5 220k R6 220k R7 2k2 R8 2k2 R9 100k R10 100k R11 47k R13 300k R14 3k3 R15 8k06 R16 150k R17 10k R18 10k R19 10k R20 47k R21 47k R22 47k R23 10k R24 47k R25 22k R26 47k R27 10k R30 10k R31 10k R32 56k R35 10k R36 10k
 R37 10k R38 10k R39 10k R40 3k3 R41 1M R42 220k R43 220k R44 2k2 R45 2k2 R47 100k R48 1k C1 100n C2 22n C4 68n C5 1n C6 10n C7 47p C8 100n C9 2n2 C10 22n C11 1n C12 1n C13 1n C14 1n C15 2n2 C16 22n C17 1n C18 1n C19 2n2 C20 1n C21 6n8 C22 120n C23 270p C24 270n
 C25 2u2 C26 22n C27 22n C28 10n C29 10n C30 33p C31 2u2 C32 2n2 C33 22n C34 2u2 PD 100k PM 100k PL 100k PB 100k PT 100k"""
KNOBS = [F("Level", "vol", 50, 20), F("Drive", "drive"), F("Mod", "mod"), F("Blend", "blend", 100), F("Bass", "bass"), F("Mid", "mid"), F("Treble", "treb"), SW("Low", "low", 1, 0), SW("Hi-mid", "himid", 1, 0),
         PK("Low nF", "C4", 1e-3, 1, 470), PK("Bite nF", "C6", 1e-3, 1, 100), PK("Alpha nF", "C16", 1e-3, 1, 220), PK("Omega nF", "C10", 1e-3, 1, 220), SUP(7)]
GAINKEY, OUT, OS, VDROP = "drive", 1.8, 1, 0.3
_op = "va/2-1"
_a = """R {m} o1 R4
OS VB {m} o1 VB {op}
"""
_b = """C o1 n C2+ifgt(low,0.5,C4,0)
R n x R5
R x o2 R6
OS VB x o2 VB {op}
C x h C5
R n l R7
R l h R11
R h r R9
R o2 r R8
C l r C6
R h l ifgt(himid,0.5,0.01,10000000)
R h r ifgt(himid,0.5,10000000,R10)
OS o2 y o3 VB {op}
R y o3 R13
C y o3 C7
C y y1 C8
R y1 y2 R14
R y2 VB PD*(1-rlog(drive))+0.01
""".replace("{op}", _op)
_omega = """R {i} t1 R15
C t1 0 C10
R t1 t2 R16
C {i} t2 C9
R t2 j R17
C j a1 C11
R j p R18
C p 0 C12
OA p a1 a1
R a1 q R19
C q a2 C13
R q s R20
C s 0 C14
OA s a2 a2
"""
_alpha = """R {i} u1 R21
C u1 0 C16
R u1 u2 R22
C {i} u2 C15
R u2 k R23
C k b1 C17
R k v R24
C v 0 C18
OA v b1 b1
R b1 w R25
C w b2 C19
R w z R26
C z 0 C20
OA z b2 b2
R b2 g R27
C g g1 C21
R g1 g2 R30
R g2 VB R31
C g2 g3 C22
OA g1 g3 g3
OA g b3 b3
"""
_mix = """R a2 mo PM*(1-lin(mod))+0.01
R mo b3 PM*lin(mod)+0.01
R mo lv PL*(1-alog(vol))+0.01
R lv VB PL*alog(vol)+0.01
"""
_eq = """R {i} t R32
C t t1 C23
R t1 t2 R35
R t2 VB R36
C t2 t3 C24
OA t1 t3 t3
OA t e0 e0
C e0 e C25
R e b3 R37
R b3 bw PB*(1-lin(bass))+0.01
R bw b1 PB*lin(bass)+0.01
C b3 bw C26
C bw b1 C27
R b1 o6 R38
R bw m6 R39
C e d3 C28
R d3 dw PT*(1-lin(treb))+0.01
R dw d1 PT*lin(treb)+0.01
C d1 o6 C29
R dw m6 R40
R m6 o6 R41
C m6 o6 C30
OS VB m6 o6 VB {op}
"""
_mid = """C {i} n8 C31
R n8 m8 R42
R m8 o8 R43
C m8 mw C32
R n8 q3 R44
R q3 mw PB*(1-lin(mid))+0.01
R mw q1 PB*lin(mid)+0.01
C q3 q1 C33
R q1 o8 R45
OS VB m8 o8 VB {op}
C o8 ou C34
R ou 0 R47+R48
"""
STAGES = [dict(what="input follower; its output is also the clean path", out="b", net="C IN a C1\nR a b R1\nR b VB R2\n"), dict(what="ten times, Low, Hi-mid, Drive", out="o3", dc="VB", net="R IN m R3\n" + _a.format(m="m", op=_op) + _b),
          dict(what="Omega", out="a2", dc="VB", net=_omega.format(i="IN")), dict(what="Alpha with its notch", out="b3", dc="VB", net=_alpha.format(i="IN")), dict(what="dip, Bass, Treble", out="o6", dc="VB", net=_eq.format(i="IN", op=_op)), dict(what="Mid, output", out="ou", dc="VB", net=_mid.format(i="IN", op=_op))]
STATE = "static struct { float dry, omega, alpha; } Y;"
DESIGN = """
    float a = k_alog(p[P_VOL]), m = k_lin(p[P_MOD]), b = k_lin(p[P_BLEND]), up = r[M_PM] * m * (1.0f - m) + r[M_PL] * (1.0f - a), dn = r[M_PL] * a, rv = up * dn / (up + dn), t = 1.0f / (rv + r[M_PB]);      /* the Blend pot between the clean path and the Level pot's wiper */
    Y.dry = (rv + r[M_PB] * (1.0f - b)) * t;
    float ga = 1.0f / (r[M_PM] * (1.0f - m) + 0.01f), gb = 1.0f / (r[M_PM] * m + 0.01f), w = r[M_PB] * b * t * a / (ga + gb + 1.0f / r[M_PL]);      /* the Mod pot between two op-amps, the Level pot below it */
    Y.omega = w * ga, Y.alpha = w * gb;"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    for (int i = 0; i < n; i++) {
        float d = STEP0(x[i]), w = STEP1(d);
        w = Y.dry * d + Y.omega * STEP2(w) + Y.alpha * STEP3(w);
        w = STEP4(w);
        x[i] = STEP5(w);
    }
}
"""
REFNET = "C IN i1 C1\nR i1 i0 R1\nR i0 VB R2\nOA i0 cl cl\nR cl m R3\n" + _a.format(m="m", op=_op) + _b + _omega.format(i="o3") + _alpha.format(i="o3") + _mix + "R lv bl PB*(1-lin(blend))+0.001\nR bl cl PB*lin(blend)+0.001\nOA bl bo bo\n" + "\n".join(
    " ".join([w[0]] + ["E" + q if q in {"t", "t1", "t2", "t3", "e0", "e", "b3", "bw", "b1", "d3", "dw", "d1", "m6"} else q for q in w[1:4]] + w[4:]) if w[0] == "OA" or w[0] == "OS" else " ".join([w[0]] + ["E" + q if q in {"t", "t1", "t2", "t3", "e0", "e", "b3", "bw", "b1", "d3", "dw", "d1", "m6"} else q for q in w[1:3]] + w[3:])
    for w in (l.split() for l in _eq.format(i="bo", op=_op).strip().splitlines())) + "\n" + _mid.format(i="o6", op=_op) + "R ou out 0.001\n"
