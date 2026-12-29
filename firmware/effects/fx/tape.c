/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Two tape machines (MOD slot). Our own design, by behaviour. What a studio machine does to a guitar: the highs are raised before the tape and lowered after it, so they are the first to be squeezed;
 * the playback head adds a bump in the bass and loses the top, both by tape speed; the transport sways. A second machine plays the same recording a little late (thickening, slapback) or early
 * and late in turn (tape flanging: Lag through zero). */
#include "../sdk/fx.h"
enum { P_DRIVE, P_SPEED, P_BUMP, P_TONE, P_WOBBLE, P_DECK2, P_LAG, P_DRIFT, P_WIDTH, P_HISS, P_MIX, P_LEVEL, NK };
#define DL 32768
#define BASE 600.0f                                                 /* both machines are this late, so that the second can be ahead */
static const float hb[10] = { 0.0248394507f, 0.0948048085f, 0.198003097f, 0.319422563f, 0.445310385f, 0.565936357f, 0.676369701f, 0.775922618f, 0.867153707f, 0.95508803f };
static struct { float u[12], d[12], pre, de, dc, z[4][2], lag, par[5], w1, w2, sway[2], hum, gs, bg; } ST;
SLOW static float line[DL];
static struct { uint32_t w, ph[4], seed; bq_t bump, top; float sp, bu, to; int clean; } S;

static void wipe(void)
{
    zero((float *)(void *)&ST, offsetof(__typeof__(ST), lag) / 4);
    zero(line, DL);
    ST.w1 = ST.w2 = BASE, ST.sway[0] = ST.sway[1] = ST.hum = 0.0f;
    S.clean = 1;
}
static void aim(const float *p, float *q)
{
    float d2 = k01(p[P_DECK2]), m = k01(p[P_MIX]), lv = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f), wd = k01(p[P_WIDTH]);
    float a = lv * m / (1.0f + 0.35f * d2 * (1.0f - wd));
    q[0] = lv * (1.0f - m), q[1] = a, q[2] = a * d2;                 /* dry, first machine, second machine */
    q[3] = wd, q[4] = k01(p[P_HISS]);
}
static void shape(const float *p, float k)
{
    static const float bump[3] = { 62.0f, 95.0f, 45.0f }, top[3] = { 8500.0f, 14500.0f, 20000.0f };
    int s = (int)(clampf(p[P_SPEED], 0.0f, 2.0f) + 0.5f);
    float bu = clampf(p[P_BUMP], 0.0f, 100.0f) * 0.08f, to = clampf(p[P_TONE], 0.0f, 100.0f), sp = (float)s;
    if (S.sp == sp && S.bu == bu && S.to == to)
        return;
    float db = bu - S.bu, dt = to - S.to;
    S.sp = sp, S.bu = k >= 1.0f || (db < 0.01f && db > -0.01f) ? bu : MA(k, db, S.bu), S.to = k >= 1.0f || (dt < 0.1f && dt > -0.1f) ? to : MA(k, dt, S.to);
    bq_peak(&S.bump, bump[s], 0.9f, S.bu, FS);
    bq_low(&S.top, clampf(top[s] * dsp_exp2(0.036f * (S.to - 75.0f)), 1200.0f, 20500.0f), 0.62f, FS);
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    S.w = 0, S.seed = 77, S.ph[0] = S.ph[1] = S.ph[2] = 0, S.ph[3] = 0x50000000u;
    S.sp = -1.0f;
    wipe();
    aim(params, ST.par);
    ST.gs = dsp_exp2(4.0f * k01(params[P_DRIVE]));
    ST.bg = dsp_exp2(-2.8f * k01(params[P_DRIVE]));
    ST.lag = BASE + clampf(params[P_LAG], -10.0f, 500.0f) * 44.1f;
    ST.w2 = ST.lag;
    shape(params, 1.0f);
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
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e5f))
        ctl(params, 0);
    S.clean = 0;
    float q[5], o[5], d[5];
    aim(params, q);
    for (int i = 0; i < 5; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    shape(params, 0.15f);
    /* onto the tape */
    static float t[2 * N], y[2][N];
    float drive = k01(params[P_DRIVE]), g = dsp_exp2(4.0f * drive), pre = ST.pre, de = ST.de, dc = ST.dc;
    for (int i = 0; i < N; i++)
        t[i] = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f));
    up2(ST.u, hb, 5, t, N);
    const float kp = 1.0f - 0.7526f;                 /* a shelf of 9.5 dB from 4 kHz at twice the rate, and its exact inverse */
    float gs = ST.gs;
    float dg = (g - gs) * (0.2f / (2.0f * N)), b0 = ST.bg, db = (dsp_exp2(-2.8f * drive) - b0) * (0.2f / (2.0f * N));
    for (int i = 0; i < 2 * N; i++) {
        float x = t[i], h;
        pre = MA(kp, x - pre, pre);
        h = MA(2.0f, x - pre, x);                                   /* 1 at 0 Hz, 3 at the top */
        gs += dg;
        float v = gs * h + 0.04f, s = v * v;
        v = v / fsqrt(1.0f + s) - 0.04f;
        /* inverse of h = 3x - 2 pre(x): x = (h + 2 pre) / 3, pre follows the x found */
        float r = (v + 2.0f * (1.0f - kp) * de) / (3.0f - 2.0f * kp);
        de = MA(kp, r - de, de);
        t[i] = r * b0;
        b0 += db;
    }
    ST.pre = pre, ST.de = de, ST.gs = gs, ST.bg = b0;
    down2(ST.d, hb, 5, t, N);
    float hiss = o[4] * o[4] * 0.004f, hu = ST.hum;
    for (int i = 0; i < N; i++) {
        float z = noise(&S.seed);
        hu = MA(0.35f, z - hu, hu);
        dc = MA(0.0007f, t[i] - dc, dc);
        t[i] = t[i] - dc + hiss * (z - hu);
    }
    ST.dc = dc, ST.hum = hu;
    bq_block(&S.bump, ST.z[0], t, N), bq_block(&S.top, ST.z[1], t, N);
    for (int i = 0; i < N; i++)
        line[(S.w + (uint32_t)i) & (DL - 1)] = t[i];
    /* the transport: a slow sway, a fast flutter, and a slide at random */
    static const float slow[3] = { 0.55f, 0.8f, 1.1f }, fast[3] = { 5.3f, 8.1f, 12.0f }, much[3] = { 1.0f, 0.6f, 0.35f };
    int s = (int)(clampf(params[P_SPEED], 0.0f, 2.0f) + 0.5f);
    float wob = k01(params[P_WOBBLE]) * much[s], drift = k01(params[P_DRIFT]);
    S.ph[0] += turns(slow[s], N / FS), S.ph[1] += turns(fast[s], N / FS), S.ph[2] += turns(slow[s] * 0.83f, N / FS), S.ph[3] += turns(0.11f, N / FS);
    ST.sway[0] = MA(0.01f, noise(&S.seed) - ST.sway[0], ST.sway[0]);
    float a1 = BASE + wob * (60.0f * wave(S.ph[0]) + 4.0f * wave(S.ph[1]) + 120.0f * ST.sway[0]);
    float want = BASE + clampf(params[P_LAG], -10.0f, 500.0f) * 44.1f, dl = want - ST.lag;
    ST.lag += clampf(dl * 0.02f, -24.0f, 24.0f);                     /* the lag is pulled along, as by a thumb on the reel */
    float a2 = ST.lag + wob * (60.0f * wave(S.ph[2] + 0x60000000u) + 4.0f * wave(S.ph[1] + 0x30000000u) - 120.0f * ST.sway[0]) + drift * 90.0f * wave(S.ph[3]);
    a2 = clampf(a2, 4.0f, DL - 200.0f), a1 = clampf(a1, 4.0f, DL - 200.0f);
    taps(line, DL - 1, S.w + 1, ST.w1, (a1 - ST.w1) * (1.0f / N), y[0], N), ST.w1 = a1;
    if (o[2] > 0.0f || q[2] > 0.0f)
        taps(line, DL - 1, S.w + 1, ST.w2, (a2 - ST.w2) * (1.0f / N), y[1], N);
    else
        for (int i = 0; i < N; i++)
            y[1][i] = 0.0f;
    ST.w2 = a2;
    S.w += N;
    for (int i = 0; i < N; i++) {
        float a = o[1] * y[0][i], b = o[2] * y[1][i], w = o[3];
        buf[2 * i] = MA(o[0], buf[2 * i], a + (1.0f - w) * b);
        buf[2 * i + 1] = MA(o[0], buf[2 * i + 1], b + (1.0f - w) * a);
        for (int k = 0; k < 4; k++)
            o[k] += d[k];
    }
}
