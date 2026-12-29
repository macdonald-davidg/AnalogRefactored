/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Analog delays whose delay element is modelled as a moving medium (DLY slot). Our own code.
 *
 * The line holds samples, key[] the place of the medium at the end of every block; the reader looks for the place that is just arriving. A change of speed therefore
 * bends what is already on its way, for as long as it takes to come out, as in the originals.
 *
 * -D BUCKET. The clock pushes the charge through two chips of
 *   4096 stages: Time is the clock, Depth and Rate sway it (triangle, 10 % peak to peak at full Chorus). Level stage (22k + 1M log over 100k, clips at the supply), pre-emphasis
 *   (100k || 1n2), 2:1 compressor, three Sallen-Key filters 16k / 2n7 and two RC poles, soft limit of the chips, expander, feedback through 1k / 47n and 22n, de-emphasis.
 *   Model 1 is our idea of a darker, modern pedal with fixed input level: not from a circuit.
 * -D PLEX: constant tape speed, Time slides the record head; Echo Volume and Sustain networks,
 *   recording and playback equalisers with the drawing's parts. Not in the manual, ours: tape speed 20.3 cm/s, tape loss as one corner (Tape), trimmer positions, curves of the
 *   preamplifier and the tape, amounts of wow and flutter. */
#include "../sdk/fx.h"
#ifdef BUCKET
enum { P_MIX, P_TIME, P_FEED, P_INPUT, P_DEPTH, P_RATE, P_MODEL, P_FILT, P_COMP, P_LEVEL, P_SYNC, P_TRAIL, NK };
#define TMAX_ 1200.0f
#else
enum { P_ECHO, P_TIME, P_SUST, P_REC, P_PRE, P_TAPE, P_WOW, P_FLUT, P_LEVEL, P_SYNC, P_TRAIL, NK };
#define TMAX_ 1200.0f
#endif
#define TL (1u << 17)
#define PL (TL / N)
#define DT (N / FS)
#define UNIT 268435456.0f                                           /* the whole way through the chips, or one second of tape */
enum { K_DRY, K_WET, K_FB, K_IN, K_LV, K_ON, K_X, NS };
static SLOW float line[TL];
static SLOW uint32_t key_[PL];
static struct {
    float z[10][2], p[8], e1, e2, y1;
#ifdef PLEX
    float up[12], dn[12];
#endif
} ST;                                                               /* audio */
static struct { float k[NS], t, f, d, r1, r2, filt; uint32_t x, blk, fill, j, ph, ph2, seed; int off; bq_t b[6]; } S;
static struct { float x[N], y[N]; } W;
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
    q[K_LV] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
    q[K_ON] = 1.0f;
#ifdef BUCKET
    float m = k01(p[P_MIX]);
    int alt = p[P_MODEL] >= 0.5f;
    q[K_DRY] = m < 0.5f ? 1.0f : 2.0f - 2.0f * m, q[K_WET] = m < 0.5f ? 2.0f * m : 1.0f;
    q[K_FB] = 0.909f * taper_log(p[P_FEED]);                        /* 10k log behind 1k */
    q[K_IN] = 0.22f + 10.0f * taper_log(p[P_INPUT]);
    if (alt)
        q[K_FB] = 0.65f * k01(p[P_FEED]), q[K_IN] = dsp_exp2((clampf(p[P_INPUT], 0.0f, 100.0f) - 45.4f) * 0.04f);
    q[K_X] = p[P_COMP] >= 0.5f ? 1.0f : 0.0f;
#else
    /* the Echo Volume pot: its wiper is grounded, each end is a node with 100k to the output */
    float k = k01(p[P_ECHO]), g = 1e-5f, a = 1.0f / 220e3f + 1e-5f + 1.0f / (k * 500e3f + 10.0f) + g, b = 1e-5f + 1.0f / ((1.0f - k) * 500e3f + 10.0f) + g, h = 0.5f / (1.0f - 0.5f * g * (1.0f / a + 1.0f / b));
    q[K_DRY] = h * 1e-5f / b * 3.41600f;                            /* 1 at Echo 0 */
    q[K_WET] = h * 1e-5f / a * 3.41600f * 1.1785f;                  /* echo at 9 as loud as the guitar at 1: the manual's setting of the record trimmer */
    q[K_FB] = 1.32f * k01(p[P_SUST]);                               /* holds at 8, as the manual expects between 6 and 8 */
    q[K_IN] = dsp_exp2((clampf(p[P_REC], 0.0f, 100.0f) - 50.0f) * 0.0398631371f);
    q[K_X] = dsp_exp2(k01(p[P_PRE]) * 3.0f);
#endif
}

static void filters(const float *p)
{
#ifdef BUCKET
    float s = 100.0f / clampf(p[P_FILT], 50.0f, 200.0f) * (p[P_MODEL] >= 0.5f ? 0.72f : 1.0f), hz = clampf(3684.0f * s, 500.0f, 9000.0f);
#else
    float hz = clampf(p[P_TAPE], 2000.0f, 12000.0f);
#endif
    if (hz == S.filt)
        return;
    S.filt = S.filt > 0.0f && (S.filt - hz > 10.0f || hz - S.filt > 10.0f) ? MA(0.12f, hz - S.filt, S.filt) : hz;
    hz = S.filt;
#ifdef BUCKET
    bq_low(&S.b[0], hz * (16.0f / 16.16f), 1.0f, FS);               /* IC3: gain 2 */
    bq_low(&S.b[1], hz, 1.0f / (3.0f - 2.3333f), FS);               /* IC6b: 1 + 33.2 / 24.9 */
    bq_low(&S.b[2], hz * 1.0328f, 0.62f, FS);                       /* IC7a: 1 + 15 / 39 */
    float u = 3684.0f / hz / PIH;
    analog(&S.b[3], 1.0f, 0.0f, 0.0f, 1.0f, u * (1.0f / 4823.0f + 1.0f / 7205.0f), u * u / (4823.0f * 7205.0f));       /* 1k 33n, 470R 47n */
#else
    bq_low(&S.b[2], hz, 0.8f, FS);
#endif
}

static void wipe(const float *p, uint32_t beat)
{
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    ST.e1 = ST.e2 = 0.02f;
    S.fill = S.x = S.blk = 0;
    float s = seconds(p, beat);
    S.t = s;
#ifdef BUCKET
    float adv = UNIT * DT / s, way = UNIT;
#else
    float adv = UNIT * DT, way = s * UNIT;
#endif
    S.d = way;
    uint32_t a = (uint32_t)adv, w = (uint32_t)way, n = w / a + 1;
    for (uint32_t i = 0; i < PL; i++)                               /* as if it had been running all along */
        key_[(0u - i) & (PL - 1)] = w - i * a;
    S.j = 0u - n;
    S.f = (float)(int32_t)(n * a - w) / (float)a;
    S.off = 1;
}

void ctl(const float *params, const uint32_t *word)
{
    S.seed = 1, S.ph = S.ph2 = 0, S.r1 = S.r2 = 0.0f, S.filt = 0.0f;
    wipe(params, word ? *word : 500u);
    aim(params, S.k);
    S.k[K_ON] = 0.0f;
    filters(params);
#ifdef BUCKET
    float t1 = 330e3f * 120e-12f, t2 = 180e3f * 150e-12f;           /* de-emphasis: 180k || 150p || (330k + 120p), over 240k */
    analog(&S.b[4], 1.0f, t1, 0.0f, 1.0f, t1 + t2 + 180e3f * 120e-12f, t1 * t2);
#else
    /* recording: 47k with 2n across the trimmer, stopped by the 24k around it; then 22k || 2n into 10k. Playback: 18k + 3n around the pair, and the head's rise with frequency */
    float a1 = 1.0f / (PIH * 1693.0f), a2 = 1.0f / (PIH * 5000.0f), b1 = 22e3f * 2e-9f, b2 = 6875.0f * 2e-9f;
    analog(&S.b[0], 1.0f, a1, 0.0f, 1.0f, a2, 0.0f);
    analog(&S.b[1], 1.0f, b1, 0.0f, 1.0f, b2, 0.0f);
    analog(&S.b[3], 1.0f, b2, 0.0f, 1.0f, b1, 0.0f);                /* playback undoes what recording added there; tape loss, the first one too */
    analog(&S.b[4], 1.0f, a2, 0.0f, 1.0f, a1, 0.0f);
#endif
}

/* moves the medium by a block */
static void run(const float *p, uint32_t beat)
{
    float s = seconds(p, beat), adv;
#ifdef BUCKET
    S.t = MA(0.03f, s - S.t, S.t);                                  /* the pot is turned by hand: about 50 ms */
    S.ph += turns(clampf(p[P_RATE], 0.05f, 10.0f), DT);
    float x = (float)(int32_t)S.ph * 4.6566e-10f, tri = 2.0f * (x < 0.0f ? -x : x) - 1.0f;
    adv = UNIT * DT / (S.t * MA(0.05f * k01(p[P_DEPTH]), tri, 1.0f));
#else
    float d0 = S.d, d1 = MA(0.012f, s * UNIT - d0, d0);
    S.r1 += 0.0091f * (noise(&S.seed) - S.r1);                      /* as in Three Heads */
    S.r2 += 0.36f * (noise(&S.seed) - S.r2);
    S.ph += turns(20.3f / 7.85f, DT), S.ph2 += turns(20.3f / 1.57f, DT);
    float w = k01(p[P_WOW]) * (0.10f * S.r1 + 0.003f * wave(S.ph)) + k01(p[P_FLUT]) * (0.0025f * wave(S.ph2) + 0.0037f * S.r2);
    adv = UNIT * DT * (1.0f + clampf(w, -0.03f, 0.03f));
    S.d = d0 + clampf(d1 - d0, -0.6f * adv, 1.5f * adv);            /* the slider cannot outrun the tape */
#endif
    S.x += (uint32_t)adv;
    S.blk++;
    key_[S.blk & (PL - 1)] = S.x + (uint32_t)S.d;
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
#ifdef PLEX
    float at = f0 * N + 3.65f;                                      /* delay of the oversampling filters */
#else
    float at = f0 * N;
#endif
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
        o[i] = S.k[i], S.k[i] = MA(0.2f, q[i] - o[i], o[i]), st[i] = (S.k[i] - o[i]) * (1.0f / N);
    filters(params);
    run(params, *beat);
    float *restrict x = W.x, *restrict y = W.y;
    head(y);
    if (!sane(y, N, 1e3f))
        zero(y, N);
    float dry = o[K_DRY], wet = o[K_WET], fb = o[K_FB], in = o[K_IN], lv = o[K_LV], s = o[K_ON], kx = o[K_X];
#ifdef BUCKET
    /* behind the chips: what the held steps of the slow clock take away, then the filters */
    float hold = clampf(1.0f - dsp_exp2(-1.44269504f * PIH * 0.45f * 4096.0f / (S.t * FS)), 0.0f, 1.0f), h = ST.p[0];
    for (int i = 0; i < N; i++)
        y[i] = h = MA(hold, y[i] - h, h);
    ST.p[0] = h;
    bq_block(&S.b[1], ST.z[1], y, N);
    bq_block(&S.b[2], ST.z[2], y, N);
    /* expander: gain = level / 0.455 (1 V p-p in, 0.7 out) */
    float e = ST.e2, a = 1.0f / 441.0f;
    for (int i = 0; i < N; i++) {
        float v = y[i], m = v < 0.0f ? -v : v;
        e = MA(a, m - e, e);
        e = e < 0.02f ? 0.02f : e;
        y[i] = v * MA(kx, MA(2.19780220f, e, -1.92f), 1.92f);
        kx += st[K_X];
    }
    ST.e2 = e;
    kx = o[K_X];
    float gain = in, dg = st[K_IN], l0 = ST.p[1], l1 = ST.p[2], pre = ST.p[3], f1 = ST.p[4], f2 = ST.p[5], f3 = ST.p[6];
    float *restrict b = buf;
    for (int i = 0; i < N; i++, b += 2) {
        float r = 22e3f + 1e5f * (gain - 0.22f), po = 1.0f / (1.0f + 27e-12f * FS * r);       /* 27p across the Level pot */
        l0 = MA(po, clampf(b[0], -8.0f, 8.0f) * gain - l0, l0), l1 = MA(po, clampf(b[1], -8.0f, 8.0f) * gain - l1, l1);
        float u = 6.5f * ftanh(l0 * 0.153846154f), v = 6.5f * ftanh(l1 * 0.153846154f), c = 0.5f * (u + v) * s;
        b[0] = MA(dry * s, u, (1.0f - s) * b[0]);
        b[1] = MA(dry * s, v, (1.0f - s) * b[1]);
        /* feedback: 0.47u, 1k with 47n, the pot, 22n into 200k */
        f1 = MA(0.0044f, y[i] - f1, f1);
        f2 = MA(0.412f, y[i] - f1 - f2, f2);
        float w = f2 * fb;
        f3 = MA(0.0052f, w - f3, f3);
        w -= f3;
        pre = MA(0.3148f, w - c - pre, pre);                        /* 2x - LP(x) for the guitar, LP for the echo; 2653 Hz */
        x[i] = MA(2.0f, c, pre);
        gain += dg, dry += st[K_DRY], fb += st[K_FB], s += st[K_ON];
    }
    ST.p[1] = l0, ST.p[2] = l1, ST.p[3] = pre, ST.p[4] = f1, ST.p[5] = f2, ST.p[6] = f3;
    /* compressor: its own output sets the gain (0.5 V p-p in, 1.17 out) */
    e = ST.e1;
    for (int i = 0; i < N; i++) {
        float g = MA(kx, 0.873f / e - 1.0f, 1.0f), v = clampf(x[i] * g, -6.5f, 6.5f), m = v < 0.0f ? -v : v;
        e = MA(a, m - e, e);
        e = e < 0.02f ? 0.02f : e;
        x[i] = v * 1.36f;                                           /* 51k / 75k, then IC3's gain of 2 */
        kx += st[K_X];
    }
    ST.e1 = e;
    bq_block(&S.b[0], ST.z[0], x, N);
    bq_block(&S.b[3], ST.z[3], x, N);
    uint32_t at = ((S.blk - 1) * N) & (TL - 1);
    for (int i = 0; i < N; i++)
        line[at + (uint32_t)i] = 2.2f * ftanh(x[i] * 0.454545455f) * (1.0f / 1.36f);
    bq_block(&S.b[4], ST.z[4], y, N);
    for (int i = 0; i < N; i++) {
        float w = 0.75f * wet * y[i], g = MA(MA((float)i, st[K_ON], o[K_ON]), lv - 1.0f, 1.0f);
        buf[2 * i] = MA(g, buf[2 * i], lv * w);
        buf[2 * i + 1] = MA(g, buf[2 * i + 1], lv * w);
        wet += st[K_WET], lv += st[K_LV];
    }
#else
    static const float hb[10] = { 0.0248394507f, 0.0948048085f, 0.198003097f, 0.319422563f, 0.445310385f, 0.565936357f, 0.676369701f, 0.775922618f, 0.867153707f, 0.95508803f };
    static float v2[2 * N];
    bq_block(&S.b[2], ST.z[2], y, N);                               /* the tape and the playback pair */
    bq_block(&S.b[3], ST.z[3], y, N);
    bq_block(&S.b[4], ST.z[4], y, N);
    float h = ST.p[0], f1 = ST.p[1], r1 = ST.p[2], f470 = ST.p[3];
    for (int i = 0; i < N; i++) {
        float u = buf[2 * i], v = buf[2 * i + 1], c;
        /* preamplifier Q5: bends the two halves differently */
        c = clampf(u, -8.0f, 8.0f) * kx, c = MA(0.08f * c, c > 4.0f ? 4.0f : c, c);
        float a = 1.8f * ftanh(c * 0.555555556f);
        c = clampf(v, -8.0f, 8.0f) * kx, c = MA(0.08f * c, c > 4.0f ? 4.0f : c, c);
        float b = 1.8f * ftanh(c * 0.555555556f), g = dry * s * (1.0f - 0.8f * (1.0f - 1.0f / kx));
        c = 0.5f * (a + b);
        buf[2 * i] = MA(g, a, (1.0f - s) * u);
        buf[2 * i + 1] = MA(g, b, (1.0f - s) * v);
        h = MA(0.00455f, c - h, h);                                 /* 32 Hz: 0.1u into 47k */
        x[i] = (c - h) * in * s * (1.0f - 0.8f * (1.0f - 1.0f / kx));
        /* playback coupling 20n; Sustain through 1n5 and 470k */
        r1 = MA(0.0125f, y[i] - r1, r1);
        y[i] -= r1;
        float w = y[i] * fb;
        f1 = MA(0.0316f, w - f1, f1);
        v2[i] = w - f1;
        kx += st[K_X], dry += st[K_DRY], s += st[K_ON], in += st[K_IN], fb += st[K_FB];
    }
    bq_block(&S.b[0], ST.z[0], x, N);                               /* only the guitar has the 2n across the trimmer */
    for (int i = 0; i < N; i++)
        x[i] += v2[i], v2[i] = x[i];
    bq_block(&S.b[1], ST.z[1], v2, N);
    up2(ST.up, hb, 5, v2, N);
    for (int i = 0; i < 2 * N; i++)
        v2[i] = 0.833333333f * ftanh(v2[i] * 1.2f);
    down2(ST.dn, hb, 5, v2, N);
    uint32_t at = ((S.blk - 1) * N) & (TL - 1);
    for (int i = 0; i < N; i++)
        line[at + (uint32_t)i] = v2[i];
    float ii = o[K_IN], iin = 1.0f / ii, di = (1.0f / S.k[K_IN] - iin) * (1.0f / N);
    for (int i = 0; i < N; i++) {
        f470 = MA(0.55f, y[i] - f470, f470);                        /* 470p on 60k */
        float w = wet * f470 * iin, g = MA(MA((float)i, st[K_ON], o[K_ON]), lv - 1.0f, 1.0f);
        buf[2 * i] = MA(g, buf[2 * i], lv * w);
        buf[2 * i + 1] = MA(g, buf[2 * i + 1], lv * w);
        wet += st[K_WET], lv += st[K_LV], iin += di;
    }
    ST.p[0] = h, ST.p[1] = f1, ST.p[2] = r1, ST.p[3] = f470;
#endif
    S.fill = S.fill < TL - N ? S.fill + N : TL;
}
