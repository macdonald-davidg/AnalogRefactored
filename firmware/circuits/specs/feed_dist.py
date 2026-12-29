# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Feed Dist: Feedback on command. A fat distortion that feeds back on command: hold a note, switch Press on, and a tone at its pitch or an octave above swells up and stays until you let go. Put Press on a footswitch.
an orange distortion with a second player inside. While Press is on, the pitch of the note you are holding is caught, and a tone at that pitch and its octave swells up into the distortion, as an amplifier that begins to
feed back. The way of the tone: two amplifiers and a filter at 690 Hz, two holders of the note's peaks and a flip-flop find the pitch; a CD4046 at 5 V (47k, 6.8n) runs at twice the note and is steered by 470k, 47k and
.22u; a tenth of a second after Press the loop is cut and the pitch stands still. Both squares swell with 470k into 10u, are filtered, mixed by Overtone and go through a resonant filter at 1.76 kHz and 150k into the
distortion. An oscillator of 6.6 Hz shakes the pitch by a few cents. OURS: Swell (50: the 470k), Vibrato (50 as built), Press 2 = by itself, half a second into a note. transistors of gain 300; the output buffer is a
wire; the 4046 as in PLL Harmony.
"""
NAME, ID, DOC = "Feed Dist", 0x1E2, ""
from kit import *
PARTS = """R3 10k R4 150k R6 100k R7 470k R10 10k R14 22R C2 47p C3 47n C7 100n R16 68k R15 100k R17 4k7 R18 1k C6 1u PD 250k C10 470n R22 2k2 C11 10n R21 6k8 C12 100n C13 22n R23 2k2 R24 6k8 PT 20k
 C8 1u R20 470k R26 10k C9 10u R19 10k PL 20k ND 1 H 300"""
KNOBS = [F("Tone", "tone"), F("Level", "vol", 50, 20), F("Dist", "dist"), F("Overtone", "over", 40), SW("Press", "press", 2), F("Swell", "swell"), F("Vibrato", "vib"), DK("Diodes", "ND"), PK("In nF", "C3", 1e-3, 1, 1000), PK("Gain k", "R17", 1, .5, 47, .1), PK("Clip nF", "C11", 1e-3, 1, 220),
         PK("Bass nF", "C12", 1e-3, 1, 470), PK("Treble nF", "C13", 1e-3, 1, 220), SUP()]
GAINKEY, OUT = "dist", 2.0
STAGES = [dict(what="mixer and transistor booster", out="m", net="""
R IN a R3
R a 0 R4
C a b C3
R b 0 R6
Q c b e N H
R c b R7
C c b C2
R e 0 R14
R VA c R10
C c p C7
R p m R16
R m VB R15
"""), dict(what="op-amp stage", out="o", dc="VB", net="""
OS IN w o
R o j PD*alog(dist)+0.001
R j w R18
R w k R17
C k 0 C6
"""), dict(what="diodes, tone", out="w", dc="VB", net="""
C IN a0 C10
R a0 d R22
DP d 0 $ND
C d 0 C11
R d s R21
C s 0 C12
C d h C13
R h t R23
R t 0 R24
R s w PT*(1-lin(tone))+0.01
R w t PT*lin(tone)+0.01
~R w 0 390
"""), dict(what="follower, level", out="v", net="""
C IN b C8
R VB b R20
~OA b e e
!Q VA b e N H
R e 0 R26
C e f C9
R f g R19
R g v PL*(1-lin(vol))+0.001
R v 0 PL*lin(vol)+0.001
""")]
STATE = """
static struct { float hp, lp[2], s2, xl, pp, pn, was, vc, ph, env, c1, c2, k1, k2, S, z[2], ho, osc, e1, e2, lfo; } T;
static struct { int up, pd, vco, f, age, tick; } U;
static struct { float swell, vib, ra, rb, a1, a2, b0; int press; } V;
#define TMS (1000.0f / 44100.0f)"""
DESIGN = """
    V.press = pick(p[P_PRESS], 3);
    V.swell = TMS / (4700.0f * fexp2(0.06f * (50.0f - p[P_SWELL])));
    V.vib = p[P_VIB] < 1.0f ? 0.0f : 0.0033f * fexp2(0.06f * (p[P_VIB] - 50.0f));
    V.ra = 0.05f + 10.0f * (1.0f - k_lin(p[P_OVER]));        /* the pot of 10k, its wiper to ground */
    V.rb = 0.05f + 10.0f * k_lin(p[P_OVER]);
    if (full) {
        T.hp = T.lp[0] = T.lp[1] = T.s2 = T.xl = T.pp = T.pn = T.was = T.vc = T.ph = T.env = T.c1 = T.c2 = T.k1 = T.k2 = T.S = T.z[0] = T.z[1] = T.ho = T.osc = T.e1 = T.e2 = T.lfo = 0.0f;
        U.up = U.pd = U.vco = U.f = U.age = U.tick = 0;
    }"""
RUN = """
/* one sample of the tone: the note in, the tone at R4 out */
static float feed(float x)
{
    T.hp += 0.000227f * (x - T.hp);
    float a = clampf(11.0f * (x - T.hp), -4.2f, 4.2f), h, was = T.was, at = 2.0f;
    T.e1 += (a < 0.0f ? -a : a) > T.e1 ? 0.01f * ((a < 0.0f ? -a : a) - T.e1) : -0.0005f * T.e1;
    T.e2 += 0.00012f * (T.e1 - T.e2);
    U.age = T.e1 < 0.03f || T.e1 > MA(1.6f, T.e2, 0.05f) ? 0 : U.age < 1000000 ? U.age + 1 : U.age;
    T.s2 += 0.0979f * (a - T.s2);                                   /* 22k, 10n */
    /* 330k, 330k, 2.2n, 220p: 693 Hz, sharpness 1.58 */
    h = (T.s2 - 0.68238f * T.lp[0] - T.lp[1]) * 0.96538f;
    float b = MA(0.049386f, h, T.lp[0]), l = MA(0.049386f, b, T.lp[1]);
    T.lp[0] = MA(0.049386f, h, b), T.lp[1] = MA(0.049386f, b, l);
    T.xl += 0.0222f * (l - T.xl);
    float r = MA(0.673f, l - T.xl, T.xl);                           /* what the two holders get */
    T.pp += (r > T.pp ? 0.0224f : 0.00206f) * (r - T.pp), T.pn += (r < T.pn ? 0.0224f : 0.00206f) * (r - T.pn);
    T.was = l;
    if (!U.up && l > T.pp + 0.004f)
        at = clampf((l - T.pp) / (l - was + 1e-9f), 0.0f, 1.0f), at = 1.0f - at;
    int on = V.press == 1 || (V.press == 2 && U.age > 22050), down = U.up && l < T.pn - 0.004f;
    U.tick = on ? (U.tick < 100000 ? U.tick + 1 : U.tick) : 0;
    const int cut = U.tick > 4410;                                  /* the loop is open, the tone is let through */
    /* the loop */
    T.lfo += 6.0f * 6.56f / 44100.0f;
    T.lfo -= T.lfo > 6.0f ? 6.0f : 0.0f;
    float w6 = T.lfo * (1.0f / 3.0f) - 1.0f, sn = 4.0f * w6 * (1.0f - (w6 < 0.0f ? -w6 : w6));
    float t = 0.0f, h1 = 0.0f, h2 = 0.0f;
    for (int e = 0; e < 3; e++) {
        float vn = !cut && U.pd > 0 ? MA(0.0909f, 5.0f - T.vc, T.vc) : !cut && U.pd < 0 ? MA(-0.0909f, T.vc, T.vc) : T.vc, f = MA(V.vib, sn, vn - 1.5f) * (2.0f * 493.7f / 44100.0f), w = 1.0f - t;
        f = clampf(f, 0.0f, 0.5f);
        int k = 0;
        if (at - t < w)
            w = at - t < 0.0f ? 0.0f : at - t, k = 1;
        if (f > 1e-7f && (1.0f - T.ph) < w * f)
            w = (1.0f - T.ph) / f, k = 2;
        t += w, T.ph += f * w, h1 += U.f ? w : 0.0f, h2 += U.vco ? w : 0.0f;
        if (!cut && U.pd)
            T.vc += w * (TMS / 113.7f) * ((U.pd > 0 ? 5.0f : 0.0f) - T.vc);
        if (!k)
            break;
        if (k == 1) {
            U.up = 1, at = 2.0f;
            U.pd += U.pd < 1;
        } else {
            T.ph = 0.0f, U.vco = !U.vco;
            if (U.vco) {
                U.f = !U.f;
                if (U.f)
                    U.pd -= U.pd > -1;
            }
        }
    }
    if (down)
        U.up = 0;
    /* the envelope and the two squares: 10k up to it and 10k on, 10k down; 47n and 22n; 1u; the pot; 10k each into 22n */
    T.env += on ? V.swell * (9.0f - T.env) : -0.00227f * T.env;
    float E = T.env > 0.6f ? T.env - 0.6f : 0.0f, i1, i2;
    if (E == 0.0f && T.S < 1e-6f && T.S > -1e-6f && T.osc < 1e-6f && T.osc > -1e-6f)
        return T.osc = 0.0f;
    const float ga = 1.0f / V.ra + 0.1f, gb = 1.0f / V.rb + 0.1f, q1 = TMS / 0.047f, q2 = TMS / 0.022f;
    float s1 = MA(0.05f, h1, 0.1f * (1.0f - h1)), s2 = MA(0.05f, h2, 0.1f * (1.0f - h2));
    T.c1 = (T.c1 + q1 * (0.05f * h1 * E + ga * T.k1 + 0.1f * T.S)) / (1.0f + q1 * (s1 + ga));
    T.c2 = (T.c2 + q2 * (0.05f * h2 * E + gb * T.k2 + 0.1f * T.S)) / (1.0f + q2 * (s2 + gb));
    i1 = ga * (T.c1 - T.k1) - 0.1f * T.S, i2 = gb * (T.c2 - T.k2) - 0.1f * T.S;
    T.k1 += TMS * i1, T.k2 += TMS * i2;
    T.S = MA(q2, 0.1f * (T.c1 - T.k1 + T.c2 - T.k2), T.S) / (1.0f + 0.3f * q2);
    /* 10k, 10k, 82n to the follower, 1n: 1758 Hz, sharpness 4.53 */
    float in = cut ? T.S : 0.0f;
    h = (in - 0.34655f * T.z[0] - T.z[1]) * 0.95772f;
    b = MA(0.12589f, h, T.z[0]), l = MA(0.12589f, b, T.z[1]);
    T.z[0] = MA(0.12589f, h, b), T.z[1] = MA(0.12589f, b, l);
    T.ho += 0.00646f * (l - T.ho);
    return l - T.ho;
}
static void run(float *x, int n)
{
    net_left = NET_WORK; net_extra = NET_EXTRA;
    const int m = 1 << OS_LOG2;
    float *a = &T.hp;
    for (unsigned i = 0; i < sizeof(T) / 4; i++)
        if (!(a[i] > -1e3f && a[i] < 1e3f)) {
            for (unsigned k = 0; k < sizeof(T) / 4; k++)
                a[k] = 0.0f;
            break;
        }
    for (int i = 0; i < n; i += m) {
        float s = 0.0f, o = T.osc, d;
        for (int k = 0; k < m; k++)
            s += x[i + k];
        s = feed(s * (1.0f / (float)m));                             /* it listens all the time, or it would not know the pitch when Press comes */
        T.osc = s, d = (s - o) * (1.0f / (float)m);
        for (int k = 0; k < m; k++) {
            o += d;
            x[i + k] = STEP3(STEP2(STEP1(STEP0(MA(1.0f / 15.0f, o, x[i + k])))));
        }
    }
}
"""
