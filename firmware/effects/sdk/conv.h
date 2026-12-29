/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Long filters in blocks: the sound of a FIR filter, sample for sample and without delay, for a fraction of its products.
 *
 * The filter is cut into parts of B taps, B being the block of sound. A part is played by a transform of 2 B samples (the block and the one before it), one product per bin, and a transform back; only the last B samples are used, as the first B are
 * mixed up with the wrap around. The transform is the "negacyclic" one: the 2 B real samples are taken as B complex ones, x[n] + i x[n + B], and evaluated at the B roots of z^B = i. It has no bin that is different from the others and no order to be put
 * right: all bins are complex and what multiplies them in the same order gives the right sound. Its twiddle factors contain the shift by a fraction of a bin.
 *
 *   conv64_in(x0, x1, X)     x0: the last block of 64, x1: this one; X: 64 complex numbers     conv16_in: the same with 16
 *   conv64_out(Y, y)         the 64 new samples
 *   conv_ir(...)             a part of the filter: the same transform with the second half empty; scale 1 / B goes in here
 *   conv_mac(X, H, P, Y)     Y = sum over P parts (even), for two bins: X and H lie as [part][re0 im0 re1 im1]
 */
#ifndef GP_CONV_H
#define GP_CONV_H
#include "fx.h"

#define C8(a) a##0, a##1, a##2, a##3, a##4, a##5, a##6, a##7
#define R2 0.70710678f
/* eight points, in place: r, i -> sums over r[m] w^(jm), w = exp(+-2 pi i / 8); D = 1 or -1 is the sign */
#define DFT8(r, i, D) do { \
    float a0 = r##0 + r##4, b0 = i##0 + i##4, a4 = r##0 - r##4, b4 = i##0 - i##4, a1 = r##1 + r##5, b1 = i##1 + i##5, a5 = r##1 - r##5, b5 = i##1 - i##5; \
    float a2 = r##2 + r##6, b2 = i##2 + i##6, a6 = r##2 - r##6, b6 = i##2 - i##6, a3 = r##3 + r##7, b3 = i##3 + i##7, a7 = r##3 - r##7, b7 = i##3 - i##7; \
    float c0 = a0 + a2, d0 = b0 + b2, c2 = a0 - a2, d2 = b0 - b2, c1 = a1 + a3, d1 = b1 + b3, c3 = a1 - a3, d3 = b1 - b3; \
    r##0 = c0 + c1, i##0 = d0 + d1, r##4 = c0 - c1, i##4 = d0 - d1; \
    r##2 = c2 - D * d3, i##2 = d2 + D * c3, r##6 = c2 + D * d3, i##6 = d2 - D * c3; \
    c0 = a4 - D * b6, d0 = b4 + D * a6, c2 = a4 + D * b6, d2 = b4 - D * a6;              /* 1 and 5, 3 and 7 */ \
    c1 = a5 - D * b7, d1 = b5 + D * a7, c3 = a5 + D * b7, d3 = b5 - D * a7; \
    a0 = R2 * (c1 - D * d1), b0 = R2 * (d1 + D * c1), a1 = R2 * (-c3 - D * d3), b1 = R2 * (D * c3 - d3); \
    r##1 = c0 + a0, i##1 = d0 + b0, r##5 = c0 - a0, i##5 = d0 - b0, r##3 = c2 + a1, i##3 = d2 + b1, r##7 = c2 - a1, i##7 = d2 - b1; } while (0)
#define DFT4(r, i, D) do { \
    float a0 = r##0 + r##2, b0 = i##0 + i##2, a1 = r##0 - r##2, b1 = i##0 - i##2, a2 = r##1 + r##3, b2 = i##1 + i##3, a3 = r##1 - r##3, b3 = i##1 - i##3; \
    r##0 = a0 + a2, i##0 = b0 + b2, r##2 = a0 - a2, i##2 = b0 - b2, r##1 = a1 - D * b3, i##1 = b1 + D * a3, r##3 = a1 + D * b3, i##3 = b1 - D * a3; } while (0)

static float cv8[9][14], cv4[5][6];                                 /* twiddle factors: [0] of the first step, [1 + j] of the second for group j */
static void cv_turn(float w, float *p)                              /* cosine and sine of w, |w| below pi */
{
    float s, c;
    dsp_sincos(w < 0.0f ? -w : w, &s, &c);
    p[0] = c, p[1] = w < 0.0f ? -s : s;
}
static void conv_init(void)
{
    for (int j = -1; j < 8; j++)                                    /* z^8 = r_j, r_j^8 = i: the turn is a sixteenth of pi, then an eighth of that and of j whole turns more */
        for (int m = 1; m < 8; m++)
            cv_turn((j < 0 ? DSP_PI / 16.0f : DSP_PI / 128.0f * (float)(1 + 4 * (j < 4 ? j : j - 8))) * (float)m, &cv8[j + 1][2 * m - 2]);
    for (int j = -1; j < 4; j++)
        for (int m = 1; m < 4; m++)
            cv_turn((j < 0 ? DSP_PI / 8.0f : DSP_PI / 32.0f * (float)(1 + 4 * (j < 2 ? j : j - 4))) * (float)m, &cv4[j + 1][2 * m - 2]);
}
/* (a + i b) (c + i s), and with the other sign of s */
#define TWF(m, a, b) r##m = MA(a, w[2 * m - 2], -(b) * w[2 * m - 1]), i##m = MA(a, w[2 * m - 1], (b) * w[2 * m - 2])
static __attribute__((noinline)) void conv64_in(const float *restrict x0, const float *restrict x1, float *restrict X, int step)     /* bins 2 k, 2 k + 1 at X[k * step ..] */
{
    float t[128];
    const float *w = cv8[0];
    for (int k = 0; k < 8; k++) {
        float r0 = x0[k], i0 = x1[k], C8(r_), C8(i_);
        (void)r_0, (void)i_0;
        float r1, r2, r3, r4, r5, r6, r7, i1, i2, i3, i4, i5, i6, i7;
#define G(m) r_##m = x0[k + 8 * m], i_##m = x1[k + 8 * m], TWF(m, r_##m, i_##m)
        G(1), G(2), G(3), G(4), G(5), G(6), G(7);
#undef G
        DFT8(r, i, 1.0f);
        float *o = t + 2 * k;
#define P(j) o[16 * j] = r##j, o[16 * j + 1] = i##j
        P(0), P(1), P(2), P(3), P(4), P(5), P(6), P(7);
#undef P
    }
    for (int j = 0; j < 8; j++) {
        const float *a = t + 16 * j;
        float *o = X + 4 * j * step;
        w = cv8[1 + j];
        float r0 = a[0], i0 = a[1], r1, r2, r3, r4, r5, r6, r7, i1, i2, i3, i4, i5, i6, i7;
#define G(m) TWF(m, a[2 * m], a[2 * m + 1])
        G(1), G(2), G(3), G(4), G(5), G(6), G(7);
#undef G
        DFT8(r, i, 1.0f);
        o[0] = r0, o[1] = i0, o[2] = r1, o[3] = i1, o += step;
        o[0] = r2, o[1] = i2, o[2] = r3, o[3] = i3, o += step;
        o[0] = r4, o[1] = i4, o[2] = r5, o[3] = i5, o += step;
        o[0] = r6, o[1] = i6, o[2] = r7, o[3] = i7;
    }
}
static __attribute__((noinline)) void conv64_out(const float *restrict Y, float *restrict y)
{
    float t[128];
    for (int j = 0; j < 8; j++) {
        const float *a = Y + 16 * j, *w = cv8[1 + j];
        float *o = t + 16 * j, r0 = a[0], i0 = a[1], r1 = a[2], i1 = a[3], r2 = a[4], i2 = a[5], r3 = a[6], i3 = a[7], r4 = a[8], i4 = a[9], r5 = a[10], i5 = a[11], r6 = a[12], i6 = a[13], r7 = a[14], i7 = a[15];
        DFT8(r, i, -1.0f);
        o[0] = r0, o[1] = i0;
#define P(m) o[2 * m] = MA(r##m, w[2 * m - 2], i##m * w[2 * m - 1]), o[2 * m + 1] = MA(i##m, w[2 * m - 2], -r##m * w[2 * m - 1])
        P(1), P(2), P(3), P(4), P(5), P(6), P(7);
#undef P
    }
    const float *w = cv8[0];
    for (int k = 0; k < 8; k++) {
        const float *a = t + 2 * k;
        float r0 = a[0], i0 = a[1], r1 = a[16], i1 = a[17], r2 = a[32], i2 = a[33], r3 = a[48], i3 = a[49], r4 = a[64], i4 = a[65], r5 = a[80], i5 = a[81], r6 = a[96], i6 = a[97], r7 = a[112], i7 = a[113];
        DFT8(r, i, -1.0f);
        y[k] = i0;                                                  /* the imaginary half is the new block */
#define P(m) y[k + 8 * m] = MA(i##m, w[2 * m - 2], -r##m * w[2 * m - 1])
        P(1), P(2), P(3), P(4), P(5), P(6), P(7);
#undef P
    }
}
static __attribute__((noinline)) void conv16_in(const float *restrict x0, const float *restrict x1, float *restrict X, int step)
{
    float t[32];
    const float *w = cv4[0];
    for (int k = 0; k < 4; k++) {
        float r0 = x0[k], i0 = x1[k], r1, r2, r3, i1, i2, i3;
        TWF(1, x0[k + 4], x1[k + 4]), TWF(2, x0[k + 8], x1[k + 8]), TWF(3, x0[k + 12], x1[k + 12]);
        DFT4(r, i, 1.0f);
        float *o = t + 2 * k;
        o[0] = r0, o[1] = i0, o[8] = r1, o[9] = i1, o[16] = r2, o[17] = i2, o[24] = r3, o[25] = i3;
    }
    for (int j = 0; j < 4; j++) {
        const float *a = t + 8 * j;
        float *o = X + 2 * j * step;
        w = cv4[1 + j];
        float r0 = a[0], i0 = a[1], r1, r2, r3, i1, i2, i3;
        TWF(1, a[2], a[3]), TWF(2, a[4], a[5]), TWF(3, a[6], a[7]);
        DFT4(r, i, 1.0f);
        o[0] = r0, o[1] = i0, o[2] = r1, o[3] = i1, o += step;
        o[0] = r2, o[1] = i2, o[2] = r3, o[3] = i3;
    }
}
static __attribute__((noinline)) void conv16_out(const float *restrict Y, float *restrict y)
{
    float t[32];
#define P(m) o[2 * m] = MA(r##m, w[2 * m - 2], i##m * w[2 * m - 1]), o[2 * m + 1] = MA(i##m, w[2 * m - 2], -r##m * w[2 * m - 1])
    for (int j = 0; j < 4; j++) {
        const float *a = Y + 8 * j, *w = cv4[1 + j];
        float *o = t + 8 * j, r0 = a[0], i0 = a[1], r1 = a[2], i1 = a[3], r2 = a[4], i2 = a[5], r3 = a[6], i3 = a[7];
        DFT4(r, i, -1.0f);
        o[0] = r0, o[1] = i0, P(1), P(2), P(3);
    }
#undef P
    const float *w = cv4[0];
#define P(m) y[k + 4 * m] = MA(i##m, w[2 * m - 2], -r##m * w[2 * m - 1])
    for (int k = 0; k < 4; k++) {
        const float *a = t + 2 * k;
        float r0 = a[0], i0 = a[1], r1 = a[8], i1 = a[9], r2 = a[16], i2 = a[17], r3 = a[24], i3 = a[25];
        DFT4(r, i, -1.0f);
        y[k] = i0, P(1), P(2), P(3);
    }
#undef P
}
/* P parts, h[0 .. P B), into H[pair of bins][part][4]; B 64 or 16. For the start and for a change of filter, not for every block */
static __attribute__((noinline)) void conv_ir(const float *h, int B, int P, float *H)
{
    float a[64], z[64];
    zero(z, 64);
    for (int p = 0; p < P; p++) {
        for (int i = 0; i < B; i++)
            a[i] = h[p * B + i] * (B == 64 ? 1.0f / 64.0f : 1.0f / 16.0f);
        (B == 64 ? conv64_in : conv16_in)(a, z, H + 4 * p, 4 * P);
    }
}
/* one pair of bins after the other: Y[4 b ..] = sum of X[b][p] H[b][p]; X's rows are `xs` floats apart, H's 4 P. P even */
static __attribute__((noinline)) void conv_mac(const float *restrict X, int xs, const float *restrict H, int P, float *restrict Y, int pairs)
{
#ifdef __arm__
    int c, gap = 4 * (xs - 4 * P);
#define CM(xr, xi, yr, yi, hr, hi, kr, ki) "vfma.f32 s0, " xr ", " hr "\n vfma.f32 s1, " xr ", " hi "\n vfma.f32 s2, " yr ", " kr "\n vfma.f32 s3, " yr ", " ki "\n vfms.f32 s0, " xi ", " hi "\n vfma.f32 s1, " xi ", " hr "\n vfms.f32 s2, " yi ", " ki "\n vfma.f32 s3, " yi ", " kr "\n"
    __asm__ volatile("1: mov %[c], %[P]\n vmov.f32 s0, #0.5\n vsub.f32 s0, s0, s0\n vmov.f32 s1, s0\n vmov.f32 s2, s0\n vmov.f32 s3, s0\n"
        "2: vldmia %[X]!, {s8-s15}\n vldmia %[H]!, {s16-s23}\n subs %[c], #2\n" CM("s8", "s9", "s10", "s11", "s16", "s17", "s18", "s19") CM("s12", "s13", "s14", "s15", "s20", "s21", "s22", "s23")
        "bne 2b\n add %[X], %[gap]\n subs %[n], #1\n vstmia %[Y]!, {s0-s3}\n bne 1b\n"
        : [X] "+r"(X), [H] "+r"(H), [Y] "+r"(Y), [n] "+r"(pairs), [c] "=&r"(c) : [P] "r"(P), [gap] "r"(gap)
        : "cc", "memory", "s0", "s1", "s2", "s3", "s8", "s9", "s10", "s11", "s12", "s13", "s14", "s15", "s16", "s17", "s18", "s19", "s20", "s21", "s22", "s23");
#undef CM
#else
    for (int b = 0; b < pairs; b++, X += xs, H += 4 * P, Y += 4) {
        float s[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        for (int p = 0; p < P; p++) {
            const float *x = X + 4 * p, *h = H + 4 * p;
            for (int k = 0; k < 4; k += 2) {
                s[k] = __builtin_fmaf(x[k], h[k], s[k]), s[k + 1] = __builtin_fmaf(x[k], h[k + 1], s[k + 1]);
                s[k] = __builtin_fmaf(-x[k + 1], h[k + 1], s[k]), s[k + 1] = __builtin_fmaf(x[k + 1], h[k], s[k + 1]);
            }
        }
        for (int k = 0; k < 4; k++)
            Y[k] = s[k];
    }
#endif
}
#endif
