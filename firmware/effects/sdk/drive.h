/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Shared by the circuit-model drives (first user: fast exponential, oversampling filters, pot taper. */
#ifndef GP_DRIVE_H
#define GP_DRIVE_H
#include "dsp.h"

#define INL static inline __attribute__((always_inline))
#ifdef MA_PLAIN
#define MA(a, b, c) ((a) * (b) + (c))                 /* a product and a sum: the M7 starts loads beside them, and waits three cycles with a load after a VFMA */
#else
#define MA(a, b, c) __builtin_fmaf((a), (b), (c))     /* a b + c, one VFMA */
#endif

INL float clampf(float x, float lo, float hi)    /* NaN -> lo */
{
#ifdef __arm__
    return __builtin_fminf(__builtin_fmaxf(x, lo), hi);              /* two instructions of one cycle, no jump; a NaN gives way to the number */
#else
    if (!(x >= lo))
        return lo;
    return x > hi ? hi : x;
#endif
}

INL float fsqrt(float x)                         /* x >= 0; the builtin would call libm for errno */
{
#ifdef __arm__
    __asm__("vsqrt.f32 %0, %0" : "+t"(x));
    return x;
#else
    return __builtin_sqrtf(x);
#endif
}

/* 2^x for |x| < 126 (not checked), cubic, relative error 7.7e-05. */
INL float fexp2(float x)
{
    int32_t i = (int32_t)(x + 128.0f);
    float f = x - (float)(i - 128);
    float p = MA(MA(MA(0.077907164f, f, 0.226233194f), f, 0.695777096f), f, 0.999927827f);
    return dsp_float(dsp_bits(p) + ((uint32_t)(i - 128) << 23));
}

/* tanh by its continued fraction (7/6), error below 1.3e-4; exactly +-1 beyond 5. */
INL float ftanh(float x)
{
    if (x > 5.0f)
        return 1.0f;
    if (x < -5.0f)
        return -1.0f;
    float u = x * x;
    return x * MA(MA(u + 378.0f, u, 17325.0f), u, 135135.0f) / MA(MA(MA(28.0f, u, 3150.0f), u, 62370.0f), u, 135135.0f);
}

INL float taper_log(float k)                     /* audio taper, 10 % at half travel; k 0..100 -> 0..1 */
{
    return (dsp_exp2(clampf(k, 0.0f, 100.0f) * 0.0633985000288463f) - 1.0f) * (1.0f / 80.0f);
}

/* Half-band filters: a pair of all-pass chains (polyphase IIR), nc sections each; st holds 2 nc + 2. */
INL void hb_paths(float *restrict st, const float *restrict co, const int nc, float a, float b, float *restrict o0,
                  float *restrict o1)
{
#pragma GCC unroll 8
    for (int i = 0; i < nc; i++) {
        float ya = MA(co[2 * i], a - st[2 * i + 2], st[2 * i]);
        float yb = MA(co[2 * i + 1], b - st[2 * i + 3], st[2 * i + 1]);
        st[2 * i] = a;
        st[2 * i + 1] = b;
        a = ya;
        b = yb;
    }
    st[2 * nc] = a;
    st[2 * nc + 1] = b;
    *o0 = a;
    *o1 = b;
}

INL void up2(float *restrict st, const float *co, const int nc, float *x, int n)
{
    for (int i = n - 1; i >= 0; i--)             /* spread first, in place, from the top */
        x[2 * i] = x[i];
    for (int i = 0; i < n; i++)
        hb_paths(st, co, nc, x[2 * i], x[2 * i], &x[2 * i], &x[2 * i + 1]);
}

INL void down2(float *restrict st, const float *co, const int nc, float *x, int n)
{
    for (int i = 0; i < n; i++) {
        float a, b;
        hb_paths(st, co, nc, x[2 * i + 1], x[2 * i], &a, &b);
        x[i] = 0.5f * (a + b);
    }
}
#endif
