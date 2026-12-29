/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Harmonic and other tremolos (MOD slot). Our own code.
 * 0: lows over 470k and 5 nF and 10 nF, highs over 220k, 220k and 250 pF, each into one half of a 12AX7 with one cathode resistor,
 *    their grids pushed against each other by the oscillator. Gain and bend of each half against that push come from the tube's equations (K_pair). The push falls with the rate as its capacitors make it.
 * 1: the oscillator on the bias of two power tubes: gain and the bend of the pair, that sounds near cut-off, from the 6L6's equations (K_power).
 * 2: AB763: a driver tube that carries .17 mA on average lights a neon lamp for about a quarter of each turn; a photocell behind the 50k Intensity pot pulls on the 220k mixing resistors. a VTL5C3's curves stand in, 5k when lit.
 * 3: square; 4: panning, both our own. What the tubes get is ten (0) and twenty (1) times the signal, our choice. Rate may follow the tempo. */
#include "../sdk/fx.h"
#include "vactrol.h"
#include "harmtrem.h"
enum { P_RATE, P_DEPTH, P_MODE, P_SHAPE, P_XOVER, P_LEVEL, P_SPREAD, P_SYNC, NK };
static struct { float z[4], h[2], g[4], lv, par[4], b[4], v2[2], l[2]; } ST;
static struct { uint32_t ph; int clean, was; } S;

static void aim(const float *p, float *q)
{
    q[0] = k01(p[P_DEPTH]), q[1] = clampf(p[P_XOVER], 100.0f, 3000.0f), q[2] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f), q[3] = k01(p[P_SPREAD]);
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    for (int i = 0; i < 4; i++)
        ST.g[i] = 1.0f;
    S.ph = 0, S.clean = 1, S.was = -1;
}
/* 0..1 over one turn; shape 0.5 = as the mode has it, less = short bursts, more = short gaps */
static float lfo(uint32_t ph, int mode, float shape)
{
    float s = 0.5f + 0.5f * wave(ph + 0x40000000u);
    if (mode == 3)
        s = clampf(0.5f + 6.0f * (s - 0.5f), 0.0f, 1.0f);
    float k = dsp_exp2(3.0f - 6.0f * shape);
    return s > 1e-6f ? dsp_exp2(k * flog2(s)) : 0.0f;
}
INL void row(const float (*restrict t)[2], float x, float *restrict g, float *restrict b)            /* x 0..32 */
{
    x = clampf(x, 0.0f, 31.999f);
    int i = (int)x;
    float f = x - (float)i;
    *g = MA(f, t[i + 1][0] - t[i][0], t[i][0]), *b = MA(f, t[i + 1][1] - t[i][1], t[i][1]);
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            ctl(params, beat);
        return;
    }
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f)) {
        ctl(params, beat);
        S.clean = 0;
    }
    int mode = (int)(clampf(params[P_MODE], 0.0f, 4.0f) + 0.5f);
    S.ph += turns(rate_hz(params[P_RATE], params[P_SYNC] >= 0.5f, *beat, 0.05f, 20.0f), N / FS);
    float q[4], want[4], shape = k01(params[P_SHAPE]);
    aim(params, q);
    for (int i = 0; i < 4; i++)
        ST.par[i] = MA(0.2f, q[i] - ST.par[i], ST.par[i]);
    const float dep = ST.par[0], sc = ST.par[1] * (1.0f / 300.0f), c = hz_pole(ST.par[1]), ch = hz_pole(1043.6f * sc), rate = rate_hz(params[P_RATE], params[P_SYNC] >= 0.5f, *beat, 0.05f, 20.0f);
    const float push = 2.6f * dep * 8.0f * frsqrt(0.75f + 0.015625f * rate * rate);
    float bend[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    uint32_t side = (uint32_t)(ST.par[3] * 0.5f * 4294967000.0f);
    for (int s = 0; s < 2; s++) {
        float a = lfo(S.ph + (s ? side : 0u), mode, shape);
        if (mode == 0)
            a = 2.0f * a - 1.0f, row(K_pair, 16.0f - push * a * 0.5f, &want[2 * s], &bend[2 * s]), row(K_pair, 16.0f + push * a * 0.5f, &want[2 * s + 1], &bend[2 * s + 1]);
        else if (mode == 1)
            row(K_power, 16.0f - 11.0f * dep * (2.0f * a - 1.0f), &want[2 * s], &bend[2 * s]), want[2 * s + 1] = want[2 * s], bend[2 * s + 1] = bend[2 * s];
        else if (mode == 2) {
            float i = clampf((a - 0.83f) * 70.0f, 0.0f, 12.0f), r;     /* .83: lit for 27 % of the turn */
            ST.l[s] = vac_step(ST.l[s], i, 0, N / FS);
            r = vac_k(ST.l[s], 0), a = 50.0f * dep + 0.01f, r = 50.0f * (1.0f - dep) + a * r / (a + r);
            want[2 * s] = want[2 * s + 1] = 3.2f * r / (r + 110.0f);
        }
        else if (mode == 4)
            a = s ? 1.0f - a : a, want[2 * s] = want[2 * s + 1] = 1.0f - dep * a;
        else
            want[2 * s] = want[2 * s + 1] = 1.0f - dep * a;
    }
    float lv = ST.lv == 0.0f ? ST.par[2] : ST.lv, dl = (ST.par[2] - lv) * (1.0f / N), up = mode == 0 ? 2.0f : mode == 1 ? 1.0f / MA(1.0f, dep, 1.0f) : mode == 2 ? 1.0f : 1.0f + 0.25f * dep;
    ST.lv = ST.par[2] + 1e-9f;
    if (mode < 3) {
        if (mode != S.was)
            for (int i = 0; i < 4; i++)
                ST.b[i] = bend[i];
        S.was = mode;
        const float hk = 0.4098f * (1.0f - 0.5f * ch) / (1.0f - ch);
        const float k1 = sc / (5e-9f * FS * 470e3f), k2 = sc / (5e-9f * FS * 500e3f), k3 = sc / (10e-9f * FS * 500e3f);
        for (int s = 0; s < 2; s++) {
            float zh = ST.h[s], z0 = ST.z[2 * s], z1 = ST.z[2 * s + 1], v2 = ST.v2[s], g0 = ST.g[2 * s], g1 = ST.g[2 * s + 1], b0 = ST.b[2 * s], b1 = ST.b[2 * s + 1], l = lv;
            const float d0 = (want[2 * s] - g0) * (1.0f / N), d1 = (want[2 * s + 1] - g1) * (1.0f / N), e0 = (bend[2 * s] - b0) * (1.0f / N), e1 = (bend[2 * s + 1] - b1) * (1.0f / N);
            for (int i = 0; i < N; i++) {
                float x = clampf(buf[2 * i + s], -16.0f, 16.0f), y;
                if (mode == 0) {
                    float lo = z0 - v2, hi, p;
                    z0 = MA(k1, x - z0, MA(-k2, lo, z0)), v2 = MA(k3, lo, v2);
                    zh = MA(ch, x - zh, zh);
                    lo = clampf(z0 - v2, -1.0f, 1.0f), hi = clampf(hk * (x - zh), -1.0f, 1.0f);
                    p = MA(10.0f * b0, lo * lo, 10.0f * b1 * hi * hi);
                    y = MA(g0, z0 - v2, MA(hk * g1, x - zh, p));
                    z1 = MA(0.003f, y - z1, z1), y -= z1;
                } else {
                    float u = clampf(x, -1.2f, 1.2f);
                    y = MA(g0, x, 400.0f * b0 * u * u * u);
                }
                buf[2 * i + s] = l * up * y;
                g0 += d0, g1 += d1, b0 += e0, b1 += e1, l += dl;
            }
            ST.h[s] = zh, ST.z[2 * s] = z0, ST.z[2 * s + 1] = z1, ST.v2[s] = v2, ST.g[2 * s] = g0, ST.g[2 * s + 1] = g1, ST.b[2 * s] = b0, ST.b[2 * s + 1] = b1;
        }
        return;
    }
    for (int s = 0; s < 2; s++) {
        float z0 = ST.z[2 * s], g0 = ST.g[2 * s], g1 = ST.g[2 * s + 1], k = mode == 3 ? 0.35f : 1.0f, d0 = k * (want[2 * s] - g0) * (1.0f / N), d1 = k * (want[2 * s + 1] - g1) * (1.0f / N), l = lv;
        for (int i = 0; i < N; i++) {
            float x = clampf(buf[2 * i + s], -16.0f, 16.0f);
            z0 = MA(c, x - z0, z0);
            buf[2 * i + s] = l * up * MA(g0, z0, g1 * (x - z0));
            g0 += d0, g1 += d1, l += dl;
        }
        ST.z[2 * s] = z0, ST.g[2 * s] = g0, ST.g[2 * s + 1] = g1;
    }
}
