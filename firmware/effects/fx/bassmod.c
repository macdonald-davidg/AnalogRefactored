/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Modulation with one or two bucket-brigade lines a side (MOD slot). Our own code, by behaviour and published descriptions, not from a circuit diagram.
 * -D TWIN: a chorus moved by two slow waves at once: the second one either adds to the first (the movement never repeats) or moves its own line (two choruses side by side). The lows can stay
 *   dry (Low Cut), so a bass keeps its ground.
 * -D ECHOFL: the flanger-and-echo of the late 1970s, one line and six places of its switch: Flange, a fuller Flange with the wet sound turned over, Slap (30 to 120 ms), Chorus,
 *   Double (chorus and slap in one), Filter (the comb stands still where Manual puts it). */
#include "../sdk/fx.h"
#ifdef TWIN
enum { P_RATE, P_DEPTH, P_RATE2, P_DEPTH2, P_MODE, P_MIX, P_DELAY, P_LOCUT, P_TONE, P_WIDTH, P_LEVEL, P_SYNC, NK };
#define TL 4096
#define WHERE
#else
enum { P_MODE, P_RATE, P_DEPTH, P_MANUAL, P_FEED, P_MIX, P_TIME, P_TONE, P_LOCUT, P_WIDTH, P_LEVEL, P_SYNC, NK };
#define TL 8192
#define WHERE SLOW                                                  /* two lines of 186 ms are more than the fast memory has beside the rest */
#endif
#define MASK (TL - 1u)
enum { K_DRY, K_WET, K_FB, K_WID, K_LV, NS };
static WHERE float line[2][TL];
static struct { float d[2][2], lp[2][3], tone[2][2][2], fb[2], k[NS], hp[2]; } ST;
static struct { uint32_t w, ph, ph2; int clean, mode, turn; float tn; bq_t t; } S;
INL float tri(uint32_t ph) { float x = (float)(int32_t)ph * 4.6566e-10f; return 2.0f * (x < 0.0f ? -x : x) - 1.0f; }

static void aim(const float *p, int mode, float *q)
{
    float m = k01(p[P_MIX]);
    q[K_DRY] = m < 0.5f ? 1.0f : 2.0f - 2.0f * m, q[K_WET] = m < 0.5f ? 2.0f * m : 1.0f;
    q[K_WID] = k01(p[P_WIDTH]), q[K_LV] = 0.016f * clampf(p[P_LEVEL], 0.0f, 100.0f);
#ifdef TWIN
    q[K_FB] = 0.0f;
    q[K_WET] *= mode ? 0.71f : 1.0f;
#else
    float f = 0.01f * clampf(p[P_FEED], -100.0f, 100.0f);
    q[K_FB] = f * (mode == 0 || mode == 1 || mode == 5 ? 0.92f : mode == 2 ? 0.8f : 0.5f);
    if (mode == 1)
        q[K_WET] = -q[K_WET];
#endif
}
static void wipe(void) { zero(&line[0][0], 2 * TL), zero((float *)(void *)&ST, offsetof(__typeof__(ST), k) / 4), ST.hp[0] = ST.hp[1] = 0.0f, S.clean = 1; }
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    wipe();
    S.w = S.ph = S.ph2 = 0, S.tn = -1.0f, S.turn = 0;
    S.mode = (int)(clampf(params[P_MODE], 0.0f, 5.0f) + 0.5f);
    aim(params, S.mode, ST.k);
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
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e5f))
        ctl(params, beat), start = 1, S.clean = 0;
#ifdef TWIN
    const int want = params[P_MODE] >= 0.5f;
#else
    const int want = (int)(clampf(params[P_MODE], 0.0f, 5.0f) + 0.5f);
#endif
    float g0 = 1.0f, g1 = 1.0f, q[NS], o[NS], d[NS];
    if (start)
        S.mode = want, S.turn = 0;
    if (S.turn)                                                     /* another mode: out in one block, change, in with the next */
        S.mode = want, S.turn = 0, g0 = 0.0f, start = 1, aim(params, want, ST.k);
    else if (want != S.mode)
        S.turn = 1, g1 = 0.0f;
    const int mode = S.mode;
    aim(params, mode, q);
    for (int i = 0; i < NS; i++)
        o[i] = ST.k[i], ST.k[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.k[i] - o[i]) * (1.0f / N);
    float tn = clampf(params[P_TONE], 0.0f, 100.0f);
    if (tn != S.tn) {
        float e = tn - S.tn;
        S.tn = S.tn < 0.0f || start || (e < 0.1f && e > -0.1f) ? tn : MA(0.15f, e, S.tn);
        bq_low(&S.t, 1500.0f * dsp_exp2(0.033f * S.tn), 0.7071f, FS);
    }
    float hz = rate_hz(params[P_RATE], params[P_SYNC] >= 0.5f, *beat, 0.03f, 15.0f), dep = k01(params[P_DEPTH]), to[2][2], wid = k01(params[P_WIDTH]);
    S.ph += turns(hz, N / FS);
#ifdef TWIN
    float hz2 = clampf(params[P_RATE2], 0.03f, 15.0f), dep2 = k01(params[P_DEPTH2]), base = 0.001f * FS * clampf(params[P_DELAY], 2.0f, 30.0f);
    S.ph2 += turns(hz2, N / FS);
    /* the swing is set by how far the pitch may bend: some 25 cents at full Depth however slow, but never more than half the delay */
    float s1 = 0.0023f * FS / hz, s2 = 0.0023f * FS / hz2, lim = 0.42f * base;
    s1 = dep * (s1 > lim ? lim : s1), s2 = dep2 * (s2 > lim ? lim : s2);
    for (int c = 0; c < 2; c++) {
        uint32_t off = c ? (uint32_t)(wid * 1073741824.0f) : 0u;     /* a quarter turn between the sides at full Width */
        float a = s1 * wave(S.ph + off), b = s2 * wave(S.ph2 - off);
        to[c][0] = mode ? base + a : base + (a + b) * 0.7f, to[c][1] = mode ? 1.31f * base + b : 0.0f;
    }
    const int lines = mode ? 2 : 1;
#else
    float man = k01(params[P_MANUAL]), slap = 0.001f * FS * clampf(params[P_TIME], 20.0f, 150.0f);
    int lines = 1;
    for (int c = 0; c < 2; c++) {
        uint32_t off = c ? (uint32_t)(wid * 1073741824.0f) : 0u;
        float t = tri(S.ph + off), v;
        if (mode <= 1 || mode == 5) {                               /* .4 to 13 ms, even in octaves */
            float x = 5.0f * (1.0f - man), sw = mode == 5 ? 0.0f : 2.4f * dep;
            v = 17.6f * dsp_exp2(clampf(x + sw * (t + (1.0f - 2.0f * x * 0.2f)), 0.0f, 5.0f));
        } else if (mode == 2)
            v = slap + 0.0012f * FS * dep * wave(S.ph + off);
        else {
            float s = 0.0021f * FS / hz;
            v = 0.0115f * FS + dep * (s > 180.0f ? 180.0f : s) * wave(S.ph + off);
        }
        to[c][0] = v, to[c][1] = slap;
    }
    if (mode == 4)
        lines = 2;
#endif
    const float lo = params[P_LOCUT] < 20.5f ? 0.0f : hz_pole(clampf(params[P_LOCUT], 20.0f, 800.0f));
    uint32_t w = S.w;
    float dry[2][N], wet[2][N];
    for (int c = 0; c < 2; c++) {
        float *restrict x = wet[c], *restrict L = line[c], *restrict y = dry[c], l0 = ST.lp[c][0], l1 = ST.lp[c][1], fb = o[K_FB], f = ST.fb[c], hp = ST.hp[c];
        for (int l = 0; l < lines; l++)
            if (start || ST.d[c][l] < 2.0f)
                ST.d[c][l] = to[c][l];
        for (int i = 0; i < N; i++)
            y[i] = clampf(buf[2 * i + c], -8.0f, 8.0f);
        for (int s = 0; s < N; s += 16) {                            /* in steps of 16: the shortest way round is 17 samples */
            float t[16], a = ST.d[c][0], da = clampf((to[c][0] - a) * (1.0f / (float)(N - s)), -0.05f, 0.05f);
            for (int i = 0; i < 16; i++) {
                float v = y[s + i];
                l0 = MA(lo, v - l0, l0), v -= l0, l1 = MA(lo, v - l1, l1);
                v = MA(fb, f, v - l1);
                hp = MA(0.004f, v - hp, hp), v -= hp;
                L[(w + (uint32_t)(s + i)) & MASK] = 1.6f * ftanh(0.625f * v);          /* the chips run full softly */
                a += da;
                t[i] = f = tap(L, MASK, w + (uint32_t)(s + i) + 1u, a > 3.0f ? a : 3.0f);
                fb += d[K_FB];
            }
            ST.d[c][0] = a;
            for (int i = 0; i < 16; i++)
                x[s + i] = t[i];
        }
        if (lines == 2) {
            float t[N], a = ST.d[c][1], da = clampf((to[c][1] - a) * (1.0f / N), -0.05f, 0.05f);
            ST.d[c][1] = taps(L, MASK, w, a, da, t, N);
            for (int i = 0; i < N; i++)
                x[i] += t[i];
        }
        bq_block(&S.t, ST.tone[c][0], x, N), bq_block(&S.t, ST.tone[c][1], x, N);
        ST.lp[c][0] = l0, ST.lp[c][1] = l1, ST.fb[c] = f, ST.hp[c] = hp;
    }
    float g = g0, dg = (g1 - g0) * (1.0f / N);
    for (int i = 0; i < N; i++) {
        float a = MA(o[K_DRY], dry[0][i], g * o[K_WET] * wet[0][i]), b = MA(o[K_DRY], dry[1][i], g * o[K_WET] * wet[1][i]);
        buf[2 * i] = o[K_LV] * a, buf[2 * i + 1] = o[K_LV] * b;
        for (int k = 0; k < NS; k++)
            o[k] += d[k];
        g += dg;
    }
    S.w = w + N;
}
