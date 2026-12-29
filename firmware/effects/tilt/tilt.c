/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Tilt: one-knob tilt EQ for the GP-200 EQ slot. Our own code.
 *
 * Knobs (DSP index order): Tilt -12..+12 dB, Pivot 200..3000 Hz, Level -15..+15 dB.
 * Tilt is the difference between the top and the bottom of the spectrum: the highs go up by Tilt/2 and the lows
 * down by Tilt/2 (negative Tilt: darker and fatter), around the Pivot, where the response stays at 0 dB. Two RBJ
 * shelves (S = 1) at the Pivot, -Tilt/2 low and +Tilt/2 high: each gives half its gain at the Pivot, so the two
 * cancel there.
 *
 * Module contract as geq.c: ctl (bind / preset apply, chain stopped) designs and clears the state; proc compares
 * the live knobs every block (a knob move does not call ctl) and redesigns on a change. Params are clamped here.
 */
#include <stddef.h>
#include "../sdk/eq.h"

#define FS 44100.0f
#define NB 2
#define NP 3

static struct {
    float p[NP];
    dsp_biquad k[NB];
    dsp_tdf2 z[2][NB];
    float level;
} S;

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
    if (!full && dsp_bits(params[0]) == dsp_bits(S.p[0]) && dsp_bits(params[1]) == dsp_bits(S.p[1]))
        return;
    for (int i = 0; i < NP; i++)
        S.p[i] = params[i];
    float half = clampf(params[0], -12.0f, 12.0f) * 0.5f;
    float fp = clampf(params[1], 200.0f, 3000.0f);
    dsp_shelf(&S.k[0], fp, -half, FS, 0);
    dsp_shelf(&S.k[1], fp, half, FS, 1);
}

static float level_of(const float *params)
{
    return dsp_exp2(clampf(params[2], -15.0f, 15.0f) * 0.166096404744368f);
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
        for (int b = 0; b < NB; b++)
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
