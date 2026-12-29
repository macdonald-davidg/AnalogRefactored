/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Grains (MOD slot): the last second and a half is cut into short pieces that come back strewn in time, pitch and place: clouds, stutters, frozen textures. Our own design.
 * Up to ten pieces sound at once, each a stretch of the line under a smooth hill, read at its own speed, forwards or backwards. Hold stops the recording: the same moment is strewn for as long as
 * one likes. Feedback writes the cloud back into the line. The line lies in the slow memory in half precision; a piece fetches what it needs for a block in one run. */
#include "../sdk/fx.h"
enum { P_MIX, P_SIZE, P_DENS, P_TIME, P_SPRAY, P_PITCH, P_REV, P_HOLD, P_FEED, P_TONE, P_WIDTH, P_LEVEL, P_SYNC, NK };
enum { K_DRY, K_WET, K_FB, K_LV, NS };
#define TL 65536u
#define NG 10
static SLOW two_t line[TL / 2];
typedef struct { float u, du, d, r, l, g; int on; } grain_t;         /* u: how far through the hill; d: samples behind the write place, r: change of d a sample */
static struct { float lp[2], hp, fb, par[NS], tn, wet[2][N]; } ST;
static struct { grain_t g[NG]; uint32_t w, seed, clean; int off, step; float wait; } S;

static void aim(const float *p, float *q)
{
    float m = k01(p[P_MIX]);
    q[K_DRY] = m < 0.5f ? 1.0f : 2.0f - 2.0f * m, q[K_WET] = m < 0.5f ? 2.0f * m : 1.0f, q[K_FB] = 0.85f * k01(p[P_FEED]), q[K_LV] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
}
static void wipe(uint32_t some)
{
    uint32_t k = TL / 2 - S.clean < some ? TL / 2 - S.clean : some;
    zero((float *)(void *)&line[S.clean], k), S.clean += k;
}
static void rest(const float *params)
{
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    for (int i = 0; i < NG; i++)
        S.g[i].on = 0;
    S.wait = 0.0f, S.clean = 0, S.step = 0;
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    rest(params);
    S.w = 0, S.seed = 77, S.off = 0;
    wipe(TL);
}
static void start(grain_t *g, const float *p)                       /* a new piece: how long, from where, how fast, which way */
{
    static const float speed[7][4] = { { 1.0f, 1.0f, 1.0f, 1.0f }, { 1.0f, 2.0f, 1.0f, 2.0f }, { 1.0f, 0.5f, 1.0f, 0.5f }, { 2.0f, 0.5f, 1.0f, 2.0f }, { 1.0f, 1.49831f, 2.0f, 1.49831f }, { 2.0f, 2.0f, 2.0f, 2.0f }, { 0.5f, 0.5f, 0.5f, 0.5f } };
    float size = clampf(p[P_SIZE], 20.0f, 500.0f) * (FS * 0.001f) * (1.0f + 0.25f * noise(&S.seed)), v = speed[(int)(clampf(p[P_PITCH], 0.0f, 6.0f) + 0.5f)][S.step & 3], b = k01(p[P_REV]);
    int back = 0.5f + 0.5f * noise(&S.seed) < b;
    float d = clampf(p[P_TIME], 0.0f, 1000.0f) * (FS * 0.001f) + 0.5f * (1.0f + noise(&S.seed)) * k01(p[P_SPRAY]) * 0.45f * FS;
    float still = p[P_HOLD] >= 0.5f ? 0.0f : 1.0f, r = back ? still + v : still - v, need = 80.0f + (r < 0.0f ? -r * size : 0.0f), most = (float)TL - 400.0f - (r > 0.0f ? r * size : 0.0f);
    g->d = clampf(d + need, need, most), g->r = r, g->u = 0.0f, g->du = 1.0f / size, g->on = 1;
    float w = 0.5f + 0.5f * k01(p[P_WIDTH]) * noise(&S.seed), x = 0.8f + 0.2f * noise(&S.seed);
    g->l = x * fsqrt(1.0f - w) * 1.41421356f, g->g = x * fsqrt(w) * 1.41421356f;
    S.step++;
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.off)
            rest(params), S.off = 1;
        wipe(3000);
        return;
    }
    if (S.off)
        wipe(TL), S.off = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e5f))
        ctl(params, beat);
    float q[NS], o[NS], d[NS];
    aim(params, q);
    for (int i = 0; i < NS; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    const int hold = params[P_HOLD] >= 0.5f;
    if (!hold) {
        float hp = ST.hp, fb = o[K_FB], x[N];
        for (int i = 0; i < N; i++) {
            float v = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f)) + fb * 0.5f * (ST.wet[0][i] + ST.wet[1][i]);
            hp = MA(0.006f, v - hp, hp), v -= hp;
            x[i] = 2.0f * ftanh(0.5f * v), fb += d[K_FB];
        }
        ST.hp = hp;
        for (int i = 0; i < N; i += 2)
            two_put(&line[((S.w + (uint32_t)i) & (TL - 1)) >> 1], x[i], x[i + 1]);
        S.w += N;
    }
    /* how many a second; pieces that overlap k times are made softer by the root of k */
    float hz = params[P_SYNC] >= 0.5f ? 1000.0f / note_ms(params[P_DENS], *beat) : clampf(params[P_DENS], 1.0f, 50.0f), size = clampf(params[P_SIZE], 20.0f, 500.0f) * 0.001f, over = hz * size;
    over = over > (float)NG - 1.0f ? (float)NG - 1.0f : over;
    float loud = over > 1.0f ? 1.8f * frsqrt(over) : 1.8f;
    S.wait -= N / FS;
    if (S.wait <= 0.0f) {
        for (int i = 0; i < NG; i++)
            if (!S.g[i].on) {
                start(&S.g[i], params);
                break;
            }
        S.wait += params[P_SYNC] >= 0.5f ? 1.0f / hz : (1.0f + 0.5f * noise(&S.seed)) / hz;
        S.wait = S.wait < 0.0f ? 0.0f : S.wait;
    }
    float *restrict L = ST.wet[0], *restrict R = ST.wet[1];
    for (int i = 0; i < N; i++)
        L[i] = R[i] = 0.0f;
    for (int k = 0; k < NG; k++) {
        grain_t *g = &S.g[k];
        if (!g->on)
            continue;
        /* the place read moves by v = 1 - r a sample (0 - r while the line stands still) */
        const float move = hold ? 0.0f : 1.0f, v = move - g->r;
        float t[2 * N + N + 16], p0 = -g->d - (hold ? 0.0f : (float)N), p1 = p0 + v * (float)(N - 1), lo = p0 < p1 ? p0 : p1;
        int a = ((int)lo - 4) & ~1, m = (int)((p0 < p1 ? p1 : p0) + 4.0f) - a + 4;
        m = (m + 1) & ~1, m = m > 3 * N + 16 ? 3 * N + 16 : m;
        uint32_t j = ((S.w + (uint32_t)a) & (TL - 1)) >> 1;
        for (int i = 0; i < m; i += 2, j = (j + 1) & (TL / 2 - 1))
            two_get(&line[j], &t[i], &t[i + 1]);
        float p = p0 - (float)a, u = g->u, gl = g->l * loud, gr = g->g * loud;
        for (int i = 0; i < N; i++) {
            int c = (int)p;
            float h = MA(-4.0f * u, u, 4.0f * u), y = lag4(t[c - 1], t[c], t[c + 1], t[c + 2], p - (float)c);
            h = u < 1.0f ? h * h : 0.0f;
            y *= h, L[i] = MA(gl, y, L[i]), R[i] = MA(gr, y, R[i]);
            p += v, u += g->du;
        }
        g->u = u, g->d += g->r * (float)N;
        if (hold)
            g->d = clampf(g->d, 70.0f, (float)TL - 300.0f);
        if (u >= 1.0f)
            g->on = 0;
    }
    float tone = ST.tn == 0.0f ? clampf(params[P_TONE], 0.0f, 100.0f) + 1.0f : MA(0.1f, clampf(params[P_TONE], 0.0f, 100.0f) + 1.0f - ST.tn, ST.tn), tn = hz_pole(700.0f * dsp_exp2(0.045f * tone));
    ST.tn = tone;
    float l0 = ST.lp[0], l1 = ST.lp[1];
    for (int i = 0; i < N; i++) {
        l0 = MA(tn, L[i] - l0, l0), l1 = MA(tn, R[i] - l1, l1), L[i] = l0, R[i] = l1;
        buf[2 * i] = o[K_LV] * MA(o[K_DRY], clampf(buf[2 * i], -8.0f, 8.0f), o[K_WET] * l0), buf[2 * i + 1] = o[K_LV] * MA(o[K_DRY], clampf(buf[2 * i + 1], -8.0f, 8.0f), o[K_WET] * l1);
        o[K_DRY] += d[K_DRY], o[K_WET] += d[K_WET], o[K_LV] += d[K_LV];
    }
    ST.lp[0] = l0, ST.lp[1] = l1;
}
