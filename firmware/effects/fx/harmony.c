/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Harmonies that know the key (MOD slot). Our own design.
 * The note is found from the clean guitar at the pedal's input (key), so the effect may stand behind a distortion: normalised square difference at 5.5 kHz, a quarter of the work per
 * block, a new answer every 6 ms. The voices are read from a line at another speed and jump by the stretch of the wave that fits best, as in Pitch.
 *   HARM: two voices, each so many steps of the scale above or below the note played.
 *   MICRO: two copies a few cents up and down, each with its own delay, crossed over into left and right (the harmonizer trick of the studios).
 *   FEED: no voice at all: a tone that grows out of a held note, as when the amp's sound sets the string going again.
 *   ARP:  one voice that walks through a pattern in the scale, in time, with a gate. */
#include "../sdk/fx.h"
#ifdef HARM
enum { P_KEY, P_SCALE, P_I1, P_I2, P_L1, P_L2, P_DRY, P_FINE, P_GLIDE, P_SPREAD, P_TONE, P_LEVEL, NK };
#define NV 2
#elif defined(MICRO)
enum { P_C1, P_C2, P_T1, P_T2, P_FEED, P_WIDTH, P_TONE, P_DRY, P_WET, P_LEVEL, NK };
#define NV 2
#elif defined(FEED)
enum { P_HARM, P_RISE, P_AMOUNT, P_VIB, P_EDGE, P_HOLD, P_TONE, P_DRY, P_LEVEL, NK };
#define NV 1
#else
enum { P_KEY, P_SCALE, P_RATE, P_PATT, P_GATE, P_GLIDE, P_DRY, P_WET, P_SPREAD, P_TONE, P_LEVEL, P_SYNC, NK };
#define NV 1
#endif
#define DL 8192
#define QL (DL / 4)
#define DMIN 40.0f
#define SPAN 1200
#define SL 256                                                      /* the note finder's line at 5.5 kHz */
#define WIN 160
#define MAXLAG 74
typedef struct { float d, d2, fade, semi, gate; int wait; } voice_t;
static struct { float lp[6], z[2][2], par[6], tn, gate, peak; } ST;
static struct { float l[DL], q[QL], s[SL], x[WIN + MAXLAG + 2], nsdf[MAXLAG + 2]; } B;
static struct { uint32_t w, ph, seed; int clean, lag, note, cand, same, step; float e0; voice_t v[NV]; bq_t f[2]; } S;
#ifdef MICRO
#define ML 8192
SLOW static float LT[2][ML];
static float back_[2][N], tm_[2];
#endif
#ifdef FEED
static struct { float f, amp, age, env, lv, ph, dc; int note, still; } FB;
static float fine_;                                                 /* the note as it is, with its bend */
#endif
__attribute__((unused)) static const uint8_t scales[8][7] = { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 }, { 0, 2, 3, 5, 7, 8, 11 }, { 0, 2, 3, 5, 7, 9, 10 }, { 0, 1, 3, 5, 7, 8, 10 }, { 0, 2, 4, 6, 7, 9, 11 }, { 0, 2, 4, 5, 7, 9, 10 }, { 0, 1, 3, 5, 6, 8, 10 } };

static void wipe(void)
{
    zero(ST.lp, 6), zero(&ST.z[0][0], 4);
    zero(&B.l[0], sizeof(B) / 4);
    ST.gate = ST.peak = 0.0f;
    for (int k = 0; k < NV; k++)
        S.v[k].d = S.v[k].d2 = 700.0f, S.v[k].fade = 0.0f, S.v[k].wait = 0, S.v[k].gate = 0.0f;
    S.clean = 1, S.lag = 0, S.cand = S.same = 0;
#ifdef MICRO
    zero(&LT[0][0], 2 * ML), zero(&back_[0][0], 2 * N), zero(tm_, 2);
#endif
#ifdef FEED
    zero((float *)(void *)&FB, 7), FB.note = 0, FB.still = 0, fine_ = 57.0f;
#endif
}
/* half tones from the note played to the one so many steps of the scale away; a note outside the scale keeps its distance to the step below it */
__attribute__((unused)) static float shift(const float *p, int steps)
{
#if defined(MICRO) || defined(FEED)
    (void)p, (void)steps;
    return 0.0f;
#else
    const uint8_t *sc = scales[(int)(clampf(p[P_SCALE], 0.0f, 7.0f) + 0.5f)];
    int rel = S.note + 120 - (int)(clampf(p[P_KEY], 0.0f, 11.0f) + 0.5f), pc = rel % 12, g = 6;
    while (g > 0 && sc[g] > pc)
        g--;
    int to = g + steps + 70, r = 12 * (to / 7 - 10) + sc[to % 7] - sc[g];
    return (float)(r > 24 ? r - 12 : r < -24 ? r + 12 : r);
#endif
}
static void aim(const float *p, float *q)
{
    float lv = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
    q[0] = lv * k01(p[P_DRY]);
#if defined(MICRO)
    float a = lv * k01(p[P_WET]), wd = k01(p[P_WIDTH]);
    q[1] = q[4] = a, q[2] = q[3] = a * (1.0f - wd);
#elif defined(FEED)
    q[1] = q[2] = lv, q[3] = q[4] = 0.0f;
#else
    float sp = k01(p[P_SPREAD]);
#endif
#if defined(MICRO) || defined(FEED)
#elif defined(HARM)
    float a = lv * k01(p[P_L1]), b = lv * k01(p[P_L2]);             /* the first voice goes left, the second right */
    q[1] = a, q[2] = a * (1.0f - sp), q[3] = b * (1.0f - sp), q[4] = b;
#else
    float a = lv * k01(p[P_WET]);
    q[1] = a * (S.step & 1 ? 1.0f - sp : 1.0f), q[2] = a * (S.step & 1 ? 1.0f : 1.0f - sp), q[3] = q[4] = 0.0f;
#endif
    q[5] = 0.0f;
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    S.w = 0, S.ph = 0, S.step = 0, S.seed = 5, S.note = 57;
    wipe();
    aim(params, ST.par);
    ST.tn = 0.0f;
    for (int k = 0; k < NV; k++)
        S.v[k].semi = 0.0f;
    bq_low(&S.f[0], 1300.0f, 0.541f, FS), bq_low(&S.f[1], 1300.0f, 1.307f, FS);
}

/* best place for the other reader: the wave around delay `from` looks most like the wave around the answer, between lo and hi samples */
static __attribute__((noinline, unused)) float match(float from, float lo, float hi)
{
    enum { LEN = 72, MOST = SPAN / 4 + 8 };
    static float t[LEN], c[LEN + MOST];                             /* the wave now, and the stretch searched */
    uint32_t now = S.w / 4;
    int f = (int)(from * 0.25f), a = (int)(lo * 0.25f), m = (int)(hi * 0.25f) - a, best = 0;
    m = m > MOST - 1 ? MOST - 1 : m;
    float top = -1e9f, e = 1e-9f;
    for (int i = 0; i < LEN; i++)
        t[i] = B.q[(now - (uint32_t)(f + i)) & (QL - 1)];
    for (int i = 0; i < LEN + m; i++)
        c[i] = B.q[(now - (uint32_t)(a + i)) & (QL - 1)];
    for (int i = 0; i < LEN; i += 2)
        e = MA(c[i], c[i], e);
    for (int k = 0; k < m; k += 2) {                                /* every other place, every other sample; then its neighbours */
        float s = 0.0f;
        for (int i = 0; i < LEN; i += 6)
            s = MA(t[i], c[k + i], MA(t[i + 2], c[k + i + 2], MA(t[i + 4], c[k + i + 4], s)));
        float r = (s > 0.0f ? s * s : -s * s) / e;
        if (r > top)
            top = r, best = k;
        e += c[k + LEN] * c[k + LEN] - c[k] * c[k];
        e = e > 1e-9f ? e : 1e-9f;
    }
    best += a;
    /* to a fraction of a sample: compare at the full rate, three samples each way */
    int g = 4 * best;
    float t2 = -1e9f, val[17];
    int at = 0, base = (int)from;
    for (int k = 0; k < 17; k++) {
        float s = 0.0f, n2 = 1e-9f;
        for (int i = 0; i < 160; i += 4) {
            float u = B.l[(S.w - (uint32_t)(base + i)) & (DL - 1)], v = B.l[(S.w - (uint32_t)(g + k - 8 + i)) & (DL - 1)];
            s = MA(u, v, s), n2 = MA(v, v, n2);
        }
        val[k] = s > 0.0f ? s * s / n2 : -s * s / n2;
        if (val[k] > t2)
            t2 = val[k], at = k;
    }
    float fr = 0.0f;
    if (at > 0 && at < 16) {
        float c = val[at - 1] - 2.0f * val[at] + val[at + 1];
        fr = c < -1e-12f ? 0.5f * (val[at - 1] - val[at + 1]) / c : 0.0f;
    }
    return (float)(g + at - 8) + clampf(fr, -1.0f, 1.0f) + (from - (float)base);
}

/* a quarter of the search per block; at its end the note */
__attribute__((unused)) static void find(void)
{
    if (S.lag == 0) {
        uint32_t now = S.w / 8 - 1;                                 /* newest first */
        float e = 0.0f;
        for (int i = 0; i < WIN + MAXLAG + 2; i++)
            B.x[i] = B.s[(now - (uint32_t)i) & (SL - 1)];
        for (int i = 0; i < WIN; i++)
            e = MA(B.x[i], B.x[i], e);
        S.e0 = e, B.nsdf[0] = 1.0f, S.lag = 1;
    }
    int end = S.lag + 19 > MAXLAG ? MAXLAG : S.lag + 19;
    for (; S.lag <= end; S.lag++) {
        const float *restrict a = B.x, *restrict b = B.x + S.lag;
        float r = 0.0f, r2 = 0.0f, e = 1e-9f, e2 = 0.0f;
        for (int i = 0; i < WIN; i += 2) {
            r = MA(a[i], b[i], r), r2 = MA(a[i + 1], b[i + 1], r2);
            e = MA(b[i], b[i], e), e2 = MA(b[i + 1], b[i + 1], e2);
        }
        B.nsdf[S.lag] = 2.0f * (r + r2) / (S.e0 + e + e2);
    }
    if (S.lag <= MAXLAG)
        return;
    S.lag = 0;
    if (S.e0 < WIN * 1e-6f)                                         /* below about -60 dB: the last note stays */
        return;
    int i = 1;
    float top = 0.0f;
    while (i < MAXLAG && B.nsdf[i] > 0.0f)                          /* past the hill around zero */
        i++;
    int from = i;
    for (; i < MAXLAG; i++)
        if (B.nsdf[i] > top && B.nsdf[i] >= B.nsdf[i - 1] && B.nsdf[i] >= B.nsdf[i + 1])
            top = B.nsdf[i];
    if (top < 0.7f)
        return;
    for (i = from; i < MAXLAG; i++)
        if (B.nsdf[i] > 0.88f * top && B.nsdf[i] >= B.nsdf[i - 1] && B.nsdf[i] >= B.nsdf[i + 1])
            break;
    if (i < 3 || i >= MAXLAG)
        return;
    float a = B.nsdf[i - 1], b = B.nsdf[i], c = B.nsdf[i + 1], cv = a - 2.0f * b + c, per = (float)i + (cv < -1e-9f ? clampf(0.5f * (a - c) / cv, -1.0f, 1.0f) : 0.0f);
    float m = 69.0f + 12.0f * flog2(FS / 8.0f / 440.0f / per), off = m - (float)S.note;
#ifdef FEED
    fine_ = m;
#endif
    if (off < 0.65f && off > -0.65f) {                              /* bends within the note leave the interval alone */
        S.same = 0;
        return;
    }
    int n = (int)(m + 0.5f);
    S.same = n == S.cand ? S.same + 1 : 0, S.cand = n;
    if (S.same >= 1 || (top > 0.95f && S.same >= 0 && off > -11.5f && off < 11.5f))
        S.note = n, S.same = 0;
}

/* one voice at `to` half tones, added to nothing: y[N] */
__attribute__((unused)) static int speak(voice_t *v, float to, float glide, float *restrict y, int busy)
{
    float sm = v->semi;
    v->semi = to - sm < 0.004f && sm - to < 0.004f ? to : MA(glide, to - sm, sm);
    float r0 = dsp_exp2(sm * (1.0f / 12.0f)), r1 = dsp_exp2(v->semi * (1.0f / 12.0f)), dr = (r1 - r0) * (1.0f / N), dd = v->d, d2 = v->d2, fade = v->fade, next = dd + (1.0f - r1) * (2.0f * N);
    if (v->wait > 0)
        v->wait--;
    if (fade <= 0.0f && !busy) {
        float use = 400.0f * (r1 > r0 ? r1 - 1.0f : r0 - 1.0f);
        if (r1 > 1.0f && next < DMIN + use)
            d2 = match(dd, DMIN + 2.0f * use + 100.0f, DMIN + 2.0f * use + 100.0f + SPAN), fade = 1.0f, busy = 1;
        else if (r1 < 1.0f && next > (float)SPAN + 300.0f)
            d2 = match(dd, DMIN + 90.0f, DMIN + 90.0f + SPAN - 100.0f), fade = 1.0f, busy = 1;
        else if (r1 == 1.0f && r0 == 1.0f && dd > DMIN + 60.0f && v->wait == 0)
            d2 = match(dd, DMIN, DMIN + 700.0f), fade = 1.0f, v->wait = 60, busy = 1;
    }
    for (int i = 0; i < N; i++) {
        uint32_t w = S.w - N + (uint32_t)i + 1;
        dd += 1.0f - r0;
        float a = tap(B.l, DL - 1, w, clampf(dd, 2.0f, DL - 8.0f));
        if (fade > 0.0f) {
            d2 += 1.0f - r0;
            float g = fade * fade * (3.0f - 2.0f * fade);
            a = MA(g, a, (1.0f - g) * tap(B.l, DL - 1, w, clampf(d2, 2.0f, DL - 8.0f)));
            fade -= 1.0f / 256.0f;
            if (fade <= 0.0f)
                dd = d2, fade = 0.0f;
        }
        r0 += dr;
        y[i] = a;
    }
    v->d = clampf(dd, 2.0f, DL - 200.0f), v->d2 = d2, v->fade = fade;
    return busy;
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    (void)beat;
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
    float k_[N], y[2][N];
    for (int i = 0; i < N; i++) {
        float x = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f));
        k_[i] = 0.5f * (clampf(key[2 * i], -8.0f, 8.0f) + clampf(key[2 * i + 1], -8.0f, 8.0f));
#ifdef MICRO
        float x2 = MA(k01(params[P_FEED]) * 0.45f, back_[0][i] + back_[1][i], x);          /* one line for both */
        x = x2;
#endif
        B.l[(S.w + (uint32_t)i) & (DL - 1)] = x;
        ST.lp[0] = MA(0.22f, x - ST.lp[0], ST.lp[0]);
        ST.lp[1] = MA(0.22f, ST.lp[0] - ST.lp[1], ST.lp[1]);
        if ((i & 3) == 3)
            B.q[((S.w + (uint32_t)i) / 4) & (QL - 1)] = ST.lp[1];
    }
    bq_block(&S.f[0], ST.z[0], k_, N), bq_block(&S.f[1], ST.z[1], k_, N);
    for (int i = 7; i < N; i += 8)
        B.s[((S.w + (uint32_t)i) / 8) & (SL - 1)] = k_[i];
    S.w += N;
#ifndef MICRO
    find();
#endif
#if defined(MICRO)
    int busy = 0;
    for (int k = 0; k < 2; k++) {
        float yy[N];
        busy = speak(&S.v[k], clampf(params[k ? P_C2 : P_C1], -50.0f, 50.0f) * 0.01f, 0.3f, yy, busy);
        float to = 4.0f + clampf(params[k ? P_T2 : P_T1], 0.0f, 150.0f) * 44.1f, from = tm_[k] < 2.0f ? to : tm_[k], dd = clampf((to - from) * (0.2f / N), -0.4f, 0.4f);
        for (int i = 0; i < N; i++)
            LT[k][(S.w - N + (uint32_t)i) & (ML - 1)] = yy[i];
        taps(LT[k], ML - 1, S.w - N + 1, from, dd, y[k], N);
        tm_[k] = MA(N, dd, from);
        for (int i = 0; i < N; i++)
            back_[k][i] = clampf(y[k][i], -8.0f, 8.0f);
    }
    const float e0 = 1.0f, de = 0.0f;
#elif defined(FEED)
    /* how loud the guitar is, and whether one note has been held */
    float pk = 1e-9f;
    for (int i = 0; i < N; i++) {
        float a = k_[i] < 0.0f ? -k_[i] : k_[i];
        pk = a > pk ? a : pk;
    }
    int hold = params[P_HOLD] >= 0.5f, hit = pk > 1.7f * FB.env + 0.003f, moved = S.note != FB.note;
    FB.env = pk > FB.env ? pk : MA(0.012f, pk - FB.env, FB.env);
    float rise = 0.1f + 4.9f * k01(params[P_RISE]) * k01(params[P_RISE]), step_ = N / FS;
    if (moved || hit)
        FB.still = 0, FB.note = S.note;
    else if (FB.still < 100000)
        FB.still++;
    int sing = FB.still > 40 && (FB.env > 0.0015f || hold);         /* held for 60 ms, and still sounding */
    FB.age = FB.still < 40 ? 0.0f : FB.age + step_;
    float full = 0.24f * k01(params[P_AMOUNT]), a0 = FB.amp, a1 = sing ? MA(sec_pole(rise * 0.35f, step_) * clampf(FB.age / rise, 0.02f, 1.0f), full - a0, a0) : a0 * (moved || hit ? 0.86f : 0.97f);
    FB.amp = a1;
    /* which partial sings: 0 changes by itself, from the note to the octave to the fifth above it, as the amp and the room take over; 1 to 5 stay */
    static const float ratio[6] = { 1.0f, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f };
    int hm = (int)(clampf(params[P_HARM], 0.0f, 5.0f) + 0.5f);
    float r = ratio[hm];
    if (hm == 0)
        r = FB.age < 1.6f * rise ? 1.0f : FB.age < 3.2f * rise ? 2.0f : 3.0f;
    S.ph += turns(5.2f, step_);
    float vib = 1.0f + 0.012f * k01(params[P_VIB]) * wave(S.ph) * clampf(FB.age - 0.4f, 0.0f, 1.0f), at = 440.0f * dsp_exp2((fine_ - 69.0f) * (1.0f / 12.0f)) * r * vib, f0 = FB.f < 20.0f || a0 < 1e-4f ? at : FB.f;
    FB.f = clampf(a0 < 1e-4f ? at : MA(0.12f, at - f0, f0), 20.0f, 6000.0f);
    float inc = f0 / FS, dinc = (FB.f - f0) * (1.0f / FS / N), da = (a1 - a0) * (1.0f / N), ph = FB.ph, ed = 1.0f + 6.0f * k01(params[P_EDGE]), eb = 1.0f / ftanh(ed * 0.9f), dc = FB.dc;
    for (int i = 0; i < N; i++) {
        ph += inc, inc += dinc;
        ph -= ph >= 1.0f ? 1.0f : 0.0f;
        float s = wave((uint32_t)(int32_t)((ph - 0.5f) * 4294967040.0f)), v = ftanh(ed * (s + 0.15f)) * eb;
        dc = MA(0.002f, v - dc, dc);
        y[0][i] = a0 * (v - dc), y[1][i] = 0.0f;
        a0 += da;
    }
    FB.ph = ph, FB.dc = dc;
    const float e0 = 1.0f, de = 0.0f;
#elif defined(HARM)
    float gl = k01(params[P_GLIDE]), glide = sec_pole(0.003f + 0.3f * gl * gl, N / FS);
    float fine = clampf(params[P_FINE], 0.0f, 50.0f) * 0.01f;
    static const uint8_t which[2] = { P_I1, P_I2 };
    int busy = 0;
    for (int k = 0; k < 2; k++) {
        float iv = clampf(params[which[k]], -14.0f, 14.0f);
        busy = speak(&S.v[k], shift(params, (int)(iv + (iv < 0.0f ? -0.5f : 0.5f))) + (k ? -fine : fine), glide, y[k], busy);
    }
    const float e0 = 1.0f, de = 0.0f;
#else
    float gl = k01(params[P_GLIDE]), glide = sec_pole(0.003f + 0.3f * gl * gl, N / FS);
    /* steps of the scale */
    static const int8_t walk[8][8] = { { 0, 2, 4, 7, 0, 2, 4, 7 }, { 7, 4, 2, 0, 7, 4, 2, 0 }, { 0, 2, 4, 7, 9, 7, 4, 2 }, { 0, 7, 0, 7, 0, 7, 0, 7 }, { 0, 4, 7, 4, 0, 4, 7, 11 }, { 0, 1, 2, 3, 4, 5, 6, 7 }, { 0, -7, 4, 0, 7, -3, 2, 0 }, { 0, 0, 0, 0, 0, 0, 0, 0 } };
    int pat = (int)(clampf(params[P_PATT], 1.0f, 8.0f) + 0.5f) - 1;
    uint32_t was = S.ph;
    S.ph += turns(rate_hz(params[P_RATE], params[P_SYNC] >= 0.5f, *beat, 0.1f, 20.0f), N / FS);
    if (S.ph < was) {
        S.step = (S.step + 1) & 7;
        if (pat == 7)
            S.seed = S.seed * 1664525u + 1013904223u;
    }
    static const int8_t luck[8] = { 0, 2, 4, 7, 9, 11, -3, -7 };    /* 8: at random */
    float to = shift(params, pat == 7 ? luck[S.seed >> 29] : walk[pat][S.step]);
    speak(&S.v[0], to, glide, y[0], 0);
    float len = clampf(params[P_GATE], 5.0f, 100.0f) * 0.01f, at = (float)S.ph * 2.3283064e-10f, e0 = ST.gate, e1 = len > 0.995f || at < len ? 1.0f : 0.0f;
    e1 = MA(e1 > e0 ? 0.45f : 0.3f, e1 - e0, e0);
    ST.gate = e1;
    float de = (e1 - e0) * (1.0f / N);
    for (int i = 0; i < N; i++)
        y[1][i] = 0.0f;
#endif
    float q[6], o[6], d[6], tone = MA(0.1f, clampf(params[P_TONE], 0.0f, 100.0f) - ST.tn, ST.tn), tn = hz_pole(900.0f * dsp_exp2(0.045f * tone)), e = e0;
    ST.tn = tone;
    aim(params, q);
    for (int i = 0; i < 6; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    for (int i = 0; i < N; i++) {
        ST.lp[2] = MA(tn, y[0][i] - ST.lp[2], ST.lp[2]), ST.lp[3] = MA(tn, ST.lp[2] - ST.lp[3], ST.lp[3]);
        ST.lp[4] = MA(tn, y[1][i] - ST.lp[4], ST.lp[4]), ST.lp[5] = MA(tn, ST.lp[4] - ST.lp[5], ST.lp[5]);
        float a = ST.lp[3] * e, b = ST.lp[5];
        buf[2 * i] = MA(o[0], buf[2 * i], MA(o[1], a, o[3] * b)), buf[2 * i + 1] = MA(o[0], buf[2 * i + 1], MA(o[2], a, o[4] * b));
        for (int k = 0; k < 5; k++)
            o[k] += d[k];
        e += de;
    }
}
