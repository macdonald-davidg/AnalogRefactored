/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* EQ: a five-band peaking EQ with a volume control, for the GP-200 EQ slot. bands at 125, 400,
 * 800, 1600 and 4000 Hz with Q 0.707, 0.88, 0.88, 1.167 and 0.707, each knob -50..50 = -12..+12 dB (0.24 dB per
 * step), Volume 0..100 = amplitude Volume/50. The filters are the public RBJ audio-EQ-cookbook peaking EQ.
 *
 * Module contract:
 *   ctl(params, word)  called by the firmware on bind and on every preset apply (chain stopped): params[0..5]
 *                      are the knob values at their DSP index. Recomputes the coefficients and clears the filter
 *                      state (as the stock EQs do), so state left by another EQ module in the shared slot RAM is
 *                      never used.
 *   proc(buf, n, params, key, &enable, &beat_ms, &zero)  once per block: buf = n interleaved stereo float frames,
 *                      processed in place. enable == 0: buffer left untouched, state kept. A knob move only
 *                      writes the live float and does NOT call ctl (effects-architecture report, section 6), so
 *                      proc compares the band knobs with the last values it saw and redesigns the bands that
 *                      changed. (Fixed 2026-12-21: the first version, staged in r4-E and never flashed, assumed a
 *                      knob move called ctl, so its band knobs would only have taken effect on a preset apply.)
 *   Callee-saved registers (r4..r11, s16..s31) are preserved by the compiler (AAPCS); nothing else is assumed.
 * State lives in .bss, linked into the EQ slot's OCRAM region; constants are in .rodata next to the code (ITCM). */
#include "../sdk/dsp.h"

#define NB 5
#define FS 44100.0f

static const float k_f0[NB] = { 125.0f, 400.0f, 800.0f, 1600.0f, 4000.0f };
static const float k_q[NB] = { 0.707f, 0.88f, 0.88f, 1.167f, 0.707f };

static struct {
    dsp_biquad k[NB];
    dsp_tdf2 z[2][NB];
    float gain;
    float p[NB];              /* band knobs as last seen, compared bit for bit (last, so k/z keep their offsets) */
} S;

static void clear_state(void)
{
    for (int ch = 0; ch < 2; ch++)
        for (int b = 0; b < NB; b++) {
            S.z[ch][b].z1 = 0.0f;
            S.z[ch][b].z2 = 0.0f;
        }
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    for (int b = 0; b < NB; b++) {
        S.p[b] = params[b];
        dsp_peaking(&S.k[b], k_f0[b], k_q[b], params[b] * 0.24f, FS);
    }
    S.gain = params[NB] * 0.02f;
    clear_state();
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key,
          const uint8_t *restrict enable)
{
    (void)key;
    if (*enable == 0)
        return;
    /* State check first: a non-finite or absurd value (from another module's use of this RAM, or upstream NaN in
     * the last block) is cleared before it can reach the output. (2026-12-21: was a finite-only check, which let a
     * planted 1e20 through.) */
    int bad = 0;   /* non-finite or absurd (|z| >= 1e6; normal state stays far below) */
    for (int ch = 0; ch < 2; ch++)
        for (int b = 0; b < NB; b++)
            bad |= !(S.z[ch][b].z1 < 1e6f && S.z[ch][b].z1 > -1e6f && S.z[ch][b].z2 < 1e6f &&
                     S.z[ch][b].z2 > -1e6f);
    if (bad)
        clear_state();
    for (int b = 0; b < NB; b++)
        if (dsp_bits(params[b]) != dsp_bits(S.p[b])) {
            S.p[b] = params[b];
            dsp_peaking(&S.k[b], k_f0[b], k_q[b], params[b] * 0.24f, FS);
        }
    /* Work on local copies so the compiler can keep them in registers (buf cannot alias them). */
    dsp_biquad k[NB];
    dsp_tdf2 zl[NB], zr[NB];
    for (int b = 0; b < NB; b++) {
        k[b] = S.k[b];
        zl[b] = S.z[0][b];
        zr[b] = S.z[1][b];
    }
    float target = params[NB] * 0.02f;
    float g = S.gain;
    float inc = (target - g) / (float)n;   /* volume ramps linearly over the block */
    for (uint32_t i = 0; i < n; i++) {
        g += inc;
        float xl = buf[2 * i], xr = buf[2 * i + 1];
#pragma GCC unroll 5   /* fully unrolled: the 20 state words stay in FPU registers across the block */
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
    S.gain = target;
}
