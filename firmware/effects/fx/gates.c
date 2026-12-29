/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Two gates (NR slot) that listen to the clean guitar, our own design.
 * -D BANDS: three gates side by side. The key and the sound are split at Split 1 and Split 2 (fourth order, the bands add up flat); each band has its own threshold, moved by Low, Mid and High from
 *   Thresh. Hiss is shut out while a low note still rings, and hum while the highs decay.
 * -D ONE: an expander for high gain with one knob that matters. Below Thresh every dB costs Steep dB more. The way down follows the guitar: a string that rings is let go slowly, a muted one is
 *   cut within some 10 ms. Told from how fast the key's level falls, not from a knob. */
#include "../sdk/fx.h"
#ifdef BANDS
enum { P_THR, P_REL, P_RANGE, P_LOW, P_MID, P_HIGH, P_X1, P_X2, P_HOLD, P_KEY, NK };
#define NB 3
#else
enum { P_THR, P_STEEP, P_RANGE, P_RING, P_KEY, NK };
#define NB 1
#endif
#define SUB 16                                                      /* samples per decision */
static struct { float z[3][10][2], pk[NB][12], env[NB], slow[NB], g[NB], f1, f2; } ST;
static struct { int clean, at, wait[NB], open[NB]; float f1, f2; bq_t k[6]; } S;

static void rest(int open)
{
    zero((float *)(void *)&ST, offsetof(__typeof__(ST), g) / 4);
    for (int b = 0; b < NB; b++)
        ST.g[b] = open ? 1.0f : 0.0f, S.open[b] = open, S.wait[b] = open ? 2205 / SUB : 0;
    S.at = 0;
}
void ctl(const float *params, const uint32_t *word)
{
    (void)params, (void)word;
    ST.f1 = ST.f2 = 0.0f, S.f1 = S.f2 = 0.0f;
    rest(0);
    S.clean = 0;
}
#ifdef BANDS
static void split(const float *p)                                   /* the crossovers glide, so that moving them does not click */
{
    float f1 = clampf(p[P_X1], 60.0f, 800.0f), f2 = clampf(p[P_X2], 1000.0f, 8000.0f);
    if (f1 == S.f1 && f2 == S.f2)
        return;
    ST.f1 = ST.f1 == 0.0f ? f1 : MA(0.1f, f1 - ST.f1, ST.f1), ST.f2 = ST.f2 == 0.0f ? f2 : MA(0.1f, f2 - ST.f2, ST.f2);
    if (f1 - ST.f1 < 0.5f && ST.f1 - f1 < 0.5f && f2 - ST.f2 < 2.0f && ST.f2 - f2 < 2.0f)
        ST.f1 = S.f1 = f1, ST.f2 = S.f2 = f2;
    bq_low(&S.k[0], ST.f1, 0.70710678f, FS), bq_high(&S.k[1], ST.f1, 0.70710678f, FS), bq_low(&S.k[2], ST.f2, 0.70710678f, FS), bq_high(&S.k[3], ST.f2, 0.70710678f, FS);
    S.k[4].b0 = S.k[2].a2, S.k[4].b1 = S.k[2].a1, S.k[4].b2 = 1.0f, S.k[4].a1 = S.k[2].a1, S.k[4].a2 = S.k[2].a2;          /* the all-pass of the upper crossover, for the low band */
}
static void bands(float z[10][2], float *restrict lo, float *restrict md, float *restrict hi)          /* lo: in; -> the three */
{
    for (int i = 0; i < N; i++)
        md[i] = lo[i];
    bq_two(&S.k[0], z[0], &S.k[0], z[1], lo, N), bq_block(&S.k[4], z[2], lo, N);
    bq_two(&S.k[1], z[3], &S.k[1], z[4], md, N);
    for (int i = 0; i < N; i++)
        hi[i] = md[i];
    bq_two(&S.k[2], z[5], &S.k[2], z[6], md, N), bq_two(&S.k[3], z[7], &S.k[3], z[8], hi, N);
}
#endif
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            rest(1), S.clean = 1;                                   /* open while it is off: switching it on does not cut a note that rings */
        return;
    }
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 3e4f))
        ctl(params, 0);
    const int src = (int)(clampf(params[P_KEY], 0.0f, 2.0f) + 0.5f);
    const float thr = clampf(params[P_THR], -90.0f, 0.0f), range = clampf(params[P_RANGE], -90.0f, 0.0f);
    float k[NB][N];
    for (int i = 0; i < N; i++) {
        float a = clampf(key[2 * i], -8.0f, 8.0f), b = clampf(0.5f * (buf[2 * i] + buf[2 * i + 1]), -8.0f, 8.0f);
        k[0][i] = src == 0 ? a : src == 1 ? b : (a < 0.0f ? -a : a) > (b < 0.0f ? -b : b) ? a : b;
    }
#ifdef BANDS
    float x[2][NB][N];
    split(params);
    bands(ST.z[2], k[0], k[1], k[2]);
    for (int c = 0; c < 2; c++) {
        for (int i = 0; i < N; i++)
            x[c][0][i] = clampf(buf[2 * i + c], -16.0f, 16.0f);
        bands(ST.z[c], x[c][0], x[c][1], x[c][2]);
    }
    for (int i = 0; i < 2 * N; i++)
        buf[i] = 0.0f;
    static const uint8_t off[3] = { P_LOW, P_MID, P_HIGH };
    static const float usual[3] = { 0.0f, -5.0f, -10.0f }, fall[3] = { 0.30f, 0.45f, 0.6f };          /* a guitar's highs are that much softer than its lows; the envelope follows each band's pitch */
    const float rel = clampf(params[P_REL], 5.0f, 2000.0f), hold = clampf(params[P_HOLD], 0.0f, 500.0f) * (FS * 0.001f / SUB), step = 60.0f * SUB / (rel * 0.001f * FS);
#else
    const float steep = clampf(params[P_STEEP], 1.0f, 10.0f), ring = clampf(params[P_RING], 20.0f, 1000.0f);
#endif
    for (int b = 0; b < NB; b++) {
        float g = ST.g[b], e = ST.env[b], *restrict top = ST.pk[b], slow = ST.slow[b];
#ifdef BANDS
        const float th = thr + usual[b] + 0.4f * (clampf(params[off[b]], 0.0f, 100.0f) - 50.0f), open = db2lin(th), shut = db2lin(th - 6.0f), lowest = range < -89.5f ? 0.0f : db2lin(range), down = db2lin(-step), up = 0.35f;
#endif
        for (int s = 0; s < N; s += SUB) {
            float p = 0.0f;
            for (int i = s; i < s + SUB; i++) {
                float a = k[b][i];
                a = a < 0.0f ? -a : a, p = a > p ? a : p;
            }
            float m = 0.0f;                                         /* the highest of the last 4.4 ms, more than half a turn of a low E: no dips inside a note */
            const int j = (S.at + s / SUB) % 12;
            top[j] = p;
            for (int i = 0; i < 12; i++)
                m = top[i] > m ? top[i] : m;
#ifdef BANDS
            e = m > e ? m : MA(fall[b] * 0.25f, m - e, e);
            if (e > open)
                S.open[b] = 1, S.wait[b] = (int)hold;
            else if (e < shut && S.open[b]) {
                if (S.wait[b] > 0)
                    S.wait[b]--;
                else
                    S.open[b] = 0;
            }
            float to = S.open[b] ? MA(up, 1.0f - g, g) : g * down;
            to = to < lowest ? lowest : to > 0.9999f ? 1.0f : to < 1e-5f ? 0.0f : to;
            slow = 0.0f;
#else
            e = m > e ? m : MA(0.12f, m - e, e);                    /* 3 ms */
            slow = e > slow ? e : MA(0.0036f, e - slow, slow);      /* 100 ms: what the note was a moment ago */
            float gap = 0.166666667f * 6.0206f * (flog2(slow + 1e-6f) - flog2(e + 1e-6f)), q = clampf(MA(0.33333333f, gap, -0.33333333f), 0.0f, 1.0f);          /* from 6 to 24 dB apart: muted */
            float rl = ring * dsp_exp2(q * flog2(12.0f / ring)), under = thr - lin2db(e), want = under > 0.0f ? -steep * under : 0.0f;
            want = want < range ? range : want;
            float aim = want < -89.5f ? 0.0f : db2lin(want), low = g * dsp_exp2(-9.96578428f * SUB / (rl * 0.001f * FS)), to = aim > g ? MA(0.45f, aim - g, g) : low > aim ? low : aim;
            to = to > 0.9999f ? 1.0f : to < 1e-5f ? 0.0f : to;
#endif
            const float d = (to - g) * (1.0f / SUB);
#ifdef BANDS
            for (int i = s; i < s + SUB; i++)
                g += d, buf[2 * i] = MA(g, x[0][b][i], buf[2 * i]), buf[2 * i + 1] = MA(g, x[1][b][i], buf[2 * i + 1]);
#else
            if (g != 1.0f || d != 0.0f)
                for (int i = s; i < s + SUB; i++)
                    g += d, buf[2 * i] *= g, buf[2 * i + 1] *= g;
#endif
            g = to;
        }
        ST.g[b] = g, ST.env[b] = e, ST.slow[b] = slow;
    }
    S.at = (S.at + N / SUB) % 12;
}
