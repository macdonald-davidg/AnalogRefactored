/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Stack: the passive Treble/Middle/Bass tone stack of classic tube amps, for the GP-200 EQ slot. Our own code.
 *
 * The circuit, its transfer function and the per-model component values. That tool also generates stack_models.h and mirrors this file's
 * arithmetic in float32 bit for bit.
 *
 * Knobs (DSP index order): Bass, Middle, Treble 0..100 (pot travel. Each model has a
 * fixed makeup gain so that its stack at 50/50/50 peaks at 0 dB; the stack itself only cuts, as the real one does,
 * and its knobs interact as the real ones do (no setting is flat).
 *
 * Design (per knob change): the analog H(s) = s (b3 s^2 + b2 s + b1) / (a3 s^3 + a2 s^2 + a1 s + 1) with s
 * normalised by 2 fs; Newton from 0 finds the real pole nearest 0 (all three are real and negative: a passive RC
 * network), forward deflation leaves a quadratic; two sections, s/(s - p) and the quadratic one, each through the
 * bilinear transform. In float32 this stays within 0.0014 dB of the float64 circuit over 20 Hz..20 kHz.
 *
 * Module contract as geq.c: ctl (bind / preset apply, chain stopped) designs and clears the state; proc compares
 * the live knobs every block (a knob move does not call ctl) and redesigns on a change. Params are clamped here. */
#include <stddef.h>
#include "../sdk/dsp.h"
#include "stack_models.h"

#define NS 2
#define NP 5
#define P_LEVEL 4
#define NEWTON_MAX 40
#define LOG2_TAPER 6.33985000288463f     /* log2(81): audio taper (81^x - 1)/80, 10 % at half travel */

static struct {
    float p[NP];
    dsp_biquad k[NS];
    dsp_tdf2 z[2][NS];
    float level;
    float makeup;
} S;

__attribute__((used)) const uint16_t eq_layout[6] = { offsetof(__typeof__(S), k), offsetof(__typeof__(S), z),
    offsetof(__typeof__(S), level), 0, 0, sizeof(S) };

static void clear_state(void)
{
    for (int ch = 0; ch < 2; ch++)
        for (int b = 0; b < NS; b++) {
            S.z[ch][b].z1 = 0.0f;
            S.z[ch][b].z2 = 0.0f;
        }
}

static float clampf(float x, float lo, float hi)
{
    if (!(x >= lo))
        return lo;
    return x > hi ? hi : x;
}

static float audio_taper(float x)
{
    return (dsp_exp2(x * LOG2_TAPER) - 1.0f) * (1.0f / 80.0f);
}

static void design(const float *params)
{
    int mi = (int)(clampf(params[3], 0.0f, (float)(NMODEL - 1)) + 0.5f);
    const float *K = k_model[mi];
    float t = audio_taper(clampf(params[2], 0.0f, 100.0f) * 0.01f);
    float l = audio_taper(clampf(params[0], 0.0f, 100.0f) * 0.01f);
    float m = clampf(params[1], 0.0f, 100.0f) * 0.01f;
    float mm = m * (1.0f - m), lm = l * m, tm = t * m, tl = t * l;
    float A1 = K[0] + K[1] * l + K[2] * m;
    float A2 = K[3] + K[4] * l + K[5] * m + K[6] * mm + K[7] * lm;
    float A3 = K[8] + K[9] * l + K[10] * m + K[11] * mm + K[12] * lm;
    float B1 = K[13] + K[14] * t + K[15] * l + K[16] * m;
    float B2 = K[17] + K[18] * t + K[19] * l + K[20] * m + K[21] * mm + K[22] * lm;
    float B3 = K[23] * t + K[24] * tm + K[25] * tl + K[26] * mm + K[27] * lm;
    float p = 0.0f;
    for (int i = 0; i < NEWTON_MAX; i++) {
        float fv = ((A3 * p + A2) * p + A1) * p + 1.0f;
        float dv = (3.0f * A3 * p + 2.0f * A2) * p + A1;
        float np = p - fv / dv;
        if (np == p)
            break;
        p = np;
    }
    float q2 = A3, q1 = A2 + p * q2, q0 = A1 + p * q1;
    float i1 = 1.0f / (1.0f - p);
    float d0 = q2 + q1 + q0, i2 = 1.0f / d0;
    dsp_biquad s1 = { i1, -i1, 0.0f, -(1.0f + p) * i1, 0.0f };
    dsp_biquad s2 = { (B3 + B2 + B1) * i2, (2.0f * B1 - 2.0f * B3) * i2, (B3 - B2 + B1) * i2,
                      (2.0f * q0 - 2.0f * q2) * i2, (q2 - q1 + q0) * i2 };
    /* A design that is not finite (cannot happen for the knob ranges above; a guard, not a feature) passes the
     * signal through rather than feed NaN to the chain. */
    int ok = 1;
    const float *c1 = &s1.b0, *c2 = &s2.b0;
    for (int i = 0; i < 5; i++)
        ok &= dsp_finite(c1[i]) & dsp_finite(c2[i]);
    if (!ok) {
        s1 = (dsp_biquad){ 1.0f, 0.0f, 0.0f, 0.0f, 0.0f };
        s2 = s1;
    }
    S.k[0] = s1;
    S.k[1] = s2;
    S.makeup = K[28];
}

static void update(const float *params, int full)
{
    int changed = full;
    for (int i = 0; i < 4; i++)
        if (dsp_bits(params[i]) != dsp_bits(S.p[i]))
            changed = 1;
    if (!changed)
        return;
    for (int i = 0; i < NP; i++)
        S.p[i] = params[i];
    design(params);
}

static float level_of(const float *params)
{
    return S.makeup * dsp_exp2(clampf(params[P_LEVEL], -15.0f, 15.0f) * 0.166096404744368f);
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    update(params, 1);
    S.level = level_of(params);
    clear_state();
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key,
          const uint8_t *restrict enable)
{
    (void)key;
    if (*enable == 0)
        return;
    int bad = 0;
    for (int ch = 0; ch < 2; ch++)
        for (int b = 0; b < NS; b++)
            bad |= !(S.z[ch][b].z1 < 1e6f && S.z[ch][b].z1 > -1e6f && S.z[ch][b].z2 < 1e6f &&
                     S.z[ch][b].z2 > -1e6f);
    if (bad)
        clear_state();
    update(params, 0);
    dsp_biquad k0 = S.k[0], k1 = S.k[1];
    dsp_tdf2 l0 = S.z[0][0], l1 = S.z[0][1], r0 = S.z[1][0], r1 = S.z[1][1];
    float target = level_of(params);
    float g = S.level;
    float inc = (target - g) / (float)n;
    for (uint32_t i = 0; i < n; i++) {
        g += inc;
        float xl = dsp_tdf2_run(&k1, &l1, dsp_tdf2_run(&k0, &l0, buf[2 * i]));
        float xr = dsp_tdf2_run(&k1, &r1, dsp_tdf2_run(&k0, &r0, buf[2 * i + 1]));
        buf[2 * i] = xl * g;
        buf[2 * i + 1] = xr * g;
    }
    S.z[0][0] = l0;
    S.z[0][1] = l1;
    S.z[1][0] = r0;
    S.z[1][1] = r1;
    S.level = target;
}
