/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Dyn EQ: one dynamic peaking band for the GP-200 EQ slot (palm-mute tightener). Our own code.
 *
 * Knobs (DSP index order): Freq 40..2000 Hz, Q 0.4..10, Thresh -60..0 dB, Range -15..+15 dB, Attack 1..100 ms,
 * Release 20..1000 ms, Level -15..+15 dB.
 *
 * Sidechain: the mono sum (L+R)/2 through an RBJ band-pass (0 dB at its peak) at Freq and Q, then a peak follower
 * with one-pole attack and release (a = 1 - exp(-1 / (t fs))). Gain computer, once per 64-sample block, from the
 * follower at the end of that block: over = level(dB) - Thresh; the band moves by over/2 (2:1) towards Range and
 * stops at Range. Range < 0 cuts the band while it is loud (palm-mute boom), Range > 0 boosts it. Below Thresh the
 * band is flat. The main path is one constant-Q peaking band (as Open PEQ) at Freq and Q with that gain, the same
 * on both channels, redesigned only when the gain or a knob changed.
 *
 * Order inside proc: knobs, sidechain over the block, gain, design, then the block is filtered while the band's
 * coefficients glide linearly from the previous design to the new one, reaching it at the block's last sample.
 * Without the glide the band steps by several dB between blocks at a note onset, which splatters above the tone
 * (own_eqs.py check D5). The stable region of (a1, a2) is a triangle, hence convex: every point of the glide is a
 * stable filter. A Freq or Q move glides the same way. There is no delay in the audio path.
 *
 * Module contract as geq.c: ctl (bind / preset apply, chain stopped) designs and clears the state; proc compares
 * the live knobs every block (a knob move does not call ctl) and redesigns on a change. Params are clamped here.
 */
#include <stddef.h>
#include "../sdk/eq.h"

#define FS 44100.0f
#define NP 7
#define P_FREQ 0
#define P_Q 1
#define P_THR 2
#define P_RANGE 3
#define P_ATT 4
#define P_REL 5
#define P_LEVEL 6
#define DB_PER_LOG2_AMP 6.02059991327962f      /* 20 log10(x) = 6.0206 log2(x) */

static struct {
    float p[NP];
    dsp_biquad k[1];          /* main band */
    dsp_tdf2 z[2][1];
    float level;
    float gdb;                /* main band gain now, dB */
    float env;                /* follower, linear peak */
    float att, rel;           /* follower coefficients */
    dsp_biquad sc;            /* sidechain band-pass */
    dsp_tdf2 scz;
} S;

__attribute__((used)) const uint16_t eq_layout[6] = { offsetof(__typeof__(S), k), offsetof(__typeof__(S), z),
    offsetof(__typeof__(S), level), offsetof(__typeof__(S), gdb), offsetof(__typeof__(S), sc), sizeof(S) };

static float clampf(float x, float lo, float hi)
{
    if (!(x >= lo))
        return lo;
    return x > hi ? hi : x;
}

static void clear_state(void)
{
    S.z[0][0].z1 = S.z[0][0].z2 = 0.0f;
    S.z[1][0].z1 = S.z[1][0].z2 = 0.0f;
    S.scz.z1 = S.scz.z2 = 0.0f;
    S.env = 0.0f;
}

/* 1 - exp(-1 / (t fs)) for t in ms: exp(-x) = 2^(-x log2 e). log2(e) * 1000 / 44100 = 0.032714... */
static float coef_ms(float ms)
{
    return 1.0f - dsp_exp2(-(0.0327141732627883f / ms));
}

/* RBJ band-pass, constant 0 dB peak gain. */
static void bandpass(dsp_biquad *k, float f0, float q)
{
    float s, c;
    dsp_sincos(2.0f * DSP_PI * f0 / FS, &s, &c);
    float alpha = s / (2.0f * q);
    float inv = 1.0f / (1.0f + alpha);
    k->b0 = alpha * inv;
    k->b1 = 0.0f;
    k->b2 = -k->b0;
    k->a1 = (-2.0f * c) * inv;
    k->a2 = (1.0f - alpha) * inv;
}

static void design_main(void)
{
    dsp_peaking_cq(&S.k[0], clampf(S.p[P_FREQ], 40.0f, 2000.0f), clampf(S.p[P_Q], 0.4f, 10.0f), S.gdb, FS);
}

/* Knobs: returns 1 when Freq or Q changed (the main band must be redesigned). */
static int update(const float *params, int full)
{
    int fq = full || dsp_bits(params[P_FREQ]) != dsp_bits(S.p[P_FREQ]) ||
             dsp_bits(params[P_Q]) != dsp_bits(S.p[P_Q]);
    int ar = full || dsp_bits(params[P_ATT]) != dsp_bits(S.p[P_ATT]) ||
             dsp_bits(params[P_REL]) != dsp_bits(S.p[P_REL]);
    for (int i = 0; i < NP; i++)
        S.p[i] = params[i];
    if (fq)
        bandpass(&S.sc, clampf(S.p[P_FREQ], 40.0f, 2000.0f), clampf(S.p[P_Q], 0.4f, 10.0f));
    if (ar) {
        S.att = coef_ms(clampf(S.p[P_ATT], 1.0f, 100.0f));
        S.rel = coef_ms(clampf(S.p[P_REL], 20.0f, 1000.0f));
    }
    return fq;
}

static float gain_db(float env)
{
    float over = DB_PER_LOG2_AMP * dsp_log2(env) - clampf(S.p[P_THR], -60.0f, 0.0f);
    float range = clampf(S.p[P_RANGE], -15.0f, 15.0f);
    if (!(over > 0.0f))
        return 0.0f;
    float g = 0.5f * over;
    if (range < 0.0f)
        return g > -range ? range : -g;
    return g > range ? range : g;
}

static float level_of(const float *params)
{
    return dsp_exp2(clampf(params[P_LEVEL], -15.0f, 15.0f) * 0.166096404744368f);
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    update(params, 1);
    clear_state();
    S.gdb = 0.0f;
    design_main();
    S.level = level_of(params);
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key,
          const uint8_t *restrict enable)
{
    (void)key;
    if (*enable == 0)
        return;
    if (!(S.z[0][0].z1 < 1e6f && S.z[0][0].z1 > -1e6f && S.z[0][0].z2 < 1e6f && S.z[0][0].z2 > -1e6f &&
          S.z[1][0].z1 < 1e6f && S.z[1][0].z1 > -1e6f && S.z[1][0].z2 < 1e6f && S.z[1][0].z2 > -1e6f &&
          S.scz.z1 < 1e6f && S.scz.z1 > -1e6f && S.scz.z2 < 1e6f && S.scz.z2 > -1e6f && S.env < 1e6f &&
          S.env >= 0.0f))
        clear_state();
    int redesign = update(params, 0);

    /* sidechain */
    dsp_biquad sc = S.sc;
    dsp_tdf2 scz = S.scz;
    float env = S.env, att = S.att, rel = S.rel;
    for (uint32_t i = 0; i < n; i++) {
        float y = dsp_tdf2_run(&sc, &scz, (buf[2 * i] + buf[2 * i + 1]) * 0.5f);
        float a = y < 0.0f ? -y : y;
        float c = a > env ? att : rel;
        env = env + c * (a - env);
    }
    if (!(env >= 1e-12f))
        env = 0.0f;
    S.scz = scz;
    S.env = env;

    /* gain computer, design */
    dsp_biquad k = S.k[0];                      /* the previous block's band */
    float g = gain_db(env);
    if (redesign || dsp_bits(g) != dsp_bits(S.gdb)) {
        S.gdb = g;
        design_main();
    }

    /* main path; b1 == a1 in a peaking band, so four coefficients glide */
    float inv_n = 1.0f / (float)n;
    float d0 = (S.k[0].b0 - k.b0) * inv_n, d1 = (S.k[0].a1 - k.a1) * inv_n;
    float d2 = (S.k[0].b2 - k.b2) * inv_n, d3 = (S.k[0].a2 - k.a2) * inv_n;
    dsp_tdf2 l = S.z[0][0], r = S.z[1][0];
    float target = level_of(params);
    float lv = S.level;
    float inc = (target - lv) / (float)n;
    for (uint32_t i = 0; i < n; i++) {
        lv += inc;
        k.b0 += d0;
        k.a1 += d1;
        k.b1 = k.a1;
        k.b2 += d2;
        k.a2 += d3;
        float xl = dsp_tdf2_run(&k, &l, buf[2 * i]);
        float xr = dsp_tdf2_run(&k, &r, buf[2 * i + 1]);
        buf[2 * i] = xl * lv;
        buf[2 * i + 1] = xr * lv;
    }
    S.z[0][0] = l;
    S.z[1][0] = r;
    S.level = target;
}
