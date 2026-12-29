/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Digital delays (DLY slot), stereo, up to four seconds. Our own design.
 * -D CLEAN: the studio kind: Mode 0 stereo, 1 ping-pong, 2 two delays (left Time, right Time x Ratio), 3 reverse; filters and a wander in the loop, Duck keeps the
 * repeats down while you play, a soft limit lets Repeats at 100 hold without running away.
 * -D AMBIENT: every repeat is smeared by four all-passes and, if wanted, comes back an octave up; Swell softens the attacks, Hold freezes the loop. */
#include "../sdk/fx.h"
#ifdef CLEAN
enum { P_MIX, P_TIME, P_FEED, P_MODE, P_RATIO, P_LOCUT, P_HICUT, P_RATE, P_DEPTH, P_DUCK, P_WIDTH, P_SYNC, P_TRAIL, NK };
#else
enum { P_MIX, P_TIME, P_FEED, P_SMEAR, P_OCT, P_SWELL, P_LOCUT, P_HICUT, P_DEPTH, P_HOLD, P_WIDTH, P_SYNC, P_TRAIL, NK };
#endif
#define TL (1u << 18)
#define AL 4096
#define GL 8192
static SLOW float line[2][TL];
#ifndef CLEAN
static SLOW float ap[2][4][AL], gran[GL];
#endif
static struct { float lo[2], hi[2], out[2], d[2], env, feed, wet, dry, wid, fb, sw, gp, oc, hold, sm; } ST;
static struct { uint32_t w, fill, ph; int off; } S;
static struct { float x[2][N], y[2][N]; } W;

static void delays(const float *p, uint32_t beat, float *t)
{
    float ms = p[P_SYNC] >= 0.5f ? note_ms(p[P_TIME], beat) : p[P_TIME];
    ms = clampf(ms, 20.0f, 60000.0f);
    for (int i = 0; i < 4 && ms > 4000.0f; i++)
        ms *= 0.5f;
    ms = clampf(ms, 20.0f, 4000.0f) * (FS * 0.001f);
    t[0] = t[1] = ms;
#ifdef CLEAN
    if (p[P_MODE] >= 1.5f && p[P_MODE] < 2.5f)
        t[1] = clampf(ms * clampf(p[P_RATIO], 10.0f, 200.0f) * 0.01f, 400.0f, TL - 1000.0f);
#endif
}
static void wipe(void) { S.fill = 0, S.off = 1, ST.lo[0] = ST.lo[1] = ST.hi[0] = ST.hi[1] = ST.out[0] = ST.out[1] = 0.0f; }
void ctl(const float *params, const uint32_t *word)
{
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    S.w = 0, S.ph = 0;
    wipe();
    float m = k01(params[P_MIX]);
    ST.dry = m < 0.5f ? 1.0f : 2.0f - 2.0f * m, ST.wet = m < 0.5f ? 2.0f * m : 1.0f;
    ST.wid = k01(params[P_WIDTH]);
    delays(params, word ? *word : 500u, ST.d);
#ifndef CLEAN
    ST.sm = 0.68f * k01(params[P_SMEAR]);
    zero(&ap[0][0][0], 8 * AL);
    zero(gran, GL);
#endif
}
/* one block from a line at a gliding delay; samples older than what was recorded are silence */
static void get(const float *restrict l, float d0, float d1, float *restrict o)
{
    float dd = (d1 - d0) * (1.0f / N);
    int base = (int)d0;
    float f0 = d0 - (float)base;
    if ((float)S.fill < (d0 > d1 ? d0 : d1) + 4.0f) {
        for (int i = 0; i < N; i++) {
            float d = MA(dd, (float)i, d0);
            o[i] = d + 3.0f > (float)(S.fill + (uint32_t)i) ? 0.0f : tap(l, TL - 1, S.w + (uint32_t)i, d);
        }
        return;
    }
    uint32_t w = S.w - (uint32_t)base + 4;
    taps(l, TL - 1, w, 4.0f + f0, dd, o, N);
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    (void)key;
    int on = *enable != 0;
    if (n != N)
        return;
    if (!on && params[P_TRAIL] < 0.5f) {
        if (!S.off)
            wipe();
        ST.feed = 0.0f;
        return;
    }
    S.off = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e6f)) {
        ctl(params, beat);
        S.off = 0;
    }
    float t[2], fb1 = k01(params[P_FEED]), fb = ST.fb, lo = hz_pole(clampf(params[P_LOCUT], 20.0f, 1000.0f)), hi = hz_pole(clampf(params[P_HICUT], 1000.0f, 16000.0f)), in0 = ST.feed, pk = 0.0f;
    delays(params, *beat, t);
    fb1 = fb1 > 0.99f ? 1.0f : fb1;
    if (S.fill == 0)
        ST.d[0] = t[0], ST.d[1] = t[1];
    float (*x)[N] = W.x, (*y)[N] = W.y;
#ifdef CLEAN
    int mode = (int)(clampf(params[P_MODE], 0.0f, 3.0f) + 0.5f);
    float hold = 0.0f, dh = 0.0f, rate = clampf(params[P_RATE], 0.05f, 10.0f);
#else
    float hold = ST.hold, dh = ((params[P_HOLD] >= 0.5f ? 1.0f : 0.0f) - hold) * (0.25f / N), rate = 0.4f;
    const int mode = 0;
#endif
    float dfi = ((on ? 1.0f : 0.0f) - in0) * (0.25f / N);
    for (int i = 0; i < N; i++) {
        float g = in0 * (1.0f - hold);
        x[0][i] = clampf(buf[2 * i], -8.0f, 8.0f) * g, x[1][i] = clampf(buf[2 * i + 1], -8.0f, 8.0f) * g;
        float a = x[0][i] < 0.0f ? -x[0][i] : x[0][i];
        pk = a > pk ? a : pk;
        in0 += dfi, hold += dh;
    }
    ST.feed = in0;
    S.ph += turns(rate, N / FS);
    float dep = 0.0025f * k01(params[P_DEPTH]) * FS / (rate > 0.5f ? 2.0f * rate : 1.0f);
#ifdef CLEAN
    if (mode == 3) {                                                /* reverse: two readers run backwards through the last Time, half a turn apart */
        float len = clampf(t[0], 2000.0f, 0.45f * TL), ph = ST.gp, step = 1.0f / len;
        for (int i = 0; i < N; i++) {
            float q = ph >= 0.5f ? ph - 0.5f : ph + 0.5f, a = 1.0f - 2.0f * (ph < 0.5f ? 0.5f - ph : ph - 0.5f), g = a * a * (3.0f - 2.0f * a);
            uint32_t w = S.w + (uint32_t)i, d1 = N + 8 + (uint32_t)(2.0f * len * ph), d2 = N + 8 + (uint32_t)(2.0f * len * q), have = S.fill + (uint32_t)i;
            for (int s = 0; s < 2; s++)
                y[s][i] = MA(g, d1 < have ? line[s][(w - d1) & (TL - 1)] : 0.0f, (1.0f - g) * (d2 < have ? line[s][(w - d2) & (TL - 1)] : 0.0f));
            ph += step;
            ph -= ph >= 1.0f ? 1.0f : 0.0f;
        }
        ST.gp = ph;
    } else
#endif
        for (int s = 0; s < 2; s++) {                               /* the reader follows Time in about a third of a second, like a tape */
            float to = t[s] + dep * wave(S.ph + (s ? 0x40000000u : 0u)), d0 = ST.d[s], d1 = d0 + clampf((to - d0) * 0.012f, -40.0f, 40.0f);
            d1 = clampf(d1, N + 8.0f, TL - 200.0f);
            get(line[s], d0, d1, y[s]);
            ST.d[s] = d1;
        }
#ifndef CLEAN
    /* smear, and an octave up of the left and right together */
    static const int an[2][4] = { { 1051, 1627, 2293, 3109 }, { 1117, 1511, 2411, 2963 } };
    float g = ST.sm, dg = (0.68f * k01(params[P_SMEAR]) - g) * (0.04f / N);
    ST.sm = MA(dg, N, g);
    for (int s = 0; s < 2; s++)
        for (int k = 0; k < 4; k++) {
            float *restrict l = ap[s][k];
            uint32_t w = S.w, m = (uint32_t)an[s][k];
            float h = g;
            for (int i = 0; i < N; i++, w++, h += dg) {
                float o = l[(w - m) & (AL - 1)], v = MA(h, o, y[s][i]);
                l[w & (AL - 1)] = v;
                y[s][i] = MA(-h, v, o);
            }
        }
    float oct = k01(params[P_OCT]), oc = ST.oc, doc = (oct - oc) * (0.2f / N), ph = ST.gp;
    for (int i = 0; i < N; i++) {
        uint32_t w = S.w + (uint32_t)i;
        gran[w & (GL - 1)] = 0.5f * (y[0][i] + y[1][i]);
        ph -= 1.0f / 5000.0f;
        ph += ph < 0.0f ? 1.0f : 0.0f;
        float q = ph >= 0.5f ? ph - 0.5f : ph + 0.5f, a = 2.0f * (ph < 0.5f ? ph : 1.0f - ph);
        a = a * a * (3.0f - 2.0f * a);
        float u = MA(a, tap(gran, GL - 1, w, 4.0f + 5000.0f * ph), (1.0f - a) * tap(gran, GL - 1, w, 4.0f + 5000.0f * q));
        y[0][i] = MA(oc, u - y[0][i], y[0][i]), y[1][i] = MA(oc, u - y[1][i], y[1][i]);
        oc += doc;
    }
    ST.gp = ph, ST.oc = oc;
    float sw = k01(params[P_SWELL]), s0 = ST.sw, tg = pk > 0.004f ? 1.0f : 0.0f;
    ST.sw = MA(tg > s0 ? sec_pole(0.01f + 1.2f * sw * sw, N / FS) : 0.03f, tg - s0, s0);
    if (sw > 0.0f)
        for (int i = 0; i < N; i++) {
            float e = MA((float)i * (1.0f / N), ST.sw - s0, s0);
            x[0][i] *= e * e, x[1][i] *= e * e;
        }
#endif
    /* loop: filters, a soft limit well above guitar level */
    float dfb = (fb1 - fb) * (0.2f / N), hh = hold - dh * N;
    for (int i = 0; i < N; i++) {
        float f = MA(hh, 1.0f - fb, fb), r[2];
        for (int s = 0; s < 2; s++) {
            float v = y[s][i], u;
            ST.lo[s] = MA(lo, v - ST.lo[s], ST.lo[s]);
            u = v - ST.lo[s];
            ST.hi[s] = MA(hi, u - ST.hi[s], ST.hi[s]);
            r[s] = MA(hh, v - ST.hi[s], ST.hi[s]) * f;              /* held: round and round as it is */
            r[s] = 3.0f * ftanh(r[s] * 0.33333333f);
            y[s][i] = MA(hh, v - ST.hi[s], ST.hi[s]);
        }
        uint32_t k = (S.w + (uint32_t)i) & (TL - 1);
        if (mode == 1)
            line[0][k] = 0.5f * (x[0][i] + x[1][i]) + r[1], line[1][k] = r[0];
        else
            line[0][k] = x[0][i] + r[0], line[1][k] = x[1][i] + r[1];
        fb += dfb, hh += dh;
    }
    ST.fb = fb, ST.hold = hold;
    S.w += N;
    S.fill = S.fill < TL - N ? S.fill + N : TL;
    float mix = k01(params[P_MIX]), duck = 0.0f;
#ifdef CLEAN
    ST.env = pk > ST.env ? MA(0.3f, pk - ST.env, ST.env) : MA(0.006f, pk - ST.env, ST.env);
    duck = k01(params[P_DUCK]) * clampf(ST.env * 12.0f, 0.0f, 1.0f);
#endif
    float wet = ST.wet, dry = ST.dry, wid = ST.wid, dw = ((mix < 0.5f ? 2.0f * mix : 1.0f) * (1.0f - 0.9f * duck) - wet) * (0.25f / N), dd = ((!on || mix < 0.5f ? 1.0f : 2.0f - 2.0f * mix) - dry) * (0.25f / N), dwi = (k01(params[P_WIDTH]) - wid) * (0.25f / N);
    for (int i = 0; i < N; i++) {
        float m = 0.5f * (y[0][i] + y[1][i]), s = 0.5f * (y[0][i] - y[1][i]) * wid;
        buf[2 * i] = MA(dry, buf[2 * i], wet * (m + s));
        buf[2 * i + 1] = MA(dry, buf[2 * i + 1], wet * (m - s));
        wet += dw, dry += dd, wid += dwi;
    }
    ST.wet = wet, ST.dry = dry, ST.wid = wid;
}
