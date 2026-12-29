/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Treadle filter (WAH slot):
 * Type 0 wah (band-pass with some of the low-passed sound under it), 1 low-pass, 2 high-pass, 3 two peaks like a vowel. */
#include "../sdk/fx.h"
enum { P_POS, P_HEEL, P_TOE, P_Q, P_TYPE, P_CURVE, P_BOOST, P_MIX, P_SMOOTH, NK };
static struct { float z[2][2], pos, par[3], g, r; } ST;
static struct { int clean; } S;
static void aim(const float *p, float *q)
{
    float m = k01(p[P_MIX]);
    q[0] = db2lin(clampf(p[P_BOOST], 0.0f, 20.0f)), q[1] = m, q[2] = 1.0f - m;
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    ST.pos = k01(params[P_POS]);
    ST.g = 0.03f, ST.r = 0.3f;
    S.clean = 1;
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            ctl(params, 0);
        return;
    }
    int start = S.clean;
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f)) {
        ctl(params, 0);
        S.clean = 0;
    }
    float q[3], o[3], d[3], sm = k01(params[P_SMOOTH]);
    aim(params, q);
    for (int i = 0; i < 3; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    ST.pos = MA(sec_pole(0.004f + 0.2f * sm * sm, N / FS), k01(params[P_POS]) - ST.pos, ST.pos);
    float lo = clampf(params[P_HEEL], 100.0f, 2000.0f), hi = clampf(params[P_TOE], 500.0f, 6000.0f), c = k01(params[P_CURVE]), pos = clampf(ST.pos, 0.0f, 1.0f);
    pos = pos > 1e-4f ? dsp_exp2(dsp_exp2(2.0f - 4.0f * c) * flog2(pos)) : 0.0f;
    float f = lo * dsp_exp2(pos * flog2(hi / lo)), s, cs;
    dsp_sincos(DSP_PI * clampf(f, 60.0f, 8000.0f) / FS, &s, &cs);
    float g1 = s / cs, r1 = 1.0f / clampf(params[P_Q], 0.5f, 15.0f), g = start ? g1 : ST.g, r = start ? r1 : ST.r, dg = (g1 - g) * (1.0f / N), dr = (r1 - r) * (1.0f / N);
    int ty = (int)(clampf(params[P_TYPE], 0.0f, 3.0f) + 0.5f);
    float a = ST.z[0][0], b = ST.z[0][1], a2 = ST.z[1][0], b2 = ST.z[1][1];
    for (int i = 0; i < N; i++) {                                   /* trapezoidal state-variable filter: stays stable while it is swept */
        float x = clampf(buf[2 * i], -8.0f, 8.0f), h = 1.0f / (1.0f + g * (g + r)), v1 = (a + g * (x - b)) * h, v2 = b + g * v1, y;
        a = 2.0f * v1 - a, b = 2.0f * v2 - b;
        float bp = r * v1, hpv = x - r * v1 - v2;
        if (ty == 0)
            y = 1.7f * MA(0.10f, v2, bp);
        else if (ty == 1)
            y = v2;
        else if (ty == 2)
            y = hpv;
        else {
            float G = clampf(2.7f * g, 0.0f, 1.2f), H = 1.0f / (1.0f + G * (G + r)), w1 = (a2 + G * (x - b2)) * H, w2 = b2 + G * w1;
            a2 = 2.0f * w1 - a2, b2 = 2.0f * w2 - b2;
            y = 1.7f * (bp + 0.6f * r * w1);
        }
        y = 2.0f * ftanh(0.5f * y * o[0]);
        y = MA(o[1], y, o[2] * x);
        buf[2 * i] = buf[2 * i + 1] = y;
        g += dg, r += dr, o[0] += d[0], o[1] += d[1], o[2] += d[2];
    }
    ST.z[0][0] = a, ST.z[0][1] = b, ST.z[1][0] = a2, ST.z[1][1] = b2, ST.g = g, ST.r = r;
}
