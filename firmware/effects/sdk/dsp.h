/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Small float32 DSP primitives for GP-200 effect modules (our own code; no vendor code).
 *
 * Built freestanding for the Cortex-M7 (fpv5, hard float): no libc, no libm, no libgcc calls. Every function is
 * static inline so a module is one translation unit. Polynomial coefficients were fitted by least squares on
 * 2000 Chebyshev nodes (build/effects.py prints how); worst relative errors over the stated ranges, in
 * float64: exp2 2.6e-9 on [0,1), sin 6.7e-9 and cos 2.2e-10 absolute on [-pi/2, pi/2]. In float32 the rounding of
 * the arithmetic itself (about 6e-8) dominates.
 */
#ifndef GP_DSP_H
#define GP_DSP_H
#include <stdint.h>

#define DSP_PI 3.14159265358979f
#define DSP_HALF_PI 1.57079632679490f

static inline uint32_t dsp_bits(float x) { union { float f; uint32_t u; } v; v.f = x; return v.u; }
static inline float dsp_float(uint32_t u) { union { float f; uint32_t u; } v; v.u = u; return v.f; }
static inline int dsp_finite(float x) { return ((dsp_bits(x) >> 23) & 0xffu) != 0xffu; }

/* 2^x for x in [-126, 127]: split into integer and fraction, polynomial for 2^f on [0, 1). */
static inline float dsp_exp2(float x)
{
    if (x < -126.0f) return 0.0f;
    if (x > 127.0f) x = 127.0f;
    int32_t i = (int32_t)x;              /* truncates toward zero */
    if ((float)i > x) i -= 1;            /* floor */
    float f = x - (float)i;
    float p = 0.00021877504796755977f;
    p = p * f + 0.0012387821468786014f;
    p = p * f + 0.009684580453719737f;
    p = p * f + 0.055480426324958046f;
    p = p * f + 0.24023050204519616f;
    p = p * f + 0.6931469286930142f;
    p = p * f + 1.0000000025868896f;
    return p * dsp_float((uint32_t)(i + 127) << 23);
}

/* 10^(dB/40): the RBJ peaking-EQ amplitude A for a gain in dB. log2(10)/40 = 0.083048202... */
static inline float dsp_db_to_A(float db) { return dsp_exp2(db * 0.0830482023721841f); }

/* sin and cos of w in [0, pi], through t = w - pi/2 in [-pi/2, pi/2]: sin w = cos t, cos w = -sin t. */
static inline void dsp_sincos(float w, float *s, float *c)
{
    float t = w - DSP_HALF_PI, u = t * t;
    float ps = 2.6051662765530855e-06f;
    ps = ps * u - 0.0001980904635756263f;
    ps = ps * u + 0.008333050617329847f;
    ps = ps * u - 0.16666657969904827f;
    ps = ps * u + 0.9999999957158398f;
    float pc = -2.605107636597921e-07f;
    pc = pc * u + 2.476013551644983e-05f;
    pc = pc * u - 0.0013888360842508774f;
    pc = pc * u + 0.041666636208923954f;
    pc = pc * u - 0.4999999935695629f;
    pc = pc * u + 0.9999999997799045f;
    *s = pc;
    *c = -(ps * t);
}

/* One biquad, normalised by a0: y = b0 x + b1 x1 + b2 x2 - a1 y1 - a2 y2, run as transposed direct form II. */
typedef struct { float b0, b1, b2, a1, a2; } dsp_biquad;
typedef struct { float z1, z2; } dsp_tdf2;

/* RBJ audio-EQ-cookbook peaking EQ at f0 Hz, quality Q, gain dB, sample rate fs. */
static inline void dsp_peaking(dsp_biquad *k, float f0, float q, float db, float fs)
{
    float s, c;
    dsp_sincos(2.0f * DSP_PI * f0 / fs, &s, &c);
    float A = dsp_db_to_A(db);
    float alpha = s / (2.0f * q);
    float inv_a0 = 1.0f / (1.0f + alpha / A);
    k->b0 = (1.0f + alpha * A) * inv_a0;
    k->b1 = (-2.0f * c) * inv_a0;
    k->b2 = (1.0f - alpha * A) * inv_a0;
    k->a1 = k->b1;
    k->a2 = (1.0f - alpha / A) * inv_a0;
}

static inline float dsp_tdf2_run(const dsp_biquad *k, dsp_tdf2 *z, float x)
{
    float y = k->b0 * x + z->z1;
    z->z1 = k->b1 * x - k->a1 * y + z->z2;
    z->z2 = k->b2 * x - k->a2 * y;
    return y;
}
#endif
