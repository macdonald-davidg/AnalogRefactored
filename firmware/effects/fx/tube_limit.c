/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*push and pull are alike, so it is one odd curve that bends with the control voltage. The side amplifier (a class B
 * stage whose dead zone DC Thresh sets, a power stage that gives 100 V and half an ampere, a bridge of germanium diodes) charges the time network of the switch. 10 to 14.
 * Everything runs at twice the sampling rate. */
#include "../sdk/fx.h"
#include "tube_limit.h"
enum { P_INPUT, P_OUTPUT, P_AC, P_DC, P_TIME, P_SCHP, P_BLEND, NK };
static struct { float u[2][12], d[2][12], vs, vu, vv, sc[2], hp[2], y[2], par[5]; } ST;
static struct { int clean; } S;
static const float hb[10] = { 0.0248394507f, 0.0948048085f, 0.198003097f, 0.319422563f, 0.445310385f, 0.565936357f, 0.676369701f, 0.775922618f, 0.867153707f, 0.95508803f };

static void aim(const float *p, float *q)
{
    q[0] = db2lin(0.4f * clampf(p[P_INPUT], 0.0f, 100.0f) - 4.0f) * 4.5f;           /* the input transformer: 1 to 4.5 for each half */
    q[1] = db2lin(0.4f * clampf(p[P_OUTPUT], 0.0f, 100.0f) - 40.0f);
    q[2] = k01(p[P_BLEND]);
    q[3] = 3.29f * k01(p[P_AC]);                                    /* behind the side amplifier's own transformer */
    q[4] = 12.2f * (k01(p[P_DC]) + 0.1f);
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    S.clean = 1;
}
INL float softplus(float x) { return x > 14.0f ? x : x < -14.0f ? 0.0f : LN2 * flog2(1.0f + dsp_exp2(1.44269504f * x)); }
INL float tube(float v, const float *restrict a, const float *restrict b, float q)          /* v: grid swing; a, b: the rows beside the control voltage */
{
    float s = v < 0.0f ? -v : v;
    s = __builtin_sqrtf(s * (1.0f / VTOP)) * (NV - 1.0f);
    s = s > NV - 1.001f ? NV - 1.001f : s;
    int m = (int)s;
    s -= (float)m;
    float g = MA(s, a[m + 1] - a[m], a[m]), h = MA(s, b[m + 1] - b[m], b[m]);
    return clampf(v, -VTOP, VTOP) * dsp_exp2(MA(q, h - g, g));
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
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        ctl(params, 0);
    S.clean = 0;
    float q[5], o[5], d[5];
    aim(params, q);
    for (int i = 0; i < 5; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (0.5f / N);
    /* uF, kOhm: the capacitor, what drains it, the two resistors into 8 and 20 uF */
    static const float ct[6] = { 2.0f, 2.0f, 4.0f, 8.0f, 4.0f, 2.0f }, rt[6] = { 51.9f, 149.9f, 220.0f, 220.0f, 220.0f, 220.0f };
    int tc = (int)(clampf(params[P_TIME], 1.0f, 6.0f) + 0.5f) - 1;
    const float dt = 1.0f / 88.2f, kc = dt / ct[tc], ko = 1.0f / rt[tc], gu = tc >= 4 ? 0.01f : 0.0f, gv = tc == 5 ? 0.01f : 0.0f, hp = hz_pole(clampf(params[P_SCHP], 20.0f, 500.0f)) * 0.5f;
    static float x[2][2 * N];
    float dry[2][N];
    for (int s = 0; s < 2; s++) {
        for (int i = 0; i < N; i++)
            dry[s][i] = x[s][i] = clampf(buf[2 * i + s], -8.0f, 8.0f);
        up2(ST.u[s], hb, 5, x[s], N);
    }
    float vs = ST.vs, vu = ST.vu, vv = ST.vv, in = o[0], ac = o[3], dc = o[4];
    for (int i = 0; i < 2 * N; i++) {
        float r = clampf(vs * ((NC - 1.0f) / CTOP), 0.0f, NC - 1.001f);
        int m = (int)r;
        float y0 = tube(x[0][i] * in, GAIN[m], GAIN[m + 1], r - (float)m), y1 = tube(x[1][i] * in, GAIN[m], GAIN[m + 1], r - (float)m);
        x[0][i] = y0, x[1][i] = y1;
        /* the side amplifier hears the output */
        ST.sc[0] = MA(hp, y0 - ST.sc[0], ST.sc[0]), ST.sc[1] = MA(hp, y1 - ST.sc[1], ST.sc[1]);
        float a = y0 - ST.sc[0], b = y1 - ST.sc[1], c;
        a = a < 0.0f ? -a : a, b = b < 0.0f ? -b : b, a = (a > b ? a : b) * ac;
        c = 8.4f * 5.7f * (softplus(a - dc) - softplus(-a - dc));
        c = (c > 100.0f ? 100.0f : c) - vs;
        float i1 = 0.375f * softplus(16.6667f * c - 10.0f), i2 = i1 - 50.0f * softplus(0.02f * i1 - 10.0f);         /* mA: diodes and 160 ohm, then the most the tubes give */
        float iu = gu * (vs - vu), iv = gv * (vs - vv);
        vs = MA(kc, i2 - ko * vs - iu - iv, vs), vu = MA(dt / 8.0f, iu, vu), vv = MA(dt / 20.0f, iv, vv);
        in += d[0], ac += d[3], dc += d[4];
    }
    ST.vs = vs, ST.vu = vu, ST.vv = vv;
    for (int s = 0; s < 2; s++) {
        down2(ST.d[s], hb, 5, x[s], N);
        float lv = o[1], mx = o[2], h = ST.hp[s];
        for (int i = 0; i < N; i++) {
            h = MA(0.002f, x[s][i] - h, h);                         /* the output transformer: 14 Hz */
            buf[2 * i + s] = MA(mx, lv * (x[s][i] - h) - dry[s][i], dry[s][i]);
            lv += 2.0f * d[1], mx += 2.0f * d[2];
        }
        ST.hp[s] = h;
    }
}
