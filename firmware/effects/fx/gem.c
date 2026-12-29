/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*Our own code.
 *
 * - 100k and the cell of a VTL5C3 to ground turn the note down, an op-amp turns it up again (7k to 107k over 3.32k and 1u): Comp is that pot, so more of it is louder and squeezes harder.
 * - The op-amp's output, once upright and once turned over, goes through 10n each to the bases of two transistors. Whatever swings more than about 1.25 V from peak to peak pushes charge through the 10n,
 *   the transistor draws hFE times that from 2.2u, and those feed the lamp over 3.32k. So it follows peaks, faster for high notes, and the cell decides how it lets go (data sheet's curves, vactrol.h).
 * - A tilt equalizer after the Quad 34: two capacitors, 15k, 47.5k, a 50k pot and an op-amp, solved as it is; Pitch chooses its middle. Volume, and 3.3n as Hi Cut.
 * Ours: Blend. The transistor buffers and their current sources are taken as plain wires, hFE 200. */
#include "../sdk/fx.h"
#include "vactrol.h"
enum { P_COMP, P_EQ, P_VOL, P_PITCH, P_VER, P_HI, P_BLEND, NK };
static struct { float c2, c3, c4, w1, w2, h1, h2, q[2], d, l, k, s10, s13, c7, hc, par[4]; } ST;
static struct { int clean; } S;
#define DT (1000.0f / FS)                                           /* ms; volts, mA, kOhm, uF */

void ctl(const float *params, const uint32_t *word)
{
    (void)word, (void)params;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    ST.k = 1.0f, ST.par[0] = -1.0f;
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
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        ctl(params, 0);
    S.clean = 0;
    const int bass = params[P_VER] >= 0.5f, pitch = (int)(clampf(params[P_PITCH], 0.0f, 2.0f) + 0.5f);
    float to[4] = { 6.81f + k01(params[P_COMP]) * 100.0f, 0.01f + 49.98f * k01(100.0f - params[P_EQ]), 0.909091f * 0.0125f * (dsp_exp2(0.0633985f * clampf(params[P_VOL], 0.0f, 100.0f)) - 1.0f), k01(params[P_BLEND]) }, o[4], dd[4];
    for (int i = 0; i < 4; i++) {
        o[i] = ST.par[0] < 0.0f ? to[i] : ST.par[i];
        dd[i] = 0.25f * (to[i] - o[i]) * (1.0f / N);
    }
    for (int i = 0; i < 4; i++)
        ST.par[i] = MA(N, dd[i], o[i]);
    /* the op-amp: 1 + Rf (100p) over 3.32k and 1u (2.2u). Rf moves slowly, so its pole is set once a block */
    const float c6 = bass ? 2.2f : 1.0f, t6 = 3.32f * c6, k6 = DT / (2.0f * t6 + DT), pf = ST.par[0] * 1e-4f, zf = pf > 1e-6f ? dsp_exp2(-1.44269504f * DT / pf) : 0.0f, bf = 0.3f * zf;          /* low-pass (1 - zf)(1 + a z)/(1 + a) with a from 0 to .3: right up to 18 kHz within .1 dB */
    const float lf = (1.0f - zf) / (1.0f + bf);
    /* tilt */
    const float cq = 5.6e-3f + (pitch == 0 ? 0.0f : pitch == 2 ? 5.6e-3f : bass ? 15e-3f : 2.7e-3f), rt = 0.5f * DT / cq, g = 1.0f / (15.0f + rt), r = 1.0f / 47.5f;
    const float pa = 50.0f - ST.par[1], pb = ST.par[1], ba = (1.0f + pb * (r + g)) / (1.0f + pa * (r + g)), den = 1.0f / MA(g, ba, r), ha = 1.0f / (1.0f + pa * (r + g));
    const float ke = -MA(ba, r, g) * den, k10 = g * den, k13 = ba * g * den;
    const float khc = params[P_HI] >= 0.5f ? 0.5305f : 1.0f, k3 = bass ? 0.00005f : 0.0007f, gA = bass ? 1.475f : 1.0f, gB = bass ? 1.5f : 1.0f, kqb = bass ? DT / 4.7f : DT / 2.21f;
    float c2 = ST.c2, c3 = ST.c3, c4 = ST.c4, w1 = ST.w1, w2 = ST.w2, h1 = ST.h1, h2 = ST.h2, qa = ST.q[0], qb = ST.q[1], d = ST.d, l = ST.l, k = ST.k, s10 = ST.s10, s13 = ST.s13, c7 = ST.c7, hc = ST.hc, rf = o[0], vo = o[2], mx = o[3];
    for (int b = 0; b < N; b += 8) {
        float rc = vac_k(l, 0), y1 = rc * 475.0f / (rc + 475.0f), k1 = y1 / (y1 + 100.0f), dk = (k1 - k) * 0.125f, lamp = 0.0f;       /* cell beside 475k, behind 100k */
        for (int i = b; i < b + 8; i++) {
            float x = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f)), v, e, u, f, a, y;
            k += dk, rf += dd[0], vo += dd[2], mx += dd[3];
            c2 = MA(0.000477f, x - c2, c2), v = x - c2;
            c3 = MA(k3, v - c3, c3), v = (v - c3) * k;
            c4 = MA(0.000477f, v - c4, c4), v -= c4;
            /* current through 3.32k and 1u, one step of the trapezoid, then through Rf and 100p */
            u = (v - w1) * (1.0f - k6), w1 = MA(2.0f * k6, v - w1, w1);
            u *= rf * (1.0f / 3.32f);
            f = u * lf + w2, w2 = MA(zf, f, bf * lf * u);
            e = clampf(v + f, -3.7f, 3.7f);
            /* the two detectors */
            h1 = MA(0.01447f, e - h1, h1), h2 = MA(0.01501f, e - h2, h2);
            a = clampf(gA * (e - h1), -4.3f, 2.8f) - qa;
            float dq = 0.0f, t;
            t = a - 0.65f, t = t > 0.0f ? t : 0.0f, dq += t, qa += t, t = a + 0.6f, t = t < 0.0f ? t : 0.0f, qa += t;
            qa = MA(DT / 2.21f, a > 0.65f ? 0.65f : a < -0.6f ? -0.6f : a, qa);
            a = clampf(-gB * (e - h2), -4.3f, 2.8f) - qb;
            t = a - 0.65f, t = t > 0.0f ? t : 0.0f, dq += t, qb += t, t = a + 0.6f, t = t < 0.0f ? t : 0.0f, qb += t;
            qb = MA(kqb, a > 0.65f ? 0.65f : a < -0.6f ? -0.6f : a, qb);
            d = MA(0.90909f, dq, d);                                /* 200 times 10n over 2.2u */
            d = d > 8.5f ? 8.5f : d;
            t = (d - 1.4f) * (1.0f / 3.32f), t = t > 0.0f ? t : 0.0f;
            d -= t * (DT / 2.2f), lamp += t;
            /* tilt equalizer, upside down as drawn: turned back here */
            y = ke * e + MA(k10, s10, k13 * s13);
            float J = (e * r + g * (y - s13)) * ha, i13 = g * (y - J * pa - s13), i10 = g * (e + J * pb - s10);
            s13 = MA(2.0f * rt, i13, s13), s10 = MA(2.0f * rt, i10, s10);
            y = -y;
            c7 = MA(0.0002063f, y - c7, c7), y -= c7;
            f = MA(khc, y - hc, hc), y = khc < 1.0f ? 0.973f * MA(0.107f, hc - f, f) : y, hc = f;
            buf[2 * i] = buf[2 * i + 1] = MA(mx, vo * y - x, x);
        }
        k = k1;
        l = vac_step(l, lamp * 0.125f, 0, 8.0f / FS);
    }
    ST.c2 = c2, ST.c3 = c3, ST.c4 = c4, ST.w1 = w1, ST.w2 = w2, ST.h1 = h1, ST.h2 = h2, ST.q[0] = qa, ST.q[1] = qb, ST.d = d, ST.l = l, ST.k = k, ST.s10 = s10, ST.s13 = s13, ST.c7 = c7, ST.hc = hc;
}
