# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Trem: Optical tremolo with shape. An optical tremolo with control over the shape: from soft pulse to hard chop, evenly spaced or limping.
optical tremolo: a lamp-and-photoresistor pair sets the gain of an inverting op-amp, and the oscillator has controls for its shape. Rate and Symmetry follow the oscillator's resistors and capacitor (Symmetry gives the
two halves their own diode path), Spacing moves its thresholds, Smooth rounds the wave. OUR MODEL: the photocoupler (a VTL5C3 type) as R = 5 kOhm (I / 10 mA)^-0.8 with 3 ms towards the light and 25 ms back; the way
Smooth and Spacing act is simplified. Rate 0 holds the light still.
"""
NAME, ID, DOC, SLOT = "Trem", 0x13A, "", "MOD"
from kit import *
PARTS = "R1 1k R2 1M R3 1k R4 47k R5 47k R6 1k R10 220k R12 2k7 R14 1k R15 1k C1 47n C2 1u C3 2.2u C5 1u C7 10u PR 100k PV 50k PY 500k RL 5 TOFF 25"
KIT_UNUSED = ("R3", "R10")
KNOBS = [F("Rate", "rate", 45), F("Depth", "depth", 60), F("Volume", "vol", 50, 20), F("Symmetry", "sym"), F("Spacing", "space"), F("Smooth", "smooth", 10), PK("LFO uF", "C7", 1, .5, 100, .5), PK("LDR ohm", "RL", 1e-3, 200, 10000, 100),
         PK("LDR ms", "TOFF", 1, 5, 200), SUP(7)]
OS, OUT, GAINKEY, HOLD = 1, 5.0, "vol", dict(rate=0)
# held light: the LED's current with the oscillator in the middle; volts: the buffer's output, 1.75 V LED
LET = """il = max((0.45*va-1.75+(0.55*va)*(1-lin(depth))*0.5)/(R15+0.3)-1.75/R14,0.005)
rh = RL*powm(il/10)"""
STAGES = [dict(what="buffer, first op-amp", out="o", net="""
R IN a R1
C a b C1
R b 0 R2
OA b e e
C e c C2
R c m R4
R m o R5
OS 0 m o 0 va/2-1.5
"""), dict(what="output", out="w", low=True, net="~DP IN 0 NONE\nC IN w C5\nR w 0 1000\n")]
STATE = """
static struct { float v, s, led, r, w; int up; } X;                  /* timing capacitor, smoothed, light, resistance, the coupling capacitor */
static struct { float au, ad, hi, lo, as, dep, va, rl, off, rf, tc, il, lim, gs, is; int run; } Y;
static float ldr(float i) { return Y.rl * fexp2(-0.8f * clog2(cmax(i, 0.002f) * 0.1f)); }
static float led_i(float v) { return cmax((v + (Y.va - v) * Y.dep - 1.75f) * Y.gs - Y.is, 0.005f); }        /* behind R15, with R14 beside it */"""
DESIGN = """
    const float tb = 64.0f / 44.1f, y = k_lin(p[P_SYM]), rr = r[M_PR] * k_alog(100.0f - p[P_RATE]);
    /* each half charges through Rate beside its part of Symmetry */
    float ru = r[M_R12] + 1.0f / (1.0f / (rr + 0.01f) + 1.0f / (r[M_PY] * (1.0f - y) + 1.0f)), rd = r[M_R12] + 1.0f / (1.0f / (rr + 0.01f) + 1.0f / (r[M_PY] * y + 1.0f));
    Y.au = 1.0f - fexp2(-CLOG2E * tb / (ru * r[M_C7]));
    Y.ad = 1.0f - fexp2(-CLOG2E * tb / (rd * r[M_C7]));
    float mid = va * (0.25f + 0.4f * k_lin(p[P_SPACE])), h = 0.17f * va;
    Y.hi = mid + h;
    Y.lo = mid - h;
    Y.as = 1.0f - fexp2(-CLOG2E * tb / (0.5f + 0.5f * clampf(p[P_SMOOTH], 0.0f, 100.0f)));
    Y.dep = 0.5f * (1.0f - k_lin(p[P_DEPTH]));
    Y.va = va;
    Y.gs = 1.0f / (r[M_R15] + 0.3f);
    Y.is = 1.75f / r[M_R14];
    Y.rl = r[M_RL];
    Y.off = 1.0f - fexp2(-CLOG2E * tb / r[M_TOFF]);
    Y.rf = r[M_R6] + r[M_PV] * k_alog(p[P_VOL]);
    Y.tc = 1.0f / (2.0f * 44.1f * (1 << OS_LOG2) * r[M_C3]);
    Y.run = p[P_RATE] > 0.0f;
    Y.il = l_il;
    Y.lim = 0.5f * va - 1.5f;
    if (full) {
        X.v = X.s = mid;
        X.led = l_il;
        X.r = l_rh;
        X.w = 0.0f;
        X.up = 1;
    }"""
RUN = """
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    if (Y.run) {
        X.v += X.up ? Y.au * (Y.va - 0.8f - X.v) : Y.ad * (0.7f - X.v);
        if (X.up ? X.v >= Y.hi : X.v <= Y.lo)
            X.up = !X.up;
        X.s += Y.as * (X.v - X.s);
        float i = led_i(X.s);
        X.led += (i > X.led ? 0.38f : Y.off) * (i - X.led);
    } else {
        X.led = Y.il;
    }
    if (!(X.led >= 0.0f && X.led < 99.0f) || !(X.v > -99.0f && X.v < 99.0f) || !(X.s > -99.0f && X.s < 99.0f)) {
        X.v = X.s = 0.5f * Y.va;
        X.led = Y.il;
    }
    float to = ldr(X.led), k = X.r, dk = (to - k) / (float)n;
    X.r = to;
    for (int j = 0; j < n; j++) {
        k += dk;
        float i = (STEP0(x[j]) - X.w) / (k + Y.tc);                 /* through the capacitor and the photoresistor */
        X.w = MA(2.0f * Y.tc, i, X.w);
        x[j] = clampf(-Y.rf * i, -Y.lim, Y.lim);
    }
}

static void run_low(float *x, int n)
{
    for (int i = 0; i < n; i++)
        x[i] = STEP1(x[i]);
}
"""
REFNET = """
R IN a R1
C a b C1
R b 0 R2
OA b e e
C e c C2
R c m R4
R m o R5
OS 0 m o 0 va/2-1.5
C o l C3
R l n rh
R n q R6+PV*alog(vol)
OS 0 n q 0 va/2-1.5
C q out C5
R out 0 1000
"""
