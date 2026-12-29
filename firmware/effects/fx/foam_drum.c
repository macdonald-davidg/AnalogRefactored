/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/*Our own design.
 * The speaker stands still and a drum of foam throws the sound round: one source of Doppler shift, loudness and brightness for the whole range the speaker gives, no horn. The original
 * takes only the middle: below and above its crossover the guitar amp goes on playing; Amp is that part. the same 199 Hz), five to eight seconds from standstill to full speed. The other figures are typical ones. */
#include "../sdk/fx.h"
enum { P_SPEED, P_SLOW, P_FAST, P_INERT, P_DEPTH, P_THROB, P_AMP, P_DRIVE, P_DIST, P_WIDTH, P_TONE, P_LEVEL, NK };
#define DL 1024
static struct { float hz, z[4][2], y[2], w[2], par[8], up[12], dn[12], lp, hp; } ST;
static struct { float l[DL], v[2 * N]; } B;
static struct { uint32_t w, ph; int clean; bq_t k[4]; float tone; } S;
static const float hb[10] = { 0.0248394507f, 0.0948048085f, 0.198003097f, 0.319422563f, 0.445310385f, 0.565936357f, 0.676369701f, 0.775922618f, 0.867153707f, 0.95508803f };

static float speed(const float *p)
{
    int s = (int)(clampf(p[P_SPEED], 0.0f, 2.0f) + 0.5f);           /* 0 slow, 1 fast, 2 stopped */
    return s == 0 ? 0.7f * clampf(p[P_SLOW], 25.0f, 300.0f) * 0.01f : s == 1 ? 6.2f * clampf(p[P_FAST], 25.0f, 200.0f) * 0.01f : 0.0f;
}
static void aim(const float *p, float *q)
{
    q[0] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f), q[1] = k01(p[P_AMP]), q[2] = db2lin(0.24f * clampf(p[P_DRIVE], 0.0f, 100.0f)), q[3] = clampf(p[P_DEPTH], 0.0f, 200.0f) * 0.01f;
    q[4] = k01(p[P_THROB]), q[5] = clampf(p[P_DIST], 10.0f, 150.0f) * 0.01f, q[6] = k01(p[P_WIDTH]), q[7] = 1.0f / (0.3f + 0.7f * q[2]);
}
static void wipe(void)
{
    float h = ST.hz;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    zero(B.l, DL);
    ST.hz = h, S.clean = 1;
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    S.w = 0, S.ph = 0, S.tone = 0.0f;
    ST.hz = speed(params);
    wipe();
    aim(params, ST.par);
    zero((float *)(void *)S.k, sizeof(S.k) / 4);
    float a = 1.0f / (1.0f + 2.0f * FS * 800e-6f);
    S.k[0].b0 = 1.0f - a, S.k[0].b1 = a - 1.0f, S.k[0].a1 = 2.0f * a - 1.0f;        /* 4 ohms, 200 uF */
    const float g = 0.1427f, q = 0.1f, m = 1.0f / (1.0f + g / q + g * g);          /* a wide hole about 2 kHz: 4 (1 + s s L C) over the same plus s L */
    S.k[2].b0 = S.k[2].b2 = (1.0f + g * g) * m, S.k[2].b1 = S.k[2].a1 = 2.0f * (g * g - 1.0f) * m, S.k[2].a2 = (1.0f - g / q + g * g) * m;
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            wipe();
        return;
    }
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e5f)) {
        ST.hz = 0.0f;
        ctl(params, 0);
    }
    if (S.clean)
        aim(params, ST.par);
    S.clean = 0;
    float q[8], o[8], d[8], hz0 = ST.hz, want = speed(params), in = 100.0f / clampf(params[P_INERT], 10.0f, 300.0f);
    ST.hz += (want - hz0) * clampf(in * (N / FS) / (want > hz0 ? 2.2f : 2.0f), 0.0f, 1.0f);
    aim(params, q);
    for (int i = 0; i < 8; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    float tn = clampf(params[P_TONE], 0.0f, 100.0f);
    if (tn != S.tone || S.tone == 0.0f) {
        S.tone = S.tone == 0.0f || (tn - S.tone < 0.5f && S.tone - tn < 0.5f) ? tn : MA(0.1f, tn - S.tone, S.tone);
        bq_low(&S.k[1], 2600.0f * dsp_exp2(0.014f * S.tone), 0.8f, FS);
    }
    float *restrict v = B.v, a[N];
    for (int i = 0; i < N; i++)
        v[i] = a[i] = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f));
    up2(ST.up, hb, 5, v, N);
    float g = o[2], m = o[7];
    for (int i = 0; i < 2 * N; i++)
        v[i] = (ftanh(v[i] * g + 0.1f) - 0.0996680f) * m * 1.01f, g += 0.5f * d[2], m += 0.5f * d[7];
    down2(ST.dn, hb, 5, v, N);
    bq_block(&S.k[0], ST.z[0], v, N), bq_block(&S.k[1], ST.z[1], v, N);
    for (int i = 0; i < N; i++)
        B.l[(S.w + (uint32_t)i) & (DL - 1)] = v[i];
    bq_block(&S.k[2], ST.z[2], a, N);
    uint32_t ph0 = S.ph, ph1 = ph0 + turns(ST.hz, N / FS);
    S.ph = ph1;
    for (int s = 0; s < 2; s++) {
        uint32_t off = (uint32_t)((0.03f + 0.22f * o[6]) * 4294967296.0f) * (s ? 1u : 0xffffffffu);
        float D[2], G[2], K[2];
        for (int e = 0; e < 2; e++) {
            const float *p = e ? ST.par : o;
            float c = wave((e ? ph1 : ph0) + off + 0x40000000u), r = 0.13f * p[3], far = fsqrt(p[5] * p[5] + r * r - 2.0f * p[5] * r * c + 1e-6f), front = 0.5f + 0.5f * c;
            D[e] = 8.0f + (far - p[5] + 0.26f) * (FS / 343.0f), G[e] = 1.0f - p[4] * 0.8f * (1.0f - front), K[e] = 0.62f - 0.42f * p[4] * (1.0f - front);
        }
        float *restrict y = v, x = D[0], gg = G[0], k = K[0], z = ST.y[s], lv = o[0], am = o[1], dgg = (G[1] - G[0]) * (1.0f / N), dk = (K[1] - K[0]) * (1.0f / N);
        taps(B.l, DL - 1, S.w, clampf(x, 4.0f, DL - 80.0f), (clampf(D[1], 4.0f, DL - 80.0f) - clampf(x, 4.0f, DL - 80.0f)) * (1.0f / N), y, N);
        for (int i = 0; i < N; i++) {
            z = MA(k, y[i] - z, z);
            buf[2 * i + s] = lv * MA(1.5f * gg, z, am * a[i]);
            gg += dgg, k += dk, lv += d[0], am += d[1];
        }
        ST.y[s] = z;
    }
    S.w += N;
}
