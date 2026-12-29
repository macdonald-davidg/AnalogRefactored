/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A delay only for thickening (MOD slot, so that an echo can stand behind it): up to four copies of the sound, each 2 to 50 ms late with its own level and place. Our own design.
 * A few ms added to the same sound cut a comb into it, worst when both sides are put together to mono. Against that: Low Cut keeps the lows of the copies out, Drift lets every copy
 * wander by itself, and Smooth sends each through two short all-passes of its own, so the cuts fall in other places for every copy and no pitch stands out. */
#include "../sdk/fx.h"
enum { P_T1, P_L1, P_A1, P_T2, P_L2, P_A2, P_T3, P_L3, P_A3, P_T4, P_L4, P_A4, P_DRIFT, P_LOCUT, P_SMOOTH, NK };
#define V 4
#define TL 4096
#define AL 64
static float line[TL];
static struct { float d[V], g[V][2], dry, lo[2], ap[V][2][AL]; } ST;
static struct { uint32_t w, ph[V]; int clean; } S;
static const uint8_t LEN[V][2] = { { 23, 53 }, { 29, 47 }, { 19, 59 }, { 31, 43 } };
static const float HZ[V] = { 0.31f, 0.23f, 0.41f, 0.17f };

/* what every copy adds to each side, and the dry sound's part: the whole stays as loud as the guitar alone */
static void gains(const float *p, float (*g)[2], float *dry)
{
    float s = 1.0f;
    for (int v = 0; v < V; v++) {
        float a = k01(p[P_L1 + 3 * v]), x, y;
        a = a > 0.0f ? a * a * (3.0f - 2.0f * a) * 0.5f + 0.5f * a : 0.0f;
        dsp_sincos(DSP_PI * 0.25f * (1.0f + 0.01f * clampf(p[P_A1 + 3 * v], -100.0f, 100.0f)), &y, &x);
        g[v][0] = a * x * 1.41421356f, g[v][1] = a * y * 1.41421356f, s = MA(0.75f * a, a, s);          /* three quarters: Low Cut and the places take a little */
    }
    *dry = s = frsqrt(s);
    for (int v = 0; v < V; v++)
        g[v][0] *= s, g[v][1] *= s;
}
static void wipe(void) { zero(line, TL), zero((float *)(void *)&ST, sizeof(ST) / 4), S.clean = 1; }
void ctl(const float *params, const uint32_t *word)
{
    (void)params, (void)word;
    wipe();
    S.w = 0;
    for (int v = 0; v < V; v++)
        S.ph[v] = (uint32_t)v * 0x50000000u;
}
/* two all-passes in a row, in place; with k = 0 a plain delay of both lengths */
static void smooth(float *restrict x, float *restrict a, float *restrict b, const uint8_t *len, float k, uint32_t w)
{
    for (int i = 0; i < N; i++, w++) {
        float *restrict p = a + (w & (AL - 1)), *restrict q = b + (w & (AL - 1)), d = a[(w - len[0]) & (AL - 1)], e = b[(w - len[1]) & (AL - 1)];
        float u = MA(-k, d, x[i]), y = MA(k, u, d), z = MA(-k, e, y);
        *p = u, *q = z, x[i] = MA(k, z, e);
    }
}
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
    int start = S.clean;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        ctl(params, beat), start = 1;
    S.clean = 0;
    float g[V][2], dry, l0 = ST.lo[0], l1 = ST.lo[1], mix[2][N], t[N];
    const float lo = params[P_LOCUT] < 20.5f ? 0.0f : hz_pole(clampf(params[P_LOCUT], 20.0f, 800.0f)), k = 0.65f * k01(params[P_SMOOTH]), dr = k01(params[P_DRIFT]);
    gains(params, g, &dry);
    if (start)
        ST.dry = 1.0f;                                              /* the copies come in by themselves, some ms later */
    const float y0 = ST.dry, dy = (dry - y0) * (0.2f / N);
    for (int i = 0; i < N; i++) {
        float a = clampf(buf[2 * i], -8.0f, 8.0f), b = clampf(buf[2 * i + 1], -8.0f, 8.0f), x = 0.5f * (a + b), y = MA(dy, (float)i, y0);
        mix[0][i] = a * y, mix[1][i] = b * y;
        l0 = MA(lo, x - l0, l0), x -= l0, l1 = MA(lo, x - l1, l1);
        line[(S.w + (uint32_t)i) & (TL - 1)] = x - l1;
    }
    ST.dry = MA((float)N, dy, y0), ST.lo[0] = l0, ST.lo[1] = l1;
    for (int v = 0; v < V; v++) {
        S.ph[v] += turns(HZ[v], N / FS);
        float ms = clampf(params[P_T1 + 3 * v], 2.0f, 50.0f), sw = 0.9f * dr, d = ST.d[v];
        if (sw > 0.12f * ms)
            sw = 0.12f * ms;
        float to = 0.001f * FS * MA(sw, wave(S.ph[v]), ms) - (float)(LEN[v][0] + LEN[v][1]);          /* the all-passes are part of the time */
        if (start)
            d = to;
        float dd = clampf((to - d) * (1.0f / N), -0.03f, 0.03f), *r = ST.g[v], q0 = r[0], q1 = r[1], e0 = (g[v][0] - q0) * (0.2f / N), e1 = (g[v][1] - q1) * (0.2f / N);
        d = taps(line, TL - 1, S.w, d, dd, t, N);
        ST.d[v] = d;
        smooth(t, ST.ap[v][0], ST.ap[v][1], LEN[v], k, S.w);
        for (int i = 0; i < N; i++)
            mix[0][i] = MA(q0, t[i], mix[0][i]), mix[1][i] = MA(q1, t[i], mix[1][i]), q0 += e0, q1 += e1;
        r[0] = q0, r[1] = q1;
    }
    S.w += N;
    for (int i = 0; i < N; i++)
        buf[2 * i] = mix[0][i], buf[2 * i + 1] = mix[1][i];
}
