# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Vibe: Lamp-driven throb. The throbbing lamp-driven swirl of the late 1960s. Chorus mixes the dry sound in, Vibrato is only the moving one.
transistor preamplifier, four phase splitters with staggered capacitors and light-dependent resistors around one pulsing lamp. Mode: 0 Chorus (with the dry signal), 1 Vibrato. The audio path follows the circuit, the
phase splitters' distortion and clipping included. 12.7, 6.9, 7.7 and 6.2 kOhm in full light (LDR min k sets the first, the others follow), 2.8, 2.6, 3.3 and 4.2 MOhm in the dark; Speed ends at 7.6 Hz as there. How the
light moves is OUR MODEL: a sine drives the lamp, whose brightness follows with a thermal lag and a power law, and the LDRs follow the light faster than the dark. Speed 0 holds the lamp still.
"""
NAME, ID, DOC, SLOT = "Vibe", 0x138, "", "MOD"
from kit import *
PARTS = """R4 1M2 R5 1M2 R6 100k R7 47k R8 6k8 R9 4k7 R10 3k3 R11 1k2 R12 75k R13 75k R14 47k R15 220k R16 4k7 R20 4k7 R21 4k7 R22 4k7 R26 4k7 R27 4k7 R28 4k7 R32 4k7 R33 4k7 R34 4k7
 C1 1u C2 1u C3 10u C4 330p C5 1u C7 15n C10 220n C13 470p C16 4n7 PP 50k PV 100k H 400 LAG 45 RL 12.7"""
KIT_UNUSED = "R12 R13 R14 R15 C5 PP".split()
KNOBS = [F("Speed", "speed", 40), F("Intensity", "depth", 60), F("Volume", "vol", 70, 20), SW("Mode", "mode", 1), F("Offset", "bias", 50), PK("Stage 1 nF", "C7", 1e-3, 1, 220, .5), PK("Stage 2 nF", "C10", 1e-3, 5, 2200, 5), PK("Stage 3 pF", "C13", 1e-6, 50, 10000, 10),
         PK("Stage 4 nF", "C16", 1e-3, .5, 100, .1), PK("Lamp ms", "LAG", 1, 5, 200), PK("LDR min k", "RL", 1, 1, 50)]
OS, OUT, GAINKEY, HOLD, VDROP, LIMIT = 1, 0.7, "vol", dict(speed=0), 0.0, 85
RAILS = {"VH": "15"}
# the held lamp: brightness b = (0.25 + 0.5 offset)^1.7 of full, R = RL b^-0.9
LET = "bh = 0.25+0.005*bias\nrh = RL*pw153(1/bh)\nr1 = par(rh,2790)"
_pre = """C IN b C1
Q c b e N H
R c k5 R5
R k5 VH R6
C k5 0 C3
Q c2 c e2 N H
R VH c2 R7
C c2 0 C4
R e2 0 R8
R e2 kb 0.001
C kb 0 C2
R b kb R4
Q c3 c2 e3 N H
R VH c3 R9
R e3 e R10
R e 0 R11
"""
STAGES = [dict(what="preamplifier, the last transistor without its saturation, which made the solver work ten times as long; out: its emitter output", out="e3", net=_pre.replace("Q c3", "QA c3") + "~C e3 z0 1\n~R z0 z1 R12+R13\n~R z1 0 5\n~R z0 z2 r1+R16\n~C z2 c3 C7\n"),
          dict(what="output pot", out="w", low=True, net="~DP IN 0 NONE\nC IN a 1\nR a w PV*(1-lin(vol))\nR w 0 PV*lin(vol)\n")]
STATE = """
static struct { float q[4], l[4], y[4], p[4], a[4], n[4], ph, lamp, ldr; } X;      /* the stages' capacitors, the splitters' ln(current), what the light sets at the end of the last block; oscillator, filament, photoresistor */
static struct { float g[4], t[4], k[4], h, up, dp, amp, off, a, rl, mix, wet, z, top; int run; } Y;
#define IQ 0.785f                                                   /* mA in a splitter at rest */
#define TT 0.0517f                                                  /* its two junctions in series: 2 VT */
static __attribute__((noinline)) void light(float b)                                          /* the light -> each stage's conductance y behind its photoresistor and what follows from it */
{
    static const float lit[4] = { 1.0f, 0.540f, 0.606f, 0.490f }, dark[4] = { 1.0f / 2790.0f, 1.0f / 2590.0f, 1.0f / 3320.0f, 1.0f / 4160.0f };
    float c = fexp2(0.9f * 1.7f * clog2(cmax(b, 0.004f))) / Y.rl;
    for (int j = 0; j < 4; j++) {
        float y = 1.0f / (Y.z + 1.0f / (c / lit[j] + dark[j])), p = 1.0f / (y + Y.g[j]), e = Y.h + (1.0f + Y.k[j]) * y * Y.g[j] * p;
        X.y[j] = y;
        X.p[j] = p;
        X.a[j] = 1.0f / (e * TT);                                   /* e: what the splitter before drives */
        X.n[j] = CLN2 * clog2(X.a[j] * IQ);
    }
}"""
DESIGN = """
    static const uint8_t cn[4] = { M_C7, M_C10, M_C13, M_C16 };
    const float fs2 = 2.0f * 44.1f * (1 << OS_LOG2);
    for (int i = 0; i < 4; i++) {
        Y.t[i] = 1.0f / (fs2 * r[cn[i]]);
        Y.g[i] = 1.0f / Y.t[i];                                     /* the current from the emitter to the capacitor also passes the transistor: the collector does not feel it */
    }
    Y.k[0] = r[M_R9] * (1.0f / (r[M_R10] + r[M_R11]) + 0.5f / (r[M_R12] + 50.0f));
    Y.k[1] = Y.k[2] = Y.k[3] = 1.147f;                              /* the splitter also feeds its bias network: 4.7 k / (100 k || 47 k) */
    Y.h = 1.147f / 4.7f;
    Y.top = 7.5f;                                                   /* from emitter to collector at rest */
    Y.dp = 0.00145125f * 0.35f * fexp2(0.0444f * p[P_SPEED]);        /* turns per block of 64: 0.35 to 7.6 Hz */
    Y.run = p[P_SPEED] > 0.0f;
    Y.off = 0.25f + 0.005f * p[P_BIAS];
    Y.amp = 0.55f * k_lin(p[P_DEPTH]);
    Y.a = 1.45125f / r[M_LAG];
    Y.rl = r[M_RL];
    const float rm = 1.0f / (r[M_R12] + 25.0f), rw = 1.0f / (r[M_R13] + 25.0f), load = 1.0f / r[M_PV];
    Y.mix = rm / (rm + rw + load);                                  /* chorus: the middle of the mixing pot */
    Y.wet = rw / (rm + rw + load);
    const float thru = (1.0f / r[M_R14]) / (1.0f / r[M_R14] + 1.0f / r[M_R15] + load);
    Y.z = r[M_R16];
    if (p[P_MODE] > 0.5f) {
        Y.mix = 0.0f;
        Y.wet = thru;
    }
    if (full) {
        for (int i = 0; i < 4; i++)
            X.q[i] = X.l[i] = 0.0f;
        X.ph = 0.0f;
        X.lamp = X.ldr = Y.off;
        light(Y.off);
    }"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    float s, c, u = Y.off;
    if (Y.run) {
        X.ph += Y.dp;
        X.ph -= (float)(int)X.ph;
        dsp_sincos(DSP_PI * (X.ph < 0.5f ? 2.0f * X.ph : 2.0f - 2.0f * X.ph), &s, &c);
        u += Y.amp * c;
        X.lamp += Y.a * (cmax(u, 0.0f) - X.lamp);                   /* the filament */
        X.ldr += (X.lamp > X.ldr ? 0.12f : 0.035f) * (X.lamp - X.ldr);     /* about 12 ms towards the light, 40 ms back */
    } else {
        X.lamp = X.ldr = u;
    }
    if (!(X.ldr >= 0.0f && X.ldr < 9.0f) || !(X.ph >= 0.0f && X.ph <= 1.0f)) {
        X.lamp = X.ldr = Y.off;
        X.ph = 0.0f;
    }
    float at[4][4], by[4][4];
    const float w1 = 1.0f / (float)n;
    for (int j = 0; j < 4; j++)
        at[j][0] = X.y[j], at[j][1] = X.p[j], at[j][2] = X.a[j], at[j][3] = X.n[j];
    light(X.ldr);
    for (int j = 0; j < 4; j++)
        by[j][0] = (X.y[j] - at[j][0]) * w1, by[j][1] = (X.p[j] - at[j][1]) * w1, by[j][2] = (X.a[j] - at[j][2]) * w1, by[j][3] = (X.n[j] - at[j][3]) * w1;
    for (int i = 0; i < n; i++) {
        float d = STEP0(clampf(x[i], -4.0f, 4.0f)), v = d;
#pragma GCC unroll 4
        for (int j = 0; j < 4; j++) {
            float *m = at[j], y = m[0] += by[j][0], p = m[1] += by[j][1], g = Y.g[j];
            m[2] += by[j][2];
            m[3] += by[j][3];
            if (j) {                                                /* the splitter before: v + TT ln(I / IQ) = its base, I = IQ + e v + b; w = I / (e TT), one step from the last sample's logarithm */
                float b = y * g * p * X.q[j], x_ = v * (1.0f / TT) + (IQ + b) * m[2], w = cmax(x_ - X.l[j], 0.02f);
                w = cmax(w * (1.0f + x_ + m[3] - CLN2 * clog2(w)) / (w + 1.0f), 1e-3f);
                X.l[j] = x_ - w;
                v -= TT * X.l[j];
            }
            float c = cmin(Y.k[j] * v, Y.top - v), o = (v * y - g * (c + X.q[j])) * p;      /* c: the collector, upside down; it cannot go below the emitter */
            X.q[j] += 2.0f * Y.t[j] * (o - v) * y;                  /* the current into the capacitor comes from the emitter through the photoresistor and passes the transistor: the collector does not feel it */
            v = o;
        }
        x[i] = STEP1XY(Y.mix * d + Y.wet * 0.997f * v);
    }
}
"""
RUN = RUN.replace("STEP1XY", "") + """
static void run_low(float *x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = STEP1(x[i]);
}
"""
def _ps(i, n, c, rc, re, rin): return f"""Q VH b{n} f{n} N H
Q cc{n} f{n} ee{n} N H
R VH cc{n} {rc}
R ee{n} 0 {re}
R k{n} VH 100
R k{n} 0 47
R b{n} k{n} 100
C k{n} ee{n} 1
C cc{n} b{n+1} {c}
C ee{n} l{n} 1
R l{n} b{n+1} {('', 'par(0.540*rh,2590)', 'par(0.606*rh,3320)', 'par(0.490*rh,4160)')[n]}+{rin}
"""
REFNET = _pre + "C c3 b1 C7\nC e3 l0 1\nR l0 b1 r1+R16\n" + _ps(0, 1, "C10", "R20", "R21", "R22") + _ps(0, 2, "C13", "R26", "R27", "R28") + _ps(0, 3, "C16", "R32", "R33", "R34") + """Q VH b4 e4 N H
R k4 VH 68
R k4 0 47
R b4 k4 100
C k4 e4 1
R e4 0 22
C e4 wt 1
C e3 dr C5
R dr m1 R12+PP/2
R m1 wt R13+PP/2
R wt vb R14
R vb 0 R15
R m1 top ifgt(mode,0.5,100000000,0.001)
R vb top ifgt(mode,0.5,0.001,100000000)
R top out PV*(1-lin(vol))
R out 0 PV*lin(vol)
"""
