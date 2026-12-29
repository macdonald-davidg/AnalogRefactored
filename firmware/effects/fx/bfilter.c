/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Envelope filter for the bass guitar (WAH slot), our own design: a low-pass of four poles the picking opens, or a band-pass, with the lows and the clean string kept beside it, each with its own
 * knob. The level is taken from the clean bass through a filter that hears the string, not the pick noise; the way down can be long without fluttering on low notes, because the peak is held for
 * a whole turn of a low B. */
#include "../sdk/fx.h"
enum { P_SENS, P_WET, P_DRY, P_DECAY, P_Q, P_FREQ, P_RANGE, P_TYPE, P_ATT, P_KEEP, P_DRIVE, P_LEVEL, NK };
enum { K_WET, K_DRY, K_KEEP, K_LV, K_DR, NS };
static struct { float z[3], w[2], lp[2], sl, pk[24], env, g, r, k[NS]; } ST;
static struct { int at, clean; } S;
static void aim(const float *p, float *q)
{
    q[K_WET] = 0.02f * clampf(p[P_WET], 0.0f, 100.0f), q[K_DRY] = 0.01f * clampf(p[P_DRY], 0.0f, 100.0f), q[K_KEEP] = 0.01f * clampf(p[P_KEEP], 0.0f, 100.0f), q[K_LV] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f), q[K_DR] = dsp_exp2(4.0f * k01(p[P_DRIVE]));
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.k);
    ST.g = 0.02f, ST.r = 1.0f, S.at = 0, S.clean = 1;
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            ctl(params, 0);
        return;
    }
    int start = S.clean;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        ctl(params, 0), start = 1;
    S.clean = 0;
    float q[NS], o[NS], d[NS], p = 0.0f, sl = ST.sl;
    aim(params, q);
    for (int i = 0; i < NS; i++)
        o[i] = ST.k[i], ST.k[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.k[i] - o[i]) * (1.0f / N);
    for (int i = 0; i < N; i++) {
        sl = MA(0.1f, clampf(key[2 * i], -8.0f, 8.0f) - sl, sl);     /* 740 Hz */
        float a = sl < 0.0f ? -sl : sl;
        p = a > p ? a : p;
    }
    ST.sl = sl, ST.pk[S.at] = p, S.at = S.at == 23 ? 0 : S.at + 1;
    for (int i = 0; i < 24; i++)                                    /* 35 ms */
        p = ST.pk[i] > p ? ST.pk[i] : p;
    ST.env = MA(p > ST.env ? sec_pole(clampf(params[P_ATT], 1.0f, 200.0f) * 1e-3f, N / FS) : sec_pole(clampf(params[P_DECAY], 20.0f, 2000.0f) * 1e-3f, N / FS), p - ST.env, ST.env);
    float to = ST.env * db2lin(0.42f * clampf(params[P_SENS], 0.0f, 100.0f) - 4.0f), s, c;
    to = to / (0.7f + to) * 1.3f, to = to > 1.0f ? 1.0f : to;
    float f = clampf(params[P_FREQ], 40.0f, 2000.0f) * dsp_exp2(clampf(params[P_RANGE], -100.0f, 100.0f) * 0.05f * to);
    dsp_sincos(DSP_PI * clampf(f, 30.0f, 9000.0f) / FS, &s, &c);
    const int band = params[P_TYPE] >= 0.5f;
    float g1 = s / c, r1 = 1.0f / clampf(params[P_Q], 0.5f, 12.0f), g = start ? g1 : ST.g, r = start ? r1 : ST.r, dg = (g1 - g) * (1.0f / N), dr = (r1 - r) * (1.0f / N);
    float a = ST.z[0], b = ST.z[1], a2 = ST.w[0], b2 = ST.w[1], l0 = ST.lp[0], l1 = ST.lp[1];
    const float kl = hz_pole(120.0f);
    for (int i = 0; i < N; i++) {
        float x = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f)), u = x * o[K_DR];
        u = u / fsqrt(MA(0.25f * u, u, 1.0f)) * (1.0f / (0.6f * o[K_DR] + 0.4f));
        float h = 1.0f / (1.0f + g * (g + r)), v1 = (a + g * (u - b)) * h, v2 = b + g * v1;
        a = 2.0f * v1 - a, b = 2.0f * v2 - b;
        float y = band ? v1 * (r < 0.5f ? 1.4f * r + 0.3f : 1.0f) : v2, h2 = 1.0f / (1.0f + g * (g + 1.4142f));          /* the second pair of poles without a hump */
        v1 = (a2 + g * (y - b2)) * h2, v2 = b2 + g * v1;
        a2 = 2.0f * v1 - a2, b2 = 2.0f * v2 - b2;
        y = band ? y : v2;
        y = 2.0f * ftanh(0.5f * y);
        l0 = MA(kl, x - l0, l0), l1 = MA(kl, l0 - l1, l1);
        y = o[K_LV] * MA(o[K_WET], y, MA(o[K_DRY], x, o[K_KEEP] * l1));
        buf[2 * i] = buf[2 * i + 1] = y;
        g += dg, r += dr;
        for (int j = 0; j < NS; j++)
            o[j] += d[j];
    }
    ST.z[0] = a, ST.z[1] = b, ST.w[0] = a2, ST.w[1] = b2, ST.lp[0] = l0, ST.lp[1] = l1, ST.g = g, ST.r = r;
}
