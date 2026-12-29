/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Pickup changer (PRE slot). Our own design. A magnetic pickup with its cable is a second order low-pass with a peak; where it sits under the string, and how wide it is, takes notches out.
 * The peak of the pickup in the guitar (From) is taken back and the peak, voice, notch and output of another (To) are given instead. Typical published values, no particular guitar. */
#include "../sdk/fx.h"
enum { P_FROM, P_TO, P_AMOUNT, P_CABLE, P_TONE, P_VOLUME, P_LEVEL, NK };
typedef struct { float hz, q, mid, mdb, notch, ndb, low, db; } pu_t;  /* resonance with 500 pF, its sharpness; a hump or dip; a notch; bass shelf at 200 Hz; output */
static const pu_t from[4] = { { 4300.0f, 2.2f, 0, 0, 0, 0, 0, 0 }, { 2600.0f, 1.5f, 0, 0, 0, 0, 0, 5.0f }, { 3300.0f, 1.8f, 0, 0, 0, 0, 0, 3.0f }, { 15000.0f, 0.7f, 0, 0, 0, 0, 0, 0 } };
static const pu_t to_[10] = {
    { 4300.0f, 2.4f, 350.0f, 2.0f, 2400.0f, -3.0f, 2.0f, 0.0f },     /* 0 single coil, neck */
    { 4600.0f, 2.0f, 900.0f, -4.0f, 1900.0f, -5.0f, -1.0f, -1.0f },  /* 1 two single coils between the places: the quack */
    { 4900.0f, 2.6f, 1500.0f, 2.0f, 0, 0, -3.5f, -0.5f },            /* 2 single coil, bridge */
    { 4000.0f, 2.8f, 1200.0f, 3.0f, 0, 0, -3.0f, 1.0f },             /*metal plate, wider coil */
    { 3300.0f, 1.9f, 700.0f, 2.0f, 3900.0f, -3.0f, 1.0f, 3.0f },
    { 2700.0f, 1.6f, 450.0f, 2.0f, 3300.0f, -6.0f, 2.0f, 4.0f },     /* 5 vintage humbucker, neck */
    { 2700.0f, 1.7f, 850.0f, 2.5f, 3600.0f, -5.0f, -1.5f, 5.0f },    /* 6 vintage humbucker, bridge */
    { 1900.0f, 1.2f, 650.0f, 4.5f, 3000.0f, -6.0f, -0.5f, 9.0f },    /* 7 hot humbucker */
    { 6800.0f, 2.0f, 2500.0f, 2.5f, 0, 0, -2.0f, -3.0f },
    { 15000.0f, 0.7f, 0, 0, 0, 0, -1.0f, 2.0f },                     /* 9 active, flat */
};
static struct { float z[4][2], lv; } ST;
static struct { bq_t k[4]; float p[14]; int clean, set; } S;         /* p: what the filters are made from now; it glides */

static void want(const float *q, float *p)
{
    const pu_t *f = &from[(int)(clampf(q[P_FROM], 0.0f, 3.0f) + 0.5f)], *t = &to_[(int)(clampf(q[P_TO], 0.0f, 9.0f) + 0.5f)];
    float a = k01(q[P_AMOUNT]), cab = clampf(q[P_CABLE], 0.0f, 100.0f), tone = k01(q[P_TONE]), vol = k01(q[P_VOLUME]);
    /* the cable's capacitance lies across the coil: 50 is the 500 pF the values are for, 0 is 150, 100 is 1500 pF */
    float c = cab < 50.0f ? 0.3f + 0.014f * cab : 1.0f + 0.04f * (cab - 50.0f);
    float res = 1.0f / fsqrt(c), hz = t->hz * res;
    float q2 = t->q * (0.35f + 0.65f * vol) * (0.4f + 0.6f * clampf(tone * 2.0f, 0.0f, 1.0f));          /* pots turned down take the peak away */
    hz = tone < 0.5f ? hz * dsp_exp2(-3.4f * (1.0f - 2.0f * tone)) : hz;
    p[0] = flog2(f->hz), p[1] = f->q;
    float up = flog2(hz) - p[0];
    up = up > 1.5f ? 1.5f : up;                                     /* no more than 18 dB of highs: what the pickup never gave is only hiss */
    p[2] = MA(a, up, p[0]), p[3] = MA(a, q2 - p[1], p[1]);
    p[4] = t->mid > 0.0f ? flog2(t->mid) : 10.0f, p[5] = a * t->mdb;
    p[6] = t->notch > 0.0f ? flog2(t->notch) : 11.5f, p[7] = a * t->ndb;
    p[8] = a * t->low;
    p[9] = db2lin(clampf(q[P_LEVEL], 0.0f, 100.0f) * 0.4f - 20.0f + a * 0.6f * (t->db - f->db)) * MA(a, MA(vol, 0.7f, 0.3f) - 1.0f, 1.0f);
}
static void make(const float *p)
{
    /* (s^2 + s w1/q1 + w1^2) / (s^2 + s w2/q2 + w2^2), unity at 0 Hz, each corner bent back for the bilinear rule */
    float s, c, g1, g2;
    dsp_sincos(DSP_PI * clampf(dsp_exp2(p[0]), 100.0f, 16000.0f) / FS, &s, &c), g1 = s / c;
    dsp_sincos(DSP_PI * clampf(dsp_exp2(p[2]), 100.0f, 16000.0f) / FS, &s, &c), g2 = s / c;
    float q1 = p[1], q2 = p[3], r = (g2 * g2) / (g1 * g1), n = 1.0f / (1.0f + g2 / q2 + g2 * g2);
    bq_t *k = &S.k[0];
    k->b0 = r * (1.0f + g1 / q1 + g1 * g1) * n, k->b1 = r * 2.0f * (g1 * g1 - 1.0f) * n, k->b2 = r * (1.0f - g1 / q1 + g1 * g1) * n;
    k->a1 = 2.0f * (g2 * g2 - 1.0f) * n, k->a2 = (1.0f - g2 / q2 + g2 * g2) * n;
    bq_peak(&S.k[1], dsp_exp2(p[4]), 0.9f, p[5], FS), bq_peak(&S.k[2], dsp_exp2(p[6]), 1.6f, p[7], FS), bq_peak(&S.k[3], 90.0f, 0.5f, p[8], FS);
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    want(params, S.p);
    ST.lv = S.p[9];
    make(S.p);
    S.clean = 1, S.set = 0;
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
    float p[14], x[N], far = 0.0f;
    want(params, p);
    for (int i = 0; i < 9; i++) {
        float d = p[i] - S.p[i];
        far += d < 0.0f ? -d : d;
        S.p[i] = d < 1e-3f && d > -1e-3f ? p[i] : MA(0.05f, d, S.p[i]);
    }
    if (far > 0.0f)
        make(S.p);
    float lv = ST.lv;
    ST.lv = MA(0.1f, p[9] - lv, lv);
    float dl = (ST.lv - lv) * (1.0f / N);
    for (int i = 0; i < N; i++)
        x[i] = clampf(buf[2 * i], -8.0f, 8.0f);
    for (int k = 0; k < 4; k++)
        bq_block(&S.k[k], ST.z[k], x, N);
    for (int i = 0; i < N; i++, lv += dl)
        buf[2 * i] = buf[2 * i + 1] = lv * x[i];
}
