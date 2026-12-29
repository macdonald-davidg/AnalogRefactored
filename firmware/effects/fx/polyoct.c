/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Polyphonic octaves (PRE slot): chords may ring. After E. Thuillier, "Real-time polyphonic octave doubling for the guitar" (Aalto University, 2016):
 * a bank of complex band filters splits the guitar so finely that each band holds about one partial; doubling or halving the band's phase moves it by an octave.
 * Up: y^2 / |y|. Down: the square root, whose sign is carried on whenever the band turns through half a circle; two down: the same once more.
 * Runs at 11.025 kHz. Filters and spacing are our own. */
#include "../sdk/fx.h"
/* -D ORGAN: the same bank plays drawbars: besides the octaves one and a half times and three times the band's phase, all bands evened out, with key click and the vibrato of the console.
 * -D STRINGS (MOD slot, stereo): the string machine of the seventies: four choirs from 16 to 2 feet out of the same bank, slow to come and slow to go, through three delay lines that two waves sway
 *   a third of a turn apart (its Ensemble). Plays chords, listens to the clean guitar.
 * -D TWELVE: the octave strings of a twelve-string guitar and the second strings in unison, plucked a moment later and never quite in tune. */
#if defined(ORGAN)
enum { P_D16, P_D5, P_D8, P_D4, P_D2, P_D1, P_CLICK, P_SUSTAIN, P_ATTACK, P_VIB, P_DRIVE, P_TONE, P_DRY, P_LEVEL, NK };
#elif defined(STRINGS)
enum { P_D16, P_D8, P_D4, P_D2, P_ATTACK, P_RELEASE, P_SUSTAIN, P_ENS, P_BRIGHT, P_WIDTH, P_DRY, P_LEVEL, NK };
#elif defined(TWELVE)
enum { P_UP, P_UNI, P_TUNE, P_PLUCK, P_TONE, P_DRY, P_LEVEL, NK };
#else
enum { P_DRY, P_UP, P_DOWN1, P_DOWN2, P_UP2, P_TONE, P_ATTACK, P_LEVEL, NK };
#endif
#if defined(ORGAN) || defined(STRINGS)
#define BARS                                                        /* the bank plays drawbars */
#endif
#define NB 72
#define M 16
#ifndef RC
#define RC 0.005f
#endif
#define FL (FS / 4)
static const float hbl[10] = { 0.0248394507f, 0.0948048085f, 0.198003097f, 0.319422563f, 0.445310385f, 0.565936357f, 0.676369701f, 0.775922618f, 0.867153707f, 0.95508803f }, hbh[4] = { 0.0424547099f, 0.17073985f, 0.393319893f, 0.745713589f };
static struct { float y[NB][4], im[NB], im1[NB], s1[NB], s2[NB], rr[NB], ri[NB], wt[NB], wn[NB], d1[6], d2[12], u1[6], u2[12], par[6], lp, env, at, x_[4], sw[3]; } ST;
static struct { float p[NB][2], g[NB][2]; int up[NB]; int clean, ready; } K;
static float V[N], OUT[N], DLY_[256];
static uint32_t W;
#if defined(ORGAN) || defined(TWELVE) || defined(STRINGS)
#define LL 2048
static float LN[2][LL];
static uint32_t PH[3], SEED;
#endif

/* The bank works in stages over a block of M samples, each a straight walk in which no sample waits for the one before it; only the filters themselves have to, so three bands run side by side */
static float A[3][2][M], B[3][2][M], WE[M], KE;                      /* first and second pole of three bands, real and imaginary; what a sample counts in the mean over the last while (RC), and what is left of the old one */
static __attribute__((noinline)) void filters(int b)
{
#define F(k) float pr##k = K.p[b + k][0], pi##k = K.p[b + k][1], g##k = K.g[b + k][0], ar##k = ST.y[b + k][0], ai##k = ST.y[b + k][1], br##k = ST.y[b + k][2], bi##k = ST.y[b + k][3];
    F(0) F(1) F(2)
#undef F
    for (int i = 0; i < M; i++) {
        float v = V[i];
#define F(k) float t##k = MA(pr##k, ar##k, MA(-pi##k, ai##k, g##k * v)); ai##k = MA(pr##k, ai##k, pi##k * ar##k), ar##k = t##k;
        F(0) F(1) F(2)
#undef F
#define F(k) t##k = MA(pr##k, br##k, MA(-pi##k, bi##k, ar##k)), bi##k = MA(pr##k, bi##k, MA(pi##k, br##k, ai##k)), br##k = t##k;
        F(0) F(1) F(2)
#undef F
#define F(k) A[k][0][i] = ar##k, A[k][1][i] = ai##k, B[k][0][i] = br##k, B[k][1][i] = bi##k;
        F(0) F(1) F(2)
#undef F
    }
#define F(k) ST.y[b + k][0] = ar##k, ST.y[b + k][1] = ai##k, ST.y[b + k][2] = br##k, ST.y[b + k][3] = bi##k;
    F(0) F(1) F(2)
#undef F
}
#define SIGN 0x80000000u
typedef uint32_t __attribute__((may_alias)) bits_t;                  /* a float's bits, read in place: without this the compiler may move the read before the write */
#define FOUR _Pragma("GCC unroll 4") for (int j = 0; j < 4; j++)
/* x[i]: cosines; -> the cosine of half the angle, with the sign bits of f */
INL void half_way(const float *restrict x, const uint32_t *restrict f, float *restrict y)
{
    float h[M], r[M];
    for (int i = 0; i < M; i += 4) {
        FOUR h[i + j] = clampf(MA(0.5f, x[i + j], 0.5f), 1e-12f, 1.0f);
    }
    frsqrts(h, r, M);
    for (int i = 0; i < M; i += 4) {
        FOUR r[i + j] *= h[i + j];
    }
    const bits_t *restrict q = (const bits_t *)(const void *)r;
    bits_t *restrict o = (bits_t *)(void *)y;
    for (int i = 0; i < M; i += 2) {
        uint32_t a = q[i] ^ f[i], b = q[i + 1] ^ f[i + 1];
        o[i] = a, o[i + 1] = b;
    }
}
/* one band: its share of the octaves is added to OUT */
static __attribute__((noinline)) void band(int b, const float *restrict ar, const float *restrict ai, const float *restrict br, const float *restrict bi,
#ifdef BARS
    const float *restrict dr)
#else
    float ku, float g1, float g2, float k4)
#endif
{
    float c[M], s[M], w[M], c1[M], a2 = 1e-14f, b2 = 0.0f, a3 = 0.0f, b3 = 0.0f, wt = ST.wt[b], dwt = (ST.wn[b] - wt) * (1.0f / M);
    uint32_t f[M];
#ifndef BARS
    const int ups = ku > 0.0f || k4 > 0.0f, dn = g1 > 0.0f || g2 > 0.0f;
#endif
    float m[M], v[M];
    for (int i = 0; i < M; i += 4) {                                /* size and direction */
        FOUR m[i + j] = MA(br[i + j], br[i + j], MA(bi[i + j], bi[i + j], 1e-14f));
    }
    frsqrts(m, v, M);
    for (int i = 0; i < M; i += 4) {
        FOUR c[i + j] = br[i + j] * v[i + j], s[i + j] = bi[i + j] * v[i + j];
        FOUR w[i + j] = m[i + j] * v[i + j] * MA((float)j, dwt, wt);
        wt += 4.0f * dwt;
        b2 += m[i] + m[i + 1], b3 += m[i + 2] + m[i + 3];
        a2 = MA(ar[i], ar[i], MA(ai[i], ai[i], a2)), a3 = MA(ar[i + 1], ar[i + 1], MA(ai[i + 1], ai[i + 1], a3));
        a2 = MA(ar[i + 2], ar[i + 2], MA(ai[i + 2], ai[i + 2], a2)), a3 = MA(ar[i + 3], ar[i + 3], MA(ai[i + 3], ai[i + 3], a3));
    }
    b2 += b3, a2 += a3;
    /* half the angle; when the band passes the negative axis the root would jump: carry the sign. On the numbers' sign bits */
    const bits_t *restrict kr = (const bits_t *)(const void *)br, *restrict ki = (const bits_t *)(const void *)bi;
    uint32_t was = dsp_bits(ST.im[b]), g = dsp_bits(ST.s1[b]) & SIGN;
    for (int i = 0; i < M; i++) {
        uint32_t q = ki[i];
        g ^= kr[i] & (q ^ was) & SIGN, was = q, f[i] = g;
    }
    ST.im[b] = dsp_float(was), ST.s1[b] = dsp_float(0x3f800000u | g);
#ifndef BARS
    if (dn)
#endif
        half_way(c, f, c1);
#ifndef BARS
    float o_[M];
    if (dn) {
        for (int i = 0; i < M; i += 4) {
            FOUR o_[i + j] = g1 * c1[i + j];
        }
        uint32_t p1 = dsp_bits(ST.im1[b]), h = dsp_bits(ST.s2[b]) & SIGN;                    /* once more; the sign is followed even while nobody listens */
        for (int i = 0; i < M; i++) {
            uint32_t z = ki[i] ^ f[i], x = f[i];
            h ^= x & (z ^ p1) & SIGN, p1 = z, f[i] = h;
        }
        ST.im1[b] = p1 & SIGN ? -1.0f : 1.0f, ST.s2[b] = dsp_float(0x3f800000u | h);
        if (g2 > 0.0f) {
            float c2[M];
            half_way(c1, f, c2);
            for (int i = 0; i < M; i += 4) {
                FOUR o_[i + j] = MA(g2, c2[i + j], o_[i + j]);
            }
        }
    } else
        for (int i = 0; i < M; i++)
            o_[i] = 0.0f;
    if (ups)
#endif
    {
        /* a pole turns a tone by the angle of (second pole x conjugate of the first); twice that angle, averaged over a while, is taken off the band's
         * phase: then neighbouring bands agree, which doubling would otherwise spoil. (ex, ey): that turn, for this block */
        float rr = ST.rr[b], ri = ST.ri[b], ew = 1.0f / MA(rr, rr, MA(ri, ri, 1e-20f)), ex = (rr * rr - ri * ri) * ew, ey = 2.0f * rr * ri * ew, q0 = KE * rr, q1 = KE * ri, q2 = 0.0f, q3 = 0.0f;
        for (int i = 0; i < M; i += 2) {
            float x = WE[i] * br[i], y = WE[i] * bi[i], z = WE[i + 1] * br[i + 1], v = WE[i + 1] * bi[i + 1];
            q0 = MA(x, ar[i], MA(y, ai[i], q0)), q1 = MA(y, ar[i], MA(-x, ai[i], q1));
            q2 = MA(z, ar[i + 1], MA(v, ai[i + 1], q2)), q3 = MA(v, ar[i + 1], MA(-z, ai[i + 1], q3));
        }
        ST.rr[b] = q0 + q2, ST.ri[b] = q1 + q3;
#ifdef BARS
        const float d4 = K.up[b] ? dr[3] : 0.0f, d3 = b < 46 ? dr[4] : 0.0f, d1 = b < NB / 2 ? dr[5] : 0.0f, e0 = dr[0], e1 = dr[1], e2 = dr[2];
#endif
        for (int i = 0; i < M; i += 4) {
            float x[4], cu[4], o[4];
            FOUR {
                float y_ = MA(ex, s[i + j], -ey * c[i + j]);
                x[j] = MA(ex, c[i + j], ey * s[i + j]);
                cu[j] = MA(x[j], x[j], -y_ * y_);
            }
#ifdef BARS
            FOUR {
                float h = c1[i + j], l = e0 + e1 * MA(4.0f * h, h, -3.0f), u = e2 + d3 * MA(4.0f * x[j], x[j], -3.0f);
                o[j] = MA(h, l, MA(x[j], u, cu[j] * MA(2.0f * d1, cu[j], d4) - d1));                             /* 16 and 5 1/3; 8 and 2 2/3; 4 and 2 feet */
            }
#else
            FOUR o[j] = MA(cu[j], MA(2.0f * k4, cu[j], ku), o_[i + j]) - k4;
#endif
            FOUR OUT[i + j] = MA(w[i + j], o[j], OUT[i + j]);
        }
    }
#ifndef BARS
    else
        for (int i = 0; i < M; i++)
            OUT[i] = MA(w[i], o_[i], OUT[i]);
#endif
    /* the second pole's gain squared once more: a band counts less the farther its tone is from its centre */
    ST.wt[b] = wt, ST.wn[b] = 1.8f * clampf(b2 / a2 * K.g[b][1], 0.0f, 1.0f);
}

static void wipe(void)
{
    zero((float *)(void *)&ST, offsetof(__typeof__(ST), par) / 4);
    ST.lp = ST.env = ST.at = 0.0f;
    zero(ST.x_, 7);
#if defined(ORGAN) || defined(TWELVE) || defined(STRINGS)
    zero(&LN[0][0], 2 * LL);
#endif
    zero(DLY_, 256);
    for (int i = 0; i < NB; i++)
        ST.s1[i] = ST.s2[i] = 1.0f;
    K.clean = 1;
}
static void aim(const float *p, float *q)
{
#ifdef BARS
    q[0] = 0.02f * clampf(p[P_DRY], 0.0f, 100.0f), q[1] = q[2] = q[3] = q[4] = 0.0f, q[5] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
#ifdef STRINGS
    q[1] = k01(p[P_WIDTH]);
#endif
#elif defined(TWELVE)
    q[0] = 0.01f * clampf(p[P_DRY], 0.0f, 100.0f), q[1] = 0.04f * clampf(p[P_UP], 0.0f, 100.0f), q[2] = q[3] = q[4] = 0.0f, q[5] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
#else
    q[0] = 0.02f * clampf(p[P_DRY], 0.0f, 100.0f), q[1] = 0.03f * clampf(p[P_UP], 0.0f, 100.0f), q[2] = 0.03f * clampf(p[P_DOWN1], 0.0f, 100.0f), q[3] = 0.03f * clampf(p[P_DOWN2], 0.0f, 100.0f), q[4] = 0.03f * clampf(p[P_UP2], 0.0f, 100.0f), q[5] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
#endif
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    W = 0;
#if defined(ORGAN) || defined(TWELVE) || defined(STRINGS)
    PH[0] = 0, PH[1] = 0x55000000u, PH[2] = 0xa0000000u, SEED = 9;
#endif
    wipe();
    aim(params, ST.par);
    KE = 1.0f;
    for (int i = M - 1; i >= 0; i--)
        WE[i] = RC * KE, KE *= 1.0f - RC;
    for (int i = 0; i < NB; i++) {
        /* centres about evenly spaced on the ear's scale, 55 Hz to 3.4 kHz */
        float f = 190.0f * (dsp_exp2(0.0581f * (float)i + 0.367f) - 1.0f), bw = 0.0581f * LN2 * (f + 190.0f) * 0.62f, s, c, r = dsp_exp2(-1.44269504f * 2.0f * DSP_PI * bw / FL);
        dsp_sincos(2.0f * DSP_PI * f / FL, &s, &c);
        K.p[i][0] = r * c, K.p[i][1] = r * s;
        /* two equal poles: gain (1 - r)^2 at the centre; the phase of band i at its centre is taken out by turning its output, alternate signs keep neighbours together */
        K.g[i][0] = (1.0f - r) * (1.0f - r), K.g[i][1] = (1.0f - r) * (1.0f - r);
        K.up[i] = 2.0f * f < 0.46f * FL;
    }
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!K.clean)
            wipe();
        return;
    }
    K.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f)) {
        wipe();
        aim(params, ST.par);
        K.clean = 0;
    }
    float q[6], o[6], d[6];
    aim(params, q);
    for (int i = 0; i < 6; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    static float x[N];
    float pk = 0.0f;
    for (int i = 0; i < N; i++) {
#ifdef STRINGS
        x[i] = V[i] = clampf(key[2 * i], -8.0f, 8.0f);
#else
        x[i] = V[i] = clampf(buf[2 * i], -8.0f, 8.0f);
#endif
        float a = x[i] < 0.0f ? -x[i] : x[i];
        pk = a > pk ? a : pk;
        OUT[i] = 0.0f;
    }
    /* Attack: the octaves bloom behind each new note */
#ifdef TWELVE
    const float slow = 0.0f;
#else
    float slow = k01(params[P_ATTACK]);
#endif
    float jump = pk > 1.6f * ST.env + 0.002f ? 1.0f : 0.0f;
    int hit = jump > 0.0f;
    (void)hit;
    ST.env = pk > ST.env ? pk : ST.env * 0.985f;
    if (jump > 0.0f && slow > 0.0f)
        ST.at = 0.0f;
    float a0 = ST.at;
    ST.at = MA(sec_pole(0.002f + 0.5f * slow * slow, N / FS), 1.0f - a0, a0);
    down2(ST.d1, hbh, 2, V, N / 2);
    down2(ST.d2, hbl, 5, V, M);
#ifdef STRINGS
    float dr[6] = { 0.011f * clampf(params[P_D16], 0.0f, 100.0f), 0.0f, 0.011f * clampf(params[P_D8], 0.0f, 100.0f), 0.011f * clampf(params[P_D4], 0.0f, 100.0f), 0.0f, 0.011f * clampf(params[P_D2], 0.0f, 100.0f) };
#elif defined(ORGAN)
    float dr[6];
    for (int i = 0; i < 6; i++)
        dr[i] = 0.011f * clampf(params[P_D16 + i], 0.0f, 100.0f);
#else
    float gu = ST.par[1], g1 = ST.par[2], g2 = ST.par[3], g4 = ST.par[4];
#endif
    for (int b = 0; b < NB; b += 3) {
        filters(b);
        for (int k = 0; k < 3; k++) {
#ifdef BARS
            band(b + k, A[k][0], A[k][1], B[k][0], B[k][1], dr);
#else
            band(b + k, A[k][0], A[k][1], B[k][0], B[k][1], K.up[b + k] ? gu : 0.0f, g1, g2, b + k < NB / 2 ? g4 : 0.0f);
#endif
        }
    }
    up2(ST.u2, hbl, 5, OUT, M);
    up2(ST.u1, hbh, 2, OUT, N / 2);
#if defined(STRINGS)
    /* evened out like the organ; the envelope is the choir's own: up by Attack, down by Release, whatever the string does */
    float po = 1e-9f, sus = k01(params[P_SUSTAIN]);
    for (int i = 0; i < N; i++) {
        float a = OUT[i] < 0.0f ? -OUT[i] : OUT[i];
        po = a > po ? a : po;
    }
    float e = ST.sw[0], g0 = ST.sw[1], h0 = ST.sw[2];
    e = po > e ? MA(0.5f, po - e, e) : MA(0.02f, po - e, e);
    float gt = MA(sus, 0.2f / (e + 0.004f), 1.0f - sus), op = pk > 0.004f ? 1.0f : 0.0f, at = 0.004f + 1.5f * slow * slow, re = 0.02f + 3.0f * k01(params[P_RELEASE]) * k01(params[P_RELEASE]);
    gt = gt > 24.0f ? 24.0f : gt;
    ST.sw[0] = e, ST.sw[1] = MA(0.2f, gt - g0, g0), ST.sw[2] = op > 0.0f ? MA(sec_pole(at, N / FS), 1.0f - h0, h0) : MA(-sec_pole(re, N / FS), h0, h0);
    float dg = (ST.sw[1] - g0) * (1.0f / N), dh = (ST.sw[2] - h0) * (1.0f / N), br = k01(params[P_BRIGHT]), tn = hz_pole(1200.0f * dsp_exp2(3.3f * br)), lp = ST.lp, hp = ST.x_[3], ens = k01(params[P_ENS]);
    (void)a0;
    for (int i = 0; i < N; i++) {
        float v = OUT[i] * g0 * h0;
        g0 += dg, h0 += dh;
        v = v / fsqrt(1.0f + 0.6f * v * v) * 0.8f;
        lp = MA(tn, v - lp, lp), hp = MA(0.02f, lp - hp, hp);
        v = lp - 0.6f * hp;                                         /* thin below, silk above */
        LN[0][(W + (uint32_t)i) & (LL - 1)] = v;
    }
    ST.lp = lp, ST.x_[3] = hp;
    static float y[3][N];
    PH[0] += turns(0.63f, N / FS), PH[1] += turns(6.1f, N / FS);
    for (int k = 0; k < 3; k++) {
        uint32_t t = (uint32_t)k * 0x55555555u;
        float to = 260.0f + ens * MA(88.0f, wave(PH[0] + t), 9.0f * wave(PH[1] + t)), from = ST.x_[k] < 2.0f ? to : ST.x_[k], dd = clampf((to - from) * (1.0f / N), -0.05f, 0.05f);
        taps(LN[0], LL - 1, W + 1, from, dd, y[k], N);
        ST.x_[k] = MA(N, dd, from);
    }
    W += N;
    for (int i = 0; i < N; i++) {
        float m = 0.42f * (y[0][i] + y[1][i] + y[2][i]), s = 0.6f * o[1] * (y[0][i] - y[2][i]);
        buf[2 * i] = o[5] * MA(o[0], clampf(buf[2 * i], -8.0f, 8.0f), m + s), buf[2 * i + 1] = o[5] * MA(o[0], clampf(buf[2 * i + 1], -8.0f, 8.0f), m - s);
        o[0] += d[0], o[1] += d[1], o[5] += d[5];
    }
}
#elif defined(ORGAN)
    /* every note as loud as the last: the level of the bank is evened out, by Sustain; it lets go at the very end */
    float po = 1e-9f, sus = k01(params[P_SUSTAIN]);
    for (int i = 0; i < N; i++) {
        float a = OUT[i] < 0.0f ? -OUT[i] : OUT[i];
        po = a > po ? a : po;
    }
    float e = ST.sw[0], g0 = ST.sw[1];
    e = po > e ? MA(0.5f, po - e, e) : MA(0.02f, po - e, e);
    float gt = MA(sus, 0.22f / (e + 0.004f), 1.0f - sus), dt = 1.0f + 5.0f * k01(params[P_DRIVE]) * k01(params[P_DRIVE]), dv = ST.x_[3] < 1.0f ? dt : ST.x_[3], ddv;
    ST.x_[3] = MA(0.12f, dt - dv, dv), ddv = (ST.x_[3] - dv) * (1.0f / N);
    gt = gt > 24.0f ? 24.0f : gt;
    ST.sw[0] = e, ST.sw[1] = MA(0.3f, gt - g0, g0);
    float dg = (ST.sw[1] - g0) * (1.0f / N), ck = ST.sw[2], cg = k01(params[P_CLICK]) * 0.5f;
    if (hit)
        ck = 1.0f;
    int vib = (int)(clampf(params[P_VIB], 0.0f, 6.0f) + 0.5f);                                              /* 1 to 3 vibrato, 4 to 6 chorus, as on the console */
    static const float deep[4] = { 0.0f, 7.0f, 14.0f, 22.0f };
    PH[0] += turns(6.9f, N / FS);
    float dep = deep[vib > 3 ? vib - 3 : vib], want = 40.0f + dep * wave(PH[0]), ch = vib > 3 ? 0.5f : vib ? 1.0f : 0.0f, d0 = ST.x_[0], dd, c0 = ST.x_[1], dc, tn = hz_pole(900.0f * dsp_exp2(4.0f * k01(params[P_TONE]))), lp = ST.lp, da = (ST.at - a0) * (1.0f / N), hp = ST.x_[2];
    if (d0 < 2.0f)
        d0 = 40.0f;
    dd = (clampf(want, d0 - 24.0f, d0 + 24.0f) - d0) * (1.0f / N), ST.x_[0] = MA(N, dd, d0), ST.x_[1] = MA(0.2f, ch - c0, c0), dc = (ST.x_[1] - c0) * (1.0f / N);
    static float y[N];
    for (int i = 0; i < N; i++) {
        float nz = noise(&SEED);
        hp = MA(0.25f, nz - hp, hp);
        float v = MA(OUT[i], g0, cg * ck * (nz - hp)) * (slow > 0.0f ? a0 : 1.0f) * dv;
        ck *= 0.993f, g0 += dg, a0 += da, dv += ddv;
        v = v / fsqrt(1.0f + 0.5f * v * v) * 1.3f;
        lp = MA(tn, v - lp, lp);
        OUT[i] = LN[0][(W + (uint32_t)i) & (LL - 1)] = lp;
    }
    taps(LN[0], LL - 1, W + 1, d0, dd, y, N);
    W += N;
    for (int i = 0; i < N; i++) {
        float v = o[5] * MA(o[0], x[i], MA(1.0f - c0, OUT[i], c0 * y[i]));
        buf[2 * i] = buf[2 * i + 1] = v;
        c0 += dc, o[0] += d[0], o[5] += d[5];
    }
    ST.sw[2] = ck, ST.x_[2] = hp, ST.lp = lp;
}
#elif defined(TWELVE)
    /* the second strings: each on a line of its own, late by the pluck and wandering a little */
    static float y[3][N];
    float tn = hz_pole(1500.0f * dsp_exp2(3.4f * k01(params[P_TONE]))), lp = ST.lp, late = 20.0f + clampf(params[P_PLUCK], 0.0f, 25.0f) * 44.1f, tune = k01(params[P_TUNE]), br = ST.x_[3];
    static const float hz_[3] = { 0.31f, 0.47f, 0.23f }, more[3] = { 1.0f, 1.25f, 0.7f };
    for (int i = 0; i < N; i++) {
        LN[0][(W + (uint32_t)i) & (LL - 1)] = OUT[i];
        br = MA(0.12f, x[i] - br, br);
        LN[1][(W + (uint32_t)i) & (LL - 1)] = MA(0.5f, x[i] - br, x[i]);                                   /* a thinner string */
    }
    for (int k = 0; k < 3; k++) {
        PH[k] += turns(hz_[k] * (0.6f + 0.8f * tune), N / FS);
        float to = clampf(late * more[k] + 42.0f * tune * (1.0f + wave(PH[k])), 4.0f, LL - 100.0f), from = ST.x_[k] < 2.0f ? to : ST.x_[k], dd = clampf((to - from) * (1.0f / N), -0.05f, 0.05f);
        taps(LN[k ? 1 : 0], LL - 1, W + 1, from, dd, y[k], N);
        ST.x_[k] = MA(N, dd, from);
    }
    W += N;
    float u0 = ST.sw[0], u1 = MA(0.2f, 0.014f * clampf(params[P_UNI], 0.0f, 100.0f) - u0, u0), du = (u1 - u0) * (1.0f / N);
    ST.sw[0] = u1;
    for (int i = 0; i < N; i++) {
        lp = MA(tn, y[0][i] - lp, lp);
        float v = 0.8f * o[5] * MA(o[0], x[i], MA(u0 * 0.6f, y[1][i] + y[2][i], lp));
        buf[2 * i] = buf[2 * i + 1] = v;
        u0 += du, o[0] += d[0], o[5] += d[5];
    }
    ST.lp = lp, ST.x_[3] = br;
}
#else
    float tn = hz_pole(700.0f * dsp_exp2(4.0f * k01(params[P_TONE]))), lp = ST.lp, da = (ST.at - a0) * (1.0f / N);
    for (int i = 0; i < N; i++) {
        lp = MA(tn, OUT[i] - lp, lp);
        float y = o[5] * MA(o[0], x[i], (slow > 0.0f ? a0 : 1.0f) * lp);
        buf[2 * i] = buf[2 * i + 1] = y;
        a0 += da, o[0] += d[0], o[5] += d[5];
    }
    ST.lp = lp;
}
#endif
