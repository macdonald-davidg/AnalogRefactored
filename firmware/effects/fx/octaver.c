/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Analog octave divider (PRE slot). Our own code.
 *
 * - Input stage 1 + 10k / 2k7. Trigger way: 22k 10n, then 330k 330k 2n2 220p round a follower (three poles near 700 Hz); 33k / 33k + 68k 10n give a smaller, later copy whose two peak
 *   holders (1k into 1u, back through 11k) are compared with the larger one: a positive peak sets a flip-flop, a negative one resets it, so it turns once a cycle whatever the
 *   overtones do; two dividers behind it.
 * - Octave: a germanium diode behind 1u lifts the wave until it only just touches zero (that is what makes the turned wave strong at half the pitch), then an op-amp passes it at
 *   -0.57 or, with the FET off, +0.50; 22k 22n, 330k 330k 4n7 470p. The second octave does the same with the first one's output: 22k 47n, 10n 1n.
 * - The three Level pots with 100k each into one node.
 * Ours: Oct +1 (a rectifier), Gate, Track and Tone as knobs (the drawing's filters at 690 and 330 Hz), the op-amps' limits at 4 V. */
#include "../sdk/fx.h"
enum { P_DRY, P_OCT1, P_OCT2, P_UP, P_TRACK, P_TONE, P_GATE, P_LEVEL, NK };
typedef struct { bq_t a, b; } f3_t;
static struct { float par[5], z[6][2], in, n2, hp, hn, c1, c2, dc, env, s1, s2; } ST;
static struct { f3_t tr, o1, o2; float ft, fo; int ff, q1, q2, clean; } S;

static void bil(bq_t *k, float a1, float a2)                        /* 1 / (1 + a1 s + a2 s2) */
{
    float w = 2.0f * FS, w2 = w * w, n = 1.0f / (1.0f + a1 * w + a2 * w2);
    k->b0 = n, k->b1 = 2.0f * n, k->b2 = n;
    k->a1 = 2.0f * (1.0f - a2 * w2) * n, k->a2 = (1.0f - a1 * w + a2 * w2) * n;
}
/* 22k with c1 to ground, then 330k, 330k, c2 back from the follower, c3 to ground: one real pole and a pair */
static void three(f3_t *f, float c1, float c2, float c3)
{
    const float r1 = 22e3f, r = 330e3f;
    float t = r * r * c2 * c3, d1 = (2.0f * r + r1) * c3 + r1 * c1, d2 = t + r1 * c1 * 2.0f * r * c3 + r1 * r * c2 * c3, d3 = r1 * c1 * t, u = d1;
    for (int i = 0; i < 30; i++)
        u -= (((u - d1) * u + d2) * u - d3) / ((3.0f * u - 2.0f * d1) * u + d2);
    bil(&f->a, u, 0.0f), bil(&f->b, d1 - u, d3 / u);
}
static void aim(const float *p, float *q)
{
    q[0] = 2.0f * k01(p[P_DRY]), q[1] = 2.0f * k01(p[P_OCT1]), q[2] = 2.0f * k01(p[P_OCT2]), q[3] = 3.0f * k01(p[P_UP]), q[4] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    S.ft = S.fo = 0.0f, S.ff = S.q1 = S.q2 = 0, S.clean = 1;
    ST.s1 = ST.s2 = 1.0f;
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
    float ft = clampf(params[P_TRACK], 80.0f, 1400.0f), fo = clampf(params[P_TONE], 100.0f, 5000.0f), q[5], o[5], d[5];
    if (ft != S.ft) {
        float k = 690.0f / ft;
        S.ft = ft;
        three(&S.tr, k * 10e-9f, k * 2.2e-9f, k * 220e-12f);
    }
    if (fo != S.fo) {
        float e = fo - S.fo;
        S.fo = S.fo < 100.0f || (e < 3.0f && e > -3.0f) ? fo : MA(0.06f, e, S.fo);
        float k = 330.0f / S.fo;
        three(&S.o1, k * 22e-9f, k * 4.7e-9f, k * 470e-12f), three(&S.o2, k * 47e-9f, k * 10e-9f, k * 1e-9f);
    }
    aim(params, q);
    for (int i = 0; i < 5; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    static float x[N], t[N], y[N], u[N], a1[N], a2[N], w[N];
    float in = ST.in;
    for (int i = 0; i < N; i++) {
        float v = clampf(buf[2 * i], -8.0f, 8.0f);
        x[i] = v;
        in = MA(0.0010f, v - in, in);                               /* 22n into 1M */
        t[i] = y[i] = clampf(4.7037037f * (v - in), -4.0f, 4.0f);
    }
    ST.in = in;
    bq_block(&S.tr.a, ST.z[0], t, N);
    bq_block(&S.tr.b, ST.z[1], t, N);
    float n2 = ST.n2, hp = ST.hp, hn = ST.hn, thr = 4.7f * db2lin(clampf(params[P_GATE], -90.0f, -20.0f)), env = ST.env, c1 = ST.c1;
    const float ka = 1.0f - 0.97758f, kd = 1.0f - 0.99794f, kn = 0.02219f;                   /* 1 ms, 11 ms; 101k with 10n */
    for (int i = 0; i < N; i++) {
        float v = t[i];
        n2 = MA(kn, v - n2, n2);                                    /* the voltage across the 10n: n2 is it, the tap is 0.67 of the rest above it */
        float s = MA(0.673267327f, v - n2, n2);
        hp = MA(s > hp ? ka : kd, s - hp, hp), hn = MA(s < hn ? ka : kd, s - hn, hn);
        if (!S.ff && v > hp && v > thr) {
            S.ff = 1;
            S.q1 ^= 1;
            S.q2 ^= S.q1;
        } else if (S.ff && v < hn && v < -thr)
            S.ff = 0;
        env = MA(0.0015f, (hp - hn > thr ? 1.0f : 0.0f) - env, env);
        float g = S.q1 ? -0.574468085f : 0.497033290f, z = y[i] - c1;
        c1 = MA(0.00064f, z, c1);                                   /* 1u into some 35k; the diode holds the bottom at -0.2 V */
        if (z < -0.2f)
            c1 = y[i] + 0.2f, z = -0.2f;
        ST.s1 = MA(0.5f, g - ST.s1, ST.s1);
        a1[i] = z * ST.s1;
        a2[i] = S.q2 ? -0.574468085f : 0.497033290f;
        w[i] = v < 0.0f ? -v : v;
    }
    ST.n2 = n2, ST.hp = hp, ST.hn = hn, ST.c1 = c1;
    bq_block(&S.o1.a, ST.z[2], a1, N);
    bq_block(&S.o1.b, ST.z[3], a1, N);
    float c2 = ST.c2;
    for (int i = 0; i < N; i++) {
        float z = a1[i] - c2;
        c2 = MA(0.00064f, z, c2);
        if (z < -0.2f)
            c2 = a1[i] + 0.2f, z = -0.2f;
        ST.s2 = MA(0.5f, a2[i] - ST.s2, ST.s2);
        u[i] = z * ST.s2;
    }
    ST.c2 = c2;
    bq_block(&S.o2.a, ST.z[4], u, N);
    bq_block(&S.o2.b, ST.z[5], u, N);
    float dc = ST.dc, e = ST.env, de = (env - e) * (1.0f / N);
    for (int i = 0; i < N; i++) {                                   /* the direct way has 4.7 / 3 of the guitar at full Level: 1 at 50 here */
        float r = e * MA(o[1], a1[i], MA(o[2], u[i], 0.5f * o[3] * w[i]));
        dc = MA(0.0015f, r - dc, dc);
        float v = o[4] * MA(o[0], x[i], 0.425196850f * (r - dc));
        buf[2 * i] = buf[2 * i + 1] = v;
        e += de;
        for (int k = 0; k < 5; k++)
            o[k] += d[k];
    }
    ST.dc = dc, ST.env = env;
}
