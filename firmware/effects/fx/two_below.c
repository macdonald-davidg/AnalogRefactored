/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Fuzz with a square wave one or two octaves down (DST slot). Our own design and code, 2026-12-28; old boxes of this kind gave the idea, none gave a part.
 *
 * - The note, less rumble (30 Hz) and brightness (1.2 kHz, Track), is amplified 330 times against stops at +-4 V: a hard fuzz with almost any note.
 * - A comparator turns it into 0 and 1, holding 20 mV either way of its middle; two flip-flops halve it and halve it again.
 * - The fuzz also fills a store: 4 ms up, 90 ms down (Hold), .6 V lost on the way in. Both voices are this store switched on and off, one by the note, one by the half or the quarter of it. So both keep one
 *   strength while the note is strong, then sink and stutter together. Follow lets them sink with the note itself.
 * - Blend goes from one voice to the other at equal power. Behind it Body, a high-pass at 45 Hz, and Tone, a low-pass at 1.8 kHz, 50 as designed.
 * The switches' edges are averaged over the sample they fall in; behind the low-pass that leaves few aliases. */
#include "../sdk/fx.h"
enum { P_BLEND, P_DRIVE, P_OCT, P_HOLD, P_TRACK, P_FOLLOW, P_TONE, P_BODY, P_LEVEL, NK };
static struct { float par[7], low, hp, mid, sup, body, t1, env, last; } ST;
static struct { int clean, up, q1, q2; } S;
#define STOP 4.0f

static float times(float v) { return dsp_exp2(0.04f * (clampf(v, 0.0f, 100.0f) - 50.0f)); }                /* a quarter .. four times */
static void aim(const float *p, float *q)
{
    float s, c;
    dsp_sincos(1.5707963f * k01(p[P_BLEND]), &s, &c);
    q[0] = c, q[1] = s, q[2] = 330.0f * db2lin(0.4f * (clampf(p[P_DRIVE], 0.0f, 100.0f) - 50.0f)), q[3] = 0.0018f * clampf(p[P_LEVEL], 0.0f, 100.0f);
    q[4] = k01(p[P_FOLLOW]), q[5] = hz_pole(clampf(1800.0f * times(p[P_TONE]), 100.0f, 12000.0f)), q[6] = hz_pole(45.0f * times(100.0f - p[P_BODY]));
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    S.clean = 1, S.up = S.q1 = S.q2 = 0;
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
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e5f))
        ctl(params, 0);
    S.clean = 0;
    const int two = params[P_OCT] >= 1.5f;
    float q[7], g[7], d[7];
    aim(params, q);
    for (int i = 0; i < 7; i++)
        g[i] = ST.par[i], d[i] = 0.2f * (q[i] - g[i]) * (1.0f / N), ST.par[i] = MA(0.2f, q[i] - g[i], g[i]);
    const float kt = hz_pole(1200.0f * times(params[P_TRACK])), down = sec_pole(0.09f * times(params[P_HOLD]), 1.0f / FS);
    float low = ST.low, hp = ST.hp, mid = ST.mid, sup = ST.sup, body = ST.body, t1 = ST.t1, env = ST.env, was = ST.last;
    int up = S.up, q1 = S.q1, q2 = S.q2;
    for (int i = 0; i < N; i++) {
        const float u = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f)), m = u < 0.0f ? -u : u;
        hp = MA(0.00427f, u - hp, hp);
        low = MA(kt, u - hp - low, low);
        const float now = g[2] * low, vo = clampf(now, -STOP, STOP);
        mid = MA(0.0028f, vo - mid, mid);                           /* 20 Hz: a lopsided fuzz still finds its middle */
        const float lim = mid + (up ? -0.02f : 0.02f), a0 = up ? 1.0f : 0.0f, b0 = (two ? q2 : q1) ? 1.0f : 0.0f;
        float edge = 0.0f;
        if (up ? vo < lim : vo > lim) {
            edge = clampf((now - lim) / (now - was + (up ? -1e-9f : 1e-9f)), 0.0f, 1.0f);                  /* how much of the sample is left after it */
            up = !up;
            if (up) {
                q1 = !q1;
                if (!q1)
                    q2 = !q2;
            }
        }
        was = now;
        const float a = MA(edge, (up ? 1.0f : 0.0f) - a0, a0), b = MA(edge, ((two ? q2 : q1) ? 1.0f : 0.0f) - b0, b0);
        const float in = (vo < 0.0f ? -vo : vo) - 0.6f;
        sup = in > sup ? MA(0.00565f, in - sup, sup) : MA(-down, sup, sup);
        env = MA(m > env ? 0.01f : 0.0003f, m - env, env);
        const float e = sup * MA(g[4], clampf(env * 6.0f, 0.0f, 1.5f) - 1.0f, 1.0f);
        const float v = e * MA(g[0], a - 0.5f, g[1] * (b - 0.5f));
        body = MA(g[6], v - body, body);
        t1 = MA(g[5], v - body - t1, t1);
        buf[2 * i] = buf[2 * i + 1] = g[3] * t1;
        for (int k = 0; k < 7; k++)
            g[k] += d[k];
    }
    ST.low = low, ST.hp = hp, ST.mid = mid, ST.sup = sup, ST.body = body, ST.t1 = t1, ST.env = env, ST.last = was;
    S.up = up, S.q1 = q1, S.q2 = q2;
}
