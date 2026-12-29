/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Freeze (MOD slot): catches a chord and holds it for as long as wanted, with nothing that repeats. A piece of 0.19 s is taken apart into its partials; each peak of the
 * spectrum is then carried on at its own frequency (a phase vocoder with locked peaks), frame after frame, half overlapping. The Fourier transforms are cut into small
 * portions, one per block. Our own design. */
#include "../sdk/fx.h"
enum { P_HOLD, P_AUTO, P_DRY, P_FROZEN, P_ATT, P_REL, P_MOVE, P_TONE, P_LOCUT, P_SENS, P_WAIT, NK };
#define LG 12
#define M (1 << LG)                                                 /* complex points */
#define L (2 * M)                                                   /* samples of a frame */
#define PART 512
#define SPIN 256                                                    /* lines turned in a block: the dearest of the jobs */
#define FLY 1024
static float z[L], qw[M];                                           /* the transform at work; the first quarter turn of tw, in the chip's memory: the transforms leap about in it */
static SLOW float ring[L], re[M + 1], im[M + 1], tw[L], out_[3][L], adv[M + 1], turn[M + 1];     /* tw: cosine and sine of k / L turns; adv, turn: per peak, in turns */
static SLOW uint16_t peak[M + 1];
static struct { float dry, wet, env, lo, hi, fast, slow, lpc, hpc; } ST;
enum { IDLE, TABLE, LOAD, FORTH, UNPACK, PEAKS, MOVE, TURN, BACK, STORE };
static struct { uint32_t w, from, seed; int job, idx, stage, cur, fresh, play, sound, have, want, held, wait, clean, table, since, due; } S;

static void start(const float *p)
{
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    zero(ring, L);
    ST.dry = 0.01f * clampf(p[P_DRY], 0.0f, 100.0f), ST.wet = 0.02f * clampf(p[P_FROZEN], 0.0f, 100.0f);
    ST.lpc = hz_pole(clampf(p[P_TONE], 500.0f, 16000.0f)), ST.hpc = hz_pole(clampf(p[P_LOCUT], 20.0f, 1000.0f));
    S.w = 0, S.seed = 77, S.job = S.table ? IDLE : TABLE, S.idx = 0, S.stage = 0, S.cur = 0, S.fresh = 0, S.play = 0, S.sound = 0, S.have = 0, S.want = 0, S.held = 0, S.wait = 0, S.since = 1000, S.due = 0, S.clean = 1;
}
void ctl(const float *params, const uint32_t *word) { (void)word; S.table = 0; start(params); }

INL void circle(float t, float *s, float *c)                        /* sine and cosine of t turns, 0 <= t < 1 */
{
    float g = t >= 0.5f ? -1.0f : 1.0f;
    dsp_sincos(clampf((t >= 0.5f ? t - 0.5f : t) * (2.0f * DSP_PI), 0.0f, DSP_PI), s, c);
    *s *= g, *c *= g;
}
INL float frac(float t) { t -= (float)(int)t; return t < 0.0f ? t + 1.0f : t; }
INL float power(int i) { return MA(re[i], re[i], im[i] * im[i]); }
INL uint32_t rev(uint32_t k)
{
#ifdef __arm__
    __asm__("rbit %0, %0" : "+r"(k));
#else
    k = (k >> 16) | (k << 16), k = ((k & 0xff00ff00u) >> 8) | ((k & 0x00ff00ffu) << 8), k = ((k & 0xf0f0f0f0u) >> 4) | ((k & 0x0f0f0f0fu) << 4);
    k = ((k & 0xccccccccu) >> 2) | ((k & 0x33333333u) << 2), k = ((k & 0xaaaaaaaau) >> 1) | ((k & 0x55555555u) << 1);
#endif
    return k >> (32 - LG);
}

/* radix 2, decimation in time, input in bit-reversed order; true when all stages are done */
static int fft_some(float sign)
{
    int st = S.stage, i = S.idx, left = FLY;
    while (left > 0 && st < LG) {
        int half = 1 << st;
        for (; left > 0 && i < M / 2; i++, left--) {
            int k = i & (half - 1), a = 2 * (((i >> st) << (st + 1)) + k), b = a + 2 * half, q = 2 * (k * (M >> st)), far = q >= M;
            const float *w = &qw[far ? q - M : q];
            float c = far ? -w[1] : w[0], s = sign * (far ? w[0] : w[1]), xr = MA(z[b], c, -z[b + 1] * s), xi = MA(z[b], s, z[b + 1] * c), yr = z[a], yi = z[a + 1];
            z[a] = yr + xr, z[a + 1] = yi + xi, z[b] = yr - xr, z[b + 1] = yi - xi;
        }
        if (i >= M / 2)
            i = 0, st++;
    }
    S.stage = st, S.idx = i;
    return st >= LG;
}
static void next(int job) { S.job = job, S.idx = 0, S.stage = 0; }

static void work(float move)
{
    int i = S.idx, e = i + PART;
    if (S.job == TABLE) {
        for (; i < e && i < M; i++) {
            circle((float)i * (1.0f / L), &tw[2 * i + 1], &tw[2 * i]);
            if (i < M / 2)
                qw[2 * i] = tw[2 * i], qw[2 * i + 1] = tw[2 * i + 1];
        }
        S.idx = i;
        if (i >= M)
            next(IDLE), S.table = 1;
    } else if (S.job == LOAD) {                                     /* two samples make one complex number; Hann window */
        for (; i < e; i++) {
            uint32_t r = 2 * rev((uint32_t)i), q = S.from + 2u * (uint32_t)i;
            float g = i < M / 2 ? 1.0f : -1.0f;
            int j = 2 * (2 * i & (M - 1));
            z[r] = ring[q & (L - 1)] * (0.5f - 0.5f * g * tw[j]), z[r + 1] = ring[(q + 1u) & (L - 1)] * (0.5f - 0.5f * g * tw[j + 2]);
        }
        S.idx = i;
        if (i >= M)
            next(FORTH);
    } else if (S.job == FORTH) {
        if (fft_some(-1.0f))
            next(UNPACK);
    } else if (S.job == UNPACK) {                                   /* the spectrum of the real signal from that of the pairs */
        for (; i < e && i <= M; i++) {
            int a = i & (M - 1), b = (M - i) & (M - 1);
            float ar = z[2 * a], ai = z[2 * a + 1], br = z[2 * b], bi = -z[2 * b + 1], er = 0.5f * (ar + br), ei = 0.5f * (ai + bi), dr = 0.5f * (ai - bi), di = -0.5f * (ar - br), c = i < M ? tw[2 * i] : -1.0f, s = i < M ? tw[2 * i + 1] : 0.0f;
            re[i] = er + dr * c + di * s, im[i] = ei + di * c - dr * s;
        }
        S.idx = i;
        if (i > M)
            next(PEAKS);
    } else if (S.job == PEAKS) {                                    /* every line belongs to a peak: up to the valley on either side */
        for (; i < e && i <= M; i++) {
            float b = power(i), a = i > 0 ? power(i - 1) : 0.0f, c = i < M ? power(i + 1) : 0.0f;
            turn[i] = adv[i] = 0.0f;
            peak[i] = i > 0 ? peak[i - 1] : 0;
            if (i > 0 && i < M && b >= a && b > c && b > 1e-10f) {
                float la = flog2(a + 1e-20f), lb = flog2(b + 1e-20f), lc = flog2(c + 1e-20f);
                adv[i] = frac(0.5f * ((float)i + clampf(0.5f * (la - lc) / (la - 2.0f * lb + lc - 1e-6f), -0.5f, 0.5f)));       /* turns per half frame */
                peak[i] = (uint16_t)i;
                for (int j = i - 1; j >= 0 && j > i - 24 && peak[j] != j && power(j) <= power(j + 1); j--)
                    peak[j] = (uint16_t)i;
            }
        }
        S.idx = i;
        if (i > M)
            S.have = 1, S.want = 0, next(MOVE);
    } else if (S.job == MOVE) {                                     /* the peaks move first; they are few */
        for (e = i + 4 * PART; i < e && i < M; i++)
            if (i > 0 && peak[i] == i)
                turn[i] = frac(turn[i] + adv[i] + 0.25f * move * noise(&S.seed));
        S.idx = i;
        if (i >= M)
            next(TURN);
    } else if (S.job == TURN) {
        for (e = i + SPIN; i < e && i < M; i++) {
            int b = M - i;
            float s, c;
            circle(clampf(turn[peak[i]], 0.0f, 0.999999f), &s, &c);
            float ar = re[i] * c - im[i] * s, ai = re[i] * s + im[i] * c;
            circle(clampf(turn[peak[b]], 0.0f, 0.999999f), &s, &c);
            float br = re[b] * c - im[b] * s, bi = -(re[b] * s + im[b] * c), er = ar + br, ei = ai + bi, dr = ar - br, di = ai - bi;
            float or_ = dr * tw[2 * i] - di * tw[2 * i + 1], oi = dr * tw[2 * i + 1] + di * tw[2 * i];
            uint32_t r = 2 * rev((uint32_t)i);
            z[r] = 0.5f * (er - oi), z[r + 1] = 0.5f * (ei + or_);
        }
        S.idx = i;
        if (i >= M)
            next(BACK);
    } else if (S.job == BACK) {
        if (fft_some(1.0f))
            next(STORE);
    } else if (S.job == STORE) {
        float *q = out_[(S.cur + 1) % 3];
        for (e = i + 2 * PART; i < e; i++)
            q[i] = clampf(z[i] * (1.0f / M), -8.0f, 8.0f);
        S.idx = i;
        if (i >= L)
            S.fresh = 1, next(IDLE);
    }
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            start(params);
        return;
    }
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        start(params);
    S.clean = 0;
    float pk = 0.0f;
    for (int i = 0; i < N; i++) {
        float m = clampf(0.5f * (buf[2 * i] + buf[2 * i + 1]), -8.0f, 8.0f);
        ring[(S.w + (uint32_t)i) & (L - 1)] = m;
        m = m < 0.0f ? -m : m, pk = m > pk ? m : pk;
    }
    S.w += N;
    int hold = params[P_HOLD] >= 0.5f, aut = params[P_AUTO] >= 0.5f;
    ST.fast = pk > ST.fast ? pk : MA(0.07f, pk - ST.fast, ST.fast);
    if (ST.fast > db2lin(clampf(params[P_SENS], -70.0f, -10.0f)) && ST.fast > 2.0f * ST.slow && S.since > 20) {
        S.since = 0;
        if (aut && !hold && S.wait == 0)
            S.wait = 120;                                           /* 0.17 s after the pick the string has settled */
    }
    S.since += S.since < 1000;
    ST.slow = MA(ST.fast > ST.slow ? 0.10f : 0.04f, ST.fast - ST.slow, ST.slow);
    if (S.wait > 0 && --S.wait == 0 && aut)
        S.want = 1;
    if (hold && !S.held)                                            /* pressed right after a pick: wait until the attack is out of the piece that is caught */
        S.due = 1;
    if (!hold)
        S.due = 0;
    if (S.due && S.since >= (int)(clampf(params[P_WAIT], 0.0f, 250.0f) * (0.001f * FS / N)))
        S.due = 0, S.want = 1, S.have = S.sound;
    S.held = hold;

    if (S.job == IDLE && S.table) {
        if (S.want)
            S.from = S.w, S.want = 0, next(LOAD), S.fresh = 0;
        else if (S.have && !S.fresh)
            next(MOVE);
    }
    work(k01(params[P_MOVE]));
    if (S.sound ? S.play >= M : S.fresh) {                          /* next half frame */
        if (S.fresh)
            S.cur = (S.cur + 1) % 3, S.fresh = 0, S.sound = S.sound == 0 ? 1 : 2;
        else
            S.sound = 0;                                            /* nothing new in time: leave with the last frame's end */
        S.play = 0;
    }
    /* Auto 1 lets go when the strings are muted, Auto 2 keeps the pad */
    int keep = hold || (aut && (params[P_AUTO] >= 1.5f || S.wait || ST.fast > 0.06f * db2lin(clampf(params[P_SENS], -70.0f, -10.0f)))), on = keep && S.sound;
    float at = N / (clampf(params[P_ATT], 5.0f, 5000.0f) * 0.001f * FS), rl = N / (clampf(params[P_REL], 5.0f, 10000.0f) * 0.001f * FS), e0 = ST.env, e1 = clampf(on ? e0 + at : e0 - rl, 0.0f, 1.0f), de = (e1 - e0) * (1.0f / N);
    ST.env = e1;
    if (!keep && e1 == 0.0f)
        S.have = 0;
    float d = ST.dry, w = ST.wet, dd = (0.01f * clampf(params[P_DRY], 0.0f, 100.0f) - d) * (0.2f / N), dw = (0.02f * clampf(params[P_FROZEN], 0.0f, 100.0f) - w) * (0.2f / N), lo = ST.lo, hi = ST.hi;
    ST.lpc = MA(0.2f, hz_pole(clampf(params[P_TONE], 500.0f, 16000.0f)) - ST.lpc, ST.lpc), ST.hpc = MA(0.2f, hz_pole(clampf(params[P_LOCUT], 20.0f, 1000.0f)) - ST.hpc, ST.hpc);
    const float *a = &out_[S.cur][S.play], *b = &out_[(S.cur + 2) % 3][M + S.play];
    for (int i = 0; i < N; i++) {
        float x = (S.sound ? a[i] : 0.0f) + (S.sound == 2 ? b[i] : 0.0f);
        lo = MA(ST.hpc, x - lo, lo), hi = MA(ST.lpc, x - lo - hi, hi);
        x = hi * e0 * w;
        buf[2 * i] = MA(clampf(buf[2 * i], -16.0f, 16.0f), d, x), buf[2 * i + 1] = MA(clampf(buf[2 * i + 1], -16.0f, 16.0f), d, x);
        e0 += de, d += dd, w += dw;
    }
    if (S.sound)
        S.play += N;
    ST.dry = d, ST.wet = w, ST.lo = lo, ST.hi = hi;
}
