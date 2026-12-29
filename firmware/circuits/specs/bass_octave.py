# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Bass Octave: Bass octave fuzz, clean blend. A bass octave fuzz: a transformer folds the note up an octave, a two-voice filter gives it a brassy honk, and the clean bass stays beside it. Rare and spluttery; good on guitar too.
the bass octave fuzz: a phase splitter drives a transformer through four diodes, which folds the wave up an octave, a two-voice filter shapes it, and the clean bass is mixed in beside it. Volume is the pot they added.
Harmonic: 0 low (through the filter), 1 high (the unfiltered octave too). Brass: 0 Brass 1, 1 Brass 2, as the switch is drawn. the transformer (42TM018, 10 to 10 kOhm) as two halves coupled fully, 1.3 H each, 275 Ohm
each by its data sheet (Trafo H turns it: bass); 2N3391 of gain 400; the darlington 2N5308 as two transistors of 100; the 8 V rail worked out as a steady voltage. The diodes, the transformer with its windings' resistance
and the splitter's cut-off are solved by hand (see below); against the whole circuit the typical worst harmonic is off by 1 dB, very faint ones by more.
"""
NAME, ID, DOC, VDROP = "Bass Octave", 0x1D0, "", 0.0
from kit import *
PARTS = """R1 1M5 R2 150k R3 150k R4 12k R5 390R R6 470k R7 10k R8 470R R9 10k R10 10k R11 4k7 R12 1M5 R13 12k R14 2k2 R15 150R R17 2k2 R18 220k R19 220k R20 82k R21 2k2 R22 22k R23 3k3 R24 47k R25 6k8 R26 47k R27 6k8 R28 150k R29 1k R30 1M5 R31 47k
 C1 100n C2 1u C3 100n C4 1u C5 100n C6 1u C7 47n C8 1u C9 1u C10 100n C11 10n C12 10n C13 4n7 C14 4n7 C15 47n PS 10k PB 10k PR 10k PV 100k ND 1 H 400 HD 100 LM 1.3 RW 275R"""
KIT_UNUSED = "R16 R32 R33 C16 C17".split()
RAILS = {"VC": "va*0.865"}
KNOBS = [F("Volume", "vol", 50, 20), F("Bass Vol", "bass", 30), F("Brass Vol", "brass", 90), F("Sens", "sens", 70), SW("Harmonic", "harm", 1), SW("Brass", "voice", 1), DK("Diodes", "ND"), PK("In nF", "C1", 1e-3, 1, 1000), PK("Fuzz nF", "C7", 1e-3, .5, 220, .5),
         PK("Trafo H", "LM", 1, .05, 10, .05), PK("Octave nF", "C11", 1e-3, .5, 220, .5), PK("Filter nF", "C13 C14", 1e-3, .5, 100, .5), PK("Notch nF", "C12", 1e-3, .5, 220, .5), PK("hFE", "H", 1, 50, 900, 10), SUP()]
GAINKEY, OUT, LIMIT = "sens", 4.0, 40
LET = "gb = 1/(R9+PB*lin(bass)*(1-lin(bass)))\ngk = 1/(R10+par(PR*lin(brass)+0.001,PR*(1-lin(brass))+ifgt(harm,0.5,par(R28,R20),R28)))"
_in = "R IN 0 R1\nC IN {b} C1\nR {b} 0 R2\nR {c} {b} R3\nR VC {c} R4\nR {e} 0 R5\nQ {c} {b} {e} N H\nC {e} {d} C2\nR {d} 0 PB\nC {c} {t} C3\nR {t} {g} PS*(1-lin(sens))\nR {g} 0 PS*lin(sens)\n"
_oct = """C {i} b4 C5
R c4 b4 R12
R VA c4 R13
R e4 0 R15
Q c4 b4 e4 N H
C c4 0 C7
R VA c5 R14
R e5 0 R17
Q c5 c4 e5 N H
C c5 A C9
C e5 B C8
D L A $ND
D B L $ND
D A M $ND
D M B $ND
R M m1 RW
L m1 x 2*LM
R L l1 RW
L l1 x 2*LM
L x B -LM
C m1 l1 C11
R m1 l1 ifgt(harm,0.5,42,90)
R m1 p 4700
R p 0 4700
R l1 n 4700
R n s 4700
OA p n s
"""
_filt = """C {i} b6 C10
R VA b6 R18
R b6 0 R19
QA VA b6 r N H
R r 0 R21
R r md ifgt(voice,0.5,R22,R23)
C u md C13
C md x7 C14
R u nn ifgt(voice,0.5,R24,R25)
R nn x7 ifgt(voice,0.5,R26,R27)
C nn r C12
R c7 x7 R30
R VA c7 R31
C c7 u C15
Q c7 x7 q7 N HD
Q c7 q7 e7 N HD
R q7 e7 20000
R e7 0 R29
R u J R28
R b6 J ifgt(harm,0.5,R20,100000000)
"""
_mix = "C {i} b2 C4\nR c2 b2 R6\nR VC c2 R7\nR e2 0 R8\nQ c2 b2 e2 N H\nQA VC c2 e3 N H\nR e3 0 R11\nC e3 o C6\nR o out PV*(1-alog(vol))\nR out 0 PV*alog(vol)\n"
_sp = """C {i} b4 C5
R c4 b4 R12
R VA c4 R13
R e4 0 R15
Q c4 b4 e4 N H
C c4 0 C7
R VA c5 R14
R e5 0 R17
Q c5 c4 e5 N H
"""
STAGES = [dict(what="input transistor (its emitter, d: the clean bass), Sensitivity, gain, phase splitter", out="s", tap="d", net=_in.format(b="b", c="c", e="e", d="d", t="t", g="g") + _sp.format(i="g") + "R c5 p 4700\nR p 0 4700\nR e5 n 4700\nR n s 4700\nOA p n s\n"),
          dict(what="follower, two-voice filter", out="J", net="C IN b6 C10\nR VA b6 R18\nR b6 0 R19\nOA b6 r r\n" + _filt[_filt.index("R r md"):].replace("Q c7 q7 e7", "QA c7 q7 e7") + "~R J kk PR*(1-lin(brass))+0.001\n~R kk 0 PR*lin(brass)+0.001\n"),
          dict(what="mixer, output", out="out", net="R IN j 1/(gb+gk)\nC j b2 C4\nR c2 b2 R6\nR VC c2 R7\nR e2 0 R8\nQ c2 b2 e2 N H\nOA c2 e3 e3\nC e3 o C6\nR o out PV*(1-alog(vol))\nR out 0 PV*alog(vol)\n")]
# Four diodes and the transformer: the halves are coupled fully, so both diode pairs see one voltage v; what flows through both windings at once leaves a drop u on them. The splitter is
# stiff while its transistor carries more than the diodes take (what leaves the emitter's side is made up on the collector's), then it is off: its two resistors in series. Three unknowns.
STATE = """
static struct { float uc, v, c, w, hc, hl, v1, c1, w1; int cold, off; } X;
static struct { float dry, wet, ci, gc, gl, g, is, l, zs, zo, gs, ue, rw, wk, ro, i0, gv, bs, bo; } Y;
static float drive(float e, float bz)             /* e: the voltage before a resistance, bz: that resistance in 1/(2 is l) -> the current through it; X.v, w, c follow */
{
    /* all in nVt. w: the voltage across the sides less u, which the current they share leaves on the windings; v: across half the transformer
       b sinh w + w + u = a, u + q sinh u = p sinh w, e^-v cosh w - e^v cosh u = G v + h */
    float a = __builtin_fabsf(e) * Y.l, h = (X.hl - X.hc) * Y.wk * Y.i0, i = 0.0f, v = X.v + clampf(X.v - X.v1, -1.0f, 1.0f), u = X.c + clampf(X.c - X.c1, -1.0f, 1.0f), w = X.w + clampf(X.w - X.w1, -1.0f, 1.0f);      /* start where the last two point */
    for (int k = 0; k < 24; k++) {
        float en = cexp2(-v * CLOG2E), x = cexp2(w * CLOG2E), o = cexp2(u * CLOG2E), m = en * x, d = 1.0f / (m * o), y = d * en * o;      /* one division for three reciprocals */
        float ep = d * x * o, z = 0.5f * (x - y), c = 0.5f * (x + y), b = bz * en, p = Y.ro * en, q = Y.ro * ep;
        y = d * m;
        float t = 0.5f * (o - y), g = 0.5f * (o + y), pc = p * c, bz_ = b * z, pz = p * z, qt = q * t;
        m = MA(b, c, 1.0f);
        o = MA(q, g, 1.0f);
        d = 1.0f / MA(m, o, pc);
        float r = a - bz_ - w - u, s = pz - u - qt, dw = MA(o, r, -s) * d, du = MA(m, s, pc * r) * d;
        s = -qt - pz;
        float wv = MA(o, bz_, -s) * d, uv = MA(m, s, pc * bz_) * d;      /* how w and u follow v */
        float dv = (en * MA(z, dw, c) - ep * MA(t, du, g) - Y.gv * v - h) / (en * (c - z * wv) + ep * MA(t, uv, g) + Y.gv);
        dv = clampf(dv, -2.5f, 2.5f);
        dw = clampf(MA(wv, dv, dw), -2.5f, 2.5f);
        du = clampf(MA(uv, dv, du), -2.5f, 2.5f);
        i = 2.0f * Y.is * en * (z + c * dw - z * dv);               /* through the splitter */
        v += dv;
        w += dw;
        u += du;
        if (__builtin_fabsf(dv) < 0.15f && __builtin_fabsf(dw) < 0.15f && __builtin_fabsf(du) < 0.15f)
            break;
    }
    X.v = v;
    X.c = u;
    X.w = w;
    return e > 0.0f ? i : -i;
}
static float bridge(float u0)
{
    if (X.cold) {
        X.uc = u0;
        X.cold = X.off = 0;
    }
    float o = X.v, w = X.w, c = X.c, i = 0.0f;
    for (int k = 0; k < 2; k++) {                                   /* the splitter's transistor on or off, first as it was on the last sample */
        i = X.off ? drive(Y.ue - X.uc, Y.bo) : drive(u0 - X.uc, Y.bs);
        /* more than it carries: it is off, both its resistors feed the diodes. Off, but the resistors would leave it something to carry: it is on */
        int off = i > (Y.ue - u0) * Y.gs;
        if (off == X.off || k)
            break;
        X.off = off;
        X.v = o;
        X.w = w;
        X.c = c;
    }
    X.v1 = o;
    X.w1 = w;
    X.c1 = c;
    X.uc += i * Y.ci;
    float t = X.v / Y.l;
    t -= Y.rw * (Y.g * t + (X.hl - X.hc) * Y.wk);        /* behind the windings' resistance */
    X.hc = Y.gc * t;
    X.hl += 2.0f * Y.gl * t;
    return 2.0f * t;
}"""
DESIGN = """
    const float dt = 1.0f / (44.1f * (1 << OS_LOG2));
    float gt = 1.0f / (l_gb + l_gk);
    Y.dry = k_lin(p[P_BASS]) * l_gb * gt;
    Y.wet = k_lin(p[P_BRASS]) * l_gk * gt;
    Y.is = d_ND[0];
    Y.l = 1.0f / (d_ND[1] * CVT);
    Y.ci = dt * (r[M_C8] + r[M_C9]) / (r[M_C8] * r[M_C9]);
    Y.zs = 0.026f + r[M_R13] / r[M_H] + Y.ci;                            /* the emitter's own resistance */
    Y.zo = r[M_R14] + r[M_R17] + Y.ci;
    Y.gs = 1.0f / (r[M_R14] + r[M_R17]);
    Y.ue = (cmax(va - (va - 0.62f) * r[M_R13] / (r[M_R13] + r[M_R15] + r[M_R12] / r[M_H]), 0.7f) - 0.635f) / r[M_R17] * (r[M_R14] + r[M_R17]);      /* STEP0 counts from rest: from there to the splitter's cut-off */
    Y.ro = r[M_RW] * Y.is * Y.l;
    Y.gc = 4.0f * r[M_C11] / dt;                                    /* both halves: four times the capacitor */
    Y.gl = 0.5f * dt / r[M_LM];
    float rl = p[P_HARM] > 0.5f ? 42.0f : 90.0f;
    Y.g = Y.gc + Y.gl + 4.0f / rl;
    Y.rw = 0.5f * r[M_RW];
    Y.wk = 1.0f / (1.0f + Y.g * Y.rw);
    Y.g *= Y.wk;
    Y.i0 = 0.5f / Y.is;
    Y.gv = Y.g / Y.l * Y.i0;
    Y.bs = Y.zs * 2.0f * Y.is * Y.l;
    Y.bo = Y.zo * 2.0f * Y.is * Y.l;
    if (full) {
        X.v = X.c = X.w = X.v1 = X.c1 = X.w1 = X.hc = X.hl = 0.0f;
        X.cold = 1;
    }"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (!(X.uc > -99.0f && X.uc < 99.0f) || !(X.v > -99.0f && X.v < 99.0f) || !(X.w > -99.0f && X.w < 99.0f) || !(X.c > -99.0f && X.c < 99.0f) || !(X.hc > -1e6f && X.hc < 1e6f) || !(X.hl > -1e6f && X.hl < 1e6f)) {
        X.v = X.c = X.w = X.v1 = X.c1 = X.w1 = X.hc = X.hl = 0.0f;
        X.cold = 1;
    }
    for (int i = 0; i < n; i++) {
        float d, w = bridge(STEP0(x[i], &d));
        w = STEP1(w);
        x[i] = STEP2(Y.dry * d + Y.wet * w);
    }
}
"""
_r = _in.format(b="b", c="c", e="e", d="d", t="t", g="g").replace("R d 0 PB\n", "R d dw PB*(1-lin(bass))\nR dw 0 PB*lin(bass)\nR dw jn R9\n")
REFNET = _r + _oct.format(i="g") + _filt.format(i="s") + "R J kw PR*(1-lin(brass))\nR kw 0 PR*lin(brass)\nR kw jn R10\n" + _mix.format(i="jn").replace(" o C6", " oo C6").replace("R o out", "R oo out")
