/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Hiss reducer (NR slot): what a gate cannot do. A low-pass that opens with the playing and closes over the hiss as a note dies, and below it an expander that turns down gently instead of shutting.
 * It listens to the clean guitar (key), so it can stand behind a distortion.
 * Both models are our own design. the note's level v follows its mean (5 ms up, 16 ms down); the
 * gain is v / (v + threshold), 6 dB down at the threshold and 2 to 1 below it, so it begins long before one hears it; what two high-passes of 4 kHz leave, measured against the level, lifts the filter by up to 18 kHz. */
#include "../sdk/fx.h"
enum { P_THRESH, P_FILTER, P_RANGE, P_RELEASE, P_KEY, P_LEVEL, P_MODEL, NK };
static struct { float env, z[2][4], g, fc, hp, lv, v, h1, h2, tr; } ST;
static struct { int clean; } S;
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    ST.g = 0.0f, ST.fc = 14.0f, ST.lv = 0.02f * clampf(params[P_LEVEL], 0.0f, 100.0f);
    S.clean = 1;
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
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        ctl(params, 0);
    S.clean = 0;
    int own = params[P_KEY] >= 0.5f;                                /* 1: listen to what comes in here */
    float pk = 0.0f, hp = ST.hp;
    for (int i = 0; i < N; i++) {
        float x = own ? 0.5f * (buf[2 * i] + buf[2 * i + 1]) : 0.5f * (key[2 * i] + key[2 * i + 1]);
        x = clampf(x, -8.0f, 8.0f);
        hp = MA(0.011f, x - hp, hp);                                /* hum below 80 Hz does not hold it open */
        x -= hp, x = x < 0.0f ? -x : x;
        pk = x > pk ? x : pk;
    }
    ST.hp = hp;
    int hush = params[P_MODEL] >= 0.5f;
    const float th = db2lin(clampf(params[P_THRESH], -80.0f, -10.0f));
    if (hush) {
        float v = clampf(ST.v, 0.0f, 20.0f), h1 = ST.h1, h2 = ST.h2, tr = ST.tr;
        const float per = 1.0f / (v + th);                          /* the level of the block before */
        for (int i = 0; i < N; i++) {
            float x = own ? 0.5f * (buf[2 * i] + buf[2 * i + 1]) : 0.5f * (key[2 * i] + key[2 * i + 1]), a;
            x = clampf(x, -8.0f, 8.0f), a = 0.87f * (x < 0.0f ? -x : x);     /* the ripple makes it read that much high */
            v = MA(a > v ? 0.0045f : 0.0014f, a - v, v);
            h1 = MA(0.434f, x - h1, h1), x -= h1;                   /* 4 kHz, twice */
            h2 = MA(0.434f, x - h2, h2), x -= h2;
            x = (x < 0.0f ? -x : x) * per, x = x > 1.0f ? 1.0f : x;
            tr = MA(x > tr ? 0.03f : 0.0004f, x - tr, tr);          /* 0.7 ms up, 60 ms down */
        }
        ST.v = v, ST.h1 = h1, ST.h2 = h2, ST.tr = tr;
    }
    float rl = clampf(params[P_RELEASE], 20.0f, 2000.0f) * 0.001f;
    ST.env = pk > ST.env ? MA(0.8f, pk - ST.env, ST.env) : MA(sec_pole(0.05f + 0.3f * rl, N / FS), pk - ST.env, ST.env);
    float over = lin2db(ST.env) - clampf(params[P_THRESH], -80.0f, -10.0f), flt = k01(params[P_FILTER]), rg = clampf(params[P_RANGE], 0.0f, 60.0f);
    /* the filter: fully open 24 dB above the threshold, at 700 Hz when all is quiet; the expander works from the threshold down, 1 to 2.5 */
    float o = clampf((over + 6.0f) * (1.0f / 30.0f), 0.0f, 1.0f), fc = 14.4f - flt * 4.95f * (1.0f - o), g = over < 0.0f ? clampf(1.5f * over, -rg, 0.0f) : 0.0f, slow = sec_pole(rl, N / FS);
    if (hush) {
        float w = 18000.0f * clampf(MA(20.0f, ST.tr, -0.2f), 0.0f, 1.0f);                       /* a hundredth of treble in the note begins to open it, six hundredths open it all */
        fc = flog2(dsp_exp2(14.4f - flt * 4.95f) + w), fc = fc > 14.4f ? 14.4f : fc;
        g = lin2db(ST.v / (ST.v + th)), g = g < -rg ? -rg : g;
    }
    float f0 = ST.fc, g0 = ST.g;
    ST.fc = MA(fc > f0 ? 0.55f : slow, fc - f0, f0), ST.g = MA(g > g0 ? 0.55f : slow, g - g0, g0);
    float a = db2lin(g0), b = db2lin(ST.g), da = (b - a) * (1.0f / N), lv = ST.lv, dl = 0.15f * (0.02f * clampf(params[P_LEVEL], 0.0f, 100.0f) - lv) * (1.0f / N);
    /* two poles, trapezoidal, so the corner may run; steps of tan() between the block's ends */
    float s, c, k0, k1;
    dsp_sincos(DSP_PI * clampf(dsp_exp2(f0), 100.0f, 20500.0f) / FS, &s, &c), k0 = s / c;
    dsp_sincos(DSP_PI * clampf(dsp_exp2(ST.fc), 100.0f, 20500.0f) / FS, &s, &c), k1 = s / c;
    float dk = (k1 - k0) * (1.0f / 16.0f);
    float open = clampf((ST.fc - 13.9f) * 2.5f, 0.0f, 1.0f), op0 = clampf((f0 - 13.9f) * 2.5f, 0.0f, 1.0f), dop = (open - op0) * (1.0f / N);          /* wide open: nothing in the way */
    for (int i = 0; i < N; i += 4, k0 += dk) {
        float r = 1.0f / MA(k0, k0 + 1.41421356f, 1.0f), a2 = k0 * r, a3 = k0 * a2;
        for (int j = i; j < i + 4; j++) {
            for (int ch = 0; ch < 2; ch++) {
                float *z = ST.z[ch], x = clampf(buf[2 * j + ch], -100.0f, 100.0f), v3 = x - z[1], v1 = MA(r, z[0], a2 * v3), v2 = MA(a2, z[0], MA(a3, v3, z[1]));
                z[0] = 2.0f * v1 - z[0], z[1] = 2.0f * v2 - z[1];
                buf[2 * j + ch] = MA(op0, x - v2, v2) * a * lv;
            }
            a += da, lv += dl, op0 += dop;
        }
    }
    ST.lv = lv;
}
