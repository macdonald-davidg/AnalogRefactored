/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Gate: noise gate / expander for the GP-200 NR slot that listens to the clean guitar. Our own code.
 *
 * Knobs (DSP index order): Thresh -80..0 dB, Release 5..2000 ms, Range -90..0 dB, Hyst 0..20 dB, Attack 0.1..50 ms,
 * Hold 0..500 ms, Adapt 0..100, Expand 0 (off: gate) .. 10, Low cut 0 (off) .. 500 Hz, High cut 1..20 kHz (20: off),
 * Key 0 guitar, 1 the slot's own input, 2 whichever is louder.
 *
 * Key: the firmware hands every module the signal from before the chain (process argument 4: guitar plus FX return),
 * so the gate can sit after a distortion and still judge the guitar itself. Levels are peak levels, 0 dB = 1.0.
 * Detector: high-pass and low-pass (2nd order each), then the highest peak of the last 14.5 ms (more than a period of the
 * low E, so the level does not dip between the peaks of a low note), falling no faster than 5 ms.
 * Gate: opens above Thresh, closes when the level has been below Thresh - Hyst for Hold. The gain rises as one pole with
 * Attack and falls as a straight line in dB, 60 dB per Release, down to Range (-90: silence).
 * Adapt: a string that rings out drops slowly, a muted one at once. A second level with 150 ms fall is compared with
 * the first: from 6 dB to 24 dB apart, Release goes towards 10 ms and Hold towards 0, by the share Adapt says.
 * Expand n: no switching; every dB below Thresh costs n dB more, down to Range, with the same Attack and Release.
 * Both channels get the same gain, so a stereo signal keeps its picture. No delay in the audio path. An open gate
 * passes the samples unchanged.
 *
 * Module contract as in sdk/pedal.h. ctl starts closed (a preset change does not let a burst of noise through). While
 * the block is off the gate waits open, so switching it on does not cut a note that is ringing.
 */
#include <stddef.h>
#include "../sdk/drive.h"

#define FS 44100.0f
#define PER_MS (FS * 0.001f)
#define SUB 16                                                      /* samples per decision of the expander */
#define NH 10                                                       /* blocks of 64 samples the peak looks back */
enum { P_THR, P_REL, P_RANGE, P_HYST, P_ATT, P_HOLD, P_ADAPT, P_EXPAND, P_LOW, P_HIGH, P_KEY, NK };

typedef struct { float g, k, a1, a2, a3; } svf_t;                   /* zero-delay state-variable filter */

static struct {
    float z[4];                                                     /* filter states: high-pass 1, 2, low-pass 1, 2 */
    float env, slow, g;                                             /* level, its slow companion, gain now */
    float top[NH];                                                  /* highest peak of each of the last blocks */
    int at, wait, open;                                             /* place in top; samples left of Hold */
    float p[NK], topen, tclose, floor, att, hold;
    svf_t hp, lp;
} S;

__attribute__((used)) const uint16_t layout[4] = { sizeof(S), offsetof(__typeof__(S), z), 7 + NH, 0 };

INL float log2f_(float x)                                           /* x > 0; within 0.01 */
{
    uint32_t b = dsp_bits(x);
    float m = dsp_float((b & 0x7FFFFFu) | 0x3F800000u);
    return (float)((int32_t)(b >> 23) - 128) + MA(MA(-0.34484843f, m, 2.02466578f), m, -0.67487759f);
}

INL float db(float x) { return dsp_exp2(x * 0.166096404744368f); }
INL float pole(float ms) { return 1.0f - dsp_exp2(-1.44269504f / (ms * PER_MS)); }

static void svf(svf_t *f, float hz)                                 /* Butterworth */
{
    float s, c;
    dsp_sincos(DSP_PI * hz / FS, &s, &c);
    f->g = s / c;
    f->k = 1.41421356f;
    f->a1 = 1.0f / (1.0f + f->g * (f->g + f->k));
    f->a2 = f->g * f->a1;
    f->a3 = f->g * f->a2;
}

INL float svf_run(const svf_t *f, float *z1, float *z2, float x, int high)
{
    float v3 = x - *z2, v1 = f->a1 * *z1 + f->a2 * v3, v2 = *z2 + f->a2 * *z1 + f->a3 * v3;
    *z1 = 2.0f * v1 - *z1;
    *z2 = 2.0f * v2 - *z2;
    return high ? x - f->k * v1 - v2 : v2;
}

static void design(const float *p)
{
    for (int i = 0; i < NK; i++)
        S.p[i] = p[i];
    float t = clampf(p[P_THR], -80.0f, 0.0f), r = clampf(p[P_RANGE], -90.0f, 0.0f);
    S.topen = db(t);
    S.tclose = db(t - clampf(p[P_HYST], 0.0f, 20.0f));
    S.floor = r > -89.5f ? db(r) : 0.0f;
    S.att = pole(clampf(p[P_ATT], 0.1f, 50.0f));
    S.hold = clampf(p[P_HOLD], 0.0f, 500.0f) * PER_MS;
    svf(&S.hp, clampf(p[P_LOW], 10.0f, 500.0f));
    svf(&S.lp, clampf(p[P_HIGH], 1000.0f, 18000.0f));
}

static void rest(int open)
{
    for (int i = 0; i < 4; i++)
        S.z[i] = 0.0f;
    for (int i = 0; i < NH; i++)
        S.top[i] = 0.0f;
    S.env = S.slow = 0.0f;
    S.at = 0;
    S.open = open;
    S.g = open ? 1.0f : S.floor;
    S.wait = open ? 2205 : 0;                                       /* 50 ms to find out whether a note rings */
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    design(params);
    rest(0);
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    if (*enable == 0) {
        rest(1);
        return;
    }
    int moved = 0;
    for (int i = 0; i < NK; i++)
        moved |= dsp_bits(params[i]) != dsp_bits(S.p[i]);
    if (moved)
        design(params);
    if (!(S.z[0] < 1e6f && S.z[0] > -1e6f && S.z[1] < 1e6f && S.z[1] > -1e6f && S.z[2] < 1e6f && S.z[2] > -1e6f &&
          S.z[3] < 1e6f && S.z[3] > -1e6f && S.env >= 0.0f && S.env < 1e6f && S.slow >= 0.0f && S.slow < 1e6f && S.g >= 0.0f && S.g <= 1.0f))
        rest(0);
    float top = 0.0f, now = 0.0f;
    for (int i = 0; i < NH; i++)
        top = S.top[i] > top ? S.top[i] : top;
    if (top > 1e6f) {
        rest(0);
        top = 0.0f;
    }

    /* how suddenly did the playing stop? */
    float apart = 6.0206f * (log2f_(S.slow + 1e-6f) - log2f_(S.env + 1e-6f));
    float quick = clampf((apart - 6.0f) * (1.0f / 18.0f), 0.0f, 1.0f) * clampf(params[P_ADAPT], 0.0f, 100.0f) * 0.01f;
    float rel = clampf(params[P_REL], 5.0f, 2000.0f);
    if (rel > 10.0f)
        rel *= dsp_exp2(quick * log2f_(10.0f / rel));
    float fall = dsp_exp2(-9.96578428f / (rel * PER_MS));           /* 60 dB */
    int hold = (int)(S.hold * (1.0f - quick));

    int src = (int)(clampf(params[P_KEY], 0.0f, 2.0f) + 0.5f), low = params[P_LOW] >= 10.0f, high = params[P_HIGH] < 18000.0f;
    float slope = clampf(params[P_EXPAND], 0.0f, 10.0f), g = S.g, env = S.env, slow = S.slow, target = S.open ? 1.0f : S.floor;
    for (uint32_t i = 0; i < n; i++) {
        float own = 0.5f * (buf[2 * i] + buf[2 * i + 1]), a = 0.0f, b = 0.0f;
        if (src != 1)
            a = clampf(key[2 * i], -8.0f, 8.0f);
        if (src != 0)
            b = clampf(own, -8.0f, 8.0f);
        if (src == 1 || (src == 2 && __builtin_fabsf(b) > __builtin_fabsf(a)))
            a = b;
        if (low)
            a = svf_run(&S.hp, &S.z[0], &S.z[1], a, 1);
        if (high)
            a = svf_run(&S.lp, &S.z[2], &S.z[3], a, 0);
        a = __builtin_fabsf(a);
        now = a > now ? a : now;
        top = a > top ? a : top;
        env = env * 0.99547542f + 1e-12f;                           /* 5 ms */
        env = top > env ? top : env;
        slow = env > slow ? env : slow + 1.5116e-4f * (env - slow); /* 150 ms */

        if (slope >= 0.5f) {
            if (i % SUB == 0) {
                target = 1.0f;
                if (env < S.topen) {
                    target = dsp_exp2(clampf(slope * log2f_((env + 1e-9f) / S.topen), -60.0f, 0.0f));
                    if (target < S.floor || target < 3.2e-5f)
                        target = S.floor;
                }
            }
        } else if (env >= S.topen) {
            S.open = 1;
            S.wait = hold;
            target = 1.0f;
        } else if (S.open && env >= S.tclose) {
            S.wait = hold > S.wait ? hold : S.wait;
        } else if (S.open) {
            if (quick > 0.0f && S.wait > hold)
                S.wait = hold;
            if (--S.wait < 0) {
                S.open = 0;
                target = S.floor;
            }
        }
        if (g < target) {
            g += S.att * (target - g);
            if (target - g < 1e-5f)
                g = target;
        } else if (g > target) {
            g *= fall;
            if (g < target || g < 1e-5f)
                g = target;
        }
        if (g != 1.0f) {
            buf[2 * i] *= g;
            buf[2 * i + 1] *= g;
        }
    }
    S.top[S.at] = now;
    S.at = S.at + 1 < NH ? S.at + 1 : 0;
    S.g = g;
    S.env = env;
    S.slow = slow;
}
