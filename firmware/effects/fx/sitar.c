/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Sitar (PRE slot). Our own design. Three things make the sound: the strings lie on a flat, slightly curved bridge (jawari), so the string's length changes with its swing and a slow comb of
 * highs runs through every note; eleven sympathetic strings below, tuned to the raga, answer by themselves over the same kind of bridge; and a drone. */
#include "../sdk/fx.h"
enum { P_KEY, P_SCALE, P_BUZZ, P_SYMP, P_RING, P_DRONE, P_PACE, P_TONE, P_DRY, P_LEVEL, P_SYNC, NK };
#define NS 11
#define ND 4
#define SL 256                                                      /* strings below: the lowest is G3, 225 samples */
#define ML 1024                                                     /* drone: the lowest is C2, 674 */
static struct { float lp[NS + ND], par[5], env, hp, h2, z[3], buzz, ex[ND]; } ST;
static float below[NS][SL], drones[ND][ML];
static float body[1024];
static struct { uint32_t w, ph, seed; int clean, step, key, scale; float len[NS + ND], g[NS + ND]; float ring; } S;
static const uint8_t scales[8][7] = { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 8, 11 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 1, 3, 5, 7, 8, 10 }, { 0, 2, 4, 6, 7, 9, 11 }, { 0, 2, 4, 5, 7, 9, 10 }, { 0, 1, 3, 5, 6, 8, 10 } };

static void wipe(void)
{
    zero((float *)(void *)&ST, offsetof(__typeof__(ST), par) / 4);
    zero(&ST.env, (sizeof(ST) - offsetof(__typeof__(ST), env)) / 4);
    zero(&below[0][0], NS * SL), zero(&drones[0][0], ND * ML);
    zero(body, 1024);
    S.clean = 1;
}
static void aim(const float *p, float *q)
{
    float lv = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
    q[0] = lv * k01(p[P_DRY]), q[1] = lv, q[2] = 0.4f * k01(p[P_SYMP]), q[3] = 1.5f * k01(p[P_DRONE]), q[4] = 0.0f;
}
static void tune(const float *p)
{
    int key = (int)(clampf(p[P_KEY], 0.0f, 11.0f) + 0.5f), sc = (int)(clampf(p[P_SCALE], 0.0f, 7.0f) + 0.5f);
    float ring = clampf(p[P_RING], 0.0f, 100.0f);
    if (key == S.key && sc == S.scale && ring == S.ring)
        return;
    S.key = key, S.scale = sc, S.ring = ring;
    static const uint8_t drone[ND] = { 7, 12, 12, 0 };              /* fifth, root, root, root below: the tanpura */
    for (int i = 0; i < NS + ND; i++) {
        /* sympathetic: from the fifth below the root's octave up through the scale, a little out of tune with each other */
        int st = i < NS ? 12 * ((i + 4) / 7) + scales[sc][(i + 4) % 7] : drone[i - NS];
        float m = (float)((i < NS ? 48 : 36) + key + st) + (i < NS ? 0.03f * (float)((i * 5) % 3 - 1) : i == NS + 2 ? 0.04f : 0.0f), hz = 440.0f * dsp_exp2((m - 69.0f) * (1.0f / 12.0f)), t60 = (i < NS ? 0.6f : 2.5f) * dsp_exp2(0.03f * ring);
        S.len[i] = FS / hz;
        S.g[i] = dsp_exp2(-9.9658f / (t60 * hz));
    }
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    S.w = 0, S.ph = 0xc0000000u, S.seed = 21, S.step = 4, S.key = -1;
    wipe();
    aim(params, ST.par);
    tune(params);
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
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        ctl(params, beat);
    S.clean = 0;
    tune(params);
    float q[5], o[5], d[5];
    aim(params, q);
    for (int i = 0; i < 5; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    static float x[N], y[N], w_[N];
    /* the main string over the bridge: read a little late, the lateness follows the swing, so every wave leans over; its highs come out and slide down as the note dies */
    float bz = k01(params[P_BUZZ]), b0 = ST.buzz, db = (0.2f * (bz - b0)) * (1.0f / N), env = ST.env, hp = ST.hp, h2 = ST.h2;
    for (int i = 0; i < N; i++) {
        float v = clampf(buf[2 * i], -8.0f, 8.0f), a = v < 0.0f ? -v : v;
        x[i] = v;
        env = a > env ? MA(0.05f, a - env, env) : MA(0.00012f, a - env, env);
        body[(S.w + (uint32_t)i) & 1023] = v;
        float u = v / (env + 0.004f);                               /* the swing, whatever the loudness */
        u = clampf(u, -1.5f, 1.5f);
        h2 = MA(0.25f, u - h2, h2);
        float bend = h2 > -0.2f ? (h2 + 0.2f) * (h2 + 0.2f) : 0.0f, late = tap(body, 1023, S.w + (uint32_t)i + 1, 3.0f + 26.0f * b0 * bend);
        float e = late - v;
        hp = MA(0.18f, e - hp, hp);
        float s = (e - hp) * 1.6f;
        y[i] = MA(b0, s, late);
        w_[i] = (v - tap(body, 1023, S.w + (uint32_t)i + 1, 9.0f)) * 0.12f;             /* what shakes the bridge */
        b0 += db;
    }
    ST.buzz = b0, ST.env = env, ST.hp = hp, ST.h2 = h2;
    /* the drone is plucked in turn: fifth, root, root, low root, a rest */
    float hz = rate_hz(params[P_PACE], params[P_SYNC] >= 0.5f, *beat, 0.2f, 8.0f);
    uint32_t was = S.ph;
    S.ph += turns(hz, N / FS);
    if (S.ph < was) {
        S.step = S.step >= 4 ? 0 : S.step + 1;
        if (S.step < ND && o[3] > 0.0f)
            ST.ex[S.step] = 1.0f;
    }
    static float sum[N];
    for (int i = 0; i < N; i++)
        sum[i] = 0.0f;
    int most = o[3] > 0.0f || q[3] > 0.0f ? NS + ND : NS, from = o[2] > 0.0f || q[2] > 0.0f ? 0 : NS;
    for (int k = from; k < most; k++) {
        const uint32_t mask = k < NS ? SL - 1 : ML - 1;
        float *restrict l = k < NS ? below[k] : drones[k - NS], lp = ST.lp[k], g = S.g[k], len = S.len[k] - (k < NS ? 0.389f : 0.613f), lv = k < NS ? o[2] : o[3], dl = (k < NS ? d[2] : d[3]), ex = k < NS ? 0.0f : ST.ex[k - NS], in = k < NS ? 1.0f : 0.0f;
        const float damp = k < NS ? 0.72f : 0.62f;
        for (int i = 0; i < N; i++) {
            uint32_t w = S.w + (uint32_t)i;
            float z = l[(w - 1) & mask] * 6.0f;
            z = z > 0.0f ? (z > 1.0f ? 1.0f : z) : 0.0f;             /* pressed against the bridge the string is a little shorter */
            float r = len - 1.6f * z;
            int m = (int)r;
            float t = r - (float)m, a = l[(w - (uint32_t)m) & mask], b = l[(w - (uint32_t)m - 1) & mask], v = MA(t, b - a, a);
            lp = MA(damp, v - lp, lp);
            float p = 0.0f;
            if (ex > 0.001f)
                p = ex * 0.10f * noise(&S.seed), ex *= 0.985f;
            float f = MA(g, lp, MA(in, w_[i], p));
            l[w & mask] = f;
            sum[i] = MA(lv, v, sum[i]);
            lv += dl;
        }
        ST.lp[k] = lp;
        if (k >= NS)
            ST.ex[k - NS] = ex > 0.001f ? ex : 0.0f;
    }
    /* the gourd and a bright top */
    float tn = k01(params[P_TONE]), c1 = hz_pole(1200.0f * dsp_exp2(3.6f * tn)), z0 = ST.z[0], z1 = ST.z[1], z2 = ST.z[2];
    for (int i = 0; i < N; i++) {
        float v = MA(3.0f, sum[i], y[i]);
        z0 = MA(0.02f, v - z0, z0);                                  /* 140 Hz out: thin and nasal */
        v = MA(-0.75f, z0, v);
        z1 = MA(c1, v - z1, z1);
        z2 = MA(0.11f, z1 - z2, z2);
        v = MA(0.8f, z1 - z2, 0.7f * z1);
        v = MA(o[0], x[i], 0.6f * o[1] * v);
        buf[2 * i] = buf[2 * i + 1] = v;
        o[0] += d[0], o[1] += d[1];
    }
    ST.z[0] = z0, ST.z[1] = z1, ST.z[2] = z2;
    S.w += N;
}
