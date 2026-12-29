/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Ring modulator and frequency shifter (MOD slot). Mode 0: ring (sum and difference tones only), 1: with the original left in (amplitude modulation), 2: every
 * partial moved up by Freq, 3: down, 4: up on the left and down on the right. The shifter splits the signal in two copies a quarter turn apart with two chains
 * of all-passes (Hilbert pair, 8 sections). Our own design up to here; three rougher ones, at twice the rate because they clip:
 * 5: the volume pot, an amplifier of 48 that hits +-13.5 V, a multiplier MC1495 (10k, 3.3k, 1.14 mA: .0289 / V for its one output) with 2.7 V of the
 *    Wien bridge's sine, then a transistor that shorts the ring while the note is weak (Squelch; opens in 20 ms, closes in 200) and a second amplifier of 48 that clips again. Its Modulation pot is Mix.
 * 6, 7: our own analyzer: an amplifier of 30 that runs into its supply, a multiplier, 1k and 47 nF (3.4 kHz); 7 with a filter, two poles at 716 Hz (22k, 22k, 15 and 6.8 nF), for bells without the hash.
 * The zener diodes in the bridge's corner hold its sine; trimmed as meant it is nearly pure, so it is a pure one here. */
#include "../sdk/fx.h"
#include "ringmod.h"
#include "half.h"
#define NF (int)(sizeof(K_filter) / sizeof(bq_t))
#define NP (int)(sizeof(K_plain) / sizeof(bq_t))
_Static_assert(NF <= 3 && NP <= 3, "zf");
enum { P_MIX, P_FREQ, P_FINE, P_MODE, P_RATE, P_DEPTH, P_FEED, P_HICUT, P_LEVEL, P_DRIVE, P_SQ, NK };
static struct { float z[2][8], hc[2], par[4], fb, f, last, os[4][3], hp, vg, od, ka, kb, zf[3][2]; } ST;
static struct { uint32_t ph, lfo; int clean, was; } S;
static const float ap[2][4] = { { 0.6923878f, 0.93606543f, 0.98822952f, 0.99874885f }, { 0.40219212f, 0.85617109f, 0.97229095f, 0.99528848f } };

static void aim(const float *p, float *q)
{
    float m = k01(p[P_MIX]), l = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
    q[0] = l * (m < 0.5f ? 1.0f : 2.0f - 2.0f * m), q[1] = l * (m < 0.5f ? 2.0f * m : 1.0f), q[2] = 0.85f * k01(p[P_FEED]), q[3] = hz_pole(clampf(p[P_HICUT], 1000.0f, 16000.0f));
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    ST.f = clampf(params[P_FREQ] + params[P_FINE], 0.0f, 5000.0f);
    S.ph = S.lfo = 0, S.clean = 1, S.was = 0;
}
INL float chain(const float *restrict a, float *restrict z, float x)    /* four sections in z^-2: y = a^2 (x + y2) - x2 */
{
    for (int k = 0; k < 4; k++) {
        float y = MA(a[k] * a[k], x, z[k]);
        z[k] = MA(a[k] * a[k], y, -x);
        x = y;
    }
    return x;
}
/* the rough ones; left and right together, as such pedals have one jack */
static __attribute__((noinline)) void vintage(float *restrict buf, const float *restrict params, int mode, uint32_t ph, uint32_t inc, uint32_t di)
{
    const float pot = clampf(params[P_DRIVE], 0.0f, 100.0f), vol = (dsp_exp2(0.0633985f * pot) - 1.0f) * 0.0125f, od1 = (mode == 5 ? 48.0f : 30.0f) * (pot > 50.0f && mode != 5 ? 1.0f + 0.02f * (pot - 50.0f) : mode == 5 ? vol : 0.02f * pot);
    const float m = k01(params[P_MIX]), lv = 0.02f * clampf(params[P_LEVEL], 0.0f, 100.0f), rest = 4.0f - 0.08f * clampf(params[P_SQ], 0.0f, 100.0f);
    float ka, kb, od = ST.od, odv = (od1 - od) * (1.0f / N), hp = ST.hp, vg = ST.vg, ga = 1.0f;
    ST.od = od1;
    if (mode == 5) {                                                /* 47k from each side to the pot's ends, wiper to ground, 47k on, 47k to ground behind */
        float a = 1.0f / (2.0f + 47.0f / (50.0f * (1.0f - m) + 0.01f)), b = 1.0f / (2.0f + 47.0f / (50.0f * m + 0.01f)), s = 1.0f / (3.0f - a - b);
        ka = a * s, kb = b * s;
    } else
        ka = 0.1f * (1.0f - m), kb = m;
    const float out = lv * (mode == 5 ? 0.3f : 0.5f);
    ka *= out, kb *= out;
    float g0 = ST.ka, g1 = ST.kb, d0, d1;
    d0 = 0.2f * (ka - g0) * (1.0f / N), d1 = 0.2f * (kb - g1) * (1.0f / N);
    ST.ka = MA(0.2f, ka - g0, g0), ST.kb = MA(0.2f, kb - g1, g1);
    for (int i = 0; i < N; i++) {
        float x = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f)), y[2], w[2], v = 0.0f;
        od += odv, g0 += d0, g1 += d1;
        hp = MA(0.0014f, x - hp, hp);
        x = (x - hp) * od;
        y[0] = half_(hb_b, ST.os[0], x), y[1] = half_(hb_b + 1, ST.os[1], x);
        for (int k = 0; k < 2; k++) {
            float u = clampf(y[k], -13.5f, 13.5f), c = wave(ph + 0x40000000u);
            ph += inc >> 1;
            v += 0.5f * u;
            w[k] = mode == 5 ? clampf(ga * 0.0289f * 0.723f * 2.68f * 48.0f * u * c, -13.5f, 13.5f) : 0.16f * u * c;
        }
        inc += di;
        float r = 0.5f * (half_(hb_b, ST.os[2], w[1]) + half_(hb_b + 1, ST.os[3], w[0]));
        if (mode == 5) {                                            /* rectifier times ten on top of what the trimmer gives (Squelch 0: just open), 1k and 10k at 20 uF; the transistor lets go at -4 V, 40 ohms at 0 */
            float to = clampf(MA(10.0f, v < 0.0f ? -v : v, rest), 0.0f, 13.0f), o;
            vg = MA(to > vg ? 0.00113f : 0.0f, to - vg, vg - 0.000113f * vg);
            o = clampf(1.0f - 0.25f * vg, 0.0f, 1.0f);
            ga = 1.0f / (1.0f + 1175.0f * o);
        } else {
            const bq_t *q = mode == 7 ? K_filter : K_plain;
            for (int k = 0; k < (mode == 7 ? NF : NP); k++)
                r = bq_run(&q[k], ST.zf[k], r);
        }
        buf[2 * i] = buf[2 * i + 1] = MA(g0, v, g1 * r);
    }
    ST.hp = hp, ST.vg = vg;
    S.ph = ph;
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
    int mode = (int)(clampf(params[P_MODE], 0.0f, 7.0f) + 0.5f);
    float q[4], d[4], g[4];
    aim(params, q);
    for (int i = 0; i < 4; i++)
        g[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - g[i], g[i]), d[i] = (ST.par[i] - g[i]) * (1.0f / N);
    S.lfo += turns(clampf(params[P_RATE], 0.05f, 10.0f), N / FS);
    float f0 = ST.f, to = clampf(params[P_FREQ] + params[P_FINE], 0.0f, 5000.0f) * dsp_exp2(1.5f * k01(params[P_DEPTH]) * wave(S.lfo));
    float f1 = MA(0.15f, to - f0, f0);
    ST.f = f1;
    uint32_t ph = S.ph, inc = turns(f0, 1.0f / FS), di = (uint32_t)(int32_t)((f1 - f0) * (4294967296.0f / FS / N));
    if (mode > 4) {
        if (S.was < 5)
            ST.ka = ST.kb = ST.od = 0.0f;
        S.was = mode;
        vintage(buf, params, mode, ph, inc, di);
        return;
    }
    S.was = mode;
    float fb = ST.fb, h0 = ST.hc[0], h1 = ST.hc[1], old = ST.last;
    for (int i = 0; i < N; i++) {
        float x = clampf(buf[2 * i], -8.0f, 8.0f), v = MA(g[2], fb, x), c = wave(ph + 0x40000000u), s = wave(ph), a, b;
        ph += inc, inc += di;
        if (mode < 2)
            a = b = mode ? 0.6f * v * (1.0f + c) : 1.41f * v * c;
        else {
            /* odd and even samples have their own memory: the sections work in steps of two samples */
            int e = i & 1;
            float re = chain(ap[0], &ST.z[0][4 * e], old), im = chain(ap[1], &ST.z[1][4 * e], v);
            float up = MA(c, re, s * im), dn = MA(c, re, -s * im);
            a = mode == 3 ? dn : up, b = mode == 2 ? up : dn;
        }
        old = v;
        h0 = MA(g[3], a - h0, h0), h1 = MA(g[3], b - h1, h1);
        fb = ftanh(0.5f * (h0 + h1));
        buf[2 * i] = MA(g[0], x, g[1] * h0), buf[2 * i + 1] = MA(g[0], x, g[1] * h1);
        for (int k = 0; k < 4; k++)
            g[k] += d[k];
    }
    S.ph = ph, ST.fb = fb, ST.hc[0] = h0, ST.hc[1] = h1, ST.last = old;
}
