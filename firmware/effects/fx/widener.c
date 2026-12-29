/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*Straight path, filters before and behind the two bucket-brigade chips and the output mixer with its cross-feed are the drawing's networks
 * (dimension.h, written by dimension.py). Before the chips a 2:1 compressor (NE570, 10 k into .47 uF), behind each its expander; the chips are ideal delays with a soft limit.
 * Triangle and sweep follow from the parts: 1 / (4 * .33 * R * 5 uF); 100 pF charged with 38 uA up to a voltage that the triangle moves: 1024 steps of the clock are 2.7 ms a volt.
 * Ours: 5 ms in the middle (the drawing does not fix it: the slow comparator adds to each step of the clock) and the knobs Mix, Rate, Depth. */
#include "../sdk/fx.h"
#include "widener.h"
enum { P_MODE, P_MIX, P_RATE, P_DEPTH, P_STEREO, P_DELAY, P_LEVEL, NK };
#define DL 2048
#define REF 0.698f                                                  /* the NE570's 0 dB: .775 V, as the mean of a rectified sine */
#define LEN(k) (int)(sizeof(k) / sizeof(k[0]))
static struct { float dry[8], send[6], back[2][4], out[4][8], env, xp[2], par[3], d[2]; } ST;
_Static_assert(LEN(K_DRY) <= 4 && LEN(K_DRY1) == LEN(K_DRY) && LEN(K_SEND) <= 3 && LEN(K_BACK) <= 2 && LEN(K_WS) <= 4 && LEN(K_WD) <= 4 && LEN(K_W1) <= 4 && LEN(K_W2) <= 4, "state");
static float line[DL];
static struct { uint32_t w, ph; int clean, stereo; } S;

static void wipe(void)
{
    zero((float *)(void *)&ST, offsetof(__typeof__(ST), par) / 4);
    zero(line, DL);
    S.clean = 1;
}
static void aim(const float *p, float *q)
{
    q[0] = clampf(p[P_MIX], 0.0f, 200.0f) * 0.01f;
    q[1] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
    q[2] = clampf(p[P_DELAY], 2.5f, 12.0f) * 44.1f;
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    S.w = 0, S.ph = 0, S.stereo = -1;
    wipe();
    aim(params, ST.par);
    ST.d[0] = ST.d[1] = ST.par[2];
}
INL float tri(uint32_t ph) { float x = (float)(int32_t)ph * 4.6566e-10f; return 2.0f * (x < 0.0f ? -x : x) - 1.0f; }
static __attribute__((noinline)) void chain(const bq_t *k, int m, float *z, float *x)
{
    for (int i = 0; i < m; i++)
        bq_block(k + i, z + 2 * i, x, N);
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    (void)key, (void)beat;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            wipe();
        return;
    }
    int start = S.clean, st = !(params[P_STEREO] < 0.5f);
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e5f)) {
        ctl(params, beat);
        start = 1, S.clean = 0;
    }
    if (st != S.stereo) {                                           /* the jack of output B: other parts in the mixer */
        zero(ST.out[0], 32);
        S.stereo = st;
    }
    static const float hz[4] = { 0.297f, 0.297f, 0.617f, 0.842f }, ms[4] = { 1.10f, 1.83f, 1.12f, 1.14f };
    float q[3], g[2], dg[2];
    aim(params, q);
    for (int i = 0; i < 2; i++)
        g[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - g[i], g[i]), dg[i] = (ST.par[i] - g[i]) * (1.0f / N);
    ST.par[2] = MA(0.02f, q[2] - ST.par[2], ST.par[2]);
    int mo = (int)(clampf(params[P_MODE], 1.0f, 4.0f) + 0.5f) - 1;
    S.ph += turns(hz[mo] * clampf(params[P_RATE], 25.0f, 400.0f) * 0.01f, N / FS);
    float a = tri(S.ph) * ms[mo] * 44.1f * clampf(params[P_DEPTH], 0.0f, 150.0f) * 0.01f, to[2] = { clampf(ST.par[2] + a, 6.0f, DL - 80.0f), clampf(ST.par[2] - a, 6.0f, DL - 80.0f) };

    static float x[N], y[2][N], o[2][N];
    for (int i = 0; i < N; i++)
        o[0][i] = x[i] = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f));
    chain(st ? K_DRY : K_DRY1, LEN(K_DRY), ST.dry, o[0]);
    chain(K_SEND, LEN(K_SEND), ST.send, x);
    float e = ST.env;
    for (int i = 0; i < N; i++) {                                   /* the compressor hears its own output: y = x REF / mean |y| */
        float v = x[i] * REF / (e + 0.01f);
        e = MA(0.00481f, (v < 0.0f ? -v : v) - e, e);
        line[(S.w + (uint32_t)i) & (DL - 1)] = 1.2f * ftanh(v * (1.0f / 1.2f));
    }
    ST.env = e;
    for (int k = 0; k < 2; k++) {
        float d = start ? to[k] : ST.d[k], dd = clampf((to[k] - d) * (1.0f / N), -0.4f, 0.4f), r = ST.xp[k];
        ST.d[k] = taps(line, DL - 1, S.w + 1, d, dd, y[k], N);
        chain(K_BACK, LEN(K_BACK), ST.back[k], y[k]);
        for (int i = 0; i < N; i++) {
            float v = y[k][i];
            r = MA(0.00481f, (v < 0.0f ? -v : v) - r, r);
            y[k][i] = v * (r + 0.01f) * (1.0f / REF);
        }
        ST.xp[k] = r;
    }
    S.w += N;
    if (st) {
        for (int i = 0; i < N; i++) {                               /* half sum and half difference of the outputs */
            float p = 0.5f * y[0][i], m = 0.5f * y[1][i];
            y[0][i] = p + m;
            y[1][i] = p - m;
        }
        chain(K_WS, LEN(K_WS), ST.out[0], y[0]);
        chain(K_WD, LEN(K_WD), ST.out[1], y[1]);
    } else {
        chain(K_W1, LEN(K_W1), ST.out[2], y[0]);
        chain(K_W2, LEN(K_W2), ST.out[3], y[1]);
    }
    float wet = g[0], lv = g[1];
    for (int i = 0; i < N; i++) {
        float p = wet * (y[0][i] + y[1][i]), m = st ? wet * (y[0][i] - y[1][i]) : p;
        buf[2 * i] = lv * (o[0][i] + p);
        buf[2 * i + 1] = lv * (o[0][i] + m);
        wet += dg[0], lv += dg[1];
    }
}
