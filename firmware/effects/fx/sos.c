/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Long sound-on-sound (DLY slot): two tape machines in a room, the tape running from the first to the second. What you play comes back after the way of the tape, up to 23 seconds later, and with
 * Sustain near the top it stays and piles up. Every round the tape loses a little (Age) and gives way softly when it is full. Our own design. */
#include "../sdk/fx.h"
enum { P_TIME, P_SUSTAIN, P_SEND, P_AGE, P_WOW, P_WAY, P_WIDTH, P_WET, P_DRY, P_LEVEL, P_SYNC, NK };
#define DL (1 << 20)
SLOW static float line[DL];
static struct { float z[4], par[4], fb, send, d, dn, fade, sway, wow; } ST;
static struct { uint32_t w, ph, born, seed; int clean; float side; } S;

/* the tape is long: wiping it takes a second, so old sound is told from new by how much has been written since the start */
static void wipe(void)
{
    zero((float *)(void *)&ST, 4);
    ST.fade = 0.0f, ST.sway = ST.wow = 0.0f;
    S.born = 0;
    S.clean = 1;
}
static float want(const float *p, uint32_t beat)
{
    float s = clampf(p[P_TIME], 0.2f, 23.0f);
    if (p[P_SYNC] >= 0.5f) {                                        /* the nearest whole number of beats */
        float b = clampf((float)(beat & 0xffffu), 100.0f, 3000.0f) * 0.001f, n = (float)(int)(s / b + 0.5f);
        s = clampf((n < 1.0f ? 1.0f : n) * b, 0.2f, 23.0f);
    }
    return s * FS;
}
static void aim(const float *p, float *q)
{
    float lv = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
    q[0] = lv * 0.01f * clampf(p[P_DRY], 0.0f, 100.0f), q[1] = lv * 0.01f * clampf(p[P_WET], 0.0f, 100.0f), q[2] = k01(p[P_WIDTH]), q[3] = 0.0f;
}
void ctl(const float *params, const uint32_t *word)
{
    S.w = 0, S.ph = 0, S.seed = 3, S.side = 1.0f;
    wipe();
    aim(params, ST.par);
    ST.d = ST.dn = want(params, word ? *word : 500u);
    ST.fb = 0.0f, ST.send = params[P_SEND] >= 0.5f ? 1.0f : 0.0f;
}
/* what was on the tape before the start is not read: it may be anything */
INL float play(uint32_t w, float d, uint32_t i) { return d + 4.0f > (float)(S.born + i) ? 0.0f : tap(line, DL - 1, w, d); }

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            wipe();
        return;
    }
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 3e6f))
        ctl(params, beat);
    S.clean = 0;
    float q[4], o[4], d[4], sus = k01(params[P_SUSTAIN]), fb0 = ST.fb, sn0 = ST.send, age = k01(params[P_AGE]);
    aim(params, q);
    for (int i = 0; i < 4; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    ST.fb = MA(0.2f, sus * (2.0f - sus) - fb0, fb0), ST.send = MA(0.08f, (params[P_SEND] >= 0.5f ? 1.0f : 0.0f) - sn0, sn0);          /* Sustain 100: nothing is lost but by Age */
    float dfb = (ST.fb - fb0) * (1.0f / N), dsn = (ST.send - sn0) * (1.0f / N);
    float to = want(params, *beat);
    if (ST.fade <= 0.0f && (to - ST.d > 40.0f || ST.d - to > 40.0f))
        ST.dn = to, ST.fade = 1.0f;                                 /* a new length: cross-fade to it */
    S.ph += turns(0.37f, N / FS);
    ST.sway = MA(0.004f, noise(&S.seed) - ST.sway, ST.sway);
    float wow = k01(params[P_WOW]) * (70.0f * wave(S.ph) + 260.0f * ST.sway), dw = 0.0f;
    float w0 = ST.wow;
    ST.wow = wow, dw = (wow - w0) * (1.0f / N);
    float lp = hz_pole(16000.0f * dsp_exp2(-3.2f * age)), hp = hz_pole(12.0f + 90.0f * age * age), z0 = ST.z[0], z1 = ST.z[1], z2 = ST.z[2], fade = ST.fade, a0 = o[0], a1 = o[1], wd = o[2];
    int back = params[P_WAY] >= 0.5f;
    float sd = S.side;
    for (int i = 0; i < N; i++, S.w++) {
        float x = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f)), y, len = ST.d, r = w0;
        if (back) {                                                 /* backwards, in pieces of one length */
            uint32_t m = (uint32_t)len, p = S.w % m;
            r = 2.0f * (float)p - len + 4.0f;
            if (p == 0)
                sd = -sd;
            float e = (float)(p < m - p ? p : m - p) * (1.0f / 600.0f);
            y = play(S.w, len + clampf(r, 4.0f - len, len), (uint32_t)i) * (e < 1.0f ? e : 1.0f);
        } else {
            y = play(S.w, clampf(len + r, 4.0f, DL - 8.0f), (uint32_t)i);
            if (S.w % (uint32_t)len == 0)
                sd = -sd;
        }
        if (fade > 0.0f) {
            float y2 = play(S.w, clampf(ST.dn + w0, 4.0f, DL - 8.0f), (uint32_t)i);
            y = MA(fade, y, (1.0f - fade) * y2);
            fade -= 1.0f / 2048.0f;
            if (fade <= 0.0f)
                fade = 0.0f, ST.d = ST.dn;
        }
        w0 += dw;
        z0 = MA(lp, y - z0, z0);                                    /* what a round costs */
        z1 = MA(hp, z0 - z1, z1);
        float c = MA(age, z0 - z1 - y, y), in = MA(sn0, x, fb0 * c), s = in * in;
        line[S.w & (DL - 1)] = in / fsqrt(1.0f + 0.03f * s);         /* a full tape gives way */
        z2 = MA(0.0005f, sd - z2, z2);
        float pan = wd * z2;
        buf[2 * i] = MA(a0, buf[2 * i], a1 * (1.0f - (pan > 0.0f ? pan : 0.0f)) * y), buf[2 * i + 1] = MA(a0, buf[2 * i + 1], a1 * (1.0f + (pan < 0.0f ? pan : 0.0f)) * y);
        a0 += d[0], a1 += d[1], wd += d[2], fb0 += dfb, sn0 += dsn;
    }
    S.born = S.born > (1u << 24) ? S.born : S.born + N, S.side = sd;
    ST.z[0] = z0, ST.z[1] = z1, ST.z[2] = z2, ST.fade = fade;
}
