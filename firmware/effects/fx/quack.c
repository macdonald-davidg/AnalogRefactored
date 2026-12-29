/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Envelope filters (WAH slot), three circuits; our own code.
 * 0. One transconductance amplifier whose + input takes the note through 47n and the output through 6k8 and 2n2 against 330 ohms; its current
 *    charges the node with 33n to the input (and 68n in Lo), an op-amp integrates that (47k, 1n8). All of it is one linear net but for the amplifier's own curve: the net is solved when a knob
 *    moves, the curve with Newton at twice the rate. The control current: a half-wave rectifier of gain (22k + Range) / 15k, 680 ohms and 4.7u, a transistor over 4k7, and 1M that keeps it from stopping.
 * 1. A Wien bridge around an op-amp of gain 2.58 (3 would oscillate), its two resistors the cells of a VTL5C4/2 beside 220k, 22n each. An amplifier of 48 at most, a doubler, 2k2 into the lamp;
 *    Level sends it a little current besides.
 * 2: Minimoog's ladder of transistors: four equal poles, the output fed back; the first pair's curve is kept, those of the others left out. The follower is ours, as the drawing has none.
 * Reso, Attack and Decay at 50 are the circuits as drawn. Down is ours. */
#include "../sdk/fx.h"
#include "half.h"
#include "vactrol.h"
enum { P_MODEL, P_SENS, P_FREQ, P_RESO, P_RANGE, P_ATT, P_DEC, P_DOWN, P_LEVEL, NK };
static struct { float os[4][3], c[5], x, hp, hd, c3, env, l, k, o[4], lv; } ST;
static struct { float m[3][7], key[3]; int clean, model; } S;
#define T_ (1.0f / 88.2f)                                           /* ms; volts, mA, kOhm, uF throughout */
#define VT2 0.0517f

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    ST.lv = -1.0f;
    S.clean = 1, S.model = (int)(clampf(params[P_MODEL], 0.0f, 2.0f) + 0.5f), S.key[0] = -1.0f;
}

/* Micro V: the nodes behind 47 ohms (E), at the amplifier's + input (X), at its output (Y) and the output (O), as sums of the source, five capacitors' memories and the amplifier's current */
static __attribute__((noinline)) void net(float reso, int range)
{
    const float g3 = 2.0f * 0.047f / T_, g4 = 2.0f * 0.033f / T_, g5 = range == 2 ? 0.0f : 2.0f * (range ? 0.033f : 0.068f) / T_, g7 = 2.0f * 0.0022f / T_, g9 = 2.0f * 0.0018f / T_;
    const float gf = 1.0f / (6.8f * dsp_exp2(0.04f * (reso - 50.0f))), gx = (range == 2 ? 1.0f : 2.0f) / 0.33f;
    float a[4][11] = {
        { 1.0f / 0.047f + g3 + g4, -g3, -g4, 0.0f, 1.0f / 0.047f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f },
        { -g3, gx + g3 + gf + g7, 0.0f, -gf - g7, 0.0f, -1.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f },
        { -g4, 0.0f, g4 + g5 + 1.0f / 47.0f, 0.0f, 0.0f, 0.0f, -1.0f, 1.0f, 0.0f, 0.0f, 1.0f },
        { 0.0f, 0.0f, 1.0f / 47.0f, g9, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f } };            /* what goes into the op-amp's - input is zero */
    for (int i = 0; i < 4; i++) {
        float p = 1.0f / a[i][i];
        for (int j = i; j < 11; j++)
            a[i][j] *= p;
        for (int k = 0; k < 4; k++) {
            if (k == i)
                continue;
            float f = a[k][i];
            for (int j = i; j < 11; j++)
                a[k][j] = MA(-f, a[i][j], a[k][j]);
        }
    }
    for (int j = 0; j < 7; j++)
        S.m[0][j] = a[1][4 + j], S.m[1][j] = a[2][4 + j], S.m[2][j] = a[3][4 + j];
}

static __attribute__((noinline)) void micro(float *restrict y, int n, float ib, float db, const float *restrict g)
{
    const float (*m)[7] = (const float (*)[7])S.m;
    float a = ST.c[0], b = ST.c[1], c = ST.c[2], d = ST.c[3], e = ST.c[4], x = ST.x;
    for (int i = 0; i < n; i++, ib += db) {
        float s = y[i], x0 = MA(m[0][0], s, MA(m[0][1], a, MA(m[0][2], b, MA(m[0][3], c, MA(m[0][4], d, m[0][5] * e))))), k = m[0][6], I;
        for (int j = 0; j < 2; j++) {
            float t = ftanh(x * (1.0f / VT2)), f = x0 + k * ib * t - x, q = k * ib * (1.0f - t * t) * (1.0f / VT2) - 1.0f;
            x -= f / q;
        }
        I = ib * ftanh(x * (1.0f / VT2));
        x = MA(k, I, x0);
        float Y = MA(m[1][0], s, MA(m[1][1], a, MA(m[1][2], b, MA(m[1][3], c, MA(m[1][4], d, MA(m[1][5], e, m[1][6] * I))))));
        float O = MA(m[2][0], s, MA(m[2][1], a, MA(m[2][2], b, MA(m[2][3], c, MA(m[2][4], d, MA(m[2][5], e, m[2][6] * I))))));
        O = clampf(O, -3.4f, 3.4f);
        /* E from its own capacitor row: what the two amplifier nodes and the source leave */
        float E = (s * (1.0f / 0.047f) + a + b + MA(g[0], x, g[1] * Y)) * g[5];
        a = MA(2.0f * g[0], E - x, -a), b = MA(2.0f * g[1], E - Y, -b), c = MA(2.0f * g[2], Y, -c), d = MA(2.0f * g[3], O - x, -d), e = MA(-2.0f * g[4], O, -e);
        y[i] = O;
    }
    ST.c[0] = a, ST.c[1] = b, ST.c[2] = c, ST.c[3] = d, ST.c[4] = e, ST.x = x;
}

static __attribute__((noinline)) void wien(float *restrict y, int n, float g, float dg, float gain)
{
    float p = ST.c[0], v = ST.c[1];
    for (int i = 0; i < n; i++, g += dg) {
        float q = g / (1.0f + g), w = 1.5786f * y[i], h = 1.0f + 2.0f * g - g * q, a = p - q * v, P = (a - q * w) / (h - q * gain), O = MA(gain, P, -w);
        if (O > 3.5f || O < -3.5f)
            O = clampf(O, -3.5f, 3.5f), P = MA(q, O, a) / h;
        float V = MA(q, O - P, v / (1.0f + g));
        p = 2.0f * P - p, v = 2.0f * V - v;
        y[i] = O;
    }
    ST.c[0] = p, ST.c[1] = v;
}

static __attribute__((noinline)) void ladder(float *restrict y, int n, float g, float dg, float k)
{
    float a = ST.c[0], b = ST.c[1], c = ST.c[2], d = ST.c[3];
    for (int i = 0; i < n; i++, g += dg) {
        float r = 1.0f / (1.0f + g), G = g * r, s = MA(G, MA(G, MA(G, a, b), c), d) * r, u = (y[i] - k * s) / (1.0f + k * G * G * G * G), v;
        u = ftanh(u);
        v = (u - a) * G, u = v + a, a = u + v;
        v = (u - b) * G, u = v + b, b = u + v;
        v = (u - c) * G, u = v + c, c = u + v;
        v = (u - d) * G, u = v + d, d = u + v;
        y[i] = u;
    }
    ST.c[0] = a, ST.c[1] = b, ST.c[2] = c, ST.c[3] = d;
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    if (n != N)
        return;
    const int model = (int)(clampf(params[P_MODEL], 0.0f, 2.0f) + 0.5f);
    if (!*enable) {
        if (!S.clean)
            ctl(params, 0);
        return;
    }
    if (model != S.model || !sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        ctl(params, 0);
    S.clean = 0;
    const float sens = clampf(params[P_SENS], 0.0f, 100.0f), fr = clampf(params[P_FREQ], 0.0f, 100.0f), reso = clampf(params[P_RESO], 0.0f, 100.0f), at = dsp_exp2(0.06f * (clampf(params[P_ATT], 0.0f, 100.0f) - 50.0f)), de = dsp_exp2(0.05f * (clampf(params[P_DEC], 0.0f, 100.0f) - 50.0f));
    const int range = (int)(clampf(params[P_RANGE], 0.0f, 2.0f) + 0.5f), down = params[P_DOWN] >= 0.5f;
    float y[2 * N], x[N], lv = 0.02f * clampf(params[P_LEVEL], 0.0f, 100.0f), k0 = ST.k, k1, dt = 1.0f / 44.1f;
    /* what comes in: Micro V 100n into 200k and half of it behind the emitter follower; 440 10n into 210k; ladder 10u */
    float hp = ST.hp, env = ST.env;
    const float kh = model == 0 ? 0.00113f : model == 1 ? 0.0107f : 0.0003f;
    for (int i = 0; i < N; i++) {
        float u = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f));
        hp = MA(kh, u - hp, hp);
        x[i] = u - hp;
    }
    ST.hp = hp;
    if (model == 0) {
        const float ri = 22.0f + 10.0f * sens, g = 0.5f * ri / 15.0f, ka = dt / (0.68f * 4.7f * at), kd = dt * (1.0f / 47.0f + 1.0f / (ri + 0.68f)) / (4.7f * de);
        for (int i = 0; i < N; i++) {
            float r = x[i] * g;
            r = r > 3.0f ? 3.0f : r;
            env -= kd * env;
            if (r > env)
                env += ka / (1.0f + ka) * (r - env);
        }
        float e = env - 0.55f, i = (0.5f / 4.7f) * (e + fsqrt(e * e + 0.004f)) + 0.0081f * dsp_exp2(0.06f * fr);
        k1 = down ? 0.0081f * 0.6f / i : i;
        if (S.key[0] != reso || S.key[1] != (float)range)
            net(reso, range), S.key[0] = reso, S.key[1] = (float)range;
    } else if (model == 1) {
        const float pot = 100.0f * (1.0f - 0.0125f * (dsp_exp2(0.0633985f * sens) - 1.0f)), ri = 10.0f + pot, g = 0.952f * 470.0f / ri, kc = dt / (ri * 0.1f), kl = dt / 2.2f;
        const float up = 0.01f * fr, bias = 7.7f / (200.0f - 100.0f * up) - 1.3f / (22.0f + 100.0f * up);
        float hd = ST.hd, c3 = ST.c3, l = ST.l;
        for (int i = 0; i < N; i++) {
            hd = MA(kc, x[i] - hd, hd);
            float o = clampf(MA(g, x[i] - hd, 0.952f * x[i]), -3.5f, 3.5f), v;
            c3 = o - c3 < -0.6f ? o + 0.6f : c3;                    /* the doubler: 4.7u, two diodes, 1u */
            v = o - c3 - 0.6f - env;
            if (v > 0.0f)
                env += 0.8246f * v, c3 += 0.1754f * v;
            float i_ = (env - 1.35f) * (1.0f / 2.25f);
            i_ = i_ > 0.0f ? i_ : 0.0f;
            env -= kl * i_ * 2.2f;
            i_ += bias;
            l = vac_step(l, i_ > 0.0f ? i_ : 0.0f, 1, i_ > l ? 0.001f * dt / at : 0.001f * dt / de);
        }
        ST.hd = hd, ST.c3 = c3, ST.l = l;
        float r = vac_k(down ? 0.03f / (l + 0.01f) : l, 1);
        r = r * 220.0f / (r + 220.0f);
        k1 = 0.5f * T_ / (0.022f * r);
        k1 = k1 > 1.2f ? 1.2f : k1;
    } else {
        const float ka = sec_pole(0.004f * at, (1.0f / FS)), kd = sec_pole(0.25f * de, (1.0f / FS));
        for (int i = 0; i < N; i++) {
            float a = x[i] < 0.0f ? -x[i] : x[i];
            env += (a > env ? ka : kd) * (a - env);
        }
        float o = env * db2lin(0.4f * sens), f, s, c;
        o = 6.0f * o / (0.5f + o);
        f = clampf(80.0f * dsp_exp2(0.055f * fr + (down ? 6.0f - o : o) + (range == 2 ? 1.0f : range ? 0.5f : 0.0f)), 30.0f, 16000.0f);
        dsp_sincos(DSP_PI * f / 88200.0f, &s, &c);
        k1 = s / c;
    }
    ST.env = env;
    if (ST.lv < 0.0f)
        k0 = k1, ST.lv = lv;
    ST.k = k1;
    for (int i = 0; i < N; i++) {
        float u = x[i] * (model == 0 ? 0.5f : model == 1 ? 0.476f : 4.0f);
        y[2 * i] = half_(hb_b, ST.os[0], u), y[2 * i + 1] = half_(hb_b + 1, ST.os[1], u);
    }
    const float dk = (k1 - k0) * (0.5f / N);
    if (model == 0) {
        const float g3 = 2.0f * 0.047f / T_, g4 = 2.0f * 0.033f / T_, g[6] = { g3, g4, range == 2 ? 0.0f : 2.0f * (range ? 0.033f : 0.068f) / T_, 2.0f * 0.0022f / T_, 2.0f * 0.0018f / T_, 1.0f / (1.0f / 0.047f + g3 + g4) };
        micro(y, 2 * N, k0, dk, g);
    } else if (model == 1)
        wien(y, 2 * N, k0, dk, 3.0f - 0.4215f * dsp_exp2(0.055f * (50.0f - reso)));
    else
        ladder(y, 2 * N, k0, dk, 0.042f * reso);
    lv *= model == 0 ? 0.8f : model == 1 ? 1.0f : 0.5f;
    float l0 = ST.lv, dl = (lv - l0) * (1.0f / N);
    ST.lv = lv;
    for (int i = 0; i < N; i++, l0 += dl)
        buf[2 * i] = buf[2 * i + 1] = l0 * 0.5f * (half_(hb_b, ST.os[2], y[2 * i + 1]) + half_(hb_b + 1, ST.os[3], y[2 * i]));
}
