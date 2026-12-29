/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Moving filters (WAH slot), our own design. Mode 0: the picking moves the filter, up or down (Range below zero); 1: a wave does; 2: eight steps in time; 3: a new random place
 * at every step. Type 0 low-pass, 1 band-pass, 2 high-pass, 3 the band cut out. Two filters in a row with Slope 1. Trapezoidal state-variable filters: stable while they are swept. */
#include "../sdk/fx.h"
enum { P_MODE, P_SENS, P_RANGE, P_FREQ, P_Q, P_TYPE, P_ATT, P_REL, P_RATE, P_PATT, P_SLOPE, P_MIX, P_LEVEL, P_SYNC, NK };
static struct { float z[2][2], env, u, g, r, par[3], sl; } ST;
static struct { uint32_t ph, seed; int step, clean; float hold; } S;
static const uint8_t patt[8][8] = { { 0, 1, 2, 3, 4, 5, 6, 7 }, { 7, 6, 5, 4, 3, 2, 1, 0 }, { 0, 2, 4, 7, 5, 3, 1, 4 }, { 0, 7, 0, 5, 0, 7, 3, 5 }, { 7, 0, 0, 5, 0, 0, 7, 0 }, { 0, 0, 7, 7, 2, 2, 5, 5 }, { 7, 4, 1, 7, 4, 1, 7, 1 }, { 1, 3, 1, 6, 1, 3, 7, 0 } };
static void aim(const float *p, float *q)
{
    float m = k01(p[P_MIX]);
    q[0] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f), q[1] = m, q[2] = 1.0f - m;
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    ST.g = 0.03f, ST.r = 0.5f;
    S.ph = 0, S.seed = 7, S.step = 0, S.clean = 1, S.hold = 0.5f;
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            ctl(params, beat);
        return;
    }
    int start = S.clean;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        ctl(params, beat);
    S.clean = 0;
    int mode = (int)(clampf(params[P_MODE], 0.0f, 3.0f) + 0.5f), ty = (int)(clampf(params[P_TYPE], 0.0f, 3.0f) + 0.5f), pt = (int)(clampf(params[P_PATT], 1.0f, 8.0f) + 0.5f) - 1;
    float q[3], o[3], d[3], pk = 0.0f, to;
    aim(params, q);
    for (int i = 0; i < 3; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    for (int i = 0; i < N; i++) {                                   /* listens to the clean guitar */
        float a = clampf(key[2 * i], -8.0f, 8.0f);
        a = a < 0.0f ? -a : a;
        pk = a > pk ? a : pk;
    }
    float at = sec_pole(clampf(params[P_ATT], 1.0f, 500.0f) * 0.001f, N / FS), re = sec_pole(clampf(params[P_REL], 10.0f, 2000.0f) * 0.001f, N / FS);
    uint32_t was = S.ph;
    S.ph += turns(rate_hz(params[P_RATE], params[P_SYNC] >= 0.5f, *beat, 0.05f, 20.0f), N / FS);
    if (S.ph < was) {
        S.step = (S.step + 1) & 7;
        S.hold = 0.5f + 0.5f * noise(&S.seed);
    }
    if (mode == 0) {
        ST.env += (pk > ST.env ? at : re) * (pk - ST.env);
        to = ST.env * db2lin(0.48f * clampf(params[P_SENS], 0.0f, 100.0f) - 6.0f);
        to = to / (0.6f + to) * 1.35f;                              /* soft at the end */
        to = to > 1.0f ? 1.0f : to;
    } else {
        to = mode == 1 ? 0.5f + 0.5f * wave(S.ph - 0x40000000u) : mode == 2 ? (float)patt[pt][S.step] * (1.0f / 7.0f) : S.hold;
        if (mode > 1)                                               /* Attack and Release round the corners of the steps */
            to = ST.env += (to > ST.env ? at : re) * (to - ST.env);
        else
            ST.env = to;
    }
    float f = clampf(params[P_FREQ], 60.0f, 4000.0f) * dsp_exp2(clampf(params[P_RANGE], -100.0f, 100.0f) * 0.045f * to), s, cs;
    dsp_sincos(DSP_PI * clampf(f, 40.0f, 12000.0f) / FS, &s, &cs);
    float g1 = s / cs, r1 = 1.0f / clampf(params[P_Q], 0.5f, 15.0f), g = start ? g1 : ST.g, r = start ? r1 : ST.r, dg = (g1 - g) * (1.0f / N), dr = (r1 - r) * (1.0f / N);
    float a = ST.z[0][0], b = ST.z[0][1], a2 = ST.z[1][0], b2 = ST.z[1][1], sl = ST.sl, dsl = ((params[P_SLOPE] >= 0.5f ? 1.0f : 0.0f) - sl) * (0.2f / N);
    for (int i = 0; i < N; i++) {
        float x = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f)), h = 1.0f / (1.0f + g * (g + r)), y = x, c = 1.0f;
        for (int k = 0; k < 2; k++) {
            float *p = k ? &a2 : &a, *z = k ? &b2 : &b, v1 = (*p + g * (y - *z)) * h, v2 = *z + g * v1, w;
            *p = 2.0f * v1 - *p, *z = 2.0f * v2 - *z;
            w = ty == 0 ? v2 : ty == 1 ? (r < 0.4f ? 1.6f * r + 0.36f : 1.0f) * v1 : ty == 2 ? y - r * v1 - v2 : y - r * v1;
            w = 2.0f * ftanh(0.5f * w);
            y = MA(c, w - y, y);
            c = sl;
        }
        y = MA(o[1], y, o[2] * x) * o[0];
        buf[2 * i] = buf[2 * i + 1] = y;
        g += dg, r += dr, sl += dsl, o[0] += d[0], o[1] += d[1], o[2] += d[2];
    }
    ST.z[0][0] = a, ST.z[0][1] = b, ST.z[1][0] = a2, ST.z[1][1] = b2, ST.g = g, ST.r = r, ST.sl = sl;
}
