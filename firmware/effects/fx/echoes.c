/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Delays with a character of their own (DLY slot), one source for six effects. Our own code; none is a copy of a product's program.
 * -D RACK:  early digital. treble up (47k, 10k, 4n7), three pairs of poles (4.5 kHz, 8.9 kHz, 8.0 kHz by their parts), treble up
 *           again (47k, 22k, 2n7), NE570: out = sqrt(.396 V x in), 12 bits over 5 V, two pairs of poles (8.8, 15.8 kHz), NE570: out = in x mean / .378 V, treble down twice. The repeats go round from behind
 *           the expander into the compressor. Its .68 uF make 7 ms. The clock: 3 x 64 kbit are 16,384 samples of 12 bits, so 20 to 81 kHz
 *           over each of the three ranges; holding every sample that long costs treble (1.7 dB at 7 kHz at the longest), which is in. The images above 13 kHz are not.
 *           input amplifier of up to 30 (Preamp), treble up (43k, 22k, 1n), four pairs of poles (10.0, 14.8, 16.9, 17.6 kHz), 2.8 times, 12 bits at 64 kHz whose
 *           step is four times as coarse above 3.1 V, three pairs (14.8, 19.3, 17.5 kHz), treble down, the two switched filters. Repeats get their own, weaker treble boost (20k, 22k, 3n3, 2k2). The direct sound goes
 *           through the same input amplifier and two diodes at 8.8 V.
 *           treble up (33k, 10k, 2n7), three poles (15.0 and 26.7 kHz), treble up again into an NE570, 8 bits over 3.4 V, NE570, treble down, six
 *           poles; the repeats go round through 22k with 1n5, what is heard through 3k3, 1k and 27n, which undo the first boost. 65,536 samples: 33 kHz and up over each of three ranges.
 * -D DRUM:  four heads at 1/4, 2/4, 3/4 and 4/4 of Time, a drum that comes round after 2.84 x Time. the twelve head positions, Echo /
 *           Repeat / Swell, ours: the recording stage's treble (three times, up from 3.7 to 11 kHz, taken back behind the heads). The heads, the wire on the drum
 *           and the playback stage together. Wow, wear: ours.
 * -D OIL. From the EVO-1 drawing: the playback stage (47M | 47p over 1M) falls from 72 Hz on, so the disc is written with as much more treble and overloads there first.
 *           From a lab test of 1978: echoes gone soft above some 2 kHz, sooner with long times. The disc turns in 0.3 s whatever the Time and shakes the pitch as it goes. Leftover charge, heads: ours.
 * -D TAPS:  up to eight echoes in a pattern, spread over left and right.
 * -D SHIFT: every repeat moves by an interval, left and right apart, forwards or backwards. 2:1 compressor, 10 bits at
 *           33.5 kHz, filters with the drawn parts, a reader that runs through 1024 samples (30.6 ms) and starts over. The second output, normally the one heard, is the first one again out of the last quarter
 *           of the memory. At each start over the sound goes to the first output in 512 output samples and back in 512 more (counter, exclusive-ORs and resistors on HD910 page 3). The memory of the second
 *           can be 1024, 512 or 256 long (its two upper address lines can be held); only at 512 does its own jump fall where it is silent, at small intervals exactly, at large ones not quite, which is
 *           what the manual says of the glitches. The manual's text speaks of 1024, the delay mode's longest.
 * -D SWEEP: a resonant filter in the loop, moved by a slow oscillator, by steps, or by the playing. */
#include "../sdk/fx.h"
#if defined RACK
enum { P_MIX, P_TIME, P_FEED, P_MODEL, P_BAND, P_GRIT, P_RATE, P_DEPTH, P_INV, P_HOLD, P_WIDTH, P_SYNC, P_TRAIL, P_PRE, P_LOCUT, NK };
#elif defined DRUM
enum { P_MIX, P_TIME, P_FEED, P_HEADS, P_MODE, P_DRIVE, P_TONE, P_WOW, P_WEAR, P_SPREAD, P_SYNC, P_TRAIL, NK };
#elif defined OIL
enum { P_MIX, P_TIME, P_FEED, P_HEADS, P_WOW, P_MURK, P_REST, P_DRIVE, P_SPREAD, P_SYNC, P_TRAIL, NK };
#elif defined TAPS
enum { P_MIX, P_TIME, P_FEED, P_PATT, P_TAPS, P_SHAPE, P_SPREAD, P_LOCUT, P_HICUT, P_DEPTH, P_DUCK, P_SYNC, P_TRAIL, NK };
#elif defined SHIFT
enum { P_MIX, P_TIME, P_FEED, P_PL, P_PR, P_FINE, P_GRAIN, P_SMOOTH, P_STAY, P_REV, P_HICUT, P_WIDTH, P_SYNC, P_TRAIL, NK };
#else
enum { P_MIX, P_TIME, P_FEED, P_TYPE, P_FREQ, P_RES, P_DEPTH, P_RATE, P_SHAPE, P_ENV, P_WIDTH, P_SYNC, P_TRAIL, NK };
#endif

#if defined TAPS
#define TL (1u << 19)
#define LN 1
#else
#define TL (1u << 18)
#define LN 2
#endif
#if defined DRUM || defined OIL
#define MEDIUM
#define TMAX_ 1000.0f
#elif defined TAPS
#define TMAX_ 2000.0f
#else
#define TMAX_ 4000.0f
#endif
#define NH 9
static SLOW float line[LN][TL];
#ifdef RACK
#define NZ 28
#else
#define NZ 8
#endif
static struct { float d[NH], z[NZ][2], c[8], up[3][12], dn[3][12], wet, dry, feed, wid, fb, env, par[6], pan[2 * NH];
#ifdef DRUM
    float lead, de[3];
#endif
} ST;
static struct { uint32_t w, fill, ph, ph2, seed; int off, fresh, kind; float r1, r2, last; } S;
static struct { float x[2][N], y[2][N], t[2 * N]; } W;

static float samples(const float *p, uint32_t beat, float most)      /* Time in samples; long notes are halved until they fit */
{
    float ms = p[P_SYNC] >= 0.5f ? note_ms(p[P_TIME], beat) : p[P_TIME];
    ms = clampf(ms, 10.0f, 60000.0f);
    for (int i = 0; i < 6 && ms > most; i++)
        ms *= 0.5f;
    return clampf(ms, 10.0f, most) * (FS * 0.001f);
}

/* one block from a line at a gliding delay; samples older than what was recorded are silence */
static __attribute__((noinline)) void get(const float *restrict l, float d0, float d1, float *restrict o)
{
    float dd = (d1 - d0) * (1.0f / N);
    if ((float)S.fill < (d0 > d1 ? d0 : d1) + 4.0f) {
        for (int i = 0; i < N; i++) {
            float d = MA(dd, (float)i, d0);
            o[i] = d + 3.0f > (float)(S.fill + (uint32_t)i) ? 0.0f : tap(l, TL - 1, S.w + (uint32_t)i, d);
        }
        return;
    }
    taps(l, TL - 1, S.w, d0, dd, o, N);
}
/* reader k moves towards its place in about a third of a second, like a tape, and is read there */
static void reader(int k, const float *restrict l, float to, float *restrict o)
{
    to = clampf(to, N + 8.0f, TL - 300.0f);
    float d0 = S.fresh ? to : ST.d[k], e = to - d0, d1 = e < 0.02f && e > -0.02f ? to : d0 + clampf(e * 0.012f, -40.0f, 40.0f);
    if (d0 < N + 8.0f)
        d0 = d1 = to;
    get(l, d0, d1, o);
    ST.d[k] = d1;
}
/* a parameter that follows its knob in about 10 ms: value at the start of the block, step per sample */
static float glide(int k, float to, float *step)
{
    float a = S.fresh ? to : ST.par[k], b = MA(0.2f, to - a, a);
    ST.par[k] = b, *step = (b - a) * (1.0f / N);
    return a;
}
INL float limit(float x) { return 3.0f * ftanh(x * 0.33333333f); }
INL uint32_t at(int i) { return (S.w + (uint32_t)i) & (TL - 1); }

static void wipe(void)
{
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    S.fill = 0, S.off = 1, S.fresh = 1;
}

/* ------------------------------------------------------------------------------------------------ the six kinds: x in, y the echoes out, and the recording */
#if defined RACK
#include "rack.h"
INL void shelf(bq_t *k, float num, float den)                       /* (1 + num s) / (1 + den s) */
{
    float a = 2.0f * FS * num, b = 2.0f * FS * den, n = 1.0f / (1.0f + b);
    k->b0 = (1.0f + a) * n, k->b1 = (1.0f - a) * n, k->b2 = 0.0f, k->a1 = (1.0f - b) * n, k->a2 = 0.0f;
}
static void compact(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])
{
    static const float hz[5] = { 4467.8f, 8902.0f, 7997.6f, 8841.9f, 15759.0f }, qs[5] = { 0.652f, 1.74f, 2.95f, 0.739f, 2.6f };       /* the followers give .987 of what they get, which tames the peaks */
    bq_t k[5], e1, d1, e2, d2;
    float bw = clampf(p[P_BAND], 25.0f, 150.0f) * 0.01f, rate = clampf(p[P_RATE], 0.05f, 10.0f), dh, df;
    for (int i = 0; i < 5; i++)
        bq_low(&k[i], clampf(hz[i] * bw, 800.0f, 18000.0f), qs[i], FS);
    shelf(&e1, 267.9e-6f, 47e-6f), shelf(&d1, 47e-6f, 267.9e-6f), shelf(&e2, 186.3e-6f, 59.4e-6f), shelf(&d2, 59.4e-6f, 186.3e-6f);
    S.ph += turns(rate, N / FS);
    int hold = p[P_HOLD] >= 0.5f;
    float swing = hold ? 0.0f : 0.004f * k01(p[P_DEPTH]) * FS / (rate > 0.5f ? 2.0f * rate : 1.0f), step = 5.0f / 4096.0f * dsp_exp2(4.0f * k01(p[P_GRIT])), inv = 1.0f / step;
    float fb1 = k01(p[P_FEED]), h0 = glide(0, hold ? 1.0f : 0.0f, &dh), f0 = glide(1, (fb1 > 0.99f ? 1.0f : fb1) * (p[P_INV] >= 0.5f ? -1.0f : 1.0f), &df);
    if (hold)
        t = (float)(int)t;
    const float ka = 1.0f / 300.0f;                                 /* .68 uF on 10k */
    float khz = 16384.0f * 44.1f / t, a0;
    while (khz > 81.92f)
        khz *= 0.25f;
    khz = khz < 20.48f ? 20.48f : khz, a0 = 83.2f / (khz * khz);    /* 1 - sin(x) / x at 7 kHz over 2 (1 - cos) */
    for (int s = 0; s < 2; s++) {
        float *restrict r = W.t, *restrict v = W.t + N, *restrict l = line[s], *restrict o = y[s], (*z)[2] = ST.z + 9 * s;
        float q = (float)(int32_t)(S.ph + (s ? 0x40000000u : 0u)) * 4.6566e-10f, tri = 2.0f * (q < 0.0f ? -q : q) - 1.0f, e = clampf(ST.c[s], 1e-3f, 2.5f);
        reader(s, l, t + swing * (1.0f + tri), r);
        for (int i = 0; i < N; i++)
            o[i] = r[i];
        bq_block(&k[3], z[0], o, N), bq_block(&k[4], z[1], o, N);
        for (int i = 0; i < N; i++) {
            float a = o[i] < 0.0f ? -o[i] : o[i];
            o[i] = o[i] * e * (1.0f / 0.378f);
            e = MA(ka, a - e, e), e = e < 1e-3f ? 1e-3f : e;
        }
        ST.c[s] = e;
        bq_block(&d2, z[2], o, N);
        float s1 = ST.c[s + 6], s2 = ST.par[2 + s];
        for (int i = 0; i < N; i++) {
            float u = o[i];
            o[i] = MA(a0, u - 2.0f * s1 + s2, s1), s2 = s1, s1 = u;
        }
        ST.c[s + 6] = s1, ST.par[2 + s] = s2;
        for (int i = 0; i < N; i++)
            v[i] = 0.702f * x[s][i];
        bq_block(&e1, z[3], v, N), bq_block(&k[0], z[4], v, N), bq_block(&k[1], z[5], v, N), bq_block(&k[2], z[6], v, N);
        float h = h0, f = f0;
        for (int i = 0; i < N; i++) {
            v[i] = limit(MA(1.0f - h, v[i], f * o[i]));             /* op-amps at 9 V */
            h += dh, f += df;
        }
        bq_block(&e2, z[7], v, N);
        e = clampf(ST.c[s + 2], 1e-3f, 2.5f), h = h0;
        float lo = ST.c[s + 4];
        for (int i = 0; i < N; i++) {
            float u = v[i], a, g;
            lo = MA(0.0023f, u - lo, lo);                           /* coupling capacitors, 16 Hz */
            u = clampf((u - lo) * 0.396f / e, -2.5f, 2.5f);
            g = u * inv, u = (float)(int32_t)(g + (g < 0.0f ? -0.5f : 0.5f)) * step;
            a = u < 0.0f ? -u : u;
            e = MA(ka, a - e, e), e = e < 1e-3f ? 1e-3f : e;
            l[at(i)] = h > 0.999f ? r[i] : MA(h, r[i] - u, u);
            h += dh;
        }
        ST.c[s + 2] = e, ST.c[s + 4] = lo;
        bq_block(&d1, z[8], o, N);
        for (int i = 0; i < N; i++)
            o[i] *= 1.424f;
    }
}
INL float top(float bw) { return bw < 0.99f ? hz_pole(2000.0f * dsp_exp2(4.0f * bw - 1.0f)) : 1.0f; }      /*2, 4, 8 kHz at 25, 50, 75 */
/* what the two others share: clock that moves with the wave, the feedback and hold glides */
typedef struct { float t, dep, step, h0, dh, f0, df; } way_t;
static void way(const float *p, float t, float bits, way_t *w)
{
    float rate = clampf(p[P_RATE], 0.05f, 10.0f), fb1 = k01(p[P_FEED]), d = k01(p[P_DEPTH]);
    int hold = p[P_HOLD] >= 0.5f;
    S.ph += turns(rate, N / FS);
    w->t = hold ? (float)(int)t : t, w->dep = hold ? 0.0f : 0.3f * d * d;
    w->step = bits * dsp_exp2(4.0f * k01(p[P_GRIT]));
    w->h0 = glide(0, hold ? 1.0f : 0.0f, &w->dh), w->f0 = glide(1, (fb1 > 0.99f ? 1.0f : fb1) * (p[P_INV] >= 0.5f ? -1.0f : 1.0f), &w->df);
}
static void fetch(int s, const way_t *w, float *restrict r)
{
    float q = (float)(int32_t)(S.ph + (s ? 0x40000000u : 0u)) * 4.6566e-10f, tri = 2.0f * (q < 0.0f ? -q : q) - 1.0f;
    reader(s, line[s], w->t * MA(w->dep, tri, 1.0f), r);
}
static __attribute__((noinline)) void chain(const bq_t *k, int n, float (*restrict z)[2], float *restrict v)
{
    for (int i = 0; i < n; i++)
        bq_block(&k[i], z[i], v, N);
}

static __attribute__((noinline)) void rk(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])
{
    way_t w;
    float bw = clampf(p[P_BAND], 25.0f, 150.0f) * 0.01f, lo = clampf(p[P_LOCUT], 0.0f, 3.0f), dg;
    way(p, t, 1.92e-3f, &w);
    const float g0 = glide(4, 0.303f * (p[P_PRE] < 1.0f ? 50.0f : clampf(p[P_PRE], 1.0f, 100.0f)), &dg)        , inv = 1.0f / w.step;      /* 0: a patch from before this knob was there */
    S.r1 = g0, S.r2 = dg;
    const float ch = top(bw), cl = lo < 0.5f ? 0.0f : hz_pole(62.5f * dsp_exp2((float)(int)(lo + 0.5f)));
    for (int s = 0; s < 2; s++) {
        float *restrict r = W.t, *restrict v = W.t + N, *restrict l = line[s], *restrict o = y[s], (*z)[2] = ST.z + 14 * s, h = w.h0, f = w.f0, g = g0, a = ST.c[s], b = ST.c[2 + s];
        fetch(s, &w, r);
        for (int i = 0; i < N; i++)
            o[i] = r[i];
        chain(K_rk_b, N_RK_B, z, o);
        for (int i = 0; i < N; i++) {
            a = MA(ch, o[i] - a, a), b = MA(cl, a - b, b);
            o[i] = a - b;
            v[i] = g * x[s][i], g += dg;
        }
        ST.c[s] = a, ST.c[2 + s] = b;
        chain(K_rk_in, 1, z + N_RK_B, v);
        for (int i = 0; i < N; i++) {
            float q = bq_run(K_rk_fb, z[N_RK_B + 1], o[i]);
            v[i] = clampf(MA(1.0f - h, v[i], f * q), -13.5f, 13.5f);
            h += w.dh, f += w.df;
        }
        chain(K_rk_a, N_RK_A, z + N_RK_B + 2, v);
        h = w.h0;
        for (int i = 0; i < N; i++) {
            float u = clampf(2.8f * v[i], -13.5f, 13.5f), c = u > 3.1f || u < -3.1f ? 4.0f : 1.0f, q = u * inv * (c > 1.0f ? 0.25f : 1.0f);
            u = (float)(int32_t)(q + (q < 0.0f ? -0.5f : 0.5f)) * w.step * c * (1.0f / 2.8f);
            l[at(i)] = h > 0.999f ? r[i] : MA(h, r[i] - u, u);
            h += w.dh;
            o[i] *= 1.0f / 15.15f;
        }
    }
}

static __attribute__((noinline)) void eight_bit(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])
{
    way_t w;
    float bw = clampf(p[P_BAND], 25.0f, 150.0f) * 0.01f, khz = 65536.0f * 44.1f / t;
    way(p, t, 3.41f / 256.0f, &w);
    while (khz > 262.0f)                                            /* the two shorter ranges: an eighth, a hundred-and-twenty-eighth of the memory */
        khz *= 0.125f;
    khz = khz < 32.77f ? 32.77f : khz;
    const float inv = 1.0f / w.step, a0 = 83.2f / (khz * khz), ka = 1.0f / 207.0f;
    const float ch = top(bw);
    const float m0 = 330e-6f / 165e-6f, m1 = 1.0f - dsp_exp2(-1.44269504f / (165e-6f * FS));          /* what each NE570 measures: twice as much of the treble, from 480 Hz on */
    for (int s = 0; s < 2; s++) {
        float *restrict r = W.t, *restrict v = W.t + N, *restrict l = line[s], *restrict o = y[s], (*z)[2] = ST.z + 14 * s, h = w.h0, f = w.f0, e = clampf(ST.c[s], 1e-3f, 4.0f), q = z[11][0], s1 = z[13][0], s2 = z[13][1];
        fetch(s, &w, r);
        for (int i = 0; i < N; i++) {
            float u = r[i], a;
            o[i] = u * e * (1.0f / 0.651f);
            q = MA(m1, u - q, q), a = MA(m0, u - q, q), a = a < 0.0f ? -a : a;
            e = MA(ka, a - e, e), e = e < 1e-3f ? 1e-3f : e;
            u = o[i], o[i] = MA(a0, u - 2.0f * s1 + s2, s1), s2 = s1, s1 = u;
        }
        ST.c[s] = e, z[11][0] = q, z[13][0] = s1, z[13][1] = s2;
        chain(K_pds_b, N_PDS_B, z, o);
        s1 = ST.c[6 + s];
        for (int i = 0; i < N; i++)
            s1 = MA(ch, o[i] - s1, s1), o[i] = s1, v[i] = x[s][i];
        ST.c[6 + s] = s1;
        chain(K_pds_in, 1, z + 5, v);
        for (int i = 0; i < N; i++) {
            v[i] = 1.4f * ftanh(MA(1.0f - h, v[i], f * bq_run(&K_pds_fb[1], z[9], bq_run(K_pds_fb, z[8], o[i]))) * (1.0f / 1.4f));                         /* op-amps at 5 V */
            h += w.dh, f += w.df;
        }
        chain(K_pds_out, 1, z + 10, o);
        chain(K_pds_a, N_PDS_A, z + 6, v);
        h = w.h0, e = clampf(ST.c[2 + s], 1e-3f, 4.0f), q = z[12][0];
        float lo = ST.c[4 + s];
        for (int i = 0; i < N; i++) {
            float u = v[i], a;
            lo = MA(0.0023f, u - lo, lo);
            u = clampf((u - lo) * 0.651f / e, -1.7f, 1.7f), a = u * inv;
            u = (float)(int32_t)(a + (a < 0.0f ? -0.5f : 0.5f)) * w.step;
            q = MA(m1, u - q, q), a = MA(m0, u - q, q), a = a < 0.0f ? -a : a;
            e = MA(ka, a - e, e), e = e < 1e-3f ? 1e-3f : e;
            l[at(i)] = h > 0.999f ? r[i] : MA(h, r[i] - u, u);
            h += w.dh;
        }
        ST.c[2 + s] = e, ST.c[4 + s] = lo, z[12][0] = q;
    }
}
_Static_assert(N_PDS_B == 5 && N_PDS_A == 2 && N_PDS_FB == 2 && N_RK_A + N_RK_B == 10, "places in ST.z");
static void voice(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])
{
    int m = (int)(clampf(p[P_MODEL], 0.0f, 2.0f) + 0.5f);
    if (m != S.kind)
        zero(&ST.z[0][0], 2 * NZ), zero(ST.c, 8), zero(&ST.par[2], 2), S.kind = m;
    (m == 0 ? compact : m == 1 ? rk : eight_bit)(p, t, x, y);
}
#elif defined MEDIUM
INL float tube(float c) { c = MA(0.08f * c, c > 4.0f ? 4.0f : c, c); return 1.8f * ftanh(c * 0.555555556f); }
static const float hb[10] = { 0.0248394507f, 0.0948048085f, 0.198003097f, 0.319422563f, 0.445310385f, 0.565936357f, 0.676369701f, 0.775922618f, 0.867153707f, 0.95508803f };
static __attribute__((noinline)) void twice(int k, float *restrict v, float g0, float dg, float n0, float dn)      /* a tube stage at 88.2 kHz: gain into it, gain behind it */
{
    up2(ST.up[k], hb, 5, v, N);
    for (int i = 0; i < 2 * N; i++) {
        v[i] = tube(v[i] * g0) * n0;
        g0 += 0.5f * dg, n0 += 0.5f * dn;
    }
    down2(ST.dn[k], hb, 5, v, N);
}
static void voice(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])
{
    float *restrict v = W.t, *restrict l = line[0], sp = k01(p[P_SPREAD]), wow = k01(p[P_WOW]), dg, dn, dfb, g0, n0, back0;
    float drv = db2lin(0.24f * clampf(p[P_DRIVE], 0.0f, 100.0f)), sum[N];
    g0 = glide(0, drv, &dg), n0 = glide(1, 1.0f / (0.2f + 0.8f * drv), &dn);
    S.r1 += 0.0091f * (noise(&S.seed) - S.r1), S.r2 += 0.3f * (noise(&S.seed) - S.r2);
#ifdef DRUM
    /* which heads the twelve positions join, bit 0 the first */
    static const uint8_t sel[12] = { 1, 2, 4, 8, 3, 6, 12, 5, 10, 7, 14, 15 };
    static const float place[4] = { 0.25f, 0.5f, 0.75f, 1.0f };
    const float turn = 2.84f, wear = k01(p[P_WEAR]), rest = 0.35f * wear * wear;
    int prog = (int)(clampf(p[P_HEADS], 1.0f, 12.0f) + 0.5f) - 1, mode = (int)(clampf(p[P_MODE], 0.0f, 2.0f) + 0.5f), hear = mode == 2 ? 15 : sel[prog], back = mode == 0 ? 0 : sel[prog], nh = 4;
    S.ph += turns(FS / (turn * t), N / FS), S.ph2 += turns(FS / (turn * t) * 9.3f, N / FS);
    float dev = 1.0f + wow * (0.0045f * wave(S.ph) + 0.0011f * wave(S.ph2) + 0.05f * S.r1 + 0.0012f * S.r2), trem = 1.0f;
    float hz = 10500.0f - 6500.0f * wear;
#else
    static const uint8_t sel[4] = { 4, 6, 7, 5 };
    static const float place[4] = { 0.29f, 0.53f, 1.0f, 1.0f };
    const float turn = 1.0f + 0.3f * FS / t, rest = 0.6f * k01(p[P_REST]);        /* the leftover comes one turn after the echo */
    int hear = sel[(int)(clampf(p[P_HEADS], 0.0f, 3.0f) + 0.5f)], back = 4, nh = 3;
    S.ph += turns(1.0f / 0.3f, N / FS), S.ph2 += turns(2.0f / 0.3f, N / FS);
    float a = wave(S.ph), dev = 1.0f + wow * (0.014f * a + 0.0035f * wave(S.ph2 + 0x30000000u) + 0.07f * S.r1), trem = 1.0f + 0.22f * wow * wave(S.ph + 0x50000000u);
    float hz = 5000.0f * dsp_exp2(-2.0f * k01(p[P_MURK])) / (1.0f + t * (0.5f / (0.33f * FS)));
#endif
    int nb = 0, nr = 0;
    for (int k = 0; k < nh; k++)
        nb += back >> k & 1, nr += hear >> k & 1;
    float fb = 1.25f * k01(p[P_FEED]) / (float)(nb ? nb : 1), f0 = glide(2, nb ? fb : 0.0f, &dfb), loud = nr > 1 ? 1.0f / fsqrt((float)nr) : 1.0f;
    for (int i = 0; i < N; i++)
        y[0][i] = y[1][i] = sum[i] = 0.0f;
    for (int k = 0; k < nh; k++) {
        /* switched heads fade; the places stay warm so that a switch does not bend the pitch */
        float w = hear >> k & 1 ? loud : 0.0f, lg = w * (k & 1 ? 1.0f - sp : 1.0f), rg = w * (k & 1 ? 1.0f : 1.0f - sp), a = ST.pan[2 * k], b = ST.pan[2 * k + 1], u = ST.c[k], uu = back >> k & 1 ? 1.0f : 0.0f;
        if (S.fresh)
            a = lg, b = rg, u = uu;
        float da = (lg - a) * (0.2f / N), db = (rg - b) * (0.2f / N), du = (uu - u) * (0.2f / N);
        reader(k, l, t * place[k] * dev, v);
        for (int i = 0; i < N; i++) {
            y[0][i] = MA(a, v[i], y[0][i]), y[1][i] = MA(b, v[i], y[1][i]), sum[i] = MA(u, v[i], sum[i]);
            a += da, b += db, u += du;
        }
        ST.pan[2 * k] = a, ST.pan[2 * k + 1] = b, ST.c[k] = u;
    }
    reader(4, l, t * turn * dev, v);                                /* what the eraser left, one turn later */
    bq_t q;
    bq_low(&q, hz, 0.7f, FS);
#ifdef OIL
    const float kp = 0.0102061f, ku = 13.93f;                       /* 72 Hz; the playback stage, one at 1 kHz */
    float p0 = ST.c[6], p1 = ST.c[7], p2 = ST.z[7][1], c0 = ST.z[6][0], c1 = ST.z[6][1], c2 = ST.z[7][0];
    for (int i = 0; i < N; i++) {
        p0 = MA(kp, y[0][i] - p0, p0), p1 = MA(kp, y[1][i] - p1, p1), p2 = MA(kp, sum[i] - p2, p2);
        c0 = MA(0.0043f, p0 - c0, c0), c1 = MA(0.0043f, p1 - c1, c1), c2 = MA(0.0043f, p2 - c2, c2);         /* 30 Hz: coupling capacitors */
        y[0][i] = ku * (p0 - c0), y[1][i] = ku * (p1 - c1), sum[i] = ku * (p2 - c2);
    }
    ST.z[6][0] = c0, ST.z[6][1] = c1, ST.z[7][0] = c2;
    ST.c[6] = p0, ST.c[7] = p1, ST.z[7][1] = p2;
    bq_block(&q, ST.z[4], sum, N);
#endif
    back0 = 1.0f / (g0 * n0);
#ifdef DRUM
    float ld = ST.lead;
    const float kl = hz_pole(11000.0f), kd = hz_pole(3666.7f);
    bq_t hp;
    bq_high(&hp, 130.0f, 0.5f, FS);
    float d0 = ST.de[0];
#else
    float lo = ST.c[4], h = ST.c[5], was = ST.c[3];
    const float hh = hz_pole(1.2f * hz);
#endif
    for (int i = 0; i < N; i++) {                                   /* recording: guitar, repeats, the remains */
#ifdef DRUM
        d0 = MA(kd, sum[i] - d0, d0);                               /* the lift of the recording stage taken back */
        sum[i] = MA(f0 * back0, MA(0.33333333f, sum[i] - d0, d0), 0.5f * (x[0][i] + x[1][i]));
        f0 += dfb;
    }
    ST.de[0] = d0;
    bq_block(&hp, ST.z[2], sum, N), bq_block(&q, ST.z[3], sum, N);
    for (int i = 0; i < N; i++) {
        float s = sum[i];
        ld = MA(kl, s - ld, ld);
        v[i] = MA(back0, rest * v[i], MA(2.0f, s - ld, s));
    }
#else
        float u = 0.5f * (x[0][i] + x[1][i]), s = MA(f0 * back0, limit(sum[i]), u);          /* the playback transistor's own end */
        lo = MA(0.0085f, s - lo, lo);                               /* 60 Hz */
        s -= lo;
        h = MA(hh, s - h, h);
        v[i] = MA(back0, rest * v[i], (h - (1.0f - kp) * was) * (1.0f / (kp * ku)));         /* the recording side: its exact opposite */
        was = h;
        f0 += dfb;
    }
    ST.c[4] = lo, ST.c[5] = h, ST.c[3] = was;
#endif
#ifdef DRUM
    ST.lead = ld;
#endif
    twice(0, v, g0, dg, n0, dn);
    for (int i = 0; i < N; i++)
        l[at(i)] = v[i];
#ifdef DRUM
    float tn = 0.01f * (clampf(p[P_TONE], 0.0f, 100.0f) - 50.0f), gb = db2lin(-18.0f * tn), gt = db2lin(18.0f * tn), z0 = ST.c[6], z1 = ST.c[7], e0 = ST.de[1], e1 = ST.de[2];
    for (int i = 0; i < N; i++) {                                   /* one knob from bass to treble, about 700 Hz */
        e0 = MA(kd, y[0][i] - e0, e0), e1 = MA(kd, y[1][i] - e1, e1);
        y[0][i] = MA(0.33333333f, y[0][i] - e0, e0), y[1][i] = MA(0.33333333f, y[1][i] - e1, e1);
        z0 = MA(0.095f, y[0][i] - z0, z0), z1 = MA(0.095f, y[1][i] - z1, z1);
        y[0][i] = MA(gb, z0, gt * (y[0][i] - z0)), y[1][i] = MA(gb, z1, gt * (y[1][i] - z1));
    }
    ST.c[6] = z0, ST.c[7] = z1, ST.de[1] = e0, ST.de[2] = e1;
#else
    bq_block(&q, ST.z[0], y[0], N), bq_block(&q, ST.z[1], y[1], N);
#endif
    if (S.fresh)
        S.last = trem;
    float dt = (trem - S.last) * (1.0f / N), tr = S.last;
    for (int i = 0; i < N; i++)
        y[0][i] *= tr, y[1][i] *= tr, tr += dt;
    S.last = trem;
}
#elif defined TAPS
/* places in quarter notes, 0 = no more; the last number of a row is the length of the loop */
static const float patt[12][NH] = {
    { 0.5f, 1.0f, 1.5f, 2.0f, 2.5f, 3.0f, 3.5f, 4.0f, 4.0f },                                   /* 1 eighths */
    { 0.75f, 1.5f, 2.25f, 3.0f, 0, 0, 0, 0, 3.0f },                                             /* 2 dotted eighths */
    { 0.75f, 1.0f, 1.75f, 2.0f, 2.75f, 3.0f, 3.75f, 4.0f, 4.0f },                               /* 3 dotted eighth and quarter */
    { 0.5f, 0.75f, 1.0f, 1.5f, 1.75f, 2.0f, 0, 0, 2.0f },                                       /* 4 gallop */
    { 0.33333333f, 0.66666667f, 1.0f, 1.33333333f, 1.66666667f, 2.0f, 0, 0, 2.0f },             /* 5 triplets */
    { 0.66666667f, 1.0f, 1.66666667f, 2.0f, 2.66666667f, 3.0f, 3.66666667f, 4.0f, 4.0f },       /* 6 shuffle */
    { 0.75f, 1.5f, 2.5f, 3.0f, 4.0f, 0, 0, 0, 4.0f },                                           /* 7 clave */
    { 0.146f, 0.236f, 0.382f, 0.618f, 1.0f, 1.618f, 2.618f, 0, 2.618f },                        /* 8 golden ratio: slowing down */
    { 1.0f, 1.618f, 2.0f, 2.236f, 2.382f, 2.472f, 2.528f, 2.562f, 2.618f },                     /* 9 the same turned round: speeding up */
    { 0.25f, 0.5f, 0.75f, 1.0f, 1.25f, 1.5f, 1.75f, 2.0f, 2.0f },                               /* 10 sixteenths */
    { 0.11f, 0.17f, 0.29f, 0.41f, 0.53f, 0.67f, 0.83f, 1.0f, 1.0f },                            /* 11 cluster */
    { 0.25f, 0.75f, 1.0f, 1.75f, 2.5f, 3.0f, 3.25f, 3.75f, 4.0f } };                            /* 12 broken */
static void voice(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])
{
    static const float side[8] = { -0.6f, 0.6f, -1.0f, 1.0f, -0.3f, 0.3f, -0.8f, 0.8f };
    const float *r = patt[(int)(clampf(p[P_PATT], 1.0f, 12.0f) + 0.5f) - 1];
    float *restrict v = W.t, *restrict l = line[0], g[8], pw = 0.0f, sp = k01(p[P_SPREAD]), sh = k01(p[P_SHAPE]), dep = 0.0016f * FS * k01(p[P_DEPTH]), df;
    int n = 0, most = (int)(clampf(p[P_TAPS], 1.0f, 8.0f) + 0.5f);
    while (n < 8 && r[n] > 0.0f)
        n++;
    n = n > most ? most : n;
    for (int k = 0; k < n; k++) {                                   /* Shape: 0 dying away, 50 level, 100 growing */
        float u = n > 1 ? (float)k / (float)(n - 1) : 0.0f;
        g[k] = sh < 0.5f ? 1.0f - (1.0f - 2.0f * sh) * 0.85f * u : 1.0f - (2.0f * sh - 1.0f) * 0.85f * (1.0f - u);
        pw = MA(g[k], g[k], pw);
    }
    pw = clampf(MA(0.15f, (float)(n - 1), 1.0f) / fsqrt(pw + 1e-9f), 0.0f, 1.0f);
    S.ph += turns(0.7f, N / FS);
    for (int i = 0; i < N; i++)
        y[0][i] = y[1][i] = 0.0f;
    for (int k = 0; k < 8; k++) {
        float w = k < n ? g[k] * pw : 0.0f, pn = sp * side[k], lg = w * (pn > 0.0f ? 1.0f - pn : 1.0f), rg = w * (pn < 0.0f ? 1.0f + pn : 1.0f), a = ST.pan[2 * k], b = ST.pan[2 * k + 1];
        if (S.fresh)
            a = lg, b = rg;
        if (k >= n && a < 1e-5f && b < 1e-5f) {
            ST.d[k] = 0.0f, ST.pan[2 * k] = ST.pan[2 * k + 1] = 0.0f;
            continue;
        }
        float da = (lg - a) * (0.2f / N), db = (rg - b) * (0.2f / N);
        reader(k, l, (k < n ? r[k] * t : ST.d[k]) + dep * wave(S.ph + 0x30000000u * (uint32_t)k), v);
        for (int i = 0; i < N; i++) {
            y[0][i] = MA(a, v[i], y[0][i]), y[1][i] = MA(b, v[i], y[1][i]);
            a += da, b += db;
        }
        ST.pan[2 * k] = a, ST.pan[2 * k + 1] = b;
    }
    reader(8, l, r[8] * t, v);
    float fb1 = k01(p[P_FEED]), f = glide(0, fb1 > 0.99f ? 1.0f : fb1, &df), lo = hz_pole(clampf(p[P_LOCUT], 20.0f, 1000.0f)), hi = hz_pole(clampf(p[P_HICUT], 1000.0f, 16000.0f));
    float z0 = ST.c[0], z1 = ST.c[1];
    for (int i = 0; i < N; i++) {                                   /* the filters sit in front of the line: the first echo is already coloured */
        float u = MA(f, v[i], 0.5f * (x[0][i] + x[1][i]));
        z0 = MA(lo, u - z0, z0), u -= z0;
        z1 = MA(hi, u - z1, z1);
        l[at(i)] = limit(z1);
        f += df;
    }
    ST.c[0] = z0, ST.c[1] = z1;
}
#elif defined SHIFT
/* where the grain that starts now fits best to the one that is sounding: 64 places, 32 points each */
static __attribute__((noinline)) float seek(const float *restrict l, uint32_t w, float now, float next)
{
    uint32_t a = w - (uint32_t)now, b = w - (uint32_t)next;
    float best = 0.0f, win = 1e-6f;
    for (uint32_t o = 0; o < 512; o += 8) {
        float c = 0.0f, e = 1e-6f;
        for (uint32_t j = 0; j < 32; j++) {
            uint32_t q = j * 19u;
            float u = l[(a - q) & (TL - 1)], v = l[(b - o - q) & (TL - 1)];
            c = MA(u, v, c), e = MA(v, v, e);
        }
        c = c > 0.0f ? c * c / e : 0.0f;
        if (c > win * 1.02f)
            win = c, best = (float)o;
    }
    return best;
}
static void doubler(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])
{
    const float full = 1024.0f * FS / 33500.0f, ka = 1.0f / 441.0f, st = 5.0f / 512.0f;
    float df, dw, fb1 = k01(p[P_FEED]), f0 = glide(0, fb1 > 0.99f ? 1.0f : fb1, &df), k0 = glide(1, p[P_STAY] >= 0.5f ? 1.0f : 0.0f, &dw), hi = hz_pole(clampf(p[P_HICUT], 1000.0f, 16000.0f)), fine = clampf(p[P_FINE], -50.0f, 50.0f);
    bq_t a, b, c;                                                   /* 12.5k (the HF trimmer, set for a straight 12 kHz), 620, 30n, 510p; 6k8, 4k7, 3n9, 2n2; behind: 18k, 18k, 1n, 330p */
    bq_low(&a, 14600.0f, 1.63f, FS), bq_low(&b, 9609.0f, 0.654f, FS), bq_low(&c, 15392.0f, 0.87f, FS);
    if (S.kind != 1)
        S.kind = 1, S.fill = 0, S.fresh = 1;                        /* what is on the line was written another way */
    for (int s = 0; s < 2; s++) {
        float semi = clampf(p[s ? P_PR : P_PL], -24.0f, 24.0f) + (s ? -0.01f : 0.01f) * fine, ratio = dsp_exp2(semi * (1.0f / 12.0f)), v = 1.0f - ratio, late = 0.5f * full, run = 0.5f * full / ratio;
        float *restrict l = line[s], *restrict o = y[s], *restrict r = W.t, *restrict w = W.t + N, ptr = ST.c[s], since = ST.c[2 + s], e = clampf(ST.c[4 + s], 1e-3f, 4.0f), h = ST.c[6 + s];
        if (S.fresh)
            ptr = 0.5f * full, since = 1e5f;
        int same = semi < 0.005f && semi > -0.005f;
        for (int i = 0; i < N; i++) {
            uint32_t now = S.w + (uint32_t)i;
            float have = (float)(S.fill + (uint32_t)i) - 3.0f, base = clampf(t, N + 6.0f, TL - 6000.0f), da = base + ptr, db, g, u, m;
            ptr = same ? ptr * 0.9995f : ptr + v, since += since < 1e5f ? 1.0f : 0.0f;
            if (ptr >= full || ptr < 0.0f)
                ptr += ptr < 0.0f ? full : -full, since = 0.0f, da = base + ptr;
            /* B is what A gave 15.3 ms ago: until its jump has come it is still on the old run */
            db = base + ptr - v * late + late;
            db += since < late ? (v < 0.0f ? -full : full) : 0.0f;
            db = clampf(db, N + 6.0f, TL - 700.0f);
            g = since < run ? since / run : since < 2.0f * run ? 2.0f - since / run : 0.0f;
            m = same ? 0.0f : 1.0f - g;
            u = da < have ? tap(l, TL - 1, now, da) : 0.0f;
            u = MA(m, (db < have ? tap(l, TL - 1, now, db) : 0.0f) - u, u);
            o[i] = u * e * 2.5f, m = u < 0.0f ? -u : u;
            e = MA(ka, m - e, e), e = e < 1e-3f ? 1e-3f : e;
        }
        ST.c[s] = ptr, ST.c[2 + s] = since, ST.c[4 + s] = e;
        bq_block(&c, ST.z[s], o, N);
        reader(s, l, t, r);
        float f = f0, k = k0;
        for (int i = 0; i < N; i++) {
            h = MA(hi, o[i] - h, h), o[i] = h;
            w[i] = limit(MA(f, MA(k, r[i] * 0.4f - h, h), x[s][i]));
            f += df, k += dw;
        }
        ST.c[6 + s] = h;
        bq_block(&a, ST.z[2 + s], w, N), bq_block(&b, ST.z[4 + s], w, N);
        e = clampf(ST.z[6 + s][0], 1e-3f, 4.0f);
        for (int i = 0; i < N; i++) {
            float u = clampf(w[i] * 0.4f / e, -2.5f, 2.5f), g = u * (1.0f / st), m;
            u = (float)(int32_t)(g + (g < 0.0f ? -0.5f : 0.5f)) * (0.5f * st) * 2.0f, m = u < 0.0f ? -u : u;
            e = MA(ka, m - e, e), e = e < 1e-3f ? 1e-3f : e;
            l[at(i)] = u;
        }
        ST.z[6 + s][0] = e;
    }
}
static void voice(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])
{
    if (p[P_SMOOTH] >= 1.5f) {
        doubler(p, t, x, y);
        return;
    }
    if (S.kind)
        S.kind = 0, S.fill = 0, S.fresh = 1;
    float df, dw, fb1 = k01(p[P_FEED]), f0 = glide(0, fb1 > 0.99f ? 1.0f : fb1, &df), stay = glide(1, p[P_STAY] >= 0.5f ? 1.0f : 0.0f, &dw), hi = hz_pole(clampf(p[P_HICUT], 1000.0f, 16000.0f));
    int rev = p[P_REV] >= 0.5f, smooth = p[P_SMOOTH] >= 0.5f;
    float gl = clampf(p[P_GRAIN], 10.0f, 500.0f) * (FS * 0.001f), fine = clampf(p[P_FINE], -50.0f, 50.0f);
    for (int s = 0; s < 2; s++) {
        float semi = clampf(p[s ? P_PR : P_PL], -24.0f, 24.0f) + (s ? -0.01f : 0.01f) * fine, ratio = dsp_exp2(semi * (1.0f / 12.0f)), v = rev ? 1.0f + ratio : 1.0f - ratio;       /* how fast the reader falls behind */
        float *restrict l = line[s], *restrict o = y[s], *restrict r = W.t;
        /* a grain sounds for two lengths, fading in and out; in its middle it reads t back */
        float len = clampf(0.9f * (t - N) / (v < 0.0f ? (v < -1.0f ? -v : 1.0f) : v > 1.0f ? v : 1.0f), 200.0f, gl);
        float ph = ST.c[s], st = 1.0f / len;
        int same = !rev && semi < 0.005f && semi > -0.005f;
        for (int i = 0; i < N; i++) {
            if (S.fresh && !i)
                ph = 0.0f, ST.c[2 + s] = ST.c[4 + s] = t - 0.5f * v * len;
            float d0 = ST.c[2 + s], d1 = ST.c[4 + s];               /* the older and the newer grain */
            float g = ph * ph * (3.0f - 2.0f * ph);
            d0 = clampf(d0, N + 6.0f, TL - 700.0f), d1 = clampf(d1, N + 6.0f, TL - 700.0f);
            uint32_t w = S.w + (uint32_t)i;
            float have = (float)(S.fill + (uint32_t)i) - 3.0f, a = d0 < have ? tap(l, TL - 1, w, d0) : 0.0f, b = d1 < have ? tap(l, TL - 1, w, d1) : 0.0f;
            o[i] = MA(g, b - a, a);
            d0 += v, d1 += v, ph += st;
            if (ph >= 1.0f) {
                ph = 0.0f, d0 = d1;
                float nx = same ? t : clampf(t - v * len, N + 6.0f, TL - 1300.0f);
                if (smooth && !same && !rev && nx + 1200.0f < (float)S.fill) {
                    nx = nx > N + 270.0f ? nx - 256.0f : nx;
                    nx += seek(l, S.w + (uint32_t)i, d0, nx);
                }
                d1 = same && d0 - t < 0.5f && t - d0 < 0.5f ? d0 : nx;
            }
            ST.c[2 + s] = d0, ST.c[4 + s] = d1;
        }
        ST.c[s] = ph;
        reader(s, l, t, r);
        float f = f0, k = stay, h = ST.c[6 + s];
        for (int i = 0; i < N; i++) {                               /* Stay: the loop goes round unshifted */
            h = MA(hi, o[i] - h, h);
            o[i] = h;
            l[at(i)] = MA(f, MA(k, r[i] - h, h), x[s][i]);
            l[at(i)] = limit(l[at(i)]);
            f += df, k += dw;
        }
        ST.c[6 + s] = h;
    }
}
#else
static void voice(const float *p, float t, float (*restrict x)[N], float (*restrict y)[N])
{
    int type = (int)(clampf(p[P_TYPE], 0.0f, 2.0f) + 0.5f), shape = (int)(clampf(p[P_SHAPE], 0.0f, 2.0f) + 0.5f);
    float rate = clampf(p[P_RATE], 0.05f, 10.0f), Q = 0.6f * dsp_exp2(4.4f * k01(p[P_RES])), k = 1.0f / Q, nrm = Q > 1.0f ? 1.0f / fsqrt(Q) : 1.0f, loop = type == 1 ? 1.0f : Q > 1.0f ? 1.0f / Q : 1.0f, pk = 0.0f, df;
    float fb1 = k01(p[P_FEED]), f0 = glide(0, (fb1 > 0.99f ? 1.0f : fb1) * loop, &df), dn, n0 = glide(1, nrm * (type == 1 ? 1.5f : 1.0f), &dn), dep = 2.5f * k01(p[P_DEPTH]);
    for (int i = 0; i < N; i++) {
        float a = x[0][i] + x[1][i];
        a = a < 0.0f ? -a : a;
        pk = a > pk ? a : pk;
    }
    ST.env = pk > ST.env ? MA(0.25f, pk - ST.env, ST.env) : MA(0.008f, pk - ST.env, ST.env);
    uint32_t p0 = S.ph;
    S.ph += turns(rate, N / FS);
    if (S.ph < p0)
        S.r1 = noise(&S.seed), S.r2 = noise(&S.seed);
    for (int s = 0; s < 2; s++) {
        float *restrict o = y[s], *restrict l = line[s], m;
        uint32_t ph = S.ph + (s ? 0x40000000u : 0u);
        if (shape == 0)
            m = wave(ph);
        else if (shape == 1)
            m = (float)(int32_t)ph * 4.6566e-10f, m = m > 0.9f ? m - 20.0f * (m - 0.9f) : m;       /* rising, with a short way back */
        else
            m = s ? S.r2 : S.r1;
        float oct = MA(dep, m, 0.045f * clampf(p[P_ENV], -100.0f, 100.0f) * clampf(ST.env * 1.5f, 0.0f, 1.0f)), a = S.fresh ? oct : ST.par[2 + s], b = MA(shape == 2 ? 0.12f : 0.35f, oct - a, a), sn, cs;
        ST.par[2 + s] = b;
        dsp_sincos(DSP_PI / FS * clampf(clampf(p[P_FREQ], 60.0f, 8000.0f) * dsp_exp2(b), 60.0f, 14000.0f), &sn, &cs);
        float g1 = sn / cs, g = ST.par[4 + s];
        if (S.fresh)
            g = g1;
        ST.par[4 + s] = g1;
        float dg = (g1 - g) * 0.25f, z1 = ST.z[s][0], z2 = ST.z[s][1], f = f0, q = n0;
        reader(s, l, t, o);
        for (int j = 0; j < 4; j++) {
            g += dg;
            float a1 = 1.0f / MA(g, g + k, 1.0f), a2 = g * a1, a3 = g * a2;
            for (int i = 16 * j; i < 16 * j + 16; i++) {
                float v3 = o[i] - z2, v1 = MA(a1, z1, a2 * v3), v2 = MA(a3, v3, MA(a2, z1, z2)), r;
                z1 = 2.0f * v1 - z1, z2 = 2.0f * v2 - z2;
                r = type == 0 ? v2 : type == 1 ? k * v1 : o[i] - MA(k, v1, v2);
                l[at(i)] = limit(MA(f, r, x[s][i]));
                o[i] = q * r;
                f += df, q += dn;
            }
        }
        ST.z[s][0] = z1, ST.z[s][1] = z2;
    }
}
#endif

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    S.w = 0, S.ph = S.ph2 = 0, S.seed = 1, S.r1 = S.r2 = S.last = 0.0f;
    wipe();
    float m = k01(params[P_MIX]);
    ST.dry = m < 0.5f ? 1.0f : 2.0f - 2.0f * m, ST.wet = m < 0.5f ? 2.0f * m : 1.0f;
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    (void)key;
    int on = *enable != 0;
    if (n != N)
        return;
    if (!on && params[P_TRAIL] < 0.5f) {
        if (!S.off)
            wipe();
        ST.feed = 0.0f;
        return;
    }
    if (S.off) {
        float m = k01(params[P_MIX]);
        ST.dry = 1.0f, ST.wet = m < 0.5f ? 2.0f * m : 1.0f;
        S.off = 0;
    }
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e6f)) {
        ctl(params, beat);
        S.off = 0;
    }
#ifdef TAPS
    const float *r = patt[(int)(clampf(params[P_PATT], 1.0f, 12.0f) + 0.5f) - 1];
    float t = samples(params, *beat, clampf((TL - 400.0f) * 1000.0f / FS / r[8], 10.0f, TMAX_));
#else
    float t = samples(params, *beat, TMAX_);
#endif
    float (*x)[N] = W.x, (*y)[N] = W.y, in = ST.feed, di = ((on ? 1.0f : 0.0f) - in) * (0.25f / N);
    for (int i = 0; i < N; i++) {
        x[0][i] = clampf(buf[2 * i], -8.0f, 8.0f) * in, x[1][i] = clampf(buf[2 * i + 1], -8.0f, 8.0f) * in;
        in += di;
    }
    ST.feed = in;
    voice(params, t, x, y);
    S.w += N, S.fresh = 0;
    S.fill = S.fill < TL - N ? S.fill + N : TL;
    float mix = k01(params[P_MIX]), duck = 0.0f, wide = 1.0f;
#ifdef TAPS
    float pk = 0.0f;
    for (int i = 0; i < N; i++) {
        float a = x[0][i] + x[1][i];
        a = a < 0.0f ? -a : a;
        pk = a > pk ? a : pk;
    }
    ST.env = pk > ST.env ? MA(0.3f, pk - ST.env, ST.env) : MA(0.006f, pk - ST.env, ST.env);
    duck = k01(params[P_DUCK]) * clampf(ST.env * 6.0f, 0.0f, 1.0f);
#endif
#ifndef MEDIUM
#ifndef TAPS
    wide = k01(params[P_WIDTH]);
#endif
#else
    /* the input tube colours the guitar as well; without Drive it is left alone */
    float want = params[P_DRIVE] >= 0.5f && on ? 1.0f : 0.0f, amt = ST.env, dm = (want - amt) * (0.2f / N);
    if (want > 0.0f || amt > 1e-4f) {
        float drv = ST.par[0], nrm = ST.par[1];
        for (int s = 0; s < 2; s++) {
            float *restrict v = W.t, a = amt;
            for (int i = 0; i < N; i++)
                v[i] = clampf(buf[2 * i + s], -8.0f, 8.0f);
            twice(1 + s, v, drv, 0.0f, nrm, 0.0f);
            for (int i = 0; i < N; i++) {
                buf[2 * i + s] = MA(a, v[i] - buf[2 * i + s], buf[2 * i + s]);
                a += dm;
            }
        }
        amt = MA(dm, N, amt);
    } else
        amt = 0.0f;
    ST.env = amt;
#endif
#ifdef RACK
    if (S.kind == 1 && on) {                                        /*its input amplifier and two diodes at 8.8 V */
        for (int s = 0; s < 2; s++) {
            float g = S.r1;
            for (int i = 0; i < N; i++) {
                float v = clampf(buf[2 * i + s], -8.0f, 8.0f) * g, q = v * v * (1.0f / 77.4f), a = MA(q * q, q * q, 1.0f);
                a *= frsqrt(a), a *= frsqrt(a);
                buf[2 * i + s] = v * frsqrt(a) * (1.0f / 15.15f), g += S.r2;
            }
        }
    }
#endif
    float wet = ST.wet, dry = ST.dry, wid = ST.wid, dw = ((mix < 0.5f ? 2.0f * mix : 1.0f) * (1.0f - 0.9f * duck) - wet) * (0.25f / N), dd = ((!on || mix < 0.5f ? 1.0f : 2.0f - 2.0f * mix) - dry) * (0.25f / N), dwi = (wide - wid) * (0.25f / N);
    for (int i = 0; i < N; i++) {
        float m = 0.5f * (y[0][i] + y[1][i]), s = 0.5f * (y[0][i] - y[1][i]) * wid;
        buf[2 * i] = MA(dry, buf[2 * i], wet * (m + s));
        buf[2 * i + 1] = MA(dry, buf[2 * i + 1], wet * (m - s));
        wet += dw, dry += dd, wid += dwi;
    }
    ST.wet = wet, ST.dry = dry, ST.wid = wid;
}
