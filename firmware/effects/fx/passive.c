/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*The network of coils, capacitors and pots is solved as one circuit: every capacitor and the coil become a resistor and a
 * voltage remembered from the sample before (trapezoid rule, twice the rate); passive.py compares it with the exact circuit. Nodes: w a x c o; five memories: coil, its capacitor, high cut, low boost, low cut.
 * Behind it the amplifier: linear up to its largest output, then it rounds. Units: V, mA, kOhm, uF, H, ms. */
#include "../sdk/fx.h"
enum { P_LB, P_LC, P_LF, P_HB, P_BW, P_HF, P_HC, P_CF, P_DRIVE, P_LEVEL, NK };
#define HB 5
static const float hb[2 * HB] = { 0.0248394507f, 0.0948048085f, 0.198003097f, 0.319422563f, 0.445310385f, 0.565936357f, 0.676369701f, 0.775922618f, 0.867153707f, 0.95508803f };
static const float CLB[4] = { 1.8f, 1.0f, 0.51f, 0.3f }, CLC[4] = { 0.062f, 0.036f, 0.018f, 0.011f }, CHB[7] = { 0.018f, 0.013f, 0.01f, 0.0082f, 0.0075f, 0.0051f, 0.0051f },
                   LHB[7] = { 0.15f, 0.12f, 0.1f, 0.05f, 0.033f, 0.033f, 0.02f }, CHC[3] = { 0.24f, 0.13f, 0.068f };
#define TOP 12.0f                                                       /* V: +21 dBm into 600 Ohm */
static struct { float e[5], up[2 * HB + 2], dn[2 * HB + 2], gin, gout; } ST;
static struct { float m[5][5], z[5]; } K;                              /* rows: the currents of coil, high cut, low boost, low cut; the output. Columns: input and the four branches' memories */
static struct { float p[NK]; int clean; } S;

INL int at(float x, int top) { return (int)(clampf(x, 0.0f, (float)top) + 0.5f); }
INL float logpot(float x) { return (dsp_exp2(clampf(x, 0.0f, 100.0f) * 0.0633985f) - 1.0f) * 0.0125f; }

static __attribute__((noinline)) void design(const float *p)
{
    const double h = 176.4;                                         /* 2/T, 1/ms */
    const int lf = at(p[P_LF], 3), hf = at(p[P_HF], 6), cf = at(p[P_CF], 2);
    const float hc = k01(p[P_HC]);
    double A[5][10];
    for (int i = 0; i < 5; i++)
        for (int j = 0; j < 10; j++)
            A[i][j] = j == i + 5 ? 1.0 : 0.0;
    /* resonance: the rule bends it down, so the pair gets the 2/T that is right there */
    const float w0 = 1.0f / fsqrt(LHB[hf] * CHB[hf]), q = w0 / 176.4f, q2 = q * q;
    const double hr = (double)(w0 / (q * (1.0f + q2 * (0.333333f + q2 * (0.133333f + 0.053968f * q2)))));
    const double zl = hr * (double)LHB[hf], zc = 1.0 / (hr * (double)CHB[hf]), z3 = 1.0 / (h * (double)CHC[cf]), z2 = 1.0 / (h * (double)CLB[lf]), z4 = 1.0 / (h * (double)CLC[lf]);
    const double yin = 1.0 / (double)(0.3f + 10.0f * (1.0f - k01(p[P_HB]))), y1 = 1.0 / ((double)(0.06f + 2.5f * k01(p[P_BW])) + zl + zc), y3 = 1.0 / (0.082 + z3), y2 = 1.0 / z2, y4 = 1.0 / z4;
#define R(a, b, y) do { double g_ = (y); A[a][a] += g_; A[b][b] += g_; A[a][b] -= g_; A[b][a] -= g_; } while (0)
    A[0][0] += yin;
    R(0, 1, 1.0 / (double)(0.002f + 10.0f * k01(p[P_HB])));
    R(0, 1, y1);
    R(1, 2, 1.0 / (double)(0.002f + 1.0f - hc));
    R(2, 3, 1.0 / (double)(0.002f + hc));
    R(2, 3, y3);
    A[3][3] += y2 + 1.0 / (double)(0.002f + 10.0f * logpot(p[P_LB]));
    R(1, 4, y4 + 1.0 / (double)(0.01f + 100.0f * logpot(p[P_LC])));
    R(4, 3, 1.0 / 12.0);
    for (int k = 0; k < 5; k++) {                                   /* the diagonal is always the largest */
        double d = 1.0 / A[k][k];
        for (int j = 0; j < 10; j++)
            A[k][j] *= d;
        for (int i = 0; i < 5; i++)
            if (i != k) {
                double f = A[i][k];
                for (int j = 0; j < 10; j++)
                    A[i][j] -= f * A[k][j];
            }
    }
    /* what each column's source drives into the nodes, + into the first, - out of the second */
    static const int8_t from[5] = { 0, 0, 2, 3, 1 }, to[5] = { -1, 1, 3, -1, 4 };
    const double y[5] = { yin, y1, y3, y2, y4 };
    for (int s = 0; s < 5; s++) {
        double v[5];
        for (int i = 0; i < 5; i++)
            v[i] = y[s] * (A[i][5 + from[s]] - (to[s] < 0 ? 0.0 : A[i][5 + to[s]]));
        for (int b = 1; b < 5; b++)
            K.m[b - 1][s] = (float)(y[b] * (v[from[b]] - (to[b] < 0 ? 0.0 : v[to[b]]) - (s == b ? 1.0 : 0.0)));
        K.m[4][s] = (float)v[4];
    }
    K.z[0] = 2.0f * (float)zl, K.z[1] = 2.0f * (float)zc, K.z[2] = 2.0f * (float)z3, K.z[3] = 2.0f * (float)z2, K.z[4] = 2.0f * (float)z4;
}
static void gains(const float *p, float *q)
{
    float d = logpot(p[P_DRIVE]);
    q[0] = 12.16f * (1.0f + 60.0f * d);
    q[1] = 0.88f * logpot(p[P_LEVEL]) * 11.6812f / (1.0f + 30.0f * d);
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    for (int i = 0; i < NK; i++)
        S.p[i] = clampf(params[i], 0.0f, 100.0f);
    design(S.p);
    gains(S.p, &ST.gin);
    S.clean = 1;
}
INL float round_off(float x)                                        /* straight to three quarters of the top, then bending into it */
{
    float a = __builtin_fabsf(x), t = a * (1.0f / TOP) - 0.75f;
    if (t <= 0.0f)
        return x;
    t = TOP * (0.75f + t / (1.0f + 4.0f * t));
    return x < 0.0f ? -t : t;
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
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e5f))
        ctl(params, 0);
    S.clean = 0;
    int moved = 0;
    for (int i = 0; i < NK; i++) {                                  /* pots glide, switches jump */
        float to = clampf(params[i], 0.0f, 100.0f), d = to - S.p[i];
        if (d == 0.0f)
            continue;
        moved |= i < P_DRIVE;
        S.p[i] = i == P_LF || i == P_HF || i == P_CF || (d < 0.5f && d > -0.5f) ? to : S.p[i] + 0.15f * d;
    }
    if (moved)
        design(S.p);
    static float x[2 * N];
    float q[2], g = ST.gin, o = ST.gout;
    gains(S.p, q);
    const float dg = (q[0] - g) * (0.5f / N), dq = (q[1] - o) * (1.0f / N);
    for (int i = 0; i < N; i++)
        x[i] = clampf(buf[2 * i], -8.0f, 8.0f);
    up2(ST.up, hb, HB, x, N);
    float e0 = ST.e[0], e1 = ST.e[1], e2 = ST.e[2], e3 = ST.e[3], e4 = ST.e[4];
    for (int i = 0; i < 2 * N; i++) {
        const float u = x[i], s1 = e1 - e0;
#define ROW(r) MA(K.m[r][4], e4, MA(K.m[r][3], e3, MA(K.m[r][2], e2, MA(K.m[r][1], s1, K.m[r][0] * u))))
        const float a = ROW(0), b = ROW(1), c = ROW(2), d = ROW(3), y = ROW(4);
        e0 = MA(K.z[0], a, -e0);                                    /* the coil: its memory turns round */
        e1 = MA(K.z[1], a, e1);
        e2 = MA(K.z[2], b, e2);
        e3 = MA(K.z[3], c, e3);
        e4 = MA(K.z[4], d, e4);
        x[i] = round_off(g * y);
        g += dg;
    }
    ST.e[0] = e0, ST.e[1] = e1, ST.e[2] = e2, ST.e[3] = e3, ST.e[4] = e4;
    down2(ST.dn, hb, HB, x, N);
    for (int i = 0; i < N; i++, o += dq)
        buf[2 * i] = buf[2 * i + 1] = o * x[i];
    ST.gin = q[0], ST.gout = q[1];
}
