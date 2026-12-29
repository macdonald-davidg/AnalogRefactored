/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Guitar synthesiser for single notes (MOD slot). The length of every cycle of the low-passed clean guitar is measured; two oscillators and a lower one play that pitch through a
 * filter which the loudness opens, and the loudness of the guitar is the loudness of the synth. Our own design; saw and square have their corners rounded (PolyBLEP).
 * -D BASSY: the same for a bass, down to the low B: slower filters in front of the measuring, and the third oscillator an octave above instead of below. */
#include "../sdk/fx.h"
#ifdef BASSY
#define LOWEST 24.0f
#define TR_LO 50.0f
#define TR_HI 800.0f
#define PER_LO 50.0f
#define PER_HI 1800.0f
#define HOLDS 0.99988f                                              /* the peaks have to last from one turn of a low B to the next */
#define THIRD 2.0f
#define FC_LO 40.0f
#else
#define LOWEST 60.0f
#define TR_LO 100.0f
#define TR_HI 1500.0f
#define PER_LO 25.0f
#define PER_HI 720.0f
#define HOLDS 0.9997f
#define THIRD 0.5f
#define FC_LO 80.0f
#endif
enum { P_MIX, P_WAVE, P_PITCH, P_DETUNE, P_SUB, P_GLIDE, P_FREQ, P_RESO, P_ENV, P_DECAY, P_TRACK, P_GATE, P_LEVEL, NK };
static struct { float z[3][2], pk, pn, per, lg, amp, slow, fenv, f[4], par[4], g, r, xl; } ST;
static struct { bq_t lo, hp; float tr; uint32_t ph[3]; int armed, cnt, bad, on, clean; float h[3]; } S;
static void aim(const float *p, float *q)
{
    float m = k01(p[P_MIX]);
    q[0] = m < 0.5f ? 1.0f : 2.0f - 2.0f * m, q[1] = (m < 0.5f ? 2.0f * m : 1.0f), q[2] = k01(p[P_SUB]), q[3] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    ST.per = 200.0f, ST.lg = 7.6f, ST.g = 0.05f, ST.r = 1.0f;
    S.tr = 0.0f, S.ph[0] = S.ph[1] = S.ph[2] = 0, S.armed = S.cnt = S.bad = S.on = 0, S.clean = 1;
    S.h[0] = S.h[1] = S.h[2] = 200.0f;
}
INL float blep(float t, float dt)                                   /* t 0..1 */
{
    if (t < dt) {
        t /= dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) / dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}
INL float osc(uint32_t ph, float dt, int w)
{
    float t = (float)ph * 2.3283064e-10f;
    if (w == 0)
        return 2.0f * t - 1.0f - blep(t, dt);
    if (w == 1) {
        float u = t < 0.5f ? t + 0.5f : t - 0.5f;
        return 0.9f * ((t < 0.5f ? 1.0f : -1.0f) + blep(t, dt) - blep(u, dt));
    }
    if (w == 2) {
        return 0.7f * ((t < 0.25f ? 1.0f : -1.0f) + 0.5f + blep(t, dt) - blep(t < 0.25f ? t + 0.75f : t - 0.25f, dt));
    }
    return 1.2f * wave(ph);
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            ctl(params, 0);
        return;
    }
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e6f))
        ctl(params, 0);
    S.clean = 0;
    float tr = clampf(params[P_TRACK], TR_LO, TR_HI), q[4], o[4], d[4];
    if (tr != S.tr)
        S.tr = tr, bq_low(&S.lo, tr, 0.7071f, FS), bq_high(&S.hp, LOWEST, 0.7071f, FS);
    aim(params, q);
    for (int i = 0; i < 4; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    static float y[N];
    float pk = 0.0f;
    for (int i = 0; i < N; i++) {
        y[i] = clampf(key[2 * i], -8.0f, 8.0f);
        float a = y[i] < 0.0f ? -y[i] : y[i];
        pk = a > pk ? a : pk;
    }
    bq_block(&S.hp, ST.z[0], y, N);
    bq_block(&S.lo, ST.z[1], y, N);
    bq_block(&S.lo, ST.z[2], y, N);
    float pp = ST.pk, pn = ST.pn, xl = ST.xl, thr = db2lin(clampf(params[P_GATE], -80.0f, -20.0f));
    for (int i = 0; i < N; i++) {
        float v = y[i];
        pp = v > pp ? v : pp * HOLDS, pn = -v > pn ? -v : pn * HOLDS;
        if (S.cnt < 100000)
            S.cnt++;
        if (!S.armed && v > 0.6f * pp && v > 0.3f * thr)
            S.armed = 1;
        else if (S.armed == 1 && v < -0.5f * pn)
            S.armed = 2;
        else if (S.armed == 2 && v >= 0.0f && xl < 0.0f) {
            float fr = v / (v - xl + 1e-12f), per = (float)S.cnt - fr + ST.f[3];   /* zero crossing between two samples */
            ST.f[3] = fr;
            S.cnt = 0, S.armed = 0;
            if (per > PER_LO && per < PER_HI) {
                S.h[2] = S.h[1], S.h[1] = S.h[0], S.h[0] = per;
                float a = S.h[0], b = S.h[1], c = S.h[2], lo = a < b ? a : b, hi = a < b ? b : a, m = c < lo ? lo : c > hi ? hi : c;       /* middle of the last three */
                float e = per / ST.per;
                if ((e > 0.94f && e < 1.06f) || S.bad >= 2)
                    ST.per = S.bad >= 2 ? m : ST.per + 0.4f * (per - ST.per), S.bad = 0;
                else
                    S.bad++;
            }
        }
        xl = v;
    }
    ST.pk = pp + 1e-9f, ST.pn = pn + 1e-9f, ST.xl = xl;
    /* loudness, and a new note */
    float was = ST.amp;
    ST.amp = pk > ST.amp ? MA(0.6f, pk - ST.amp, ST.amp) : MA(0.03f, pk - ST.amp, ST.amp);
    int hit = pk > thr && pk > 1.8f * ST.slow;
    ST.slow = MA(pk > ST.slow ? 0.25f : 0.06f, pk - ST.slow, ST.slow);
    if (!S.on && pk > thr)
        S.on = 1, hit = 1;
    else if (S.on && ST.amp < 0.5f * thr)
        S.on = 0;
    if (hit)
        ST.fenv = 1.0f;
    else
        ST.fenv *= 1.0f - sec_pole(0.02f + 1.5f * k01(params[P_DECAY]), N / FS);
    float gl = k01(params[P_GLIDE]), lw = flog2(clampf(ST.per, 20.0f, PER_HI + 80.0f)), l0 = ST.lg;
    ST.lg = !(l0 > 1.0f) || (hit && gl <= 0.0f) ? lw : MA(gl > 0.0f ? sec_pole(0.01f + 0.5f * gl * gl, N / FS) : 0.7f, lw - l0, l0);
    float base = dsp_exp2(-ST.lg + clampf(params[P_PITCH], -24.0f, 24.0f) * (1.0f / 12.0f)), det = dsp_exp2(clampf(params[P_DETUNE], 0.0f, 100.0f) * (0.4f / 1200.0f));
    base = clampf(base, 1e-4f, 0.2f);
    float f0 = base * det, f1 = base / det, f2 = THIRD * base;
    uint32_t s0 = (uint32_t)(f0 * 4294967296.0f), s1 = (uint32_t)(f1 * 4294967296.0f), s2 = (uint32_t)(f2 * 4294967296.0f);
    int w = (int)(clampf(params[P_WAVE], 0.0f, 3.0f) + 0.5f);
    float fc = clampf(params[P_FREQ], FC_LO, 8000.0f) * dsp_exp2(k01(params[P_ENV]) * 5.0f * ST.fenv), s, c;
    dsp_sincos(DSP_PI * clampf(fc, 40.0f, 14000.0f) / FS, &s, &c);
    float g1 = s / c, r1 = 1.0f / clampf(params[P_RESO], 0.5f, 12.0f), g = ST.g, r = ST.r, dg = (g1 - g) * (1.0f / N), dr = (r1 - r) * (1.0f / N), a0 = S.on ? was : was * 0.8f, a1 = ST.amp;
    if (!S.on)
        ST.amp *= 0.8f, a1 = ST.amp;
    float da = (a1 - a0) * (1.0f / N), z0 = ST.f[0], z1 = ST.f[1];
    for (int i = 0; i < N; i++) {
        float u = 0.45f * (osc(S.ph[0], f0, w) + osc(S.ph[1], f1, w)) + o[2] * osc(S.ph[2], f2, 1);
        S.ph[0] += s0, S.ph[1] += s1, S.ph[2] += s2;
        float h = 1.0f / (1.0f + g * (g + r)), v1 = (z0 + g * (u - z1)) * h, v2 = z1 + g * v1;
        z0 = 2.0f * v1 - z0, z1 = 2.0f * v2 - z1;
        float v = 1.1f * a0 * 1.5f * ftanh(v2 * 0.66666667f) * o[1];
        buf[2 * i] = o[3] * MA(o[0], clampf(buf[2 * i], -16.0f, 16.0f), v);
        buf[2 * i + 1] = o[3] * MA(o[0], clampf(buf[2 * i + 1], -16.0f, 16.0f), v);
        g += dg, r += dr, a0 += da, o[0] += d[0], o[1] += d[1], o[2] += d[2], o[3] += d[3];
    }
    ST.f[0] = z0, ST.f[1] = z1, ST.g = g, ST.r = r;
}
