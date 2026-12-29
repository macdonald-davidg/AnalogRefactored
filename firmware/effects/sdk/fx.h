/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Small tools shared by the hand-written effects of firmware/build/effects.py. */
#ifndef GP_FX_H
#define GP_FX_H
#include <stddef.h>
#include "drive.h"
#define FS 44100.0f
#define N 64
#define SLOW __attribute__((section(".bss.sdram")))
#define OWNRAM __attribute__((section(".bss.quick")))                 /* the processor's own data memory, 21 KB, for the amps alone (build/effects.py): never waits, two numbers a cycle. Not cleared by anybody */
#define LN2 0.693147181f

INL float k01(float x) { return clampf(x, 0.0f, 100.0f) * 0.01f; }
INL float db2lin(float db) { return dsp_exp2(db * 0.166096405f); }
INL float hz_pole(float hz) { return 1.0f - dsp_exp2(-1.44269504f * 6.28318531f * hz / FS); }     /* one-pole coefficient */
INL float sec_pole(float s, float step) { return 1.0f - dsp_exp2(-1.44269504f * step / s); }       /* time constant s, one use per step seconds */

static __attribute__((noinline, unused)) void zero(float *x, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++) {
        x[i] = 0.0f;
        __asm__ volatile("" : : "r"(x) : "memory");                 /* no memset call */
    }
}

/* no NaN, and the sum of the squares below lim^2 (so nothing beyond lim) */
static __attribute__((noinline, unused)) int sane(const float *x, uint32_t n, float lim)
{
    float a = 0.0f, b = 0.0f, c = 0.0f, d = 0.0f;
    for (; n & 3; n--, x++)
        a = MA(*x, *x, a);
    for (; n; n -= 4, x += 4)
        a = MA(x[0], x[0], a), b = MA(x[1], x[1], b), c = MA(x[2], x[2], c), d = MA(x[3], x[3], d);
    return a + b + c + d < lim * lim;
}

INL float noise(uint32_t *seed)                                     /* -1..1 */
{
    *seed = *seed * 1664525u + 1013904223u;
    return (float)(int32_t)*seed * 4.6566e-10f;
}

INL float wave(uint32_t ph)                                         /* sine from two parabolas, corrected; error 0.1 % */
{
    float x = (float)(int32_t)ph * 4.6566e-10f, y = 4.0f * x * (1.0f - (x < 0.0f ? -x : x));
    return MA(0.225f, y * (y < 0.0f ? -y : y) - y, y);
}
INL uint32_t turns(float hz, float seconds) { return (uint32_t)(hz * seconds * 4294967296.0f); }

/* log2, error below 2e-05; x > 0 */
INL float flog2(float x)
{
    uint32_t b = dsp_bits(x);
    float e = (float)((int32_t)(b >> 23) - 127), m = dsp_float((b & 0x7fffffu) | 0x3f800000u) - 1.0f;
    return e + MA(m * (1.0f - m), MA(MA(MA(-0.044243741f, m, 0.14701877f), m, -0.26653628f), m, 0.44183587f), m);
}
INL float lin2db(float x) { return 6.02059991f * flog2(x + 1e-9f); }

/* 1 / sqrt(x) for x > 0, within 5e-6: nothing waits for it, while the processor's own root and division stop everything else for some thirty cycles */
INL float frsqrt(float x)
{
    float y = dsp_float(0x5f375a86u - (dsp_bits(x) >> 1)), h = 0.5f * x;
    y = y * (1.5f - h * y * y);
    return y * (1.5f - h * y * y);
}

/* the same for n of them (a multiple of 4), four side by side */
static __attribute__((noinline, unused)) void frsqrts(const float *restrict x, float *restrict y, int n)
{
#ifdef __arm__
    __asm__ volatile("vmov.f32 s16, #1.5\n vmov.f32 s17, #0.5\n"
        "1: vldmia %[x]!, {s0-s3}\n subs %[n], %[n], #4\n vmov r2, r3, s0, s1\n vmov r4, r5, s2, s3\n vmul.f32 s4, s0, s17\n vmul.f32 s5, s1, s17\n vmul.f32 s6, s2, s17\n vmul.f32 s7, s3, s17\n "
        "sub.w r2, %[k], r2, lsr #1\n sub.w r3, %[k], r3, lsr #1\n sub.w r4, %[k], r4, lsr #1\n sub.w r5, %[k], r5, lsr #1\n vmov s8, s9, r2, r3\n vmov s10, s11, r4, r5\n"
        "vmul.f32 s12, s4, s8\n vmul.f32 s13, s5, s9\n vmul.f32 s14, s6, s10\n vmul.f32 s15, s7, s11\n vmul.f32 s12, s12, s8\n vmul.f32 s13, s13, s9\n vmul.f32 s14, s14, s10\n vmul.f32 s15, s15, s11\n vsub.f32 s12, s16, s12\n vsub.f32 s13, s16, s13\n vsub.f32 s14, s16, s14\n vsub.f32 s15, s16, s15\n vmul.f32 s8, s8, s12\n vmul.f32 s9, s9, s13\n vmul.f32 s10, s10, s14\n vmul.f32 s11, s11, s15\n "
        "vmul.f32 s12, s4, s8\n vmul.f32 s13, s5, s9\n vmul.f32 s14, s6, s10\n vmul.f32 s15, s7, s11\n vmul.f32 s12, s12, s8\n vmul.f32 s13, s13, s9\n vmul.f32 s14, s14, s10\n vmul.f32 s15, s15, s11\n vsub.f32 s12, s16, s12\n vsub.f32 s13, s16, s13\n vsub.f32 s14, s16, s14\n vsub.f32 s15, s16, s15\n vmul.f32 s8, s8, s12\n vmul.f32 s9, s9, s13\n vmul.f32 s10, s10, s14\n vmul.f32 s11, s11, s15\n "
        "vstmia %[y]!, {s8-s11}\n bne 1b\n"
        : [x] "+r"(x), [y] "+r"(y), [n] "+r"(n) : [k] "r"(0x5f375a86u)
        : "cc", "memory", "r2", "r3", "r4", "r5", "s0", "s1", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "s12", "s13", "s14", "s15", "s16", "s17");
#else
    for (int i = 0; i < n; i++)
        y[i] = frsqrt(x[i]);
#endif
}

typedef struct { float b0, b1, b2, a1, a2; } bq_t;
INL void bq_low(bq_t *k, float hz, float q, float fs)               /* bilinear, unity at 0 Hz */
{
    float s, c;
    dsp_sincos(DSP_PI * hz / fs, &s, &c);
    float g = s / c, n = 1.0f / (1.0f + g / q + g * g);
    k->b0 = k->b2 = g * g * n, k->b1 = 2.0f * k->b0;
    k->a1 = 2.0f * (g * g - 1.0f) * n, k->a2 = (1.0f - g / q + g * g) * n;
}
INL void bq_high(bq_t *k, float hz, float q, float fs)
{
    float s, c;
    dsp_sincos(DSP_PI * hz / fs, &s, &c);
    float g = s / c, n = 1.0f / (1.0f + g / q + g * g);
    k->b0 = k->b2 = n, k->b1 = -2.0f * n;
    k->a1 = 2.0f * (g * g - 1.0f) * n, k->a2 = (1.0f - g / q + g * g) * n;
}
INL void bq_band(bq_t *k, float hz, float q, float fs)              /* unity at the peak */
{
    float s, c;
    dsp_sincos(DSP_PI * hz / fs, &s, &c);
    float g = s / c, n = 1.0f / (1.0f + g / q + g * g);
    k->b0 = g / q * n, k->b1 = 0.0f, k->b2 = -k->b0;
    k->a1 = 2.0f * (g * g - 1.0f) * n, k->a2 = (1.0f - g / q + g * g) * n;
}
INL void bq_peak(bq_t *k, float hz, float q, float db, float fs)
{
    float s, c, A = dsp_db_to_A(db);
    dsp_sincos(2.0f * DSP_PI * hz / fs, &s, &c);
    float al = s / (2.0f * q), n = 1.0f / (1.0f + al / A);
    k->b0 = (1.0f + al * A) * n, k->b1 = k->a1 = -2.0f * c * n, k->b2 = (1.0f - al * A) * n, k->a2 = (1.0f - al / A) * n;
}
INL float bq_run(const bq_t *restrict k, float *restrict z, float x)
{
    float y = MA(k->b0, x, z[0]);
    z[0] = MA(k->b1, x, MA(-k->a1, y, z[1]));
    z[1] = MA(k->b2, x, -k->a2 * y);
    return y;
}
static __attribute__((noinline, unused)) void bq_block(const bq_t *restrict k, float *restrict z, float *restrict x, int n)
{
    float b0 = k->b0, b1 = k->b1, b2 = k->b2, a1 = k->a1, a2 = k->a2, z1 = z[0], z2 = z[1];
    for (int i = 0; i < n; i++) {
        float u = x[i], y = MA(b0, u, z1);
        z1 = MA(b1, u, MA(-a1, y, z2));
        z2 = MA(b2, u, -a2 * y);
        x[i] = y;
    }
    z[0] = z1, z[1] = z2;
}

/* two in a row, side by side: the second works while the first waits */
static __attribute__((noinline, unused)) void bq_two(const bq_t *restrict k, float *restrict z, const bq_t *restrict l, float *restrict q, float *restrict x, int n)
{
    float b0 = k->b0, b1 = k->b1, b2 = k->b2, a1 = k->a1, a2 = k->a2, z1 = z[0], z2 = z[1], c0 = l->b0, c1 = l->b1, c2 = l->b2, d1 = l->a1, d2 = l->a2, q1 = q[0], q2 = q[1];
    for (int i = 0; i < n; i++) {
        float u = x[i], y = MA(b0, u, z1), w = MA(c0, y, q1);
        z1 = MA(b1, u, MA(-a1, y, z2));
        z2 = MA(b2, u, -a2 * y);
        q1 = MA(c1, y, MA(-d1, w, q2));
        q2 = MA(c2, y, -d2 * w);
        x[i] = w;
    }
    z[0] = z1, z[1] = z2, q[0] = q1, q[1] = q2;
}

static __attribute__((noinline, unused)) float dot(const float *a, const float *b, int n)          /* n a multiple of 8 */
{
#ifdef __arm__
    register float r __asm__("s0");
    __asm__ volatile("vmov.f32 s0, #0.5\n vsub.f32 s0, s0, s0\n vmov.f32 s1, s0\n"
        "1: vldmia %[a]!, {s16-s23}\n vldmia %[b]!, {s24-s31}\n"
        "vfma.f32 s0, s16, s24\n vfma.f32 s1, s20, s28\n vfma.f32 s0, s17, s25\n vfma.f32 s1, s21, s29\n"
        "vfma.f32 s0, s18, s26\n vfma.f32 s1, s22, s30\n vfma.f32 s0, s19, s27\n vfma.f32 s1, s23, s31\n"
        "subs %[n], #8\n bne 1b\n vadd.f32 s0, s0, s1\n"
        : [a] "+r"(a), [b] "+r"(b), [n] "+r"(n), "=t"(r) : : "cc", "memory", "s1", "s16", "s17", "s18", "s19", "s20", "s21", "s22", "s23", "s24", "s25", "s26", "s27", "s28", "s29", "s30", "s31");
    return r;
#else
    float s = 0.0f, t = 0.0f;
    for (int i = 0; i < n; i += 8) {
        s = MA(a[i], b[i], s), t = MA(a[i + 4], b[i + 4], t);
        s = MA(a[i + 1], b[i + 1], s), t = MA(a[i + 5], b[i + 5], t);
        s = MA(a[i + 2], b[i + 2], s), t = MA(a[i + 6], b[i + 6], t);
        s = MA(a[i + 3], b[i + 3], s), t = MA(a[i + 7], b[i + 7], t);
    }
    return s + t;
#endif
}

/* Four sums at once, over x, x + 1, x + 2, x + 3: half the memory traffic of four dot(); n a multiple of 8 */
static __attribute__((noinline, unused)) void dot4(const float *a, const float *x, int n, float *restrict y)
{
#ifdef __arm__
    /* the window of seven samples lies in two groups of four registers, filled in turn */
#define D4(a0, a1, a2, a3, x0, x1, x2, x3, x4, x5, x6) \
    "vfma.f32 s0, " a0 ", " x0 "\n vfma.f32 s1, " a0 ", " x1 "\n vfma.f32 s2, " a0 ", " x2 "\n vfma.f32 s3, " a0 ", " x3 "\n" \
    "vfma.f32 s0, " a1 ", " x1 "\n vfma.f32 s1, " a1 ", " x2 "\n vfma.f32 s2, " a1 ", " x3 "\n vfma.f32 s3, " a1 ", " x4 "\n" \
    "vfma.f32 s0, " a2 ", " x2 "\n vfma.f32 s1, " a2 ", " x3 "\n vfma.f32 s2, " a2 ", " x4 "\n vfma.f32 s3, " a2 ", " x5 "\n" \
    "vfma.f32 s0, " a3 ", " x3 "\n vfma.f32 s1, " a3 ", " x4 "\n vfma.f32 s2, " a3 ", " x5 "\n vfma.f32 s3, " a3 ", " x6 "\n"
    __asm__ volatile("vldmia %[x]!, {s16-s19}\n vmov.f32 s0, #0.5\n vsub.f32 s0, s0, s0\n vmov.f32 s1, s0\n vmov.f32 s2, s0\n vmov.f32 s3, s0\n"
        "1: vldmia %[a]!, {s8-s15}\n vldmia %[x]!, {s20-s23}\n" D4("s8", "s9", "s10", "s11", "s16", "s17", "s18", "s19", "s20", "s21", "s22")
        "vldmia %[x]!, {s16-s19}\n" D4("s12", "s13", "s14", "s15", "s20", "s21", "s22", "s23", "s16", "s17", "s18")
        "subs %[n], #8\n bne 1b\n vstmia %[y], {s0-s3}\n"
        : [a] "+r"(a), [x] "+r"(x), [n] "+r"(n) : [y] "r"(y)
        : "cc", "memory", "s0", "s1", "s2", "s3", "s8", "s9", "s10", "s11", "s12", "s13", "s14", "s15", "s16", "s17", "s18", "s19", "s20", "s21", "s22", "s23");
#undef D4
#else
    for (int j = 0; j < 4; j++) {
        float s = 0.0f;
        for (int k = 0; k < n; k++)
            s = MA(a[k], x[j + k], s);
        y[j] = s;
    }
#endif
}

/* Two samples in one word, as half-precision numbers (11 bits and an exponent: some 72 dB below the sound itself, however soft it is): half the way to the slow memory. The processor turns them in a cycle each */
typedef union { float f; uint32_t u; } two_t;
#ifdef __arm__
INL void two_get(const two_t *p, float *restrict a, float *restrict b)
{
    float v = p->f, x, y;
    __asm__("vcvtb.f32.f16 %0, %2\n vcvtt.f32.f16 %1, %2" : "=&t"(x), "=t"(y) : "t"(v));
    *a = x, *b = y;
}
INL void two_put(two_t *p, float a, float b)
{
    float v = a;
    __asm__("vcvtb.f16.f32 %0, %1\n vcvtt.f16.f32 %0, %2" : "=&t"(v) : "t"(a), "t"(b));
    p->f = v;
}
#else
INL float half_up(uint32_t h)
{
    uint32_t s = (h & 0x8000u) << 16, e = h >> 10 & 31, m = h & 1023;
    if (!e)
        return dsp_float(s | dsp_bits((float)m * 5.9604644775390625e-8f));
    return dsp_float(s | (e == 31 ? 0x7f800000u : (e + 112) << 23) | m << 13);
}
INL uint32_t half_down(float x)                                     /* to the nearest, ties to even, as the processor does */
{
    uint32_t b = dsp_bits(x), s = b >> 16 & 0x8000u, a = b & 0x7fffffffu;
    if (a > 0x7f800000u)
        return s | 0x7e00u | (a >> 13 & 0x3ffu);
    if (a >= 0x477ff000u)
        return s | 0x7c00u;
    if (a < 0x38800000u) {                                          /* below 2^-14: whole steps of 2^-24 */
        float t = dsp_float(a) * 16777216.0f;
        uint32_t q = (uint32_t)t;
        float d = t - (float)q;
        return s | (q + (d > 0.5f || (d == 0.5f && (q & 1u))));
    }
    uint32_t q = (a - 0x38000000u) >> 13, d = a & 0x1fffu;
    return s | (q + (d > 0x1000u || (d == 0x1000u && (q & 1u))));
}
INL void two_get(const two_t *p, float *restrict a, float *restrict b) { *a = half_up(p->u & 0xffffu), *b = half_up(p->u >> 16); }
INL void two_put(two_t *p, float a, float b) { p->u = half_down(a) | half_down(b) << 16; }
#endif

/* Lagrange over four points; t 0..1 between b and c */
INL float lag4(float a, float b, float c, float d, float t)
{
    float e = b - c, c3 = (d - a + 3.0f * e) * (1.0f / 6.0f), c2 = 0.5f * (a + c) - b, c1 = c - b - c2 - c3;
    return MA(MA(MA(c3, t, c2), t, c1), t, b);
}
/* line of 2^k samples, w = index of the next sample to be written; d samples back from w (d >= 2) */
INL float tap(const float *restrict line, uint32_t mask, uint32_t w, float d)
{
    int n = (int)d;
    float t = d - (float)n;
    uint32_t i = w - (uint32_t)n;
    return lag4(line[(i + 1) & mask], line[i & mask], line[(i - 1) & mask], line[(i - 2) & mask], t);
}
/* n (a multiple of 16) outputs of tap() while w moves on and d by dd each time. The four weights are worked out every 64, 16, 8 or 4 samples (the faster d moves, the more often) and
 * slide in a straight line between: a dozen instructions per sample, and within about -75 dB of tap(). Very fast moves go through tap(). Returns d at the end */
INL void weights(float t, float *restrict q)
{
    float a = t + 1.0f, b = t - 1.0f, c = t - 2.0f, u = a * t, v = b * c;
    q[0] = t * v * (-1.0f / 6.0f), q[1] = 0.5f * a * v, q[2] = -0.5f * u * c, q[3] = u * b * (1.0f / 6.0f);
}
static __attribute__((noinline, unused)) float taps(const float *restrict line, uint32_t mask, uint32_t w, float d, float dd, float *restrict y, int n)
{
    const float v = dd < 0.0f ? -dd : dd;
    const int k = v < 0.0005f && n == 64 ? 64 : v < 0.002f ? 16 : v < 0.006f ? 8 : 4;
    if (v > 0.03125f) {
        for (; n > 0; n--, w++, d += dd)
            *y++ = tap(line, mask, w, d);
        return d;
    }
    float q[4], r[4], e[68];
    if (dd == 0.0f) {                                               /* it stands still */
        const int m = (int)d;
        weights(d - (float)m, q);
        float w0 = q[0], w1 = q[1], w2 = q[2], w3 = q[3];
        for (uint32_t p = (w - (uint32_t)m - 2u) & mask; n > 0;) {
            int j = (int)(mask + 1u - p) - 3;
            if (j <= 0) {
                *y++ = MA(w0, line[(p + 3u) & mask], MA(w1, line[(p + 2u) & mask], MA(w2, line[(p + 1u) & mask], w3 * line[p]))), p = (p + 1u) & mask, n--;
                continue;
            }
            j = j < n ? j : n, n -= j;
            const float *restrict x = line + p;
            p = (p + (uint32_t)j) & mask;
            if (w1 == 1.0f)                                         /* on a sample */
                for (x += 2; j > 0; j--)
                    *y++ = *x++;
            else
                for (float a = x[0], b = x[1], c = x[2]; j > 0; j--, x++) {
                    float z = x[3];
                    *y++ = MA(w0, z, MA(w1, c, MA(w2, b, w3 * a))), a = b, b = c, c = z;
                }
        }
        return d;
    }
    for (; n > 0; n -= k, w += (uint32_t)k) {
        int m = (int)d;
        float t = d - (float)m, g = k == 64 ? 0.015625f : k == 16 ? 0.0625f : k == 8 ? 0.125f : 0.25f;
        uint32_t p = (w - (uint32_t)m - 2u) & mask;
        const float *x = line + p;
        weights(t, q);
        weights(MA((float)k, dd, t), r);
        d = MA((float)k, dd, d);
        if (__builtin_expect(p + (uint32_t)k + 3u > mask, 0)) {     /* over the end of the ring */
            for (int i = 0; i < k + 3; i++)
                e[i] = line[(p + (uint32_t)i) & mask];
            x = e;
        }
        float w0 = q[0], w1 = q[1], w2 = q[2], w3 = q[3], d0 = (r[0] - w0) * g, d1 = (r[1] - w1) * g, d2 = (r[2] - w2) * g, d3 = (r[3] - w3) * g, a = x[0], b = x[1], c = x[2];
        x += 3;
#define TAP1(a, b, c, z) z = *x++, *y++ = MA(w0, z, MA(w1, c, MA(w2, b, w3 * a))), w0 += d0, w1 += d1, w2 += d2, w3 += d3
        for (int i = 0; i < k; i += 4) {
            float z;
            TAP1(a, b, c, z);
            TAP1(b, c, z, a);
            TAP1(c, z, a, b);
            TAP1(z, a, b, c);
        }
#undef TAP1
    }
    return d;
}
#ifndef GP_FX_TEMPO
#define GP_FX_TEMPO
/* note values of the stock Sync switch, in beats: 1/1 1/2 1/2D 1/2T 1/4 1/4D 1/4T 1/8 1/8D 1/8T 1/16 */
__attribute__((unused)) static const float notes_[11] = { 4.0f, 2.0f, 3.0f, 1.33333333f, 1.0f, 1.5f, 0.666666667f, 0.5f, 0.75f, 0.333333333f, 0.25f };
INL float note_ms(float v, uint32_t beat) { return clampf((float)(beat & 0xffffu), 100.0f, 3000.0f) * notes_[(int)clampf(v, 0.0f, 10.0f)]; }
INL float rate_hz(float v, int sync, uint32_t beat, float lo, float hi) { return clampf(sync ? 1000.0f / note_ms(v, beat) : v, lo, hi); }
#endif
#endif
