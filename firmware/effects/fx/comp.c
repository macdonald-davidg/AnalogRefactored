/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Two compressors of the PRE slot, from their circuit diagrams. Our own code.
 *
 * -D FET. 27k into a FET as a resistor to ground, a preamplifier, and from its output back to the gate: the ratio buttons take 0.166, 0.364, 0.562 or 0.802 of it
 * (56k 68k 56k 56k 47k), an amplifier of 11 with both polarities and two diodes, whose bias the same buttons set (150R 470R 560R 1k5 2k2 between the FET's own bias and -10 V): 0.27, 1.13,
 * 2.15, 4.89 V. All buttons in: 0.456 and 0.57 V. Then the Attack pot into 0.22 uF, and the Release pot back. With 27k and the FET at 50 per volt this gives by itself 4.7, 8.6, 13
 * and 25 to 1 at 20 dB. The loop has no delay in the original, so every sample solves it: a quadratic. The FET's own bend is taken away in the original by half the signal at the gate; Color gives it back.
 * -D OPTO. 68k into the photocell of a T4, 100k Gain behind; the lamp's amplifier listens behind the cell (compress) or in front of the 2k7 above it (limit), through
 * the 1M / 1 nF "limiter response". The cell's laws are a tested T4B's. */
#include "../sdk/fx.h"
#ifdef FET
enum { P_INPUT, P_OUTPUT, P_ATTACK, P_RELEASE, P_RATIO, P_BLEND, P_SCHP, P_COLOR, NK };
#else
enum { P_PEAK, P_GAIN, P_LIMIT, P_EMPH, P_TILT, P_SPEED, P_BLEND, P_COLOR, NK };
#endif
#ifndef VM
#define VM 85.0f
#endif
#define SWING (1.0f / (0.02125f * VM * 0.02125f * VM))               /* v of 1.275 is 60 V; VM: the largest amplitude at the lamp. OUR CHOICE, so that the ratios of a real unit come out */
static struct { float gr, sc, lamp, t[2], par[4], y, tilt; } ST;
static struct { int clean; } S;

static void aim(const float *p, float *q)
{
#ifdef FET
    q[0] = db2lin(clampf(p[P_INPUT], 0.0f, 100.0f) * 0.36f - 6.0f), q[1] = db2lin(clampf(p[P_OUTPUT], 0.0f, 100.0f) * 0.4f - 21.0f);
#else
    q[0] = dsp_exp2(MA(0.061f, clampf(p[P_PEAK], 0.0f, 100.0f), 0.7f)), q[1] = db2lin(clampf(p[P_GAIN], 0.0f, 100.0f) * 0.4f - 13.0f);
#endif
    q[2] = k01(p[P_BLEND]), q[3] = 0.12f * k01(p[P_COLOR]);
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    S.clean = 1;
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            ctl(params, 0);
        return;
    }
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f)) {
        ctl(params, 0);
        S.clean = 0;
    }
    float q[4], o[4], d[4], gr = ST.gr, sc = ST.sc;
    aim(params, q);
    for (int i = 0; i < 4; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    float a = o[0], b = o[1], mx = o[2], col = o[3];
#ifdef FET
    static const float tap_[5] = { 1.843f, 4.040f, 6.238f, 8.902f, 5.065f }, thr_[5] = { 0.77f, 1.63f, 2.65f, 5.39f, 1.07f };      /* amplifier and tap; bias and diode */
    int ra = (int)(clampf(params[P_RATIO], 0.0f, 4.0f) + 0.5f);
    float at = clampf(params[P_ATTACK], 20.0f, 2000.0f), rl = sec_pole(clampf(params[P_RELEASE], 50.0f, 1500.0f) * 1e-3f, 1.0f / FS), hp = hz_pole(clampf(params[P_SCHP], 20.0f, 500.0f));
    const float ka = 1.0f / (FS * 0.22e-6f * (470.0f + 32.05f * (at - 20.0f))), k = tap_[ra] * 2.1f, th = thr_[ra] * ka, w2 = (1.0f + ka) * (1.0f / 50.0f), i2 = 0.5f / w2, w4 = 4.0f * w2 * ka;
    for (int i = 0; i < N; i++) {                                   /* gr is the voltage at the gate above its rest, w the FET's divider: 1 + 27k * conductance */
        float x = clampf(buf[2 * i], -8.0f, 8.0f), u = x * a;
        sc = MA(hp, u - sc, sc);
        float s = u - sc, e = k * (s < 0.0f ? -s : s), w = 1.0f + 50.0f * gr;
        if (e > (gr * ka + th) / ka * w) {                          /* a diode conducts */
            float p = w2 + gr - th;
            w = i2 * (p + fsqrt(MA(p, p, w4 * e)));
            gr = (w - 1.0f) * (1.0f / 50.0f);
        }
        gr -= rl * gr;
        w = 1.0f + 50.0f * gr;
        float y = u / w, c = col * (w - 1.0f) / w;
        y = MA(c, y * y, y);                                        /* what the gate's half does not take away */
        y = 4.0f * ftanh(0.25f * y);
        ST.t[0] = MA(0.0015f, y - ST.t[0], ST.t[0]);
        y = b * (y - ST.t[0]);
        y = MA(mx, y - x, x);
        buf[2 * i] = buf[2 * i + 1] = y;
        a += d[0], b += d[1], mx += d[2], col += d[3];
    }
#else
    /* The cell is one state, gr: 40k5 (68k | 100k) over its resistance. Both its laws are read from the graphs of Kenetek's T4 tester (unit 138; pages of 2009 to 2013 in the Internet Archive):
     * resistance over the lamp's voltage from 36 to 100 V as a cubic of logarithms, and after a flash a conductance of .37 / t, that is d gr / dt = 2.7 (goal^2 - gr^2). The same constant
     * gives the 10 ms rise in Clairex's table for the CL-505L and the manual's 60 ms for half the release at 30 dB with seconds behind it: no other time is set here. */
    float sp = clampf(params[P_SPEED], 25.0f, 400.0f) * 0.01f, lim = 0.0397f * k01(params[P_LIMIT]);        /* 2k7 over 68k */
    float em = 0.7f * k01(params[P_EMPH]), hp = hz_pole(159.0f / clampf(k01(params[P_EMPH]) * 0.5f, 0.05f, 0.5f)), y1 = ST.y, lamp = ST.lamp;
    const float kq = sp * (2.7f / FS);
    float tl = hz_pole(700.0f), ti = MA(0.15f, clampf(params[P_TILT], -50.0f, 50.0f) * 0.12f - ST.tilt, ST.tilt), lo = db2lin(-ST.tilt), hi = db2lin(ST.tilt), dlo = (db2lin(-ti) - lo) * (1.0f / N), dhi = (db2lin(ti) - hi) * (1.0f / N);
    ST.tilt = ti;
    for (int i = 0; i < N; i++) {
        float x = clampf(buf[2 * i], -8.0f, 8.0f);
        float j = MA(lim, x, y1), s = MA(-em, sc = MA(hp, j - sc, sc), j), v = (s < 0.0f ? -s : s) * a * 0.55f;                                /* the lamp's amplifier, in front of the cell or of the 2k7 */
        v = v / fsqrt(MA(SWING, v * v, 1.0f));                      /* the 6AQ5 on its 275 V runs out of swing */
        lamp = v > lamp ? v : MA(-0.0045f, lamp, lamp);             /* the lamp glows on for some 5 ms: our guess */
        float l = clampf(flog2(lamp + 1e-4f) - 0.35f, -0.8f, 1.1f); /* log2 of volts / 60; 60 V make 16 dB */
        float to = dsp_exp2(MA(l, MA(l, MA(l, 3.3383f, -4.6991f), 5.1761f), 2.4083f)), sum = to + gr;
        gr = MA(clampf(kq * sum, 0.0f, 0.5f), to - gr, gr);
        float y = x / (1.0f + gr);
        y1 = y;
        y *= b;
        y = y + col * (y * y * 0.6f - y * y * y * 0.4f);
        y = 4.0f * ftanh(0.25f * y);
        ST.t[0] = MA(0.0015f, y - ST.t[0], ST.t[0]);
        y -= ST.t[0];
        ST.t[1] = MA(tl, y - ST.t[1], ST.t[1]);
        y = MA(lo, ST.t[1], hi * (y - ST.t[1]));
        lo += dlo, hi += dhi;
        y = MA(mx, y - x, x);
        buf[2 * i] = buf[2 * i + 1] = y;
        a += d[0], b += d[1], mx += d[2], col += d[3];
    }
    ST.y = y1, ST.lamp = lamp;
#endif
    ST.gr = gr, ST.sc = sc;
}
