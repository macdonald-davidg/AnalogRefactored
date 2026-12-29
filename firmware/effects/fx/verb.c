/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Reverbs of the RVB slot, one source for three effects (-D PLATE, HALL, SHIMMER). Our own design, not a copy of a product's algorithm.
 *
 * predelay -> input spreading -> eight delay lines in a loop with a Hadamard matrix; each line has a slow wander, a low-pass and a bass shelf that set how
 * long each part of the range rings, and an all-pass that makes the echoes denser on every pass.
 *   PLATE: the spreading is a chain of first-order all-passes whose delay falls as 1 / sqrt(f), as bending waves in a steel sheet travel: highs first, lows after.
 *   HALL: four rooms (line lengths, first reflections); SHIMMER: the loop is fed again through a pitch shifter.
 *   HOLD: the loop can be closed without loss, so that a chord stands for ever; TREM: a tremolo on the reverb or on everything; WORN: what comes out goes through an
 *   old recorder: wow, flutter, drive, a coarse converter, dust.
 * Decay is the time to -60 dB at 500 Hz: each line's gain is 10^(-3 length / Decay).
 */
#include "../sdk/fx.h"
#ifdef PLATE
enum { P_MIX, P_DECAY, P_PRE, P_TREBLE, P_BASS, P_DISP, P_SIZE, P_MOD, P_LOCUT, P_HICUT, P_WIDTH, P_TRAIL, NK };
#elif defined HALL
enum { P_MIX, P_TYPE, P_DECAY, P_PRE, P_SIZE, P_TREBLE, P_BASS, P_DIFF, P_EARLY, P_MOD, P_LOCUT, P_HICUT, P_WIDTH, P_TRAIL, NK };
#elif defined HOLD
enum { P_MIX, P_DECAY, P_HOLD, P_LAYER, P_SWELL, P_MOTION, P_SIZE, P_TREBLE, P_BASS, P_MOD, P_LOCUT, P_HICUT, P_WIDTH, P_TRAIL, NK };
#define PRE_ 10.0f
#elif defined TREM
enum { P_MIX, P_DECAY, P_PRE, P_SIZE, P_TREBLE, P_BASS, P_RATE, P_DEPTH, P_WAVE, P_ALL, P_LOCUT, P_WIDTH, P_SYNC, P_TRAIL, NK };
#define HICUT_ 9000.0f
#define MOD_ 0.2f
#elif defined WORN
enum { P_MIX, P_DECAY, P_PRE, P_SIZE, P_TREBLE, P_WOW, P_FLUT, P_GRAIN, P_DRIVE, P_DUST, P_LOCUT, P_HICUT, P_WIDTH, P_TRAIL, NK };
#define BASS_ 1.0f
#define MOD_ 0.15f
#else
enum { P_MIX, P_DECAY, P_SHIM, P_PITCH, P_PRE, P_SIZE, P_TREBLE, P_BASS, P_SWELL, P_MOD, P_LOCUT, P_HICUT, P_WIDTH, P_TRAIL, NK };
#endif
#ifdef TREM
#define BEAT , const uint32_t *beat
#else
#define BEAT
#endif
#ifndef PRE_
#define PRE_ clampf(params[P_PRE], 0.0f, 170.0f)
#endif
#ifndef HICUT_
#define HICUT_ clampf(p[P_HICUT], 1000.0f, 16000.0f)
#endif
#ifndef MOD_
#define MOD_ k01(params[P_MOD])
#endif
#ifndef BASS_
#define BASS_ clampf(p[P_BASS], 25.0f, 200.0f) * 0.01f
#endif
#define NL 8
#ifndef LEVEL
#define LEVEL 0.42f
#endif
#define LL 8192
#define AL 1024
#define PD 8192
#define MAXS 60
#define SH 8192

/* Where things lie decides as much as the arithmetic: the processor's cache has 256 places with room for four lines of 32 bytes each, and an address picks its place by its lower 13 bits. All rings turn together, so rows a power of two apart
 * would all want the same four; STEP moves each row on by a block of sound and a little. The many short rings lie in the chip's own memory, only the long ones in the SDRAM */
#define STEP 72
static float T[NL][N + 8];
#define DN 512
static SLOW struct { float line[NL][LL + STEP]
#if defined SHIMMER || defined WORN
    , gran[SH + STEP]
#endif
#ifdef WORN
    , gran2[SH]
#endif
    ; } BIG;                                                        /* gran: the pitch shifter's line */
static struct { float dif[NL][DN + STEP], ap[NL][AL + STEP], pre[2][PD + STEP]; } QUICK;
#define line BIG.line
#define dif QUICK.dif
#define ap QUICK.ap
#define pre QUICK.pre
#define gran BIG.gran
#define LONGN (sizeof(BIG) / 4)
#define BIGN (LONGN + sizeof(QUICK) / 4)
static struct { float lp[NL], ls[NL], cut[4], hc[4], x1, y[MAXS + 1], env, sl[2], len[NL], g[NL], norm, wet, dry, feed, wid, pdl, ear, dc[2]; } ST;
static struct { float p[NK], g[NL], lpc[NL], bass[NL], a[MAXS], want[NL], lsc, lo, hi, norm, df, ga; int ns, nap[NL], ndf[NL]; } K;
static struct { uint32_t w, seed, ph[2], clean; int off; float gp; } S;
static struct { float l[N], r[N], m[N / 2]; } W;
#if defined HOLD || defined TREM || defined WORN
static struct { float a[8], b[8], lay, over; uint32_t ph[3], seed, hold; int set; } X;
static void extra(void) { zero((float *)(void *)&X, sizeof(X) / 4), X.seed = 77; }
#endif

/* line lengths in ms; mutually far from simple ratios */
#ifdef HALL
#define NT 5
static const float ms[NT][NL] = { { 12.1f, 14.9f, 17.3f, 19.7f, 23.1f, 26.3f, 29.9f, 33.7f }, { 21.7f, 25.3f, 28.9f, 33.1f, 37.9f, 42.1f, 46.7f, 52.3f }, { 38.3f, 44.9f, 51.7f, 58.3f, 66.1f, 73.7f, 82.3f, 91.1f }, { 53.9f, 61.3f, 69.7f, 78.1f, 87.7f, 96.7f, 107.9f, 118.3f }, { 29.3f, 34.7f, 41.1f, 47.3f, 54.7f, 61.9f, 70.3f, 79.9f } };
/* first reflections, ms and gain, left and right */
static const float er[NT][6][3] = {
    { { 3.1f, 0.8f, 0.3f }, { 5.7f, 0.3f, 0.7f }, { 8.9f, 0.6f, -0.2f }, { 12.7f, -0.2f, 0.5f }, { 16.3f, 0.4f, 0.2f }, { 21.1f, 0.2f, 0.4f } },
    { { 5.3f, 0.7f, 0.2f }, { 9.1f, 0.2f, 0.7f }, { 13.9f, 0.6f, 0.3f }, { 19.7f, 0.3f, -0.5f }, { 27.1f, -0.4f, 0.2f }, { 35.9f, 0.2f, 0.4f } },
    { { 11.3f, 0.6f, 0.2f }, { 19.1f, 0.2f, 0.6f }, { 28.7f, 0.5f, 0.2f }, { 39.1f, 0.2f, 0.5f }, { 53.3f, 0.4f, -0.2f }, { 69.7f, -0.2f, 0.4f } },
    { { 17.9f, 0.5f, 0.2f }, { 31.3f, 0.2f, 0.5f }, { 47.9f, 0.4f, 0.2f }, { 67.1f, 0.2f, 0.4f }, { 89.3f, 0.3f, 0.2f }, { 113.0f, 0.2f, 0.3f } },
    { { 7.9f, 0.0f, 0.0f }, { 11.0f, 0.0f, 0.0f }, { 13.0f, 0.0f, 0.0f }, { 17.0f, 0.0f, 0.0f }, { 19.0f, 0.0f, 0.0f }, { 23.0f, 0.0f, 0.0f } } };
static const float shine[NT] = { 0.8f, 0.9f, 1.0f, 0.9f, 1.4f };
#elif defined PLATE
static const float ms[1][NL] = { { 17.9f, 22.3f, 27.1f, 31.9f, 37.3f, 43.1f, 49.9f, 57.1f } };
#else
static const float ms[1][NL] = { { 47.3f, 54.1f, 61.7f, 69.7f, 78.3f, 87.1f, 96.1f, 106.3f } };
#endif
static const float aps[NL] = { 7.3f, 9.1f, 10.7f, 11.9f, 13.3f, 14.9f, 16.7f, 18.7f }, dfs[NL] = { 2.3f, 3.1f, 4.7f, 7.9f, 2.7f, 3.7f, 5.3f, 8.7f };

static void wipe(uint32_t some)                                     /* clears the next `some` samples of memory; S.clean = how far it got */
{
    uint32_t k = BIGN - S.clean < some ? BIGN - S.clean : some;
    if (S.clean < LONGN) {
        uint32_t m = LONGN - S.clean < k ? LONGN - S.clean : k;
        zero((float *)(void *)&BIG + S.clean, m);
        S.clean += m, k -= m;
    }
    zero((float *)(void *)&QUICK + (S.clean - LONGN), k);
    S.clean += k;
}
static void still(void)
{
    zero((float *)(void *)&ST, offsetof(__typeof__(ST), len) / 4);
    ST.dc[0] = ST.dc[1] = 0.0f;
    S.clean = 0;
}

/* pole of a one-pole low-pass (unity at 0 Hz) whose power gain at the frequency with cosine c is m^2 (m <= 1) */
static float pole(float m, float c)
{
    float q = m * m, k = 1.0f - q, h = 1.0f - q * c;
    return k > 1e-6f ? (h - fsqrt(h * h - k * k)) / k : 0.0f;
}

static void design(const float *p, int full)
{
    int d = full;
    for (int i = 0; i < NK; i++) {
        d |= dsp_bits(p[i]) != dsp_bits(K.p[i]);
        K.p[i] = p[i];
    }
    if (!d)
        return;
#ifdef HALL
    int ty = (int)(clampf(p[P_TYPE], 0.0f, NT - 1) + 0.5f);
    float dg = 0.72f * k01(p[P_DIFF]);
#else
    int ty = 0;
    float dg = 0.62f;
#endif
    float t60 = clampf(p[P_DECAY], 200.0f, 30000.0f) * 0.001f, size = clampf(p[P_SIZE], 50.0f, 150.0f) * 0.01f, tr = clampf(p[P_TREBLE], 10.0f, 100.0f) * 0.01f, ba = BASS_, s, c, sum = 0.0f, pw = 0.0f;
    dsp_sincos(2.0f * DSP_PI * 5000.0f / FS, &s, &c);
    K.lsc = hz_pole(200.0f);
    for (int i = 0; i < NL; i++) {
        K.want[i] = ms[ty][i] * size * (FS * 0.001f);
        K.nap[i] = (int)(aps[i] * size * (FS * 0.001f));
        K.ndf[i] = (int)(dfs[i] * (FS * 0.001f));
        float trip = K.want[i] + (float)K.nap[i], e = -9.96578428f * trip / (FS * t60);
        K.g[i] = dsp_exp2(e);
        K.lpc[i] = 1.0f - pole(dsp_exp2(e * (1.0f / tr - 1.0f)), c);
        K.bass[i] = dsp_exp2(e * (1.0f / ba - 1.0f)) - 1.0f;
        sum += 1.0f - K.g[i] * K.g[i], pw += K.g[i] * K.g[i];
    }
    K.norm = LEVEL * clampf(fsqrt(sum / (pw + 1e-9f)), 0.0f, 3.0f);                                 /* same loudness for every Decay */
    K.df = dg;
    K.ga = 0.5f;
    K.lo = hz_pole(clampf(p[P_LOCUT], 20.0f, 1000.0f));
    K.hi = hz_pole(HICUT_);
#ifdef HOLD
    if (p[P_HOLD] >= 0.5f)                                          /* closed: nothing is taken away any more */
        for (int i = 0; i < NL; i++)
            K.g[i] = K.lpc[i] = 1.0f, K.bass[i] = 0.0f, K.want[i] = (float)(int)K.want[i];
#endif
#ifdef PLATE
    K.ns = (int)(0.34f * clampf(p[P_DISP], 0.0f, 150.0f) + 0.5f);  /* 34 sections = half a metre of 0.5 mm steel */
    for (int k = 0; k < K.ns; k++) {
        float w = 1.2f * dsp_exp2(1.8f * flog2(((float)k + 0.5f) / (float)K.ns)), t;
        dsp_sincos(0.5f * w, &s, &c);
        t = s / c;
        K.a[k] = (1.0f - t) / (1.0f + t);
    }
#endif
}

static __attribute__((noinline)) void allpass(float *l, uint32_t size, int n, float g, float *restrict x)      /* one block through a Schroeder all-pass, n >= N */
{
    uint32_t w = S.w & (size - 1), q = (w - (uint32_t)n) & (size - 1);
    for (int i = 0; i < N;) {                                       /* in pieces without a turn of the ring in them */
        uint32_t k = size - (w > q ? w : q), m = (uint32_t)(N - i) < k ? (uint32_t)(N - i) : k, j = m;
        const float *restrict a = l + q;
        float *restrict b = l + w, *restrict y = x + i;
        for (; j >= 4; j -= 4, a += 4, b += 4, y += 4) {            /* four side by side, so that none waits for another */
            float o0 = a[0], o1 = a[1], o2 = a[2], o3 = a[3], v0 = y[0] + g * o0, v1 = y[1] + g * o1, v2 = y[2] + g * o2, v3 = y[3] + g * o3;
            b[0] = v0, b[1] = v1, b[2] = v2, b[3] = v3;
            y[0] = o0 - g * v0, y[1] = o1 - g * v1, y[2] = o2 - g * v2, y[3] = o3 - g * v3;
        }
        for (; j; j--) {
            float o = *a++, v = *y + g * o;
            *b++ = v, *y++ = o - g * v;
        }
        i += (int)m, w = (w + m) & (size - 1), q = (q + m) & (size - 1);
    }
}
#ifdef HALL
static __attribute__((noinline)) void mix(float *restrict y, const float *restrict x, float g, int n)          /* y += g x */
{
    for (; n >= 4; n -= 4, x += 4, y += 4) {
        float a = MA(g, x[0], y[0]), b = MA(g, x[1], y[1]), c = MA(g, x[2], y[2]), d = MA(g, x[3], y[3]);
        y[0] = a, y[1] = b, y[2] = c, y[3] = d;
    }
    for (; n > 0; n--, x++, y++)
        *y = MA(g, *x, *y);
}
#endif
/* what one trip takes away: x -> low-pass a, bass shelf b of it -> g (bs b + a); two lines at once, as each value waits for the one before it. p: a, b, c, g, dg, bs of a line */
typedef struct { float a, b, c, g, dg, bs; } trip_t;
static __attribute__((noinline)) void loss(trip_t *restrict p, trip_t *restrict q, float lsc, float *restrict x, float *restrict y)
{
    float a = p->a, b = p->b, c = p->c, g = p->g, d = q->a, e = q->b, f = q->c, h = q->g, k = 1.0f - lsc, c1 = 1.0f - c, f1 = 1.0f - f;
    if (p->dg == 0.0f && q->dg == 0.0f) {
        float gb = g * p->bs, hb = h * q->bs;
        for (int i = 0; i < N; i++) {
            a = MA(c1, a, c * x[i]), d = MA(f1, d, f * y[i]);
            b = MA(k, b, lsc * a), e = MA(k, e, lsc * d);
            x[i] = MA(gb, b, g * a), y[i] = MA(hb, e, h * d);
        }
    } else {
        float dg = p->dg, dh = q->dg, bs = p->bs, es = q->bs;
        for (int i = 0; i < N; i++) {
            a = MA(c1, a, c * x[i]), d = MA(f1, d, f * y[i]);
            b = MA(k, b, lsc * a), e = MA(k, e, lsc * d);
            x[i] = MA(bs, b, a) * g, y[i] = MA(es, e, d) * h;
            g += dg, h += dh;
        }
        p->g = g, q->g = h;
    }
    p->a = a, p->b = b, q->a = d, q->b = e;
}

#ifdef PLATE
/* first-order all-passes in a row: y = x1 + a (y1 - x). Four at a time, each a sample behind the one before it, so that in a step none waits for another: what one takes in is what the one before it gave out a step ago */
static void spread(float *restrict x)
{
    float u0 = ST.x1, last = x[N - 1];                              /* the last input of a section is the last output of the one before it */
    int k = 0;
    for (; k + 4 <= K.ns; k += 4) {
        const float a0 = K.a[k], a1 = K.a[k + 1], a2 = K.a[k + 2], a3 = K.a[k + 3];
        float *restrict y = ST.y + k, y0 = y[0], y1 = y[1], y2 = y[2], y3 = y[3], u1 = y0, u2 = y1, u3 = y2, p, q, t;
        const float next = y3;
        p = x[0], q = MA(a0, y0 - p, u0), u0 = p, y0 = q;           /* the first three start one after the other */
        p = x[1], q = MA(a0, y0 - p, u0), t = MA(a1, y1 - y0, u1), u0 = p, u1 = y0, y0 = q, y1 = t;
        p = x[2], q = MA(a0, y0 - p, u0), t = MA(a1, y1 - y0, u1);
        float r = MA(a2, y2 - y1, u2);
        u0 = p, u1 = y0, u2 = y1, y0 = q, y1 = t, y2 = r;
        for (int i = 3; i < N; i++) {
            p = x[i];
            float n0 = MA(a0, y0 - p, u0), n1 = MA(a1, y1 - y0, u1), n2 = MA(a2, y2 - y1, u2), n3 = MA(a3, y3 - y2, u3);
            u0 = p, u1 = y0, u2 = y1, u3 = y2, y0 = n0, y1 = n1, y2 = n2, y3 = n3;
            x[i - 3] = n3;
        }
        y[0] = y0;
        t = MA(a1, y1 - y0, u1), r = MA(a2, y2 - y1, u2), q = MA(a3, y3 - y2, u3);
        u2 = y1, u3 = y2, y1 = t, y2 = r, y3 = q, x[N - 3] = q, y[1] = y1;
        r = MA(a2, y2 - y1, u2), q = MA(a3, y3 - y2, u3);
        u3 = y2, y2 = r, y3 = q, x[N - 2] = q, y[2] = y2;
        y3 = MA(a3, y3 - y2, u3), x[N - 1] = y3, y[3] = y3;
        u0 = next;
    }
    for (; k < K.ns; k++) {
        float a = K.a[k], y1 = ST.y[k], x1 = u0;
        u0 = y1;
        for (int i = 0; i < N; i++) {
            float p = x[i];
            y1 = MA(a, y1 - p, x1), x1 = p, x[i] = y1;
        }
        ST.y[k] = y1;
    }
    ST.x1 = last;
    for (k = K.ns; k < MAXS; k++)
        ST.y[k] = 0.0f;
}
#endif

#ifdef SHIMMER
/* two read points half a grain apart, each faded in and out; x: what goes in, replaced by the shifted sound */
static void shift(float *restrict x, float ratio)
{
    const float win = 7000.0f;
    float ph = S.gp, step = (1.0f - ratio) / win;
    uint32_t w = S.w;
    for (int i = 0; i < N; i++, w++) {
        gran[w & (SH - 1)] = x[i];
        ph += step;
        ph -= ph >= 1.0f ? 1.0f : ph < 0.0f ? -1.0f : 0.0f;
        float q = ph >= 0.5f ? ph - 0.5f : ph + 0.5f, a = 2.0f * (ph < 0.5f ? ph : 1.0f - ph);
        a = a * a * (3.0f - 2.0f * a);
        x[i] = MA(a, tap(gran, SH - 1, w, 4.0f + win * ph), (1.0f - a) * tap(gran, SH - 1, w, 4.0f + win * q));
    }
    S.gp = ph;
}
#endif

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    S.w = 0, S.seed = 1, S.ph[0] = 0, S.ph[1] = 0x40000000u, S.gp = 0.0f;
    design(params, 1);
    for (int i = 0; i < NL; i++)
        ST.len[i] = K.want[i], ST.g[i] = K.g[i];
    ST.norm = K.norm;
    still();
    wipe(BIGN);
    S.off = 0;
    float m = k01(params[P_MIX]);
    ST.dry = m < 0.5f ? 1.0f : 2.0f - 2.0f * m, ST.wet = m < 0.5f ? 2.0f * m : 1.0f;
    ST.wid = k01(params[P_WIDTH]);
    ST.pdl = PRE_ * (FS * 0.001f);
    ST.feed = ST.ear = 0.0f;
#if defined HOLD || defined TREM || defined WORN
    extra();
#endif
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable BEAT)
{
    (void)key;
    int on = *enable != 0;
    if (n != N)
        return;
    if (!on && params[P_TRAIL] < 0.5f) {
        if (!S.off)
            still(), S.off = 1;
        wipe(6000);                                                 /* a slice per block, so that switching off does not cost a peak */
        ST.feed = 0.0f;
        return;
    }
    if (S.off)
        wipe(BIGN), S.off = 0;
    design(params, 0);
#if defined HOLD || defined TREM || defined WORN
    if (!sane(X.a, 16, 1e6f))
        extra();
#endif
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e6f)) {
        ctl(params, 0);
    }
    float *restrict l = W.l, *restrict r = W.r;
    uint32_t w = S.w;
    float feed = ST.feed, df = ((on ? 1.0f : 0.0f) - feed) * (0.25f / N);
    float want = PRE_ * (FS * 0.001f), pd = ST.pdl, dp = want - pd;
    if (dp < 0.01f && dp > -0.01f)
        pd = want, dp = 0.0f;                                       /* there: from here on the same weights for all samples */
    dp = clampf(dp * 0.02f, -24.0f, 24.0f) * (1.0f / N);
#ifdef HALL
    int ty = (int)(clampf(params[P_TYPE], 0.0f, NT - 1) + 0.5f);
    float ear = ST.ear, dear = (0.8f * k01(params[P_EARLY]) - ear) * (0.25f / N), sz = clampf(params[P_SIZE], 50.0f, 150.0f) * 0.01f * (FS * 0.001f);
    static float E[2][N];
#endif
    {
        float *restrict a = &pre[0][w & (PD - 1)], *restrict b = &pre[1][w & (PD - 1)];          /* every ring is a whole number of blocks long */
        for (int i = 0; i < N; i++) {
            a[i] = clampf(buf[2 * i], -8.0f, 8.0f) * feed;
            b[i] = clampf(buf[2 * i + 1], -8.0f, 8.0f) * feed;
            feed += df;
        }
    }
    taps(pre[0], PD - 1, w, pd + 2.0f, dp, l, N);
    pd = taps(pre[1], PD - 1, w, pd + 2.0f, dp, r, N) - 2.0f;
    ST.pdl = pd;
    ST.feed = feed;
#ifdef HALL
    for (int i = 0; i < N; i++)
        E[0][i] = E[1][i] = 0.0f;
    for (int j = 0; j < 6; j++) {
        uint32_t k = w - (uint32_t)clampf(er[ty][j][0] * sz + pd, 0.0f, PD - N - 2);
        float a = er[ty][j][1], b = er[ty][j][2];
        for (int i = 0; i < N;) {                                   /* as in allpass */
            k &= PD - 1;
            int m = N - i < (int)(PD - k) ? N - i : (int)(PD - k);
            const float *restrict p = &pre[0][k];
            k += (uint32_t)m;
            mix(E[0] + i, p, a, m), mix(E[1] + i, p + PD + STEP, b, m);
            i += m;
        }
    }
#endif
#ifdef HOLD
    int hold = params[P_HOLD] >= 0.5f;
    float lay = X.lay, dl_ = ((hold ? k01(params[P_LAYER]) : 1.0f) - lay) * (0.1f / N);
    if (!X.set)
        lay = hold ? k01(params[P_LAYER]) : 1.0f, dl_ = 0.0f, X.set = 1;
    for (int i = 0; i < N; i++)
        l[i] *= lay, r[i] *= lay, lay += dl_;
    X.lay = lay;
#endif
#if defined SHIMMER || defined HOLD
    /* Swell: the way into the reverb opens slowly behind an attack */
    float swell = k01(params[P_SWELL]), peak = 0.0f, up = sec_pole(0.02f + 1.5f * swell * swell, N / FS);
    for (int i = 0; i < N; i++) {
        float a = l[i] + r[i];
        a = a < 0.0f ? -a : a;
        peak = a > peak ? a : peak;
    }
    float tgt = peak > 0.004f ? 1.0f : 0.0f, e0 = ST.env, e1 = MA(tgt > e0 ? up : 0.03f, tgt - e0, e0);
    ST.env = e1;
    for (int i = 0; i < N; i++) {
        float e = MA((float)i * (1.0f / N), e1 - e0, e0), a = swell > 0.0f ? e * e : 1.0f;
        l[i] *= a, r[i] *= a;
    }
#endif
#ifdef SHIMMER
    for (int i = 0; i < N; i++)
        T[0][i] = ST.sl[0];
#endif
#ifdef PLATE
    for (int i = 0; i < N; i++)                                     /* one driver in the middle of the sheet */
        l[i] = 0.5f * (l[i] + r[i]);
    spread(l);
    for (int i = 0; i < N; i++)
        r[i] = l[i];
#else
    for (int j = 0; j < 4; j++) {
        allpass(dif[j], DN, K.ndf[j], K.df, l);
        allpass(dif[j + 4], DN, K.ndf[j + 4], K.df, r);
    }
#endif
    /* the lines, read with a slow wander */
    float mod = MOD_ * 9.0f;
#ifdef HOLD
    mod = hold ? 0.0f : mod;
#endif
    S.ph[0] += turns(0.31f, N / FS), S.ph[1] += turns(0.47f, N / FS);
    float wob[4] = { wave(S.ph[0]), wave(S.ph[0] + 0x40000000u), wave(S.ph[1]), wave(S.ph[1] + 0x40000000u) };
    trip_t L[2];
    for (int j = 0; j < NL; j++) {
        float *restrict t = T[j];
        const float *restrict q = line[j];
        float len = ST.len[j], to = K.want[j] + mod * wob[j & 3] * (j & 4 ? -1.0f : 1.0f), d = (clampf(to, 200.0f, LL - 80.0f) - len), dl = clampf(d * 0.1f, -2.0f, 2.0f) * (1.0f / N);
#ifdef HOLD
        if (hold && d < 0.02f && d > -0.02f)                       /* whole samples: read without loss */
            len = to, dl = 0.0f;
#endif
        ST.len[j] = taps(q, LL - 1, w, len, dl, t, N);
        float e = K.g[j] - ST.g[j], small = 1e-6f;
        if (e < small && e > -small)
            ST.g[j] = K.g[j], e = 0.0f;
        L[j & 1] = (trip_t){ ST.lp[j], ST.ls[j], K.lpc[j], ST.g[j], e * (0.2f / N), K.bass[j] };
        if (j & 1) {
            loss(&L[0], &L[1], K.lsc, T[j - 1], t);
            for (int k = 0; k < 2; k++)
                ST.lp[j - 1 + k] = L[k].a, ST.ls[j - 1 + k] = L[k].b, ST.g[j - 1 + k] = L[k].g, allpass(ap[j - 1 + k], AL, K.nap[j - 1 + k], K.ga, T[j - 1 + k]);
        }
    }
#ifdef SHIMMER
    {
        static float G[N];
        float semi = clampf(params[P_PITCH], -12.0f, 24.0f), am = 0.9f * k01(params[P_SHIM]) * K.g[4];
        for (int i = 0; i < N; i++) {                               /* what comes back is limited, so that it cannot grow */
            float x = 0.35f * (T[0][i] + T[3][i] + T[5][i] - T[6][i]);
            G[i] = x;
        }
        shift(G, dsp_exp2(semi * (1.0f / 12.0f)));
        for (int i = 0; i < N; i++) {
            float x = am * 2.0f * ftanh(0.5f * G[i]);
            l[i] += x, r[i] -= x;
        }
    }
#endif
#ifdef HOLD
    float top = 0.0f;                                               /* new notes over a full loop push the old ones down a little */
    for (int i = 0; i < N; i += 4) {
        float a = T[0][i] * T[0][i] + T[3][i] * T[3][i] + T[6][i] * T[6][i];
        top = a > top ? a : top;
    }
    if (hold && top > 1.5f)
        for (int j = 0; j < NL; j++)
            for (int i = 0; i < N; i++)
                T[j][i] *= 0.985f;
#endif
    float wid = ST.wid, dw = (k01(params[P_WIDTH]) - wid) * (0.25f / N), mix = k01(params[P_MIX]);
    float wet = ST.wet, dwet = ((mix < 0.5f ? 2.0f * mix : 1.0f) - wet) * (0.25f / N), dry = ST.dry, dd = ((!on ? 1.0f : mix < 0.5f ? 1.0f : 2.0f - 2.0f * mix) - dry) * (0.25f / N);
    float c0 = ST.cut[0], c1 = ST.cut[1], h0 = ST.hc[0], h1 = ST.hc[1], h2 = ST.hc[2], h3 = ST.hc[3], lo = K.lo, hi = K.hi, norm = ST.norm, dn = (K.norm - norm) * (0.2f / N);
    for (int i = 0; i < N; i++) {
        float a0 = T[0][i], a1 = T[1][i], a2 = T[2][i], a3 = T[3][i], a4 = T[4][i], a5 = T[5][i], a6 = T[6][i], a7 = T[7][i];
        float L = a0 - a2 + a4 - a6 + 0.5f * (a1 + a7), R = a1 - a3 + a5 - a7 + 0.5f * (a0 + a6);
        float b0 = a0 + a4, b1 = a1 + a5, b2 = a2 + a6, b3 = a3 + a7, b4 = a0 - a4, b5 = a1 - a5, b6 = a2 - a6, b7 = a3 - a7;
        a0 = b0 + b2, a1 = b1 + b3, a2 = b0 - b2, a3 = b1 - b3, a4 = b4 + b6, a5 = b5 + b7, a6 = b4 - b6, a7 = b5 - b7;
        const float h = 0.35355339f;
        float x = l[i], y = r[i];
        T[0][i] = MA(h, a0 + a1, x), T[1][i] = MA(h, a0 - a1, y), T[2][i] = MA(h, a2 + a3, -x), T[3][i] = MA(h, a2 - a3, -y);
        T[4][i] = MA(h, a4 + a5, y), T[5][i] = MA(h, a4 - a5, x), T[6][i] = MA(h, a6 + a7, -y), T[7][i] = MA(h, a6 - a7, -x);
        l[i] = L * norm, r[i] = R * norm;
        norm += dn;
    }
    for (int j = 0; j < NL; j++) {
        const float *restrict a = T[j];
        float *restrict b = &line[j][w & (LL - 1)];
        for (int i = 0; i < N; i += 4) {
            float x = a[i], y = a[i + 1], z = a[i + 2], v = a[i + 3];
            b[i] = x, b[i + 1] = y, b[i + 2] = z, b[i + 3] = v;
        }
    }
#ifdef HOLD
    {                                                               /* Motion: two slow swells, left and right apart; behind the loop, so that nothing is lost in it */
        X.ph[0] += turns(0.13f, N / FS), X.ph[1] += turns(0.21f, N / FS);
        float m = 0.45f * k01(params[P_MOTION]);
        for (int s = 0; s < 2; s++) {
            float *restrict o = s ? r : l, g1 = 1.0f + m * (0.6f * wave(X.ph[0] + (s ? 0x80000000u : 0u)) + 0.4f * wave(X.ph[1] + (s ? 0x60000000u : 0u))), g = X.a[s] == 0.0f ? g1 : X.a[s], dg = (g1 - g) * (1.0f / N);
            X.a[s] = g1;
            for (int i = 0; i < N; i++)
                o[i] *= g, g += dg;
        }
    }
#elif defined TREM
    {
        int kind = (int)(clampf(params[P_WAVE], 0.0f, 2.0f) + 0.5f), all = params[P_ALL] >= 0.5f;
        float hz = rate_hz(params[P_RATE], params[P_SYNC] >= 0.5f, *beat, 0.1f, 20.0f), depth = k01(params[P_DEPTH]), c = hz_pole(700.0f);
        X.ph[0] += turns(hz, N / FS);
        float u = wave(X.ph[0]);
        u = kind == 1 ? 1.02f * ftanh(4.0f * u) : u;
        float want[3] = { 1.0f - depth * 0.5f * (1.0f + u), kind == 2 ? 1.0f - depth * 0.5f * (1.0f - u) : 1.0f - depth * 0.5f * (1.0f + u), all ? 1.0f : 0.0f }, g[3], d[3];
        for (int k = 0; k < 3; k++) {
            want[k] = clampf(want[k], 0.0f, 1.0f);
            g[k] = X.set ? X.a[k] : want[k], X.a[k] = MA(k == 2 ? 0.2f : 0.7f, want[k] - g[k], g[k]), d[k] = (X.a[k] - g[k]) * (1.0f / N);
        }
        X.set = 1;
        for (int s = 0; s < 4; s++) {                               /* the reverb, and with All the guitar as well */
            if (s > 1 && X.a[2] < 1e-4f && g[2] < 1e-4f)
                break;
            float z = X.b[s], a = g[0], b = g[1], w1 = g[2], *restrict o = s ? r : l;
            for (int i = 0; i < N; i++) {
                float x = s > 1 ? buf[2 * i + s - 2] : o[i], y;
                z = MA(c, clampf(x, -8.0f, 8.0f) - z, z);
                y = MA(a, z, b * (x - z));
                if (s > 1)
                    buf[2 * i + s - 2] = MA(on ? w1 : 0.0f, y - x, x);
                else
                    o[i] = y;
                a += d[0], b += d[1], w1 += d[2];
            }
            X.b[s] = z;
        }
    }
#elif defined WORN
    {
        X.ph[0] += turns(0.55f, N / FS), X.ph[1] += turns(6.7f, N / FS);
        X.a[0] += 0.008f * (noise(&X.seed) - X.a[0]), X.a[5] += 0.02f * (X.a[0] - X.a[5]), X.a[1] += 0.25f * (noise(&X.seed) - X.a[1]);
        float wow = k01(params[P_WOW]), fl = k01(params[P_FLUT]), place = 900.0f + wow * (330.0f * wave(X.ph[0]) + 2500.0f * X.a[5]) + fl * (11.0f * wave(X.ph[1]) + 3.0f * X.a[1]);
        place = clampf(place, 80.0f, 4000.0f);
        float p0 = X.set ? X.a[2] : place, p1 = p0 + clampf(place - p0, -3.0f, 3.0f), gr = k01(params[P_GRAIN]), dg = db2lin(0.3f * clampf(params[P_DRIVE], 0.0f, 100.0f)), g0 = X.set ? X.a[3] : dg, g1 = MA(0.2f, dg - g0, g0), dust = k01(params[P_DUST]);
        X.a[2] = p1, X.a[3] = g1, X.set = 1;
        int every = 1 + (int)(7.0f * gr);
        float lv = dsp_exp2(15.0f - 9.0f * gr), iv = 1.0f / lv, aa = every > 1 ? hz_pole(0.4f * FS / (float)every) : 1.0f, ck = X.a[4];
        dust *= dust;
        aa = aa > 1.0f ? 1.0f : aa;
        for (int s = 0; s < 2; s++) {
            float *restrict o = s ? r : l, *restrict q = s ? BIG.gran2 : gran, t[N], z0 = X.b[4 * s], z1 = X.b[4 * s + 1], held = X.b[4 * s + 2], g = g0, d = (g1 - g0) * (1.0f / N);
            for (int i = 0; i < N; i++)
                q[(w + (uint32_t)i) & (SH - 1)] = clampf(o[i], -8.0f, 8.0f);
            taps(q, SH - 1, w, p0, (p1 - p0) * (1.0f / N), t, N);
            uint32_t cnt = X.hold;
            for (int i = 0; i < N; i++) {
                float x = 0.7f * ftanh(t[i] * g * 1.42857143f) * (1.0f / (0.3f + 0.7f * g));
                if (dust > 0.0f) {                                  /* hiss, and now and then a tick; the same one left and right */
                    if (!s) {
                        uint32_t k = X.seed = X.seed * 1664525u + 1013904223u;
                        if ((k >> 12) < 60u)
                            ck = noise(&X.seed);
                        W.m[i >> 1] = ck, ck *= 0.75f;
                    }
                    x += dust * (0.02f * noise(&X.seed) + 0.15f * W.m[i >> 1]);
                }
                z0 = MA(aa, x - z0, z0), z1 = MA(aa, z0 - z1, z1);
                if (++cnt >= (uint32_t)every) {
                    float v = z1 * lv;
                    cnt = 0, held = (float)(int32_t)(v + (v < 0.0f ? -0.5f : 0.5f)) * iv;
                }
                o[i] = held;
                g += d;
            }
            if (s)
                X.hold = cnt;
            X.b[4 * s] = z0, X.b[4 * s + 1] = z1, X.b[4 * s + 2] = held;
        }
        X.a[4] = ck;
    }
#endif
    /* low cut, then twice the high cut; two walks, as every step waits for the one before it */
    const float lk = 1.0f - lo, hk = 1.0f - hi;
    for (int i = 0; i < N; i++) {
        float L = l[i], R = r[i];
#ifdef HALL
        L = MA(ear, E[0][i], L * shine[ty]), R = MA(ear, E[1][i], R * shine[ty]);
        ear += dear;
#endif
        c0 = MA(lk, c0, lo * L), c1 = MA(lk, c1, lo * R);
        h0 = MA(hk, h0, hi * (L - c0)), h1 = MA(hk, h1, hi * (R - c1));
        l[i] = h0, r[i] = h1;
    }
    for (int i = 0; i < N; i++) {
        h2 = MA(hk, h2, hi * l[i]), h3 = MA(hk, h3, hi * r[i]);
        float m = (0.5f * wet) * (h2 + h3), s = (0.5f * wet) * (h2 - h3) * wid;
        buf[2 * i] = MA(dry, buf[2 * i], m + s);
        buf[2 * i + 1] = MA(dry, buf[2 * i + 1], m - s);
        wid += dw, wet += dwet, dry += dd;
    }
    ST.cut[0] = c0, ST.cut[1] = c1, ST.hc[0] = h0, ST.hc[1] = h1, ST.hc[2] = h2, ST.hc[3] = h3;
    ST.norm = norm, ST.wid = wid, ST.wet = wet, ST.dry = dry;
#ifdef HALL
    ST.ear = ear;
#endif
    S.w += N;
}
