/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* EQ building blocks for GP-200 effect modules (our own code; no vendor code). Needs dsp.h.
 *
 * Filters are the public RBJ audio-EQ-cookbook biquads (bilinear transform with the centre frequency prewarped).
 * The *_db evaluators use this, so the
 * response can be computed from the design values without the float32 cancellation the biquad coefficients have
 * near 0 Hz (|B(1)| is about w^2, 3.5e-5 at 41 Hz). */
#ifndef GP_EQ_H
#define GP_EQ_H
#include "dsp.h"

#define EQ_DB_PER_LOG2 3.01029995663981f      /* 10 log10(x) = 3.0103 log2(x) */

/* log2(x) for x > 0: exponent, then the atanh series 2/ln2 (t + t^3/3 + ... + t^9/9) with t = (m-1)/(m+1),
 * m in [1/sqrt2, sqrt2), |t| <= 0.1716: truncation error < 3e-9. Zero, denormals and negatives give -126. */
static inline float dsp_log2(float x)
{
    uint32_t u = dsp_bits(x);
    if (!(x >= 1.1754944e-38f))
        return -126.0f;
    int32_t e = (int32_t)((u >> 23) & 0xffu) - 127;
    float m = dsp_float((u & 0x007fffffu) | 0x3f800000u);
    if (m > 1.41421356237310f) {
        m *= 0.5f;
        e += 1;
    }
    float t = (m - 1.0f) / (m + 1.0f), t2 = t * t;
    float p = t2 * 0.111111111111111f + 0.142857142857143f;
    p = p * t2 + 0.2f;
    p = p * t2 + 0.333333333333333f;
    p = p * t2 + 1.0f;
    return (float)e + 2.88539008177793f * t * p;
}

/* tan(pi f / fs) = sin w / (1 + cos w) with w = 2 pi f / fs, f in [0, fs/2). */
static inline float eq_tan_half(float f, float fs)
{
    float s, c;
    dsp_sincos(2.0f * DSP_PI * f / fs, &s, &c);
    return s / (1.0f + c);
}

/* Constant-Q peaking (the bandwidth does not change with the gain; cut is the exact inverse of
 * boost). The RBJ peaking filter's pole Q is q*A when boosting and its zero Q is q/A when cutting, so q_rbj = q/A
 * for a boost and q*A for a cut keeps the dominant pair at q. */
static inline void dsp_peaking_cq(dsp_biquad *k, float f0, float q, float db, float fs)
{
    float A = dsp_db_to_A(db);
    float m = A >= 1.0f ? A : 1.0f / A;
    dsp_peaking(k, f0, q / m, db, fs);
}

/* RBJ shelves with slope S = 1 (alpha = sin w0 / sqrt 2). high = 0 low shelf, 1 high shelf. Half the gain (in dB)
 * is reached at f0. */
static inline void dsp_shelf(dsp_biquad *k, float f0, float db, float fs, int high)
{
    float s, c;
    dsp_sincos(2.0f * DSP_PI * f0 / fs, &s, &c);
    float A = dsp_db_to_A(db);
    float sA = dsp_exp2(db * 0.0415241011860920f);          /* sqrt(A) = 10^(db/80) */
    float al2 = 2.0f * sA * (s * 0.707106781186548f);        /* 2 sqrt(A) alpha */
    float ap = A + 1.0f, am = A - 1.0f;
    float b0, b1, b2, a0, a1, a2;
    if (high) {
        b0 = A * (ap + am * c + al2);
        b1 = -2.0f * A * (am + ap * c);
        b2 = A * (ap + am * c - al2);
        a0 = ap - am * c + al2;
        a1 = 2.0f * (am - ap * c);
        a2 = ap - am * c - al2;
    } else {
        b0 = A * (ap - am * c + al2);
        b1 = 2.0f * A * (am - ap * c);
        b2 = A * (ap - am * c - al2);
        a0 = ap + am * c + al2;
        a1 = -2.0f * (am + ap * c);
        a2 = ap + am * c - al2;
    }
    float inv = 1.0f / a0;
    k->b0 = b0 * inv;
    k->b1 = b1 * inv;
    k->b2 = b2 * inv;
    k->a1 = a1 * inv;
    k->a2 = a2 * inv;
}

/* Responses in dB at Omega = tan(pi f/fs)/tan(pi f0/fs), from A = 10^(db/40). */
static inline float eq_peak_db(float om, float q, float A)
{
    float x = 1.0f - om * om;
    x *= x;
    float u = om / q, ua = A * u, ub = u / A;
    return EQ_DB_PER_LOG2 * dsp_log2((x + ua * ua) / (x + ub * ub));
}

/* Shelf, S = 1 (1/Q^2 = 2): low = A^2 n/d, high = A^2 d/n with n = (A - W^2)^2 + 2 A W^2, d = (1 - A W^2)^2 + 2 A W^2. */
static inline float eq_shelf_db(float om, float A, int high)
{
    float w2 = om * om, t = 2.0f * A * w2;
    float n = (A - w2) * (A - w2) + t, d = (1.0f - A * w2) * (1.0f - A * w2) + t;
    return 2.0f * EQ_DB_PER_LOG2 * dsp_log2(A) + EQ_DB_PER_LOG2 * dsp_log2(high ? d / n : n / d);
}
#endif
