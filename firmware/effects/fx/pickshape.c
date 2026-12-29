/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Pick shaper (PRE slot): more or less of the pick, more or less of the ringing, whatever the loudness: no threshold. Two followers of the level, one that jumps with the pick and one that comes
 * later: how far they are apart, in decibels, is the pick; and one that falls fast against one that falls slowly: that is the ringing. Pick and Sustain turn these differences into gain.
 * Split leaves the lows alone (for bass). Our own design, after the published idea of a differential envelope. */
#include "../sdk/fx.h"
enum { P_PICK, P_SUS, P_SPEED, P_LENGTH, P_SPLIT, P_CLIP, P_MIX, P_LEVEL, NK };
static struct { float e[4], g, lp[2], par[3], look[N]; } ST;
static struct { int clean; } S;
static void aim(const float *p, float *q) { q[0] = k01(p[P_MIX]), q[1] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f), q[2] = k01(p[P_CLIP]); }
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    ST.g = 1.0f, S.clean = 1;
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
    const float dt = 8.0f / FS, sp = clampf(params[P_SPEED], 1.0f, 100.0f) * 1e-3f, ln = clampf(params[P_LENGTH], 50.0f, 2000.0f) * 1e-3f;
    const float late = sec_pole(sp, dt), fall = sec_pole(0.05f, dt), quick = sec_pole(0.045f, dt), slow = sec_pole(ln, dt), up = sec_pole(0.0006f, dt);
    const float pick = 0.012f * clampf(params[P_PICK], -100.0f, 100.0f), sus = 0.012f * clampf(params[P_SUS], -100.0f, 100.0f), fc = params[P_SPLIT], lo = fc < 20.5f ? 0.0f : hz_pole(clampf(fc, 20.0f, 1000.0f));
    float q[3], o[3], d[3], a = ST.e[0], b = ST.e[1], c = ST.e[2], f = ST.e[3], g = ST.g, l0 = ST.lp[0], l1 = ST.lp[1];
    aim(params, q);
    for (int i = 0; i < 3; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    for (int s = 0; s < N; s += 8) {
        float x[8], low[8], p = 0.0f;
        for (int i = 0; i < 8; i++) {
            float v = clampf(buf[2 * (s + i)], -8.0f, 8.0f);
            l0 = MA(lo, v - l0, l0), l1 = MA(lo, l0 - l1, l1);
            low[i] = l1, x[i] = v - l1;
            v = x[i] < 0.0f ? -x[i] : x[i], p = v > p ? v : p;
        }
        a = p > a ? MA(up, p - a, a) : MA(fall, p - a, a);          /* jumps with the pick */
        b = p > b ? MA(late, p - b, b) : MA(fall, p - b, b);        /* the same, later */
        b = b > a ? a : b;
        c = p > c ? MA(up, p - c, c) : MA(quick, p - c, c);         /* falls as the note does */
        f = p > f ? MA(up, p - f, f) : MA(slow, p - f, f);          /* remembers how it began */
        float u = lin2db(a + 1e-4f) - lin2db(b + 1e-4f), w = lin2db(f + 1e-4f) - lin2db(c + 1e-4f);          /* 1e-4: silence is not a note */
        u = u > 24.0f ? 24.0f : u, w = w > 24.0f ? 24.0f : w;
        float to = db2lin(clampf(MA(pick, u, sus * w), -30.0f, 18.0f)), dg = (MA(0.5f, to - g, g) - g) * 0.125f;
        for (int i = 0; i < 8; i++) {
            float v = MA(g, x[i], low[i]), t = 1.2f * ftanh(v * 0.83333333f), dry = buf[2 * (s + i)];
            v = MA(o[2], t - v, v);
            buf[2 * (s + i)] = buf[2 * (s + i) + 1] = o[1] * MA(o[0], v - dry, dry);
            g += dg, o[0] += d[0], o[1] += d[1], o[2] += d[2];
        }
    }
    ST.e[0] = a, ST.e[1] = b, ST.e[2] = c, ST.e[3] = f, ST.g = g, ST.lp[0] = l0, ST.lp[1] = l1;
}
