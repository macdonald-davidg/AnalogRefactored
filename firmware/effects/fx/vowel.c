/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A mouth for the guitar (WAH slot): three resonances where a voice has them, moved from vowel to vowel by the pedal, the picking or a wave. Our own design.
 * Formants of a man's voice after Peterson and Barney (1952), rounded: ee, ih, eh, ae, ah, aw, uh, oo. Buzz is what the driver of a talk box gives the mouth to work with. */
#include "../sdk/fx.h"
enum { P_POS, P_FROM, P_TO, P_SENS, P_RATE, P_DEPTH, P_SHARP, P_SIZE, P_BUZZ, P_SMOOTH, P_MIX, P_LEVEL, NK };
static const float form[8][3] = { { 270, 2290, 3010 }, { 390, 1990, 2550 }, { 530, 1840, 2480 }, { 660, 1720, 2410 }, { 730, 1090, 2440 }, { 570, 840, 2410 }, { 440, 1020, 2240 }, { 300, 870, 2240 } };
static const float loud[8][3] = { { 1.0f, 0.55f, 0.45f }, { 1.0f, 0.6f, 0.4f }, { 1.0f, 0.65f, 0.4f }, { 1.0f, 0.7f, 0.35f }, { 1.0f, 0.85f, 0.25f }, { 1.0f, 0.8f, 0.15f }, { 1.0f, 0.65f, 0.2f }, { 1.0f, 0.5f, 0.12f } };
static struct { float z[3][2], g[3], a[3], r[3], env, at, par[4], up[12], dn[12], lp, dc; } ST;
static struct { uint32_t ph; int clean; } S;
static const float hb[10] = { 0.0248394507f, 0.0948048085f, 0.198003097f, 0.319422563f, 0.445310385f, 0.565936357f, 0.676369701f, 0.775922618f, 0.867153707f, 0.95508803f };

static void aim(const float *p, float *q)
{
    float m = k01(p[P_MIX]), l = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
    q[0] = l * (m < 0.5f ? 2.0f * m : 1.0f), q[1] = l * (m < 0.5f ? 1.0f : 2.0f - 2.0f * m), q[2] = db2lin(0.4f * clampf(p[P_BUZZ], 0.0f, 100.0f)), q[3] = k01(p[P_BUZZ]);
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    S.ph = 0, S.clean = 1;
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
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        ctl(params, 0);
    int start = S.clean;
    S.clean = 0;
    float q[4], o[4], d[4], v[2 * N], y[N], pk = 0.0f;
    aim(params, q);
    for (int i = 0; i < 4; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    for (int i = 0; i < N; i++) {
        float a = clampf(key[2 * i], -8.0f, 8.0f);
        a = a < 0.0f ? -a : a, pk = a > pk ? a : pk;
        v[i] = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f));
    }
    ST.env += sec_pole(pk > ST.env ? 0.008f : 0.18f, N / FS) * (pk - ST.env);
    S.ph += turns(clampf(params[P_RATE], 0.05f, 12.0f), N / FS);
    /* 0..1 between the two vowels; the way leads through those that lie between them */
    float se = 0.01f * clampf(params[P_SENS], -100.0f, 100.0f), to = k01(params[P_POS]) + 1.6f * se * ST.env / (0.15f + ST.env) + 0.5f * k01(params[P_DEPTH]) * wave(S.ph);
    to = clampf(to, 0.0f, 1.0f);
    float at = start ? to : MA(sec_pole(0.004f + 0.15f * k01(params[P_SMOOTH]), N / FS), to - ST.at, ST.at);
    ST.at = at;
    float a = clampf(params[P_FROM], 1.0f, 8.0f) - 1.0f, b = clampf(params[P_TO], 1.0f, 8.0f) - 1.0f, w = MA(at, b - a, a);
    int k = (int)w;
    k = k > 6 ? 6 : k;
    w -= (float)k;
    float size = 100.0f / clampf(params[P_SIZE], 60.0f, 170.0f), sharp = 0.35f + 0.022f * clampf(params[P_SHARP], 0.0f, 100.0f);
    /* the driver: a horn that is pushed */
    up2(ST.up, hb, 5, v, N);
    float g = o[2], bz = o[3];
    for (int i = 0; i < 2 * N; i++) {
        float x = v[i], u = (ftanh(x * g + 0.25f * bz)) * (0.45f / fsqrt(g));
        v[i] = MA(bz > 0.02f ? 1.0f : bz * 50.0f, u - x, x);
        g += 0.5f * d[2], bz += 0.5f * d[3];
    }
    down2(ST.dn, hb, 5, v, N);
    for (int i = 0; i < N; i++) {
        ST.dc = MA(0.004f, v[i] - ST.dc, ST.dc);
        v[i] -= ST.dc;
        ST.lp = MA(0.045f, v[i] - ST.lp, ST.lp);                    /* a little of what the throat lets through below the first formant */
        y[i] = 0.25f * ST.lp;
    }
    for (int f = 0; f < 3; f++) {
        float hz = form[k][f] * dsp_exp2(w * flog2(form[k + 1][f] / form[k][f])) * size, am = MA(w, loud[k + 1][f] - loud[k][f], loud[k][f]), wide = (60.0f + 0.055f * hz) / sharp, s, c;
        hz = clampf(hz, 60.0f, 9000.0f);
        dsp_sincos(DSP_PI * hz / FS, &s, &c);
        float g1 = s / c, r1 = clampf(wide / hz, 0.03f, 2.0f), g0 = start ? g1 : ST.g[f], a0 = start ? am : ST.a[f], r0 = start ? r1 : ST.r[f], z1 = ST.z[f][0], z2 = ST.z[f][1], dg = (g1 - g0) * 0.25f, dr = (r1 - r0) * 0.25f, da = (am * (1.0f + 0.35f * sharp) - a0) * (1.0f / N);
        if (start)
            a0 = am * (1.0f + 0.35f * sharp), da = 0.0f;
        ST.g[f] = g1, ST.r[f] = r1, ST.a[f] = am * (1.0f + 0.35f * sharp);
        for (int j = 0; j < 4; j++) {
            g0 += dg, r0 += dr;
            float a1 = 1.0f / MA(g0, g0 + r0, 1.0f), a2 = g0 * a1, a3 = g0 * a2;
            for (int i = 16 * j; i < 16 * j + 16; i++) {
                float v3 = v[i] - z2, v1 = MA(a1, z1, a2 * v3), v2 = MA(a3, v3, MA(a2, z1, z2));
                z1 = 2.0f * v1 - z1, z2 = 2.0f * v2 - z2;
                y[i] = MA(a0 * r0, v1, y[i]);
                a0 += da;
            }
        }
        ST.z[f][0] = z1, ST.z[f][1] = z2;
    }
    for (int i = 0; i < N; i++) {
        float x = 0.5f * (buf[2 * i] + buf[2 * i + 1]), u = 2.0f * ftanh(1.5f * y[i]);
        buf[2 * i] = buf[2 * i + 1] = MA(o[0], u, o[1] * x);
        o[0] += d[0], o[1] += d[1];
    }
}
