/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Speaker cabinet (CAB slot). The firmware knows one cabinet module only (library entry 0) and hands it the flash address of the impulse response picked in its CAB list
 * (table in the cabinet partition, 70 places of 4096 bytes, then 20 user IRs). Our own responses there are 46 ms long (stock: 23 ms): the first 256 samples at the full rate,
 * the rest at a quarter of it. A plain IR (1024 samples of 24 bits, as the stock ones and those the user loads) is turned into the same form here.
 * All 70 are copied to this slot's own memory when the preset loads, so that Cab B can change while playing: the audio side never reads the flash.
 * Both parts are played by transforms, a block at a time and without delay (../sdk/conv.h): the first as four parts of 64, the rest as 28 of 16; the filters down to the quarter rate and up again are products of the same spectra.
 * Around them: speaker resonance, cone break-up (the cone gives in as its lows swing it out, takes the highs with it and adds harmonics; measured against how loud the amplifier plays just now, so the knob
 * does the same behind every amplifier), an open back (what the cone sends backwards comes round the box 0.9 ms later, upside down, lows only: less bass, a fuller low middle), distance (highs of the air, one floor reflection), low and high cut. */
#include "../sdk/fx.h"
#include "../sdk/dsp.h"
#include "../sdk/conv.h"
#include "cabtab.h"
/* order: the knob values of an old preset, made for the stock cabinet, land here too (its Volume is 2nd, its cuts 6th and 7th); none of these can then make it loud or silent */
enum { P_LOCUT, P_VOL, P_CABB, P_BLEND, P_DIST, P_RESHZ, P_HICUT, P_RES, P_BREAK, P_OPEN, NK };
typedef struct { uint32_t magic; float gh, gt; int16_t h[HEAD], t[TAIL]; } ir_t;     /* magic: "OCB1"; the top byte of a sign-extended 24-bit sample is never that */
#define MAGIC 0x3142434Fu
#define NTAB 70
#ifdef __arm__
#define TABLE ((const uint8_t *)0x60702000)                                           /* place 1: the partition's third 4 KB block, see build/cabinets.py */
#else
const uint8_t *cab_table, *cab_ir;                                                    /* PC build: given by the test bench */
#define TABLE cab_table
#endif
SLOW static ir_t irs[NTAB];
#define BACK 40                                                     /* samples: 0.9 ms round the box */
#define PA (HEAD / 64)
#define PB (TAIL / 16)
#define LATE (LEAD / 64)                                            /* the late part starts that many blocks later */
static float A[2][2 * HEAD], B[2][2 * TAIL], LP[2 * TAPS];          /* spectra: the two cabinets in use, and the low-pass between the rates (used on the way down and up, so with the root of the 4 that makes up for the noughts) */
static uint8_t quarter[64];                                         /* bin of the quarter rate's transform for each of the full one's */
static struct { float z[4][2], air, par[7], env, fade, ref, dr, rear, back[BACK]; } ST;
static struct { float x[2][N], X[32][2 * PA][4], D[8][2 * (PB + LATE)][4], d[2][N / 4], u[2][N / 4], y[N], floor[512]; } M;
static struct { uint32_t w; int clean, id, at, late; bq_t res, lo, hi; float k[4]; } S;

static void take(int s, const float *h) { conv_ir(h, 64, PA, A[s]), conv_ir(h + HEAD, 16, PB, B[s]); }
static float room[HEAD + TAIL];
static void load(int s, const ir_t *q)
{
    for (int i = 0; i < HEAD; i++)
        room[i] = q->gh * (float)q->h[i];
    for (int i = 0; i < TAIL; i++)
        room[HEAD + i] = q->gt * (float)q->t[i];
    take(s, room);
}
static void rates(void)                                             /* the low-pass's spectrum, and which bins of the two transforms belong together: z^4 of one is z of the other */
{
    float *h = room;
    for (int i = 0; i < TAPS; i++)
        h[i] = 2.0f * lpf[i < TAPS / 2 ? i : TAPS - 1 - i];
    conv_ir(h, 64, 1, LP);
    for (int j = 0; j < 8; j++)
        for (int k = 0; k < 8; k++) {
            int a = (1 + 4 * (j < 4 ? j : j - 8) + 32 * k) & 63;
            for (int m = 0; m < 16; m++)
                if (((1 + 4 * ((m >> 2) < 2 ? m >> 2 : (m >> 2) - 4) + 16 * (m & 3)) & 63) == a)
                    quarter[8 * j + k] = (uint8_t)(2 * m);
        }
}
/* 1024 plain samples -> the two parts, all equally loud: 48 tones from 80 Hz to 6 kHz, evenly spaced to the ear. M is free while this runs. */
static __attribute__((noinline)) void plain(const int32_t *x)
{
    float *h = (float *)(void *)&M, sum = 0.0f, f = 2.0f * DSP_PI * 80.0f / FS;
    for (int i = 0; i < 1024; i++)
        h[i] = clampf((float)x[i] * (1.0f / 8388608.0f), -1.0f, 1.0f);
    for (int j = 0; j < 48; j++, f *= 1.0962f) {
        float s, c, re = 1.0f, im = 0.0f, a = 0.0f, b = 0.0f;
        dsp_sincos(f, &s, &c);
        for (int i = 0; i < 1024; i++) {
            a = MA(h[i], re, a), b = MA(h[i], im, b);
            float t = MA(re, c, -im * s);
            im = MA(re, s, im * c), re = t;
        }
        sum = MA(a, a, MA(b, b, sum));
    }
    sum *= 1.0f / 48.0f;
    float g = sum > 1e-8f ? 1.0f / __builtin_sqrtf(sum) : 0.0f;    /* an empty place stays silent */
    for (int i = 0; i < 1024; i++)
        h[i] *= g;
    for (int i = 0; i < HEAD; i++)
        room[i] = h[i] * (i < FROM ? 1.0f : xf[i - FROM]);
    for (int i = FROM; i < HEAD; i++)
        h[i] *= 1.0f - xf[i - FROM];
    for (int k = 0; k < TAIL; k++) {
        int m = LEAD + TAPS - 1 + 4 * k + 127;                       /* newest sample under the 255-tap low-pass */
        float s = 0.0f;
        for (int j = 0; j < 255; j++) {
            int i = m - j;
            if (i >= FROM && i < 1024)
                s = MA(lpg[j < 128 ? j : 254 - j], h[i], s);
        }
        room[HEAD + k] = 4.0f * s;
    }
    take(0, room);
}
static void wipe(void)
{
    zero((float *)(void *)&M, sizeof(M) / 4);
    zero(ST.z[0], 9);
    zero(ST.back, BACK);
    ST.env = ST.rear = ST.dr = 0.0f, ST.ref = 0.1f;
    S.clean = 1, S.at = S.late = 0;
}
static int cab_of(float v)
{
    int i = (int)(clampf(v, 0.0f, (float)NTAB) + 0.5f) - 1;
    return i >= 0 && irs[i].magic == MAGIC ? i : -1;
}
static void aim(const float *p, float *q)
{
    q[0] = cab_of(p[P_CABB]) < 0 ? 0.0f : k01(p[P_BLEND]), q[1] = k01(p[P_BREAK]), q[2] = k01(p[P_DIST]), q[3] = 2.0f * k01(p[P_VOL]), q[4] = clampf(p[P_RES], -12.0f, 12.0f), q[5] = 0.0f, q[6] = k01(p[P_OPEN]);
}
static void filters(const float *p, int all)
{
    float k[4] = { ST.par[4], clampf(p[P_RESHZ], 50.0f, 200.0f), clampf(p[P_LOCUT], 20.0f, 500.0f), clampf(p[P_HICUT], 2000.0f, 20000.0f) };
    if (!all)
        for (int i = 2; i < 4; i++) {                               /* the cuts glide */
            float d = k[i] - S.k[i], e = 0.002f * k[i];
            k[i] = d < e && d > -e ? k[i] : MA(0.06f, d, S.k[i]);
        }
    if (all || k[0] != S.k[0] || k[1] != S.k[1])
        bq_peak(&S.res, k[1], 1.6f, k[0], FS);
    if (all || k[2] != S.k[2])
        bq_high(&S.lo, k[2], 0.7071f, FS);
    if (all || k[3] != S.k[3])
        bq_low(&S.hi, k[3], 0.7071f, FS);
    for (int i = 0; i < 4; i++)
        S.k[i] = k[i];
}
static void start(const float *params)
{
    S.w = 0;
    wipe();
    aim(params, ST.par);
    ST.air = 0.0f, ST.fade = 1.0f;
    S.id = cab_of(params[P_CABB]);
    if (S.id >= 0)
        load(1, &irs[S.id]);
    filters(params, 1);
}
void ctl(const float *params, const uint32_t *word)
{
#ifdef __arm__
    const uint8_t *ir = (const uint8_t *)*word;
#else
    const uint8_t *ir = cab_ir;
    (void)word;
#endif
    for (int i = 0; i < NTAB; i++) {
        const uint32_t *a = (const uint32_t *)(const void *)(TABLE + 4096 * i);
        uint32_t *b = (uint32_t *)(void *)&irs[i], k = a[0] == MAGIC ? sizeof(ir_t) / 4 : 0;
        b[0] = 0;
        for (uint32_t j = 0; j < k; j++) {
            b[j] = a[j];
            __asm__ volatile("" : : : "memory");
        }
    }
    conv_init(), rates();
    if (*(const uint32_t *)(const void *)ir == MAGIC)
        load(0, (const ir_t *)(const void *)ir);
    else
        plain((const int32_t *)(const void *)ir);
    zero(B[1], 2 * TAIL), zero(A[1], 2 * HEAD);
    start(params);
}
/* the rings of spectra hold everything twice, so that a sum never runs over their end */
static __attribute__((noinline)) void again(float *restrict x, int row, int off, int n)
{
    for (; n--; x += row) {
        float a = x[0], b = x[1], c = x[2], d = x[3];
        x[off] = a, x[off + 1] = b, x[off + 2] = c, x[off + 3] = d;
    }
}
/* D = the low-pass's share of X, each bin of the quarter rate gathers four */
static __attribute__((noinline)) void down(const float *restrict X, int xs, float *restrict D)
{
    zero(D, 32);
    const float *h = LP;
    const uint8_t *q = quarter;
    for (int b = 0; b < 32; b++, X += xs)
        for (int k = 0; k < 4; k += 2, h += 2) {
            float *o = D + *q++, a = X[k], c = X[k + 1], u = h[0], v = h[1];
            o[0] = MA(-c, v, MA(a, u, o[0])), o[1] = MA(c, u, MA(a, v, o[1]));
        }
}
/* Y += the quarter rate's sound with noughts between, through the same low-pass */
static __attribute__((noinline)) void up(const float *restrict U, float *restrict Y)
{
    const float *h = LP;
    const uint8_t *q = quarter;
    for (int b = 0; b < 64; b++, h += 2, Y += 2) {
        const float *x = U + *q++;
        float a = x[0], c = x[1], u = h[0], v = h[1];
        Y[0] = MA(-c, v, MA(a, u, Y[0])), Y[1] = MA(c, u, MA(a, v, Y[1]));
    }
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
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f)) {
        start(params);
        S.clean = 0;
    }
    float q[7], o[7], d[7];
    aim(params, q);
    for (int i = 0; i < 7; i++) {
        float e = q[i] - ST.par[i];
        o[i] = ST.par[i], ST.par[i] = e < 1e-4f && e > -1e-4f ? q[i] : MA(0.15f, e, o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    }
    filters(params, 0);
    /* a change of the second cabinet: fade out, swap, fade in, about 10 ms */
    int cb = cab_of(params[P_CABB]), swap = cb >= 0 && cb != S.id;
    float f0 = ST.fade, f1 = MA(0.35f, (swap ? 0.0f : 1.0f) - f0, f0);
    if (swap && f1 < 0.02f) {
        f1 = 0.0f;
        S.id = cb;
        load(1, &irs[cb]);
    }
    ST.fade = f1;
    const int now = S.w >> 6 & 1;                                   /* the two last blocks take turns */
    float *restrict v = M.x[now], env = ST.env, br = o[1];
    for (int i = 0; i < N; i++) {
        float x = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f));
        v[i] = x;
    }
    if (S.k[0] != 0.0f)
        bq_block(&S.res, ST.z[0], v, N);
    else
        ST.z[0][0] = ST.z[0][1] = 0.0f;                             /* flat: it would pass the sound unchanged */
    if (br == 0.0f && ST.par[1] == 0.0f)
        env = ST.dr = 0.0f;
    else {
        float p = 0.0f, c = hz_pole(250.0f), g = ST.dr;
        for (int i = 0; i < N; i++)
            p = MA(v[i], v[i], p);
        p *= 1.0f / N, p *= frsqrt(p + 1e-12f);
        if (p > 0.002f)                                             /* the amplifier's level: up in 0.15 s, down in 3 s, kept through silence */
            ST.ref = MA(p > ST.ref ? 0.01f : 0.0005f, p - ST.ref, ST.ref);
        ST.dr = 1.3f * ST.par[1] / (ST.ref > 0.01f ? ST.ref : 0.01f);
        float dg = (ST.dr - g) * (1.0f / N);
        for (int i = 0; i < N; i++) {
            float u = v[i] * g;
            env = MA(c, u - env, env);                              /* how far out the cone is */
            float t = u / MA(0.35f * env, env, 1.0f), e = (ftanh(t + 0.2f) - 0.19737532f) * 1.0405f;
            br += d[1];
            v[i] = g > 0.001f ? e * MA(0.45f, br, 1.0f) / g : v[i];
            g += dg;
        }
    }
    ST.env = env;
    static float P_[32], Q_[128], y2[N];
    float bl = o[0], *restrict y = M.y;
    int two = o[0] > 0.0f || ST.par[0] > 0.0f, at = S.at = S.at ? S.at - 1 : PA - 1, lt = S.late = S.late ? S.late - 1 : PB + LATE - 1;
    conv64_in(M.x[!now], v, &M.X[0][at][0], 8 * PA);
    again(&M.X[0][at][0], 8 * PA, 4 * PA, 32);
    /* the late part: the low half at a quarter of the rate */
    float *d0_ = M.d[!now], *d1_ = M.d[now], *u0 = M.u[!now], *u1 = M.u[now];
    down(&M.X[0][at][0], 8 * PA, P_);
    conv16_out(P_, d1_);
    conv16_in(d0_, d1_, &M.D[0][lt][0], 8 * (PB + LATE));
    again(&M.D[0][lt][0], 8 * (PB + LATE), 4 * (PB + LATE), 8);
    conv_mac(&M.D[0][lt + LATE][0], 8 * (PB + LATE), B[0], PB, P_, 8);
    conv16_out(P_, u1);
    if (two) {
        conv_mac(&M.D[0][lt + LATE][0], 8 * (PB + LATE), B[1], PB, P_, 8);
        conv16_out(P_, y2);
        for (int i = 0; i < N / 4; i++)
            u1[i] = MA(ST.par[0], y2[i] - u1[i], u1[i]);
    }
    conv16_in(u0, u1, P_, 4);
    conv_mac(&M.X[0][at][0], 8 * PA, A[0], PA, Q_, 32);
    up(P_, Q_);
    conv64_out(Q_, y);
    if (two) {
        conv_mac(&M.X[0][at][0], 8 * PA, A[1], PA, Q_, 32);
        up(P_, Q_);
        conv64_out(Q_, y2);
        for (int i = 0; i < N; i++)
            y[i] = MA(bl, y2[i] - y[i], y[i]), bl += d[0];
    }
    bq_two(&S.lo, ST.z[1], &S.hi, ST.z[2], y, N);
    if (o[6] > 0.0f || ST.par[6] > 0.0f) {
        float t[N + BACK], c = hz_pole(1500.0f), r = ST.rear, k = -0.8f * o[6], dk = -0.8f * d[6];
        for (int i = 0; i < BACK; i++)
            t[i] = ST.back[i];
        for (int i = 0; i < N; i++) {
            t[BACK + i] = y[i];
            r = MA(c, t[i] - r, r);
            y[i] = MA(k, r, y[i]) * MA(0.18f, k, 1.0f), k += dk;                /* the fuller middle would be louder */
        }
        for (int i = 0; i < BACK; i++)
            ST.back[i] = t[N + i];
        ST.rear = r;
    } else
        for (int i = 0; i < BACK; i++)
            ST.back[i] = y[N - BACK + i];
    float air = ST.air, ds = o[2], lv = o[3], c = hz_pole(3500.0f), df = (f1 - f0) * (1.0f / N);
    float *restrict fl = M.floor + (S.w & 511);                    /* a whole block fits in */
    if (ds == 0.0f && ST.par[2] == 0.0f) {
        for (int i = 0; i < N; i++) {
            float x = y[i];
            fl[i] = x;
            buf[2 * i] = buf[2 * i + 1] = x * (lv * f0);
            lv += d[3], f0 += df;
        }
        air = y[N - 1];
    } else for (int i = 0; i < N; i++) {
        float x = y[i], g = M.floor[(S.w + (uint32_t)i - 307) & 511];              /* 7 ms: off the floor */
        fl[i] = x;
        air = MA(c, x - air, air);
        float a = (MA(-0.35f * ds, x - air, x) + 0.32f * ds * g) * lv * f0;
        buf[2 * i] = buf[2 * i + 1] = a;
        ds += d[2], lv += d[3], f0 += df;
    }
    ST.air = air;
    S.w += N;
}
