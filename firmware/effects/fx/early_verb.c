/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The first digital studio reverbs (RVB slot), one source for two effects. Our own code, after published descriptions; not a copy of a product's program.
 * Both run at 22.05 kHz, as the originals ran near 20 to 24 kHz: the darkness is part of the sound. Conv puts their 12-bit converter with its range switch in front and behind.
 *
 * -D FIRST: the FIRST 250). Fifteen loops side by side, each a long delay with taps on the way and a short all-pass in the loop; three taps
 *   of the input fill the start; the loops' ends jump at random between nearby places, faded, so that no tone stays. ours are primes, each some 5 % longer than the last,
 *   and all of them together 334 ms, because the machine's whole memory was 8192 samples at 24 kHz, 341 ms (D.
 * -D LEX: the ring with all-passes and two long delays on each side that J. */
#include "../sdk/fx.h"
#ifdef FIRST
enum { P_MIX, P_DECAY, P_PRE, P_BASS, P_TREBLE, P_MOD, P_CONV, P_LOCUT, P_HICUT, P_WIDTH, P_TRAIL, NK };
#define LOWCUT clampf(p[P_LOCUT], 20.0f, 1000.0f)
#else
enum { P_MIX, P_PROG, P_DECAY, P_BASS, P_XOVER, P_TREBLE, P_PRE, P_DEPTH, P_DIFF, P_MOD, P_CONV, P_HICUT, P_WIDTH, P_TRAIL, NK };
#define LOWCUT 60.0f
#endif
#define HF 22050.0f
#define M 32
#define PD 8192
#ifdef FIRST
#define NL 15
#define LL 1024
#define AL 256
#define STEP 40                                                     /* see verb.c: rows that turn together must not share a place in the cache */
static SLOW struct { float pre[2][PD + STEP]; } BIG;
static struct { float ap[NL][AL + STEP], line[NL][LL + STEP]; } QUICK;
#define PRE_ BIG.pre
static const uint16_t len[NL] = { 293, 307, 317, 337, 353, 367, 383, 401, 419, 439, 461, 487, 509, 541, 557 }, aplen[NL] = { 113, 107, 103, 97, 89, 83, 79, 73, 71, 67, 61, 59, 53, 47, 43 };
#else
#define NL 2
#define LL 16384
#define STEP 40
#define AP 4096
static SLOW struct { float dl[2][2][LL + STEP]; } BIG;
static struct { float dif[2][4][512 + STEP], ap[2][2][AP + STEP], pre[2][PD + STEP]; } QUICK;
#define PRE_ QUICK.pre
#endif
#define LONGN (sizeof(BIG) / 4)
#define BIGN (LONGN + sizeof(QUICK) / 4)
static struct { float lp[NL], ls[NL], g[NL], ga[NL], gb[NL], cut[2], z[2][2], dn[2][12], up[2][12], norm, wet, dry, feed, wid, pdl, x[2], near, fade[NL], hz; } ST;
static struct { float p[NK], g[NL], lpc[NL], bass[NL], lsc, lo, norm, gd; bq_t hi; } K;
static struct { uint8_t a[NL], b[NL]; uint16_t t[NL]; } J;
static struct { uint32_t w, seed, ph[3], clean; int off; } S;
static struct { float l[N], r[N]; } W;
static const float hb[10] = { 0.0248394507f, 0.0948048085f, 0.198003097f, 0.319422563f, 0.445310385f, 0.565936357f, 0.676369701f, 0.775922618f, 0.867153707f, 0.95508803f };

static void wipe(uint32_t some)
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
    zero(ST.lp, 2 * NL);
    zero(ST.cut, (uint32_t)(&ST.norm - ST.cut));
    S.clean = 0;
}
static float pole(float m, float c)                                 /* as in verb.c: one-pole low-pass with gain m at the frequency with cosine c */
{
    float q = m * m, k = 1.0f - q, h = 1.0f - q * c;
    return k > 1e-6f ? (h - fsqrt(h * h - k * k)) / k : 0.0f;
}
#ifdef LEX
/* lengths at 29.761 kHz from the paper: modulated all-pass, delay, all-pass, delay, for each side */
static const float ring[2][4] = { { 672, 4453, 1800, 3720 }, { 908, 4217, 2656, 3163 } }, dfl[4] = { 142, 107, 379, 277 };
static const float scale[3] = { 1.45f, 0.95f, 0.70f }, thick[3] = { 0.85f, 0.95f, 1.0f };           /* concert hall, chamber, plate */
static int places(int prog, float x) { return (int)(x * scale[prog] * (HF / 29761.0f)); }
#endif

static void design(const float *p, int full)
{
    int d = full;
    for (int i = 0; i < NK; i++) {
        d |= dsp_bits(p[i]) != dsp_bits(K.p[i]);
        K.p[i] = p[i];
    }
    if (!d)
        return;
    float t60 = clampf(p[P_DECAY], 200.0f, 70000.0f) * 0.001f, tr = clampf(p[P_TREBLE], 10.0f, 100.0f) * 0.01f, ba = clampf(p[P_BASS], 25.0f, 300.0f) * 0.01f, s, c, sum = 0.0f, pw = 0.0f;
    dsp_sincos(2.0f * DSP_PI * 5000.0f / HF, &s, &c);
#ifdef FIRST
    float xo = 220.0f;
#else
    float xo = clampf(p[P_XOVER], 100.0f, 2000.0f);
    int prog = (int)(clampf(p[P_PROG], 0.0f, 2.0f) + 0.5f);
    K.gd = thick[prog] * k01(p[P_DIFF]);
#endif
    K.lsc = 1.0f - dsp_exp2(-1.44269504f * 6.28318531f * xo / HF);
    for (int i = 0; i < NL; i++) {
#ifdef FIRST
        float trip = (float)(len[i] + aplen[i]);
#else
        float trip = (ring[i][0] + ring[i][1] + ring[i][2] + ring[i][3]) * scale[prog] * (HF / 29761.0f);
#endif
        float e = -9.96578428f * trip / (HF * t60);
        K.g[i] = dsp_exp2(e);
        K.lpc[i] = 1.0f - pole(dsp_exp2(e * (1.0f / tr - 1.0f)), c);
        K.bass[i] = dsp_exp2(e / ba) - K.g[i];                          /* what the lows get more (or less) than the middle */
        sum += 1.0f - K.g[i] * K.g[i], pw += 1.0f;
    }
#ifdef FIRST
    K.norm = 0.24f * fsqrt(sum / pw);
#else
    K.norm = 1.05f * fsqrt(sum / pw + 0.002f);
#endif
    K.lo = 1.0f - dsp_exp2(-1.44269504f * 6.28318531f * LOWCUT / HF);
}

INL float convert(float x)                                          /* 12 bits, and a range switch of four steps of 6 dB in front: "quasi 15 bit" */
{
    float a = x < 0.0f ? -x : x;
    a = clampf(a, 0.125f, 1.99f);
    uint32_t b = dsp_bits(a) & 0x7f800000u;
    float v = x * (2048.0f / 2.0f) * dsp_float(0x7f000000u - b);
    return (float)(int32_t)(v + (v < 0.0f ? -0.5f : 0.5f)) * (2.0f / 2048.0f) * dsp_float(b);
}

/* one block of a ring from place k on, straight */
static __attribute__((noinline)) void from(const float *l, uint32_t mask, uint32_t k, float *restrict o)
{
    k &= mask;
    if (k + M <= mask + 1) {
        const float *restrict a = l + k;
        for (int i = 0; i < M; i += 4) {
            float p = a[i], q = a[i + 1], r = a[i + 2], t = a[i + 3];
            o[i] = p, o[i + 1] = q, o[i + 2] = r, o[i + 3] = t;
        }
    } else
        for (int i = 0; i < M; i++)
            o[i] = l[(k + (uint32_t)i) & mask];
}
static __attribute__((noinline)) void add(const float *l, uint32_t mask, uint32_t k, float g, float *restrict o)
{
    k &= mask;
    if (k + M <= mask + 1) {
        const float *restrict a = l + k;
        for (int i = 0; i < M; i += 4) {
            float p = MA(g, a[i], o[i]), q = MA(g, a[i + 1], o[i + 1]), r = MA(g, a[i + 2], o[i + 2]), t = MA(g, a[i + 3], o[i + 3]);
            o[i] = p, o[i + 1] = q, o[i + 2] = r, o[i + 3] = t;
        }
    } else
        for (int i = 0; i < M; i++)
            o[i] = MA(g, l[(k + (uint32_t)i) & mask], o[i]);
}
static __attribute__((noinline)) void allpass(float *l, uint32_t mask, uint32_t n, float g, float *restrict x)      /* n >= M; w runs in blocks of M, so the writing never turns */
{
    float o[M], *b = l + (S.w & mask);
    from(l, mask, S.w - n, o);
    for (int i = 0; i < M; i += 4) {                                /* four side by side, so that none waits for another */
        float p = o[i], q = o[i + 1], r = o[i + 2], t = o[i + 3], v0 = MA(g, p, x[i]), v1 = MA(g, q, x[i + 1]), v2 = MA(g, r, x[i + 2]), v3 = MA(g, t, x[i + 3]);
        b[i] = v0, b[i + 1] = v1, b[i + 2] = v2, b[i + 3] = v3;
        x[i] = MA(-g, v0, p), x[i + 1] = MA(-g, v1, q), x[i + 2] = MA(-g, v2, r), x[i + 3] = MA(-g, v3, t);
    }
}

/* a low-pass and a bass shelf over a block, each step a sample behind the one it needs, so that none waits: a[i] from x[i], b[i - 1] from a[i - 1], the sum for i - 2 */
static __attribute__((noinline)) void trip(float *sa, float *sb, float c, float lsc, float g, float dg, float bs, float ds, float *restrict x)
{
    const float c1 = 1.0f - c, k = 1.0f - lsc;
    float a0 = MA(c1, *sa, c * x[0]), a1 = MA(c1, a0, c * x[1]), b0 = MA(k, *sb, lsc * a0);
    for (int i = 2; i < M; i++) {
        float a = MA(c1, a1, c * x[i]), b = MA(k, b0, lsc * a1);
        x[i - 2] = MA(g, a0, bs * b0);
        a0 = a1, a1 = a, b0 = b, g += dg, bs += ds;
    }
    x[M - 2] = MA(g, a0, bs * b0), g += dg, bs += ds;
    b0 = MA(k, b0, lsc * a1);
    x[M - 1] = MA(g, a1, bs * b0);
    *sa = a1, *sb = b0;
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    S.w = 0, S.seed = 1, S.ph[0] = 0, S.ph[1] = 0x40000000u, S.ph[2] = 0x90000000u;
    for (int i = 0; i < NL; i++)
        J.a[i] = J.b[i] = 0, J.t[i] = (uint16_t)(20 + 9 * i);
    design(params, 1);
    for (int i = 0; i < NL; i++)
        ST.g[i] = K.g[i], ST.gb[i] = K.bass[i];
    ST.norm = K.norm;
    S.clean = 0;
    wipe(BIGN);
    S.off = 0;
    float m = k01(params[P_MIX]);
    ST.dry = m < 0.5f ? 1.0f : 2.0f - 2.0f * m, ST.wet = m < 0.5f ? 2.0f * m : 1.0f;
    ST.wid = k01(params[P_WIDTH]);
    ST.pdl = clampf(params[P_PRE], 0.0f, 250.0f) * (HF * 0.001f);
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    int on = *enable != 0;
    if (n != N)
        return;
    if (!on && params[P_TRAIL] < 0.5f) {
        if (!S.off)
            still(), S.off = 1;
        wipe(6000);
        ST.feed = 0.0f;
        return;
    }
    if (S.off)
        wipe(BIGN), S.off = 0;
    design(params, 0);
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e6f))
        ctl(params, 0);
    float *restrict l = W.l, *restrict r = W.r, feed = ST.feed, df = ((on ? 1.0f : 0.0f) - feed) * (0.25f / N);
    int conv = params[P_CONV] >= 0.5f;
    for (int i = 0; i < N; i++) {
        l[i] = clampf(buf[2 * i], -8.0f, 8.0f) * feed, r[i] = clampf(buf[2 * i + 1], -8.0f, 8.0f) * feed;
        feed += df;
    }
    ST.feed = feed;
    down2(ST.dn[0], hb, 5, l, M), down2(ST.dn[1], hb, 5, r, M);
    uint32_t w = S.w, at = w & (PD - 1);
    if (conv)
        for (int i = 0; i < M; i++)
            PRE_[0][at + (uint32_t)i] = convert(l[i]), PRE_[1][at + (uint32_t)i] = convert(r[i]);
    else
        for (int i = 0; i < M; i++)
            PRE_[0][at + (uint32_t)i] = l[i], PRE_[1][at + (uint32_t)i] = r[i];
    float want = clampf(params[P_PRE], 0.0f, 250.0f) * (HF * 0.001f), pd = ST.pdl, dp = want - pd;
    if (dp < 0.01f && dp > -0.01f)
        pd = want, dp = 0.0f;                                       /* there: the same weights for all samples */
    dp = clampf(dp * 0.02f, -12.0f, 12.0f) * (1.0f / M);
    taps(PRE_[0], PD - 1, w, pd + 2.0f, dp, l, M);
    pd = taps(PRE_[1], PD - 1, w, pd + 2.0f, dp, r, M) - 2.0f;
    ST.pdl = pd;
    float L[M], R[M], t[M], mod = k01(params[P_MOD]);
#ifdef FIRST
    for (int i = 0; i < M; i++)
        l[i] = 0.70710678f * (l[i] + r[i]), L[i] = R[i] = 0.0f;
    static const uint16_t early[2][3] = { { 151, 397, 709 }, { 199, 331, 797 } };
    static const float eg[3] = { 0.9f, -0.7f, 0.5f };
    for (int k = 0; k < 3; k++)
        for (int s = 0; s < 2; s++) {
            float *restrict o = s ? R : L;
            uint32_t q = w - early[s][k] - (uint32_t)pd;
            add(PRE_[0], PD - 1, q, eg[k] * 1.2f, o), add(PRE_[1], PD - 1, q, eg[k] * 1.2f, o);
        }
    uint32_t reach = (uint32_t)(24.0f * mod);
    for (int j = 0; j < NL; j++) {
        float *restrict q = QUICK.line[j], c = K.lpc[j], lsc = K.lsc, bs = ST.gb[j], ds = (K.bass[j] - bs) * (0.2f / M), g = ST.g[j], dg = (K.g[j] - g) * (0.2f / M), fade = ST.fade[j];
        uint32_t base = w - len[j];
        /* the end of the loop waits a while at one place, then slides over to another one within 24 ms */
        from(q, LL - 1, base - J.a[j], t);
        if (J.a[j] != J.b[j]) {
            float u[M];
            from(q, LL - 1, base - J.b[j], u);
            for (int i = 0; i < M; i++) {
                fade += 1.0f / (16 * M);
                t[i] = MA(fade * fade * (3.0f - 2.0f * fade), u[i] - t[i], t[i]);
            }
            if (fade > 0.9995f)
                J.a[j] = J.b[j], fade = 0.0f;
        } else if (J.t[j])
            J.t[j]--;
        else {
            float u = 0.5f + 0.5f * noise(&S.seed), v = 0.5f + 0.5f * noise(&S.seed);
            J.b[j] = (uint8_t)(u * (float)(reach + 1)), J.t[j] = (uint16_t)(10.0f + 90.0f * v);
            J.b[j] = J.b[j] > 24 ? 24 : J.b[j];
        }
        ST.fade[j] = fade;
        trip(&ST.lp[j], &ST.ls[j], c, lsc, g, dg, bs, ds, t);
        ST.g[j] = MA((float)M, dg, g), ST.gb[j] = MA((float)M, ds, bs);
        allpass(QUICK.ap[j], AL - 1, aplen[j], 0.55f, t);
        float s0 = j & 1 ? -1.0f : 1.0f, s1 = j & 2 ? -1.0f : 1.0f, *restrict to = q + (w & (LL - 1));
        for (int i = 0; i < M; i += 2) {
            float p = t[i], u = t[i + 1], a0 = MA(s0, p, L[i]), a1 = MA(s0, u, L[i + 1]), b0 = MA(s1, p, R[i]), b1 = MA(s1, u, R[i + 1]);
            p = clampf(l[i] + p, -8.0f, 8.0f), u = clampf(l[i + 1] + u, -8.0f, 8.0f);
            to[i] = p, to[i + 1] = u, L[i] = a0, L[i + 1] = a1, R[i] = b0, R[i + 1] = b1;
        }
        /* taps on the way; the energy, not the voltage, falls evenly along the line */
        add(q, LL - 1, w - (uint32_t)(0.41f * (float)len[j]), 0.55f * s1, L), add(q, LL - 1, w - (uint32_t)(0.53f * (float)len[j]), -0.55f * s0, R);
    }
#else
    int prog = (int)(clampf(params[P_PROG], 0.0f, 2.0f) + 0.5f);
    float gd = K.gd;
    for (int k = 0; k < 4; k++) {
        uint32_t m = (uint32_t)places(prog, dfl[k]);
        allpass(QUICK.dif[0][k], 511, m, (k < 2 ? 0.75f : 0.625f) * gd, l), allpass(QUICK.dif[1][k], 511, m + 7, (k < 2 ? 0.75f : 0.625f) * gd, r);
    }
    S.ph[0] += turns(0.73f, N / FS), S.ph[1] += turns(1.13f, N / FS), S.ph[2] += turns(0.31f, N / FS);
    float *o[2] = { L, R };
    for (int i = 0; i < M; i++)
        L[i] = R[i] = 0.0f;
    float end[2][M];
    for (int j = 0; j < 2; j++)                                     /* the far end of each side feeds the other */
        from(BIG.dl[j][1], LL - 1, w - (uint32_t)places(prog, ring[j][3]), end[j]);
    for (int j = 0; j < 2; j++) {
        const float *restrict in = j ? r : l;
        float c = K.lpc[j], lsc = K.lsc, bs = ST.gb[j], ds = (K.bass[j] - bs) * (0.2f / M), g = ST.g[j], dg = (K.g[j] - g) * (0.2f / M);
        for (int i = 0; i < M; i++)
            t[i] = in[i] + end[!j][i];
        /* the first all-pass wanders, the more the higher Mod */
        float m0 = (float)places(prog, ring[j][0]), m1 = m0 + 12.0f * mod * (0.6f * wave(S.ph[j]) + 0.4f * wave(S.ph[2] + (j ? 0x70000000u : 0u))), was = ST.ga[j] > 0.0f ? ST.ga[j] : m1, u[M], *restrict q = QUICK.ap[j][0], ag = -0.7f * gd;
        m1 = was + clampf(m1 - was, -1.0f, 1.0f);
        taps(q, AP - 1, w, was, (m1 - was) * (1.0f / M), u, M);
        ST.ga[j] = m1;
        q += w & (AP - 1);
        for (int i = 0; i < M; i++) {
            float v = MA(ag, u[i], t[i]);
            q[i] = v;
            t[i] = MA(-ag, v, u[i]);
        }
        float *restrict d0 = BIG.dl[j][0] + (w & (LL - 1)), *restrict d1 = BIG.dl[j][1] + (w & (LL - 1));
        for (int i = 0; i < M; i++)
            d0[i] = clampf(t[i], -8.0f, 8.0f);
        from(BIG.dl[j][0], LL - 1, w - (uint32_t)places(prog, ring[j][1]), t);
        trip(&ST.lp[j], &ST.ls[j], c, lsc, g, dg, bs, ds, t);
        ST.g[j] = MA((float)M, dg, g), ST.gb[j] = MA((float)M, ds, bs);
        allpass(QUICK.ap[j][1], AP - 1, (uint32_t)places(prog, ring[j][2]), 0.5f * gd, t);
        for (int i = 0; i < M; i++)
            d1[i] = t[i];
    }
    /* the paper's fourteen taps. Depth fades the first ones: farther from the source */
    static const struct { uint8_t side, ch, dl, first; int16_t at; int8_t sg; } tp[14] = {
        { 1, 0, 0, 1, 266, 1 }, { 1, 0, 0, 0, 2974, 1 }, { 1, 0, 2, 0, 1913, -1 }, { 1, 0, 1, 0, 1996, 1 }, { 0, 0, 0, 0, 1990, -1 }, { 0, 0, 2, 1, 187, -1 }, { 0, 0, 1, 0, 1066, -1 },
        { 0, 1, 0, 1, 353, 1 }, { 0, 1, 0, 0, 3627, 1 }, { 0, 1, 2, 0, 1228, -1 }, { 0, 1, 1, 0, 2673, 1 }, { 1, 1, 0, 0, 2111, -1 }, { 1, 1, 2, 1, 335, -1 }, { 1, 1, 1, 1, 121, -1 } };
    float depth = k01(params[P_DEPTH]), near = ST.near == 0.0f ? 1.8f - 1.6f * depth : MA(0.1f, 1.8f - 1.6f * depth - ST.near, ST.near);
    ST.near = near;
    for (int k = 0; k < 14; k++) {
        const float *q = tp[k].dl == 2 ? QUICK.ap[tp[k].side][1] : BIG.dl[tp[k].side][tp[k].dl];
        add(q, tp[k].dl == 2 ? AP - 1 : LL - 1, w - (uint32_t)places(prog, (float)tp[k].at), 0.6f * (float)tp[k].sg * (tp[k].first ? near : 1.0f), o[tp[k].ch]);
    }
#endif
    float norm = ST.norm, dn = (K.norm - norm) * (0.2f / M), c0 = ST.cut[0], c1 = ST.cut[1], lo = K.lo;
    for (int i = 0; i < M; i++) {
        float a = L[i] * norm, b = R[i] * norm;
        norm += dn;
        c0 = MA(lo, a - c0, c0), c1 = MA(lo, b - c1, c1);
        l[i] = a - c0, r[i] = b - c1;
        if (conv)
            l[i] = convert(l[i]), r[i] = convert(r[i]);
    }
    ST.norm = norm, ST.cut[0] = c0, ST.cut[1] = c1;
    float hc = clampf(params[P_HICUT], 1000.0f, 10000.0f), hz = ST.hz;
    if (hz != hc) {
        hz = hz == 0.0f || (hz - hc < 5.0f && hc - hz < 5.0f) ? hc : MA(0.08f, hc - hz, hz);
        ST.hz = hz;
        bq_low(&K.hi, hz, 0.707f, HF);
    }
    bq_block(&K.hi, ST.z[0], l, M), bq_block(&K.hi, ST.z[1], r, M);
    up2(ST.up[0], hb, 5, l, M), up2(ST.up[1], hb, 5, r, M);
    float wid = ST.wid, dw = (k01(params[P_WIDTH]) - wid) * (0.25f / N), mix = k01(params[P_MIX]), wet = ST.wet, dwet = ((mix < 0.5f ? 2.0f * mix : 1.0f) - wet) * (0.25f / N), dry = ST.dry, dd = ((!on ? 1.0f : mix < 0.5f ? 1.0f : 2.0f - 2.0f * mix) - dry) * (0.25f / N);
    for (int i = 0; i < N; i++) {
        float m = 0.5f * (l[i] + r[i]), s = 0.5f * (l[i] - r[i]) * wid;
        buf[2 * i] = MA(dry, buf[2 * i], wet * (m + s));
        buf[2 * i + 1] = MA(dry, buf[2 * i + 1], wet * (m - s));
        wid += dw, wet += dwet, dry += dd;
    }
    ST.wid = wid, ST.wet = wet, ST.dry = dry;
    S.w += M;
}
