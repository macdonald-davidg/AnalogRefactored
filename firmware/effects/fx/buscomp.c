/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*6, 19-3-80) and 82E27 (82E27-710-7911-0). Stereo, one gain for both sides.
 * Side chain: both sides summed, a gain chip of its own under the same control voltage, a full-wave rectifier whose feedback resistor and offset the Ratio switch picks, a diode into the attack resistor, the
 * capacitor(s) of the Release switch. All in volts, kOhm, uF, mA. The loop is steep: each sample is solved for its end (one Newton step), not stepped from its start.
 * Ours: thresholds counted in dB of peak level at 4 to 1; the gain chips themselves are ideal; both follow the control voltage alike. */
#include "../sdk/fx.h"
enum { P_THR, P_RATIO, P_ATT, P_REL, P_MAKE, P_SCHP, P_BLEND, NK };
#define KL 1.2f                                                    /* log2 of gain for a volt: OUR CHOICE, so that the drawing's resistors give the 2, 4 and 10 to 1 that stand on the switch (2.0, 4.4, 9.6) */
static struct { float v, a, b, sc, par[3]; } ST;
static struct { int clean; } S;

static void aim(const float *p, float *q)
{
    q[0] = db2lin(clampf(p[P_MAKE], 0.0f, 24.0f));
    q[1] = k01(p[P_BLEND]);
    q[2] = 0.5f * 1.404f * 0.05f * db2lin(-20.5f - clampf(p[P_THR], -60.0f, 0.0f));      /* from L + R to mA behind 20 k */
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    S.clean = 1;
}
INL int sw(float x, float top) { return (int)(clampf(x, 0.0f, top) + 0.5f); }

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
    float q[3], o[3], d[3];
    aim(params, q);
    for (int i = 0; i < 3; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    static const float rf_[3] = { 212.59843f, 337.74834f, 1000.0f }, off_[3] = { 12.0f / 3900.0f, 12.0f / 1500.0f, 12.0f / 1200.0f }, ga_[6] = { 1.0f / 0.82f, 1.0f / 2.7f, 1.0f / 8.2f, 1.0f / 27.0f, 1.0f / 82.0f, 1.0f / 270.0f },
                       gr_[4] = { 1.0f / 180.0f, 1.0f / 270.0f, 1.0f / 560.0f, 1.0f / 1200.0f };
    const int ra = sw(params[P_RATIO], 2.0f), re = sw(params[P_REL], 4.0f), own = re == 4;
    const float rf = rf_[ra], off = off_[ra], ga = ga_[sw(params[P_ATT], 5.0f)], corner = ra == 0 ? -1.93f : -1e9f, rf2 = 1.0f / (1.0f / 212.59843f + 1.0f / 68.0f), dt = 1.0f / 44.1f, hp = params[P_SCHP] <= 20.5f ? 0.0f : hz_pole(clampf(params[P_SCHP], 20.0f, 500.0f));
    /* v = base - slope * (current drawn through the attack resistor), at the end of the sample. Auto: two capacitors in a row, each with its resistor */
    const float g1 = own ? 1.0f / 750.0f : gr_[re], g2 = 1.0f / 91.0f, k1 = 1.0f / (0.47f / dt + g1), k2 = own ? 1.0f / (6.8f / dt + g2) : 0.0f, zs = 1.0f / (1.0f / (k1 + k2) + 1.0f / 3300.0f);
    float v = ST.v, a = ST.a, b = ST.b, g = dsp_exp2(KL * v), sc = ST.sc;
    if (!own)
        a += b, b = 0.0f;
    for (int i = 0; i < N; i++) {
        float l = clampf(buf[2 * i], -8.0f, 8.0f), r = clampf(buf[2 * i + 1], -8.0f, 8.0f), m = l + r;
        sc = MA(hp, m - sc, sc);
        m = (m - sc) * o[2], m = m < 0.0f ? -m : m;
        float base = zs * (a * k1 * (0.47f / dt) + b * k2 * (6.8f / dt)) / (k1 + k2);           /* where the capacitors would be alone */
        float w = -(m * g - off) * rf, s = -m * g * rf * (KL * LN2), j = 0.0f;       /* the rectifier's voltage at the last gain, and how it moves with v */
        if (w < corner)
            w = corner + (w - corner) * (rf2 / 212.59843f), s *= rf2 / 212.59843f;
        if (w < v || w + s * (base - v) < base) {
            float e = base;
            for (int t = 0; t < 2; t++) {                           /* e = base + zs ga (w(e) - e) */
                float x = t ? dsp_exp2(KL * e) : g, w1 = t ? -(m * x - off) * rf : w, s1 = t ? -m * x * rf * (KL * LN2) : s, at = t ? e : v;
                if (t && w1 < corner)
                    w1 = corner + (w1 - corner) * (rf2 / 212.59843f), s1 *= rf2 / 212.59843f;
                e = (base + zs * ga * (w1 - s1 * at)) / (1.0f + zs * ga * (1.0f - s1));
                e = e < base ? e : base;
            }
            j = (base - e) / zs;
            v = e;
        } else
            v = base;
        float i_ = -j - v * (1.0f / 3300.0f);                       /* into the capacitors */
        a = k1 * (a * (0.47f / dt) + i_), b = own ? k2 * (b * (6.8f / dt) + i_) : 0.0f;
        g = dsp_exp2(KL * v);
        float y = MA(o[1], g * o[0] - 1.0f, 1.0f);
        buf[2 * i] = y * l, buf[2 * i + 1] = y * r;
        o[0] += d[0], o[1] += d[1], o[2] += d[2];
    }
    ST.v = v, ST.a = a, ST.b = b, ST.sc = sc;
}
