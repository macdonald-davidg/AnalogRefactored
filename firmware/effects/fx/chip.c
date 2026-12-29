/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Small echoes made with one digital delay chip and analog filters around it (DLY slot). Our own code.
 *
 * Version 0. Input stage 180k over 360k, a two-pole low-pass at 5 kHz before the chip and one at 2 kHz behind it
 *   (both with multiple feedback), then 1k / 10n; the repeats through 2k / 47n, the Feedback pot in series with 22n and 5k1 into the first filter's node: they lose highs and lows each time round.
 * Version 1.
 * The chips store one bit per step in a memory of fixed length: Delay is their clock, so turning it bends what is on its way, as in bucket.c, whose moving line this is.
 * -D DUSK. Mod sways the clock.
 *   OURS: the inner trimmers so that the first echo is as loud as the guitar with Mix up; the chips' soft limit; Regen holds at about 75 with middle delays, sooner with short ones, whose echoes are brighter.
 * OUR CHOICES: the chips' own error as noise that follows the level and grows with the delay (Grain); their input limit as a soft one at 1.8 V; the feedback trimmers at 10k and 5k. */
#include "../sdk/fx.h"
#ifdef DUSK
enum { P_MIX, P_TIME, P_FEED, P_MOD, P_DEPTH, P_RATE, P_FILT, P_COMP, P_LEVEL, P_SYNC, P_TRAIL, NK };
#define TMAX_ 1200.0f
#define TL (1u << 17)
#ifndef LOSS
#define LOSS 0.0115f
#endif
#else
enum { P_MIX, P_TIME, P_FEED, P_VER, P_FILT, P_GRAIN, P_DEPTH, P_RATE, P_LEVEL, P_SYNC, P_TRAIL, NK };
#define TMAX_ 1000.0f
#define TL (1u << 16)
#endif
#define PL (TL / N)
#define DT (N / FS)
#define UNIT 268435456.0f                                           /* the whole way through the chip */
enum { K_DRY, K_WET, K_FB, K_LV, K_ON, K_G, NS };
static SLOW float line[TL];
static SLOW uint32_t key_[PL];
static struct { float z[8][2], hp[2], lp[2], c18, f, e, w; } ST;    /* audio */
static struct { float k[NS], t, f, filt, bfb; uint32_t x, blk, fill, j, ph, seed; int off, ver; bq_t b[8]; } S;
static struct { float x[N], y[N], v[N]; } W;
#define PIH 6.28318531f

/* (b0 + b1 s + b2 s2) / (a0 + a1 s + a2 s2), bilinear */
static void analog(bq_t *k, float b0, float b1, float b2, float a0, float a1, float a2)
{
    float w = 2.0f * FS, w2 = w * w, n = 1.0f / (a0 + a1 * w + a2 * w2);
    b1 *= w, b2 *= w2;
    k->b0 = (b0 + b1 + b2) * n, k->b1 = 2.0f * (b0 - b2) * n, k->b2 = (b0 - b1 + b2) * n;
    k->a1 = 2.0f * (a0 - a2 * w2) * n, k->a2 = (a0 - a1 * w + a2 * w2) * n;
}

static float seconds(const float *p, uint32_t beat)
{
    float t = p[P_SYNC] >= 0.5f ? note_ms(p[P_TIME], beat) : p[P_TIME];
    t = clampf(t, 20.0f, 60000.0f);
    for (int i = 0; i < 6 && t > TMAX_; i++)
        t *= 0.5f;
    return clampf(t, 20.0f, TMAX_) * 0.001f;
}

static void aim(const float *p, float *q)
{
    float m = k01(p[P_MIX]), k = k01(p[P_FEED]);
    q[K_DRY] = m < 0.5f ? 1.0f : 2.0f - 2.0f * m, q[K_WET] = m < 0.5f ? 2.0f * m : 1.0f;
    q[K_LV] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
    q[K_ON] = 1.0f;
#ifdef DUSK
    q[K_FB] = 0.6f * k, q[K_G] = p[P_COMP] >= 0.5f ? 1.0f : 0.0f;
#else
    if (p[P_VER] >= 0.5f)
        q[K_FB] = 22.0f / (27.0f + 100.0f * k * (1.0f - k)) * k;    /* 100k pot, trimmer 5k, 22k into the filter's node */
    else
        q[K_FB] = k > 0.0f ? 10.0f / (50.0f * (1.0f - k) + 10.1f) * k / (k + 0.04f) : 0.0f; /* the pot's upper part, 5k1 and the trimmer in series */
    q[K_G] = k01(p[P_GRAIN]);
#endif
}

static void filters(const float *p)
{
#ifdef DUSK
    float s = clampf(p[P_FILT], 40.0f, 250.0f) * 0.01f, d = s - S.filt;
    if (S.filt > 0.0f && d < 0.002f && d > -0.002f)
        return;
    s = S.filt = S.filt > 0.0f ? MA(0.12f, d, S.filt) : s;
    S.ver = 0;
    analog(&S.b[0], 1.0f, 6.8e-9f * 57e3f, 0.0f, 1.0f, 6.8e-9f * 10e3f, 0.0f);
    analog(&S.b[5], 1.0f, 6.8e-9f * 10e3f, 0.0f, 1.0f, 6.8e-9f * 57e3f, 0.0f);
    /* three-pole filters as one pole and a pair. LOSS: the transistor followers (0.4 mA into 10k) give back a little less than 1, which tames the peaks a lot */
    static const float c3[2][3] = { { 6.8e-9f, 82e-9f, 330e-12f }, { 2.2e-9f, 33e-9f, 1e-9f } };
    for (int k = 0; k < 2; k++) {
        const float *c = c3[k];
        float t1 = c[0] * 1e4f * s, t2 = c[1] * 1e4f * s, t3 = c[2] * 1e4f * s, q = LOSS * t2, a1 = MA(3.0f, t3, t1) + 2.0f * q, a2 = 2.0f * t3 * (t1 + t2) + t1 * q, a3 = t1 * t2 * t3, u = a1;
        for (int i = 0; i < 24; i++) {                              /* the real root -1 / u: u3 - a1 u2 + a2 u - a3 = 0 */
            float f = ((u - a1) * u + a2) * u - a3, g = (3.0f * u - 2.0f * a1) * u + a2;
            u -= f / (g > 1e-12f || g < -1e-12f ? g : 1e-12f);
        }
        analog(&S.b[1 + 2 * k], 1.0f, 0.0f, 0.0f, 1.0f, u, 0.0f);
        analog(&S.b[2 + 2 * k], 1.0f, 0.0f, 0.0f, 1.0f, a1 - u, a3 / u);
    }
    analog(&S.b[6], 1.0f, 0.0f, 0.0f, 1.0f, s * (2e4f * 330e-12f + LOSS * 1e4f * 39e-9f), s * s * 1e8f * 39e-9f * 330e-12f);
#else
    int v = p[P_VER] >= 0.5f;
    float s = clampf(p[P_FILT], 40.0f, 250.0f) * 0.01f;             /* all capacitors together; 100 as drawn */
    float r = 50.0f * (1.0f - k01(p[P_FEED])) + 10.1f;
    if (S.filt <= 0.0f || v != S.ver)
        S.filt = s, S.bfb = r;
    else if (S.filt - s < 0.002f && s - S.filt < 0.002f && S.bfb - r < 0.05f && r - S.bfb < 0.05f)
        return;
    S.ver = v;
    s = S.filt = MA(0.12f, s - S.filt, S.filt), r = S.bfb = MA(0.12f, r - S.bfb, S.bfb);
    if (v) {
        analog(&S.b[0], 1.0f, 4.7e-9f * 57e3f, 0.0f, 1.0f, 4.7e-9f * 10e3f, 0.0f);                                  /* pre-emphasis: 47k across 10k + 4n7 */
        analog(&S.b[1], 1.0f, 0.0f, 0.0f, 1.0f, s * 470e-12f * 88e3f, s * s * 484e6f * 3.3e-9f * 470e-12f);         /* before the chip: four times 22k */
        analog(&S.b[2], 1.5f, 0.0f, 0.0f, 1.0f, s * 680e-12f * 88e3f, s * s * 726e6f * 3.3e-9f * 680e-12f);         /* behind it: 22k, 22k, 33k */
        analog(&S.b[3], 1.0f, 0.0f, 0.0f, 1.0f, s * 68e-6f, 0.0f);                                                 /* 1k, 68n */
        analog(&S.b[4], 1.0f, 4.7e-9f * 10e3f, 0.0f, 1.0f, 4.7e-9f * 57e3f, 0.0f);                                  /* de-emphasis */
        S.b[5] = S.b[4];
    } else {
        float g = 100.0f / r;                                       /* what the feedback branch adds at the first filter's node */
        analog(&S.b[0], 1.0f, 0.0f, 0.0f, 1.0f, 47e-12f * 360e3f, 0.0f);
        analog(&S.b[1], 1.0f, 0.0f, 0.0f, 1.0f, s * 2.2e-9f * (30e3f + 1e3f * g), s * s * 1e8f * 4.7e-9f * 2.2e-9f);
        analog(&S.b[2], 2.0f, 0.0f, 0.0f, 1.0f, s * 2.2e-9f * 50e3f, s * s * 2e8f * 15e-9f * 2.2e-9f);
        analog(&S.b[3], 1.0f, 0.0f, 0.0f, 1.0f, s * 10e-6f, 0.0f);
        float t = 22e-9f * 1e3f * r;                                /* repeats: 2k and 47n, then 22n into the branch */
        analog(&S.b[4], 0.0f, t, 0.0f, 1.0f, t + s * 94e-6f, t * s * 94e-6f);
    }
#endif
}

static void wipe(const float *p, uint32_t beat)
{
    zero((float *)(void *)&ST, sizeof(ST) / 4);
#ifdef DUSK
    ST.e = ST.w = 0.004f;                                           /* what the compander divides by */
#endif
    S.fill = S.x = S.blk = 0;
    S.t = seconds(p, beat);
    uint32_t a = (uint32_t)(UNIT * DT / S.t), w = (uint32_t)UNIT, n = w / a + 1;
    for (uint32_t i = 0; i < PL; i++)                               /* as if it had been running all along */
        key_[(0u - i) & (PL - 1)] = w - i * a;
    S.j = 0u - n;
    S.f = (float)(int32_t)(n * a - w) / (float)a;
    S.off = 1;
}

void ctl(const float *params, const uint32_t *word)
{
    S.seed = 1, S.ph = 0, S.filt = 0.0f, S.ver = -1;
    wipe(params, word ? *word : 500u);
    aim(params, S.k);
    S.k[K_ON] = 0.0f;
    filters(params);
}

#ifdef DUSK
#ifndef LIM
#define LIM 1.0f                                                    /* V: what a chip on 5 V takes */
#endif
#define SWAY (p[P_MOD] >= 0.5f ? 0.05f * k01(p[P_DEPTH]) : 0.0f)
#else
#define SWAY (0.03f * k01(p[P_DEPTH]))
#endif
/* moves the medium by a block */
static void run(const float *p, uint32_t beat)
{
    S.t = MA(0.03f, seconds(p, beat) - S.t, S.t);                   /* the pot is turned by hand: about 50 ms */
    S.ph += turns(clampf(p[P_RATE], 0.05f, 10.0f), DT);
    float x = (float)(int32_t)S.ph * 4.6566e-10f, tri = 2.0f * (x < 0.0f ? -x : x) - 1.0f;
    S.x += (uint32_t)(UNIT * DT / (S.t * MA(SWAY, tri, 1.0f)));
    S.blk++;
    key_[S.blk & (PL - 1)] = S.x + (uint32_t)UNIT;
}

static void head(float *restrict o)
{
    uint32_t goal = S.x, j0 = S.j, j = j0;
    float f0 = S.f;
    for (int i = 0; i < (int)PL && (int32_t)(goal - key_[(j + 1) & (PL - 1)]) >= 0 && j + 1 != S.blk; i++)
        j++;
    uint32_t p0 = key_[j & (PL - 1)];
    float f = clampf((float)(int32_t)(goal - p0) / (float)(key_[(j + 1) & (PL - 1)] - p0), 0.0f, 1.0f);
    S.j = j, S.f = f;
    float at = f0 * N;
    float step = (float)(int32_t)(j - j0) + (f - f0);
    uint32_t base = j0 * N - 1, now = (S.blk - 1) * N;
    int whole = now - base <= S.fill;
    for (int i = 0; i < N; i++) {
        float u = MA(step, (float)i, at);
        int n = (int)u;
        uint32_t k = base + (uint32_t)n;
        if (!whole && now - k > S.fill) {
            o[i] = 0.0f;
            continue;
        }
        o[i] = lag4(line[k & (TL - 1)], line[(k + 1) & (TL - 1)], line[(k + 2) & (TL - 1)], line[(k + 3) & (TL - 1)], u - (float)n);
    }
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    (void)key;
    int on = *enable != 0;
    if (n != N)
        return;
    if (!on && params[P_TRAIL] < 0.5f) {
        if (!S.off)
            wipe(params, *beat);
        S.k[K_ON] = 0.0f;
        return;
    }
    S.off = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f)) {
        ctl(params, beat);
        S.off = 0;
    }
    float q[NS], o[NS], st[NS];
    aim(params, q);
    q[K_ON] = on ? 1.0f : 0.0f;
    for (int i = 0; i < NS; i++)
        o[i] = S.k[i];
#ifndef DUSK
    if (S.ver != (params[P_VER] >= 0.5f))
        S.k[K_ON] = S.k[K_WET] = q[K_ON] = q[K_WET] = 0.0f;
#endif
    for (int i = 0; i < NS; i++)
        S.k[i] = MA(0.2f, q[i] - o[i], o[i]), st[i] = (S.k[i] - o[i]) * (1.0f / N);
#ifdef DUSK
    filters(params);
#else
    int flip = S.ver != (params[P_VER] >= 0.5f);                    /* another circuit: this block fades the old one out, the next one starts from rest */
    if (!flip)
        filters(params);
#endif
    run(params, *beat);
#ifndef DUSK
    int worn = S.ver;
#endif
    float *restrict x = W.x, *restrict y = W.y, *restrict v = W.v;
    head(y);
    if (!sane(y, N, 1e3f))
        zero(y, N);
#ifdef DUSK
    float s = o[K_ON], fb = o[K_FB], kx = o[K_G], h0 = ST.hp[0], h1 = ST.hp[1];
    for (int i = 0; i < N; i++) {                                   /* the guitar: 47n into 1M; both emphases cancel for it */
        float a = clampf(buf[2 * i], -8.0f, 8.0f), b = clampf(buf[2 * i + 1], -8.0f, 8.0f);
        h0 = MA(0.000482f, a - h0, h0), h1 = MA(0.000482f, b - h1, h1);
        a -= h0, b -= h1;
        x[i] = 0.5f * (a + b) * s;
        float d = s * MA(st[K_DRY], (float)i, o[K_DRY]), e = 1.0f - s;
        buf[2 * i] = MA(d, a, e * buf[2 * i]);
        buf[2 * i + 1] = MA(d, b, e * buf[2 * i + 1]);
        s += st[K_ON];
    }
    ST.hp[0] = h0, ST.hp[1] = h1;
    /* behind the chips: each step leaves a little charge behind, four times 2048 of them: 12 dB at .3 of the clock, close to two poles at .18; then three filters, the expander */
    float hold = clampf(1.0f - dsp_exp2(-1.44269504f * PIH * 0.18f * 4096.0f / (S.t * FS)), 0.0f, 1.0f), h = ST.f, h2 = ST.c18;
    for (int i = 0; i < N; i++) {
        h = MA(hold, y[i] - h, h);
        y[i] = h2 = MA(hold, h - h2, h2);
    }
    ST.f = h, ST.c18 = h2;
    bq_block(&S.b[3], ST.z[3], y, N);
    bq_block(&S.b[4], ST.z[4], y, N);
    bq_block(&S.b[6], ST.z[6], y, N);
    float e = ST.w;
    for (int i = 0; i < N; i++) {                                   /* gain follows the level: 0.22u at 10k */
        float m = y[i] < 0.0f ? -y[i] : y[i];
        e = MA(0.01025f, m - e, e);
        e = e < 0.004f ? 0.004f : e;
        y[i] = v[i] = y[i] * MA(kx, MA(4.21940928f, e, -1.0f), 1.0f);
        kx += st[K_G];
    }
    ST.w = e;
    kx = o[K_G];
    bq_block(&S.b[0], ST.z[0], x, N);
    e = ST.e;
    for (int i = 0; i < N; i++) {                                   /* compressor: its own output sets its gain; 1 at 0.237 V */
        float u = MA(fb, v[i], x[i]) * MA(kx, 0.237f / e - 1.0f, 1.0f), m = u < 0.0f ? -u : u;
        u = clampf(u, -4.0f, 4.0f);
        e = MA(0.01025f, m - e, e);
        e = e < 0.004f ? 0.004f : e > 4.0f ? 4.0f : e;
        x[i] = u;
        fb += st[K_FB], kx += st[K_G];
    }
    ST.e = e;
    bq_block(&S.b[1], ST.z[1], x, N);
    bq_block(&S.b[2], ST.z[2], x, N);
    uint32_t at = ((S.blk - 1) * N) & (TL - 1);
    for (int i = 0; i < N; i++)
        line[at + (uint32_t)i] = LIM * ftanh(x[i] * (1.0f / LIM));
    bq_block(&S.b[5], ST.z[5], y, N);
    float wet = o[K_WET], lv = o[K_LV];
    for (int i = 0; i < N; i++) {
        float g = MA(MA((float)i, st[K_ON], o[K_ON]), lv - 1.0f, 1.0f), z = wet * lv * y[i];
        buf[2 * i] = MA(g, buf[2 * i], z);
        buf[2 * i + 1] = MA(g, buf[2 * i + 1], z);
        wet += st[K_WET], lv += st[K_LV];
    }
    S.fill = S.fill < TL - N ? S.fill + N : TL;
#else
    float s = o[K_ON], fb = o[K_FB], c1 = worn ? 0.000303f : 0.00572f;       /* 47n into 470k, 22n into 180k */
    /* the guitar */
    float h0 = ST.hp[0], h1 = ST.hp[1], g0 = ST.lp[0], g1 = ST.lp[1];
    for (int i = 0; i < N; i++) {
        float a = clampf(buf[2 * i], -8.0f, 8.0f), b = clampf(buf[2 * i + 1], -8.0f, 8.0f);
        h0 = MA(c1, a - h0, h0), h1 = MA(c1, b - h1, h1);
        a -= h0, b -= h1;
        x[i] = 0.5f * (a + b) * s;
        if (!worn) {
            g0 = MA(0.5698f, a - g0, g0), g1 = MA(0.5698f, b - g1, g1);     /* 360k, 47p; the mixer's 12k over 22k */
            a = 4.0f * ftanh(0.5f * g0) * 0.545454545f, b = 4.0f * ftanh(0.5f * g1) * 0.545454545f;
        }
        float d = s * MA(st[K_DRY], (float)i, o[K_DRY]), e = 1.0f - s;
        buf[2 * i] = MA(d, a, e * buf[2 * i]);
        buf[2 * i + 1] = MA(d, b, e * buf[2 * i + 1]);
        s += st[K_ON];
    }
    ST.hp[0] = h0, ST.hp[1] = h1, ST.lp[0] = g0, ST.lp[1] = g1;
    /* what comes out of the chip */
    bq_block(&S.b[2], ST.z[2], y, N);
    if (worn)
        for (int i = 0; i < N; i++)                                 /* two 1N914 around the second filter */
            y[i] = 0.62f * ftanh(y[i] * 1.61290323f);
    bq_block(&S.b[3], ST.z[3], y, N);
    for (int i = 0; i < N; i++)
        v[i] = y[i];
    if (!worn)
        bq_block(&S.b[4], ST.z[4], v, N);
    /* into the chip */
    bq_block(&S.b[0], ST.z[0], x, N);
    for (int i = 0; i < N; i++) {
        x[i] = MA(fb, v[i], (worn ? 1.0f : 2.0f) * x[i]);
        fb += st[K_FB];
    }
    bq_block(&S.b[1], ST.z[1], x, N);
    float e = ST.e, w = ST.w, gr = o[K_G] * 0.02f * S.t;
    uint32_t at = ((S.blk - 1) * N) & (TL - 1);
    for (int i = 0; i < N; i++) {
        float u = 1.8f * ftanh(x[i] * 0.555555556f), m = u < 0.0f ? -u : u, r = noise(&S.seed);
        e = MA(m > e ? 0.05f : 0.002f, m - e, e);                   /* the step size follows the level */
        line[at + (uint32_t)i] = MA(gr * e, r - w, u);              /* its error leans towards the highs */
        w = r;
    }
    ST.e = e, ST.w = w;
    /* out */
    if (worn)
        bq_block(&S.b[5], ST.z[5], y, N);
    float wet = o[K_WET], lv = o[K_LV], gw = worn ? 0.626666667f : 0.3f;                /*Mix at 50 is its Mix at half */
    for (int i = 0; i < N; i++) {
        float g = MA(MA((float)i, st[K_ON], o[K_ON]), lv - 1.0f, 1.0f), z = gw * wet * lv * y[i];
        buf[2 * i] = MA(g, buf[2 * i], z);
        buf[2 * i + 1] = MA(g, buf[2 * i + 1], z);
        wet += st[K_WET], lv += st[K_LV];
    }
    S.fill = S.fill < TL - N ? S.fill + N : TL;
    if (flip) {
        uint32_t ph = S.ph;
        ctl(params, beat);
        S.k[K_WET] = 0.0f, S.ph = ph, S.off = 0;
    }
#endif
}
