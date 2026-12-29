# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Phase: One-knob four-stage phaser. One knob of late-1970s swirl. Regen goes from softer to stronger feedback.
four all-pass stages with JFETs as moving resistors, driven by the pedal's own relaxation oscillator. Regen: Vibe 1 takes the dry signal away (pitch vibrato, a common mod). Speed 0 holds the oscillator at its centre: a
fixed phaser, moved by Bias. JFETs: Oscillator: thresholds and charging from its parts; op-amp swing 0.7 V to 0.8 V below the supply (OUR CHOICE); the 47 nF at the gates smooths it.
"""
NAME, ID, DOC, SLOT = "Phase", 0x137, "", "MOD"
from kit import *
PARTS = """R1 10k R2 470k R3 10k R4 10k R5 22k R6 10k R7 10k R8 22k R9 10k R10 10k R11 22k R12 10k R13 10k R14 22k R15 18k R16 22k R17 150k R18 150k R19 220k R20 56k R21 100k R23 510k R24 3M9 R26 150k R27 470k R28 4k7
 C1 10n C2 47n C3 47n C4 47n C5 47n C6 47n C7 47n C8 15u PS 500k PD 500k PV 50k JB 1.09 JV -1.796"""
KNOBS = [F("Speed", "speed", 30), F("Depth", "depth"), F("Bias", "bias", 50), F("Volume", "vol", 100, 20), SW("Regen", "regen", 2), SW("Vibe", "vibe", 1), PK("Stages nF", "C2 C3 C4 C5", 1e-3, 1, 470), PK("Regen k", "R15 R16", 1, 12, 100),
         PK("Fet R k", "R5 R8 R11 R14", 1, 5, 100), PK("LFO uF", "C8", 1, 1, 100, .5), SUP(8)]
OS, OUT, GAINKEY, HOLD = 1, 0.6, "vol", dict(speed=0)
RAILS = {"VB": "5.1", "VN": "5.1*R27/(R26+R27)+0.5*(va-0.8+0.7)*R26/(R26+R27)", "VW": "5.1*(0.631+0.0008*(bias-50))",
         "VG": "((5.1*R27/(R26+R27)+0.5*(va-0.8+0.7)*R26/(R26+R27))/R24+5.1*(0.631+0.0008*(bias-50))/(R23+PD*lin(depth)))/(1/R24+1/(R23+PD*lin(depth)))"}
LET = "rg = ifgt(regen,1.5,R15,ifgt(regen,0.5,R16,1000000))\nwet = R17+0"
STAGES = [dict(what="input", out="p", net="C IN p C1\nR p 0 R1+R2\n~DP p 0 NONE"),
          dict(what="mixer and output; IN is the sum of dry and wet", out="w", net="""
R IN b 75
R b c R19
QA c b VB P 300
R c 0 R20
C c v C6
R v w PV*(1-lin(vol))
R w 0 PV*lin(vol)+R21
""", dc="VB")]
STATE = "static struct { float w[4], n, vg, o4, k; int up; } X;        /* the stages' capacitors, the timing capacitor, the gates, the last stage, the last Vov */"
DESIGN = """
    if (full) {
        for (int i = 0; i < 4; i++)
            X.w[i] = 0.0f;
        X.o4 = 0.0f;
        X.n = v_VN;
        X.vg = v_VG;
        X.k = v_VG - 5.1f - r[M_JV];
        X.up = 1;
    }
    Y.c = r[M_C2] * (2.0f * 44.1f * (1 << OS_LOG2));
    Y.g = 1.0f / r[M_R5];
    Y.b = r[M_JB];
    Y.vt = r[M_JV];
    Y.rg = r[M_R7] / l_rg;
    Y.in = r[M_R2] / (r[M_R1] + r[M_R2]);
    Y.dry = p[P_VIBE] > 0.5f ? 0.0f : 1.0f;
    float t = r[M_C8] * (r[M_R28] + r[M_PS] * k_alog(100.0f - p[P_SPEED])), rb = r[M_R23] + r[M_PD] * k_lin(p[P_DEPTH]), d = 1.0f / r[M_R24] + 1.0f / rb;
    Y.a = 1.0f - fexp2(-CLOG2E * (64.0f / 44.1f) / t);              /* one block's step towards the op-amp's output */
    Y.s = 1.0f - fexp2(-CLOG2E * (64.0f / 44.1f) * d / r[M_C7]);
    Y.wn = 1.0f / (r[M_R24] * d);
    Y.wb = v_VW / (rb * d);
    Y.hi = va - 0.8f;
    Y.f = r[M_R26] / (r[M_R26] + r[M_R27]);
    Y.mid = v_VN;
    Y.run = p[P_SPEED] > 0.0f;
    (void)l_wet;"""
STATE += "\nstatic struct { float c, g, b, vt, rg, in, dry, a, s, wn, wb, hi, f, mid; int run; } Y;"
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (Y.run) {
        const float lo = 0.7f, top = X.up ? Y.hi : lo;
        X.n = MA(Y.a, top - X.n, X.n);
        float th = 5.1f * (1.0f - Y.f) + Y.f * top;
        if (X.up ? X.n >= th : X.n <= th)
            X.up = !X.up;
    } else {
        X.n = Y.mid;
    }
    X.vg = MA(Y.s, Y.wn * X.n + Y.wb - X.vg, X.vg);
    if (!(X.vg > -99.0f && X.vg < 99.0f) || !(X.n > -99.0f && X.n < 99.0f)) {
        X.vg = Y.wn * Y.mid + Y.wb;
        X.n = Y.mid;
    }
    float to = cmax(X.vg - 5.1f - Y.vt, 0.0f), k = X.k, dk = (to - k) / (float)n;
    X.k = to;
    for (int i = 0; i < n; i++) {
        k += dk;
        float in = STEP0(x[i]) * Y.in, v = in, b = Y.c + Y.g + 2.0f * Y.b * k, y = 0.0f;
#pragma GCC unroll 4
        for (int j = 0; j < 4; j++) {
            float c = Y.c * (v - X.w[j]), q = MA(b, b, -4.0f * Y.b * c);
            y = 2.0f * c / (b + fsqrt(cmax(q, 0.0f)));
            if (__builtin_expect(y > k, 0))                         /* beyond the JFET's bend: a constant current */
                y = (c - Y.b * k * k) / (Y.c + Y.g);
            X.w[j] = 2.0f * (v - y) - X.w[j];
            v = j == 1 ? MA(2.0f + Y.rg, y, -v) - Y.rg * X.o4 : 2.0f * y - v;
        }
        X.o4 = v = clampf(v, -3.0f, 3.0f);
        x[i] = STEP1(0.5f * (v + in * Y.dry));
    }
}
"""
def _st(i, o, r1, r2, c, r, g=""): return f"R {i} m{o} {r1}\nR m{o} {o} {r2}\nOA p{o} m{o} {o}\nC {i} p{o} {c}\nR p{o} VB {r}\nJN p{o} VG VB JB JV\n{g}"
REFNET = "C IN i C1\nR i q R1\nR q VB R2\nOA q a a\n" + _st("a", "o1", "R3", "R4", "C2", "R5") + _st("o1", "o2", "R6", "R7", "C3", "R8", "R o4 mo2 rg\n") + _st("o2", "o3", "R9", "R10", "C4", "R11") + _st("o3", "o4", "R12", "R13", "C5", "R14") + """
R o4 b R17
R a b ifgt(vibe,0.5,1000000000,R18)
R b c R19
Q c b VB P 300
R c 0 R20
C c v C6
R v out PV*(1-lin(vol))
R out 0 PV*lin(vol)+R21
"""
