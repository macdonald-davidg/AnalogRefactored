/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Preamplifier for an acoustic guitar with a pickup under the bridge (PRE slot), our own design. Such a pickup hears the strings and not the wood: hard and nasal around 2 to 4 kHz, no body, no room.
 *  - Quack takes out the hardness, and more of it the harder one plays;
 *  - Body adds what the wood does: seven resonances of a small, a middle or a large guitar (the first is the air in the box), each a band of its own beside the straight sound;
 *  - Air: the top and a few early echoes of 2 to 13 ms, as a microphone half a metre away would hear them;
 *  - Notch is a narrow cut against feedback, Low Cut a steep one against knocks; a gentle compressor. */
#include "../sdk/fx.h"
enum { P_BODY, P_SIZE, P_QUACK, P_AIR, P_BASS, P_TREBLE, P_COMP, P_NOTCH, P_DEPTH, P_LOCUT, P_LEVEL, NK };
#define NR 7
#define LL 1024
static const float RES[3][NR][3] = {                                /* Hz, Q, share */
    { { 118.0f, 7.0f, 0.70f }, { 212.0f, 9.0f, 0.85f }, { 285.0f, 10.0f, 0.45f }, { 410.0f, 12.0f, 0.40f }, { 560.0f, 12.0f, 0.30f }, { 830.0f, 10.0f, 0.22f }, { 1250.0f, 8.0f, 0.15f } },
    { { 101.0f, 7.0f, 0.85f }, { 188.0f, 9.0f, 1.00f }, { 240.0f, 10.0f, 0.50f }, { 365.0f, 12.0f, 0.42f }, { 500.0f, 12.0f, 0.30f }, { 760.0f, 10.0f, 0.22f }, { 1150.0f, 8.0f, 0.15f } },
    { { 88.0f, 6.5f, 1.05f }, { 165.0f, 8.5f, 1.05f }, { 218.0f, 10.0f, 0.60f }, { 330.0f, 12.0f, 0.45f }, { 455.0f, 12.0f, 0.32f }, { 690.0f, 10.0f, 0.24f }, { 1050.0f, 8.0f, 0.16f } } };
static struct { float z[NR][2], c[6][2], q1, q2, eq, gr, env, tl, th, par[5], line[LL]; } ST;
static struct { bq_t r[NR], k[6]; float at[NK]; uint32_t w; int clean, size, turn; float share[NR]; } S;
enum { K_BODY, K_QK, K_AIR, K_MK, K_LV, NS };
static void aim(const float *p, float *q) { q[K_BODY] = 1.1f * k01(p[P_BODY]), q[K_QK] = k01(p[P_QUACK]), q[K_AIR] = k01(p[P_AIR]), q[K_MK] = db2lin(6.0f * k01(p[P_COMP])), q[K_LV] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f); }
static void wood(int s) { for (int i = 0; i < NR; i++) bq_band(&S.r[i], RES[s][i][0], RES[s][i][1], FS), S.share[i] = RES[s][i][2]; }
static void design(const float *p, int all)                         /* filters behind knobs glide */
{
    static const uint8_t kn[5] = { P_BASS, P_TREBLE, P_NOTCH, P_DEPTH, P_LOCUT };
    static const float lo[5] = { 0.0f, 0.0f, 50.0f, -30.0f, 20.0f }, hi[5] = { 100.0f, 100.0f, 500.0f, 0.0f, 250.0f };
    int moved = all;
    for (int i = 0; i < 5; i++) {
        float to = clampf(p[kn[i]], lo[i], hi[i]), *a = &S.at[kn[i]], d = to - *a, e = d < 0.0f ? -d : d;
        if (all || d != 0.0f)
            moved = 1, *a = all || e < 0.0005f * (hi[i] - lo[i]) ? to : MA(0.12f, d, *a);
    }
    if (!moved)
        return;
    const float *a = S.at;
    bq_high(&S.k[0], a[P_LOCUT], 0.5411961f, FS), bq_high(&S.k[1], a[P_LOCUT], 1.3065630f, FS);
    bq_peak(&S.k[2], a[P_NOTCH], 8.0f, a[P_DEPTH], FS);
    bq_peak(&S.k[3], 90.0f, 0.55f, 0.24f * (a[P_BASS] - 50.0f), FS), bq_peak(&S.k[4], 8500.0f, 0.5f, 0.24f * (a[P_TREBLE] - 50.0f), FS);
}
static void wipe(void) { zero((float *)(void *)&ST, offsetof(__typeof__(ST), par) / 4), zero(ST.line, LL), S.clean = 1; }
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    wipe();
    aim(params, ST.par);
    S.w = 0, S.turn = 0, S.size = (int)(clampf(params[P_SIZE], 0.0f, 2.0f) + 0.5f);
    wood(S.size), design(params, 1);
    bq_peak(&S.k[5], 2800.0f, 0.6f, -10.0f, FS);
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
    float q[NS], o[NS], d[NS], x[N], s[N], b[N], m0 = 1.0f, m1 = 1.0f;
    aim(params, q);
    for (int i = 0; i < NS; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.15f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    const int want = (int)(clampf(params[P_SIZE], 0.0f, 2.0f) + 0.5f);
    if (S.turn)                                                     /* another box: the wood out in one block, in with the next */
        S.size = want, S.turn = 0, wood(want), zero(&ST.z[0][0], 2 * NR), m0 = 0.0f;
    else if (want != S.size)
        S.turn = 1, m1 = 0.0f;
    m1 = (m1 - m0) * (1.0f / N);
    design(params, 0);
    for (int i = 0; i < N; i++)
        x[i] = clampf(buf[2 * i], -8.0f, 8.0f);
    if (S.at[P_LOCUT] > 20.5f)
        bq_two(&S.k[0], ST.c[0], &S.k[1], ST.c[1], x, N);
    if (S.at[P_DEPTH] < -0.05f)
        bq_block(&S.k[2], ST.c[2], x, N);
    for (int i = 0; i < N; i++)
        s[i] = x[i], b[i] = 0.0f;
    bq_block(&S.k[5], ST.c[5], s, N);                               /* the same without its hardness */
    float p = 0.0f;
    for (int i = 0; i < N; i++) {
        float a = x[i] - s[i];
        a = a < 0.0f ? -a : a, p = a > p ? a : p;
    }
    ST.eq = MA(p > ST.eq ? 0.5f : 0.03f, p - ST.eq, ST.eq);
    float hard = 0.35f + 0.65f * clampf(ST.eq * 9.0f, 0.0f, 1.0f), h0 = ST.q1, dh = (hard - h0) * (0.3f / N);
    ST.q1 = MA(0.3f, hard - h0, h0);
    for (int r = 0; r < NR; r++) {
        float t[N];
        for (int i = 0; i < N; i++)
            t[i] = x[i];
        bq_block(&S.r[r], ST.z[r], t, N);
        for (int i = 0; i < N; i++)
            b[i] = MA(S.share[r], t[i], b[i]);
    }
    /* the compressor: 2.5 to 1, slow */
    float cp = k01(params[P_COMP]), gr = ST.gr, env = ST.env;
    for (int i = 0; i < N; i++)
        env = MA(0.0011f, x[i] * x[i] - env, env);
    float over = 0.5f * lin2db(env + 1e-9f) + 34.0f, to = over > 0.0f ? 0.6f * cp * over * 0.8f : 0.0f;
    float g1 = MA(to > gr ? 0.12f : 0.012f, to - gr, gr), ga = db2lin(-gr), dg = (db2lin(-g1) - ga) * (1.0f / N);
    ST.gr = g1, ST.env = env;
    static const uint16_t at[6] = { 97, 163, 251, 337, 448, 571 };
    static const float am[6] = { 0.42f, -0.35f, 0.31f, 0.26f, -0.22f, 0.18f };
    float tl = ST.tl, th = ST.th;
    const float kl = hz_pole(3500.0f), kh = hz_pole(6000.0f);
    for (int i = 0; i < N; i++) {
        float v = MA(o[K_QK] * h0, s[i] - x[i], x[i]), e = 0.0f;
        v = MA(o[K_BODY] * m0, b[i], v);
        uint32_t w = S.w + (uint32_t)i;
        ST.line[w & (LL - 1)] = v;
        for (int j = 0; j < 6; j++)
            e = MA(am[j], ST.line[(w - at[j]) & (LL - 1)], e);
        tl = MA(kl, e - tl, tl), th = MA(kh, v - th, th);
        v = MA(o[K_AIR], MA(0.55f, tl, 0.7f * (v - th)), v);
        x[i] = v * ga * o[K_MK];
        h0 += dh, m0 += m1, ga += dg;
        o[K_QK] += d[K_QK], o[K_BODY] += d[K_BODY], o[K_AIR] += d[K_AIR], o[K_MK] += d[K_MK];
    }
    ST.tl = tl, ST.th = th, S.w += N;
    bq_two(&S.k[3], ST.c[3], &S.k[4], ST.c[4], x, N);
    for (int i = 0; i < N; i++)
        buf[2 * i] = buf[2 * i + 1] = o[K_LV] * x[i], o[K_LV] += d[K_LV];
}
