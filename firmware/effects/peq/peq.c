/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* PEQ-3 / -5: parametric EQs for the GP-200 EQ slot. Our own code. Build with -DPEQ_BANDS=3 or 5.
 *
 * Knobs (DSP index order): for each band Freq (Hz), Gain (-15..+15 dB) and Q (0.4..10); PEQ-3 then has Level
 * (-15..+15 dB clean gain). PEQ-5 has no Level: 5 x 3 = 15 knobs, the slot's limit (owner decision 2026-12-21).
 * Each band covers its own overlapping range (together 30 Hz..12 kHz, from 5-string bass low B up to the top of
 * the pickup and speaker range.
 * Bands are constant-Q peaking filters (dsp_peaking_cq): the Q you set is the width you get
 * at any gain, and a cut is the exact inverse of the same boost.
 *
 * Module contract as geq.c: ctl recomputes everything and clears the state (bind / preset apply, chain stopped);
 * proc compares the live params every block (a knob move does not call ctl) and redesigns the bands that changed.
 * Params are clamped here. */
#include <stddef.h>
#include "../sdk/eq.h"

#define FS 44100.0f

#if PEQ_BANDS == 3
#define NB 3
#define HAS_LEVEL 1
static const float k_lo[NB] = { 30.0f, 150.0f, 1000.0f };
static const float k_hi[NB] = { 600.0f, 5000.0f, 12000.0f };
#elif PEQ_BANDS == 5
#define NB 5
#define HAS_LEVEL 0
static const float k_lo[NB] = { 30.0f, 60.0f, 150.0f, 400.0f, 1000.0f };
static const float k_hi[NB] = { 400.0f, 1200.0f, 4000.0f, 8000.0f, 12000.0f };
#else
#error "PEQ_BANDS must be 3 or 5"
#endif

#define NP (3 * NB + HAS_LEVEL)
#define P_LEVEL (3 * NB)

static struct {
    float p[NP];
    dsp_biquad k[NB];
    dsp_tdf2 z[2][NB];
    float level;
} S;

/*offsets of the state fields in S. */
__attribute__((used)) const uint16_t eq_layout[6] = { offsetof(__typeof__(S), k), offsetof(__typeof__(S), z),
    offsetof(__typeof__(S), level), 0, 0, sizeof(S) };

static void clear_state(void)
{
    for (int ch = 0; ch < 2; ch++)
        for (int b = 0; b < NB; b++) {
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

static void update(const float *params, int full)
{
    for (int b = 0; b < NB; b++) {
        const float *q = params + 3 * b;
        float *o = S.p + 3 * b;
        if (full || dsp_bits(q[0]) != dsp_bits(o[0]) || dsp_bits(q[1]) != dsp_bits(o[1]) ||
            dsp_bits(q[2]) != dsp_bits(o[2])) {
            o[0] = q[0];
            o[1] = q[1];
            o[2] = q[2];
            dsp_peaking_cq(&S.k[b], clampf(q[0], k_lo[b], k_hi[b]), clampf(q[2], 0.4f, 10.0f),
                           clampf(q[1], -15.0f, 15.0f), FS);
        }
    }
}

static float level_of(const float *params)
{
#if HAS_LEVEL
    return dsp_exp2(clampf(params[P_LEVEL], -15.0f, 15.0f) * 0.166096404744368f);
#else
    (void)params;
    return 1.0f;
#endif
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    update(params, 1);
    S.level = level_of(params);
    clear_state();
}

#define DO_PRAGMA(x) _Pragma(#x)
#define UNROLL(n) DO_PRAGMA(GCC unroll n)

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key,
          const uint8_t *restrict enable)
{
    (void)key;
    if (*enable == 0)
        return;
    int bad = 0;
    for (int ch = 0; ch < 2; ch++)
        for (int b = 0; b < NB; b++)
            bad |= !(S.z[ch][b].z1 < 1e6f && S.z[ch][b].z1 > -1e6f && S.z[ch][b].z2 < 1e6f &&
                     S.z[ch][b].z2 > -1e6f);
    if (bad)
        clear_state();
    update(params, 0);
    dsp_biquad k[NB];
    dsp_tdf2 zl[NB], zr[NB];
    for (int b = 0; b < NB; b++) {
        k[b] = S.k[b];
        zl[b] = S.z[0][b];
        zr[b] = S.z[1][b];
    }
    float target = level_of(params);
    float g = S.level;
    float inc = (target - g) / (float)n;
    for (uint32_t i = 0; i < n; i++) {
        g += inc;
        float xl = buf[2 * i], xr = buf[2 * i + 1];
        UNROLL(NB)
        for (int b = 0; b < NB; b++) {
            xl = dsp_tdf2_run(&k[b], &zl[b], xl);
            xr = dsp_tdf2_run(&k[b], &zr[b], xr);
        }
        buf[2 * i] = xl * g;
        buf[2 * i + 1] = xr * g;
    }
    for (int b = 0; b < NB; b++) {
        S.z[0][b] = zl[b];
        S.z[1][b] = zr[b];
    }
    S.level = target;
}
