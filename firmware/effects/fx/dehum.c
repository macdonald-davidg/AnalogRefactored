/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Mains hum remover (NR slot). For every multiple of the mains frequency one sine and one cosine are fitted to the signal and subtracted. While nothing is played the
 * fit follows quickly; while the guitar sounds it almost stands still, so notes near a multiple of the mains frequency keep their level (a plain notch filter would eat
 * them). The mains frequency itself is followed too. Our own design. */
#include "../sdk/fx.h"
enum { P_MAINS, P_AMOUNT, P_HARM, P_SPEED, P_SENS, P_GUARD, NK };
#define NH 40
static struct { float a[NH], b[NH], w, lev, am, d; } ST;            /* w: radians per sample of the mains */
static struct { float ph; int clean, warm, hz; } S;
static float TN[NH][N + 2];                                         /* cosines and sines of the block's first half; the turn to the second half */

static void start(const float *p)
{
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    S.hz = p[P_MAINS] >= 0.5f;
    ST.w = 2.0f * DSP_PI * (S.hz ? 60.0f : 50.0f) / FS;
    ST.am = k01(p[P_AMOUNT]);
    S.ph = 0.0f, S.warm = 500, S.clean = 1;
}
void ctl(const float *params, const uint32_t *word) { (void)word; start(params); }
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            start(params);
        return;
    }
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f) || !(S.ph >= 0.0f && S.ph < 7.0f) || S.hz != (params[P_MAINS] >= 0.5f))
        start(params);
    S.clean = 0;
    float x[N], h[N], w = ST.w, w0 = 2.0f * DSP_PI * (S.hz ? 60.0f : 50.0f) / FS, pk = 0.0f;
    int nh = (int)(clampf(params[P_HARM], 1.0f, (float)NH) + 0.5f);
    for (int i = 0; i < N; i++)
        x[i] = clampf(buf[2 * i], -16.0f, 16.0f), h[i] = 0.0f;
    for (int k = 0; k < nh; k++) {                                  /* the hum as it is known */
        float c, s, cr, sr, t = (float)(k + 1), f = S.ph * t, a = ST.a[k], b = ST.b[k];
        f -= 2.0f * DSP_PI * (float)(int)(f * (0.5f / DSP_PI));
        float half = f > DSP_PI ? -1.0f : 1.0f;
        dsp_sincos(half < 0.0f ? clampf(f - DSP_PI, 0.0f, DSP_PI) : f, &s, &c);
        s *= half, c *= half;
        dsp_sincos(w * t, &sr, &cr);
        float *restrict q = TN[k];
        float c0 = c, s0 = s;
        for (int i = 0; i < N / 2; i++) {
            q[2 * i] = c, q[2 * i + 1] = s;
            float c1 = MA(c, cr, -s * sr);
            s = MA(s, cr, c * sr), c = c1;
        }
        float C = MA(c, c0, s * s0), D = MA(s, c0, -c * s0), a1 = MA(a, C, b * D), b1 = MA(b, C, -a * D);
        q[N] = C, q[N + 1] = D;
#pragma GCC unroll 4
        for (int i = 0; i < N / 2; i++) {
            c = q[2 * i], s = q[2 * i + 1];
            h[i] = MA(a, c, MA(b, s, h[i]));
            h[N / 2 + i] = MA(a1, c, MA(b1, s, h[N / 2 + i]));
        }
    }
    for (int i = 0; i < N; i++) {
        float e = x[i] - h[i];
        x[i] = e, e = e < 0.0f ? -e : e, pk = e > pk ? e : pk;
    }
    ST.lev = pk > ST.lev ? pk : MA(0.02f, pk - ST.lev, ST.lev);
    float th = db2lin(clampf(params[P_SENS], -80.0f, -20.0f)), tau = clampf(params[P_SPEED], 50.0f, 2000.0f) * 0.001f;
    int busy = ST.lev > th && S.warm == 0;
    if (S.warm)
        S.warm--;
    if (busy)
        tau *= dsp_exp2(6.0f * k01(params[P_GUARD]));               /* up to 64 times slower */
    float mu = clampf(2.0f / (tau * FS), 0.0f, 0.5f / N), num = 0.0f, den = 1e-9f;
    for (int k = 0; k < nh; k++) {
        const float *restrict v = TN[k];
        float p = 0.0f, q = 0.0f, p2 = 0.0f, q2 = 0.0f, t = (float)(k + 1), a = ST.a[k], b = ST.b[k];
#pragma GCC unroll 4
        for (int i = 0; i < N / 2; i++) {
            float c = v[2 * i], s = v[2 * i + 1];
            p = MA(x[i], c, p), q = MA(x[i], s, q);
            p2 = MA(x[N / 2 + i], c, p2), q2 = MA(x[N / 2 + i], s, q2);
        }
        p += MA(p2, v[N], -q2 * v[N + 1]), q += MA(q2, v[N], p2 * v[N + 1]);
        p *= mu, q *= mu;
        num += t * (b * p - a * q), den += t * t * (a * a + b * b);
        ST.a[k] = a + p, ST.b[k] = b + q;
    }
    for (int k = nh; k < NH; k++)
        ST.a[k] = ST.b[k] = 0.0f;
    if (!busy) {                                                    /* turning of all the partials together: the mains is a little fast or slow */
        ST.d = MA(0.05f, clampf(num / den, -0.05f, 0.05f) - ST.d, ST.d);
        ST.w = clampf(w + 0.02f * ST.d * (1.0f / N), 0.99f * w0, 1.01f * w0);
    }
    S.ph += w * (float)N;
    S.ph -= 2.0f * DSP_PI * (float)(int)(S.ph * (0.5f / DSP_PI));
    float am = ST.am, da = (k01(params[P_AMOUNT]) - am) * (0.2f / N);
    for (int i = 0; i < N; i++) {
        buf[2 * i] = buf[2 * i + 1] = MA(1.0f - am, h[i], x[i]);
        am += da;
    }
    ST.am = am;
}
