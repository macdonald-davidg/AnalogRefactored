/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Pitch pedal (PRE slot): bends by up to two octaves, for the expression pedal, with a dry blend for harmonies and detune. Our own design.
 * The sound is written to a line and read at another speed. When the reading point has drifted too far it jumps by a stretch of the wave that matches best
 * (largest normalised correlation, searched at a quarter of the rate) and the two are cross-faded: single notes and fifths stay smooth, big chords warble a little. */
#include "../sdk/fx.h"
enum { P_POS, P_HEEL, P_TOE, P_FINE, P_MIX, P_GLIDE, P_TONE, P_LEVEL, NK };
#define DL 8192
#define QL (DL / 4)
#define DMIN 40.0f
#define SPAN 1200                                                   /* how far a jump may reach, samples */
static struct { float lp[4], d, d2, fade, semi, par[4], tn; } ST;
static struct { float l[DL], q[QL]; } B;
static struct { uint32_t w; int clean, wait; } S;

static void wipe(void)
{
    zero(ST.lp, 4);
    zero(B.l, DL);
    zero(B.q, QL);
    ST.d = ST.d2 = 700.0f, ST.fade = 0.0f, ST.tn = 0.0f;
    S.clean = 1, S.wait = 0;
}
static float semis(const float *p)
{
    float k = k01(p[P_POS]), a = clampf(p[P_HEEL], -24.0f, 24.0f), b = clampf(p[P_TOE], -24.0f, 24.0f);
    return a + (b - a) * k + clampf(p[P_FINE], -50.0f, 50.0f) * 0.01f;
}
static void aim(const float *p, float *q)
{
    float m = k01(p[P_MIX]);
    q[0] = m < 0.5f ? 2.0f * m : 1.0f, q[1] = m < 0.5f ? 1.0f : 2.0f - 2.0f * m, q[2] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f), q[3] = 0.0f;
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    S.w = 0;
    wipe();
    aim(params, ST.par);
    ST.semi = semis(params);
}

/* best place for the other reader: the wave around delay `from` looks most like the wave around the answer, between lo and hi samples */
static float match(float from, float lo, float hi)
{
    enum { LEN = 72, MOST = SPAN / 4 + 8 };
    static float t[LEN], c[LEN + MOST];                             /* the wave now, and the stretch searched */
    uint32_t now = S.w / 4;
    int f = (int)(from * 0.25f), a = (int)(lo * 0.25f), m = (int)(hi * 0.25f) - a, best = 0;
    m = m > MOST - 1 ? MOST - 1 : m;
    float top = -1e9f, e = 1e-9f;
    for (int i = 0; i < LEN; i++)
        t[i] = B.q[(now - (uint32_t)(f + i)) & (QL - 1)];
    for (int i = 0; i < LEN + m; i++)
        c[i] = B.q[(now - (uint32_t)(a + i)) & (QL - 1)];
    for (int i = 0; i < LEN; i += 2)
        e = MA(c[i], c[i], e);
    for (int k = 0; k < m; k += 2) {                                /* every other place, every other sample; then its neighbours */
        float s = 0.0f;
        for (int i = 0; i < LEN; i += 6)
            s = MA(t[i], c[k + i], MA(t[i + 2], c[k + i + 2], MA(t[i + 4], c[k + i + 4], s)));
        float r = (s > 0.0f ? s * s : -s * s) / e;
        if (r > top)
            top = r, best = k;
        e += c[k + LEN] * c[k + LEN] - c[k] * c[k];
        e = e > 1e-9f ? e : 1e-9f;
    }
    best += a;
    /* to a fraction of a sample: compare at the full rate, three samples each way */
    int g = 4 * best;
    float t2 = -1e9f, val[17];
    int at = 0, base = (int)from;
    for (int k = 0; k < 17; k++) {
        float s = 0.0f, n2 = 1e-9f;
        for (int i = 0; i < 160; i += 4) {
            float u = B.l[(S.w - (uint32_t)(base + i)) & (DL - 1)], v = B.l[(S.w - (uint32_t)(g + k - 8 + i)) & (DL - 1)];
            s = MA(u, v, s), n2 = MA(v, v, n2);
        }
        val[k] = s > 0.0f ? s * s / n2 : -s * s / n2;
        if (val[k] > t2)
            t2 = val[k], at = k;
    }
    float fr = 0.0f;
    if (at > 0 && at < 16) {
        float c = val[at - 1] - 2.0f * val[at] + val[at + 1];
        fr = c < -1e-12f ? 0.5f * (val[at - 1] - val[at + 1]) / c : 0.0f;
    }
    return (float)(g + at - 8) + clampf(fr, -1.0f, 1.0f) + (from - (float)base);
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            wipe();
        return;
    }
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e5f)) {
        ctl(params, 0);
        S.clean = 0;
    }
    float q[4], o[4], d[4];
    aim(params, q);
    for (int i = 0; i < 4; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    for (int i = 0; i < N; i++) {
        float x = clampf(buf[2 * i], -8.0f, 8.0f);
        B.l[(S.w + (uint32_t)i) & (DL - 1)] = x;
        ST.lp[0] = MA(0.22f, x - ST.lp[0], ST.lp[0]);
        ST.lp[1] = MA(0.22f, ST.lp[0] - ST.lp[1], ST.lp[1]);
        if ((i & 3) == 3)
            B.q[((S.w + (uint32_t)i) / 4) & (QL - 1)] = ST.lp[1];
    }
    float sm = ST.semi, to = semis(params), gl = k01(params[P_GLIDE]);
    ST.semi = MA(sec_pole(0.004f + 0.4f * gl * gl, N / FS), to - sm, sm);
    float r0 = dsp_exp2(sm * (1.0f / 12.0f)), r1 = dsp_exp2(ST.semi * (1.0f / 12.0f)), dr = (r1 - r0) * (1.0f / N), dd = ST.d, d2 = ST.d2, fade = ST.fade;
    /* a jump is planned one block before the limit is reached */
    S.w += N;
    if (S.wait > 0)
        S.wait--;
    float next = dd + (1.0f - r1) * (2.0f * N);
    if (fade <= 0.0f && S.wait == 0) {
        float use = 400.0f * (r1 > r0 ? r1 - 1.0f : r0 - 1.0f);     /* what a cross-fade eats up at this speed */
        if (r1 > 1.0f && next < DMIN + use)
            d2 = match(dd, DMIN + 2.0f * use + 100.0f, DMIN + 2.0f * use + 100.0f + SPAN), fade = 1.0f;
        else if (r1 < 1.0f && next > (float)SPAN + 300.0f)
            d2 = match(dd, DMIN + 90.0f, DMIN + 90.0f + SPAN - 100.0f), fade = 1.0f;
        else if (r1 == 1.0f && r0 == 1.0f && dd > DMIN + 60.0f && ST.semi == to)
            d2 = match(dd, DMIN, DMIN + 700.0f), fade = 1.0f, S.wait = 60;       /* at rest: go close, less latency */
    }
    float tone = MA(0.1f, clampf(params[P_TONE], 0.0f, 100.0f) - ST.tn, ST.tn), tn = hz_pole(900.0f * dsp_exp2(0.045f * tone));
    ST.tn = tone;
    const float step = 1.0f / 256.0f;
    for (int i = 0; i < N; i++) {
        uint32_t w = S.w - N + (uint32_t)i + 1;
        dd += 1.0f - r0;
        float a = tap(B.l, DL - 1, w, clampf(dd, 2.0f, DL - 8.0f));
        if (fade > 0.0f) {
            d2 += 1.0f - r0;
            float g = fade * fade * (3.0f - 2.0f * fade);
            a = MA(g, a, (1.0f - g) * tap(B.l, DL - 1, w, clampf(d2, 2.0f, DL - 8.0f)));
            fade -= step;
            if (fade <= 0.0f)
                dd = d2, fade = 0.0f;
        }
        r0 += dr;
        ST.lp[2] = MA(tn, a - ST.lp[2], ST.lp[2]);
        ST.lp[3] = MA(tn, ST.lp[2] - ST.lp[3], ST.lp[3]);
        float x = clampf(buf[2 * i], -8.0f, 8.0f), y = o[2] * MA(o[0], ST.lp[3], o[1] * x);
        buf[2 * i] = buf[2 * i + 1] = y;
        o[0] += d[0], o[1] += d[1], o[2] += d[2];
    }
    ST.d = clampf(dd, 2.0f, DL - 200.0f), ST.d2 = d2, ST.fade = fade;
}
