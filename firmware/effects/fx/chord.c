/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Transposer for whole chords (PRE slot): another tuning, a capo, a second voice beside it, and bends of chords by the pedal. Our own design, a relative of pitch.c.
 * The sound is written to a line and read at another speed; when a reader has drifted too far it jumps by the stretch after which the wave looks most like itself, and the two are cross-faded.
 * For chords the comparison takes in a longer piece of the wave than for single notes, so that it finds a place where all strings agree fairly well, and the cross-fade is as loud as the likeness
 * asks for: waves that agree add up by halves, waves that do not by their squares, so no jump makes a dip. With every new pick a reader that lags far behind jumps close to the hand: the pick comes
 * at once, and only the ringing is patched. (A bank of filters that turns each partial by itself was tried and measured: worse, at twenty times the cost; */
#include "../sdk/fx.h"
enum { P_SHIFT, P_FINE, P_VOICE2, P_LEV2, P_PEDAL, P_TOE, P_DRY, P_TONE, P_LEVEL, NK };
#define DL 8192
#define QL (DL / 4)
#ifndef LEN
#define LEN 168                                                     /* quarter samples compared: 15 ms */
#endif
#ifndef SPAN
#define SPAN 1100                                                   /* how far a jump may reach, samples */
#endif
#ifndef FADE
#define FADE 320.0f
#endif
#ifndef HITS
#define HITS 160.0f
#endif
#define DMIN 40.0f
enum { K_ONE, K_TWO, K_DRY, K_LV, NS };
typedef struct { float d, d2, fade, like, semi, step; int wait; } reader_t;
static struct { float lp[2], t[4], tn, env, slow, par[NS]; } ST;
static struct { float l[DL], q[QL]; } B;
static struct { uint32_t w; int clean, late; reader_t v[2]; } S;

static void targets(const float *p, float *s)
{
    float a = clampf(p[P_SHIFT], -12.0f, 12.0f), t = clampf(p[P_TOE], -24.0f, 24.0f) * k01(p[P_PEDAL]);
    s[0] = a + t + clampf(p[P_FINE], -50.0f, 50.0f) * 0.01f, s[1] = a + t + clampf(p[P_VOICE2], -24.0f, 24.0f);
}
static void aim(const float *p, float *q) { q[K_ONE] = 1.0f, q[K_TWO] = 0.02f * clampf(p[P_LEV2], 0.0f, 50.0f) + 0.0f, q[K_DRY] = k01(p[P_DRY]), q[K_LV] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f); }
static void wipe(void)
{
    zero((float *)(void *)&ST, offsetof(__typeof__(ST), par) / 4);
    zero(B.l, DL), zero(B.q, QL);
    for (int i = 0; i < 2; i++)
        S.v[i].d = S.v[i].d2 = 500.0f, S.v[i].fade = 0.0f, S.v[i].like = 1.0f, S.v[i].wait = 0, S.v[i].step = 1.0f / FADE;
    S.clean = 1, S.late = 0;
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    float s[2];
    S.w = 0;
    wipe();
    aim(params, ST.par);
    targets(params, s);
    S.v[0].semi = s[0], S.v[1].semi = s[1];
}
/* the place between lo and hi samples back whose wave looks most like the one `from` back; how much alike, -1..1, in *like */
static __attribute__((noinline)) float match(float from, float lo, float hi, float *like)
{
    enum { MOST = SPAN / 4 + 8 };
    static float t[LEN], c[LEN + MOST];
    uint32_t now = S.w / 4;
    int f = (int)(from * 0.25f), a = (int)(lo * 0.25f), m = (int)(hi * 0.25f) - a, best = 0;
    m = m > MOST - 1 ? MOST - 1 : m < 2 ? 2 : m;
    float top = -1e9f, e = 1e-9f, own = 1e-9f;
    for (int i = 0; i < LEN; i++)
        t[i] = B.q[(now - (uint32_t)(f + i)) & (QL - 1)], own = MA(t[i], t[i], own);
    for (int i = 0; i < LEN + m; i++)
        c[i] = B.q[(now - (uint32_t)(a + i)) & (QL - 1)];
    for (int i = 0; i < LEN; i++)
        e = MA(c[i], c[i], e);
    for (int k = 0; k < m; k += 2) {                                /* every other place; the full rate finds what lies between */
        float s = 0.0f, u = 0.0f;
        for (int i = 0; i < LEN; i += 6)                            /* every third */
            s = MA(t[i], c[k + i], s), u = MA(t[i + 3], c[k + i + 3], u);
        s += u;
        float r = (s > 0.0f ? s * s : -s * s) / e;
        if (r > top)
            top = r, best = k;
        e += c[k + LEN] * c[k + LEN] - c[k] * c[k] + c[k + LEN + 1] * c[k + LEN + 1] - c[k + 1] * c[k + 1];
        e = e > 1e-9f ? e : 1e-9f;
    }
    int g = 4 * (best + a), at = 0, base = (int)from;
    float t2 = -1e9f, val[17], ee = 1e-9f, uu = 1e-9f, ss = 0.0f;
    for (int k = 0; k < 17; k++) {                                  /* at the full rate, between samples */
        float s = 0.0f, n2 = 1e-9f, n1 = 1e-9f;
        for (int i = 0; i < 240; i += 5) {
            float u = B.l[(S.w - (uint32_t)(base + i)) & (DL - 1)], v = B.l[(S.w - (uint32_t)(g + k - 8 + i)) & (DL - 1)];
            s = MA(u, v, s), n2 = MA(v, v, n2), n1 = MA(u, u, n1);
        }
        val[k] = s > 0.0f ? s * s / n2 : -s * s / n2;
        if (val[k] > t2)
            t2 = val[k], at = k, ee = n2, uu = n1, ss = s;
    }
    float fr = 0.0f;
    if (at > 0 && at < 16) {
        float c0 = val[at - 1] - 2.0f * val[at] + val[at + 1];
        fr = c0 < -1e-12f ? 0.5f * (val[at - 1] - val[at + 1]) / c0 : 0.0f;
    }
    (void)own;
    *like = clampf(ss * frsqrt(ee * uu + 1e-20f), 0.0f, 1.0f);
    return (float)(g + at - 8) + clampf(fr, -1.0f, 1.0f) + (from - (float)base);
}
/* one voice over a block -> did it look for a place? That is the dear part, so two voices never do it in the same block: the second (wait) looks a block ahead and then waits one if it must */
static int read(reader_t *v, float to, int hit, int wait, float *restrict y)
{
    float sm = v->semi, dd = v->d, d2 = v->d2, fade = v->fade;
    v->semi = MA(0.35f, to - sm, sm);
    if (v->semi - to < 0.002f && to - v->semi < 0.002f)
        v->semi = to;
    float r0 = dsp_exp2(sm * (1.0f / 12.0f)), r1 = dsp_exp2(v->semi * (1.0f / 12.0f)), dr = (r1 - r0) * (1.0f / N), up = r1 > r0 ? r1 : r0;
    float next = dd + (1.0f - r1) * (2.0f * N), use = FADE * (up - 1.0f) + (S.v == v ? 90.0f : 154.0f) * (up - 1.0f);          /* what a cross-fade eats up at this speed */
    if (v->wait > 0)
        v->wait--;
    const float was = fade;
    if (fade <= 0.0f && v->wait == 0 && !wait) {
        const float lo = r1 > 1.0f ? DMIN + 2.0f * use + 100.0f : DMIN + 50.0f;
        v->step = 1.0f / FADE;
        if (hit && next > lo + HITS + 60.0f && r1 != 1.0f)          /* a new pick: to the front, quickly */
            d2 = match(dd, lo, lo + HITS, &v->like), fade = 1.0f, v->step = 1.0f / 96.0f;
        else if (r1 > 1.0f && next < DMIN + use)
            d2 = match(dd, lo, lo + SPAN, &v->like), fade = 1.0f;
        else if (r1 < 1.0f && next > (float)SPAN + 300.0f)
            d2 = match(dd, lo, lo + SPAN - 60.0f, &v->like), fade = 1.0f;
        else if (r1 == 1.0f && r0 == 1.0f && dd > DMIN + 60.0f)
            d2 = match(dd, DMIN, DMIN + 700.0f, &v->like), fade = 1.0f, v->wait = 60;                         /* no shift: go close */
    }
    const int sought = was <= 0.0f && fade > 0.0f;
    const float step = v->step, like = v->like;
    for (int i = 0; i < N; i++) {
        uint32_t w = S.w - N + (uint32_t)i + 1;
        dd += 1.0f - r0;
        float a = tap(B.l, DL - 1, w, clampf(dd, 2.0f, DL - 8.0f));
        if (fade > 0.0f) {
            d2 += 1.0f - r0;
            float g = fade * fade * (3.0f - 2.0f * fade), h = 1.0f - g, z = frsqrt(MA(g, g, MA(h, h, 2.0f * like * g * h)));          /* as loud all the way as the two are alike */
            a = z * MA(g, a, h * tap(B.l, DL - 1, w, clampf(d2, 2.0f, DL - 8.0f)));
            fade -= step;
            if (fade <= 0.0f)
                dd = d2, fade = 0.0f;
        }
        r0 += dr;
        y[i] = a;
    }
    v->d = clampf(dd, 2.0f, DL - 200.0f), v->d2 = d2, v->fade = fade;
    return sought;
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
    float q[NS], o[NS], d[NS], to[2], pk = 0.0f;
    static float y[2][N];
    aim(params, q), targets(params, to);
    for (int i = 0; i < NS; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    for (int i = 0; i < N; i++) {
        float x = clampf(buf[2 * i], -8.0f, 8.0f), a = x < 0.0f ? -x : x;
        pk = a > pk ? a : pk;
        B.l[(S.w + (uint32_t)i) & (DL - 1)] = x;
        ST.lp[0] = MA(0.26f, x - ST.lp[0], ST.lp[0]), ST.lp[1] = MA(0.26f, ST.lp[0] - ST.lp[1], ST.lp[1]);
        if ((i & 3) == 3)
            B.q[((S.w + (uint32_t)i) / 4) & (QL - 1)] = ST.lp[1];
    }
    S.w += N;
    int hit = pk > 1.7f * ST.slow + 0.003f && S.late == 0;           /* a new pick */
    ST.slow = MA(pk > ST.slow ? 0.3f : 0.04f, pk - ST.slow, ST.slow);
    S.late = hit ? 24 : S.late > 0 ? S.late - 1 : 0;
    const int busy = read(&S.v[0], to[0], hit, 0, y[0]);
    const int two = o[K_TWO] > 1e-4f || q[K_TWO] > 0.0f;
    if (two)
        read(&S.v[1], to[1], hit || S.late == 23, busy, y[1]);
    float tone = MA(0.1f, clampf(params[P_TONE], 0.0f, 100.0f) - ST.tn, ST.tn), tn = hz_pole(900.0f * dsp_exp2(0.045f * tone));
    ST.tn = tone;
    for (int i = 0; i < N; i++) {
        float x = clampf(buf[2 * i], -8.0f, 8.0f), v = two ? MA(o[K_TWO], y[1][i], y[0][i]) : y[0][i];
        ST.t[0] = MA(tn, v - ST.t[0], ST.t[0]), ST.t[1] = MA(tn, ST.t[0] - ST.t[1], ST.t[1]);
        v = o[K_LV] * MA(o[K_DRY], x, ST.t[1]);
        buf[2 * i] = buf[2 * i + 1] = v;
        for (int k = 0; k < NS; k++)
            o[k] += d[k];
    }
}
