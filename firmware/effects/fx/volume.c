/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Volume pedal (VOL slot: 512 bytes of code, no memory of its own, so the state sits behind the code). Taper, a floor for lead and rhythm levels, and a treble
 * bleed: the highs are turned down less than the rest, as with a capacitor across the pot. */
#pragma GCC optimize("Os")
#include "../sdk/dsp.h"
#define MA(a, b, c) __builtin_fmaf((a), (b), (c))
#ifdef __arm__
__attribute__((section(".text.state,\"awx\",%progbits@"))) static float st[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
#else
static float st[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
#endif
void ctl(const float *params, const uint32_t *word)
{
    (void)params, (void)word;
    st[0] = st[1] = st[2] = st[3] = 0.0f;                           /* fades in, about 10 ms */
}
void proc(float *restrict buf, uint16_t n, const float *restrict p, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    if (!*enable)
        return;
    float k[4];
    for (int i = 0; i < 4; i++) {
        float v = p[i] * 0.01f;
        k[i] = v > 0.0f ? (v < 1.0f ? v : 1.0f) : 0.0f;
    }
    float x = k[0], t = x + k[1] * (x * x * x - x), g = k[2] + (1.0f - k[2]) * t, a = st[0], b = st[1];
    if (!(a >= 0.0f && a <= 1.0f && b >= 0.0f && b <= 1.0f))
        a = b = 0.0f;
    st[0] = MA(0.15f, g - a, a), st[1] = MA(0.15f, k[3] * g * (1.0f - g) - b, b);
    float da = (st[0] - a) * (1.0f / 64.0f), db = (st[1] - b) * (1.0f / 64.0f);
    for (int s = 0; s < 2; s++) {
        float z = st[2 + s], ga = a, gb = b;
        if (!(z < 1e3f && z > -1e3f))
            z = 0.0f;
        for (int i = s; i < 2 * n; i += 2) {
            float v = buf[i];
            v = v < 100.0f ? (v > -100.0f ? v : -100.0f) : 100.0f;
            z = MA(0.2f, v - z, z);
            buf[i] = MA(ga, v, gb * (v - z));
            ga += da, gb += db;
        }
        st[2 + s] = z;
    }
}
