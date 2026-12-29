/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Three-band studio compressor of the PRE slot, in stereo with one gain for both sides. Our own code, from published behaviour, not from a circuit: three bands with fourth-order crossovers that add up flat;
 * made for bass, where the low string must not pull the pick down. */
#include "../sdk/fx.h"
enum { P_LOW, P_MID, P_HIGH, P_X1, P_X2, P_RATIO, P_ATT, P_REL, P_LLOW, P_LMID, P_LHIGH, P_BLEND, P_LEVEL, NK };
static struct { float gr, slow, vslow, sc[2], dc[2], par[8], z[2][10][2], g[3], pk[3], f1, f2, y[2]; } ST;
static struct { int clean; bq_t k[6]; float f1, f2; } S;

static void aim(const float *p, float *q)
{
    for (int i = 0; i < 8; i++)
        q[i] = 0.0f;
    float s = 1.0f - 1.0f / clampf(p[P_RATIO], 1.0f, 20.0f), lv = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
    static const uint8_t amt[3] = { P_LOW, P_MID, P_HIGH }, lvl[3] = { P_LLOW, P_LMID, P_LHIGH };
    q[0] = k01(p[P_BLEND]);
    for (int b = 0; b < 3; b++) {
        float a = k01(p[amt[b]]);
        q[1 + b] = -6.0f - 38.0f * a;                               /* threshold; more of it is made up again, to 70 % */
        q[4 + b] = lv * db2lin(0.3f * (clampf(p[lvl[b]], 0.0f, 100.0f) - 50.0f) + 0.7f * s * 0.5f * 38.0f * a * k01(p[P_BLEND]));
    }
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.par);
    S.clean = 1, S.f1 = S.f2 = 0.0f;
#ifdef MULTI
    ST.g[0] = ST.g[1] = ST.g[2] = 1.0f;
#endif
}
INL float bend(float over, float knee) { return over <= -knee ? 0.0f : over >= knee ? over : (over + knee) * (over + knee) / (4.0f * knee); }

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
    float q[8], o[8], d[8];
    aim(params, q);
    for (int i = 0; i < 8; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    float f1 = clampf(params[P_X1], 60.0f, 600.0f), f2 = clampf(params[P_X2], 700.0f, 6000.0f);
    if (f1 != S.f1 || f2 != S.f2) {
        ST.f1 = ST.f1 == 0.0f ? f1 : MA(0.1f, f1 - ST.f1, ST.f1), ST.f2 = ST.f2 == 0.0f ? f2 : MA(0.1f, f2 - ST.f2, ST.f2);
        if (f1 - ST.f1 < 0.5f && ST.f1 - f1 < 0.5f && f2 - ST.f2 < 2.0f && ST.f2 - f2 < 2.0f)
            ST.f1 = S.f1 = f1, ST.f2 = S.f2 = f2;
        bq_low(&S.k[0], ST.f1, 0.70710678f, FS), bq_high(&S.k[1], ST.f1, 0.70710678f, FS), bq_low(&S.k[2], ST.f2, 0.70710678f, FS), bq_high(&S.k[3], ST.f2, 0.70710678f, FS);
        /* the sum of a fourth-order pair is an all-pass: the low band gets the one of the upper crossover, so that the three add up flat */
        S.k[4].b0 = S.k[2].a2, S.k[4].b1 = S.k[2].a1, S.k[4].b2 = 1.0f, S.k[4].a1 = S.k[2].a1, S.k[4].a2 = S.k[2].a2;
    }
    float b[3][2][N];
    for (int s = 0; s < 2; s++) {
        float *restrict lo = b[0][s], *restrict md = b[1][s], *restrict hi = b[2][s];
        for (int i = 0; i < N; i++)
            lo[i] = md[i] = clampf(buf[2 * i + s], -8.0f, 8.0f);
        bq_block(&S.k[0], ST.z[s][0], lo, N), bq_block(&S.k[0], ST.z[s][1], lo, N), bq_block(&S.k[4], ST.z[s][2], lo, N);
        bq_block(&S.k[1], ST.z[s][3], md, N), bq_block(&S.k[1], ST.z[s][4], md, N);
        for (int i = 0; i < N; i++)
            hi[i] = md[i];
        bq_block(&S.k[2], ST.z[s][5], md, N), bq_block(&S.k[2], ST.z[s][6], md, N);
        bq_block(&S.k[3], ST.z[s][7], hi, N), bq_block(&S.k[3], ST.z[s][8], hi, N);
        for (int i = 0; i < N; i++)
            buf[2 * i + s] = 0.0f;
    }
    static const float pace[3] = { 2.0f, 1.0f, 0.5f };              /* the lows take their time */
    float sl = 1.0f - 1.0f / clampf(params[P_RATIO], 1.0f, 20.0f), at0 = clampf(params[P_ATT], 0.2f, 100.0f) * 1e-3f, rl0 = clampf(params[P_REL], 20.0f, 2000.0f) * 1e-3f;
    for (int k = 0; k < 3; k++) {
        float at = sec_pole(at0 * pace[k], 8.0f / FS), rl = sec_pole(rl0 * pace[k], 8.0f / FS), hold = sec_pole(k == 0 ? 0.03f : 0.012f, 8.0f / FS), g = ST.g[k], gr = lin2db(1.0f / (g + 1e-6f)), pk = ST.pk[k], th = o[1 + k], lv = o[4 + k], mx = o[0];
        const float *restrict u = b[k][0], *restrict v = b[k][1];
        for (int i = 0; i < N; i += 8) {
            float top = 0.0f;
            for (int j = i; j < i + 8; j++) {
                float a = u[j] < 0.0f ? -u[j] : u[j], c = v[j] < 0.0f ? -v[j] : v[j];
                a = a > c ? a : c, top = a > top ? a : top;
            }
            pk = top > pk ? top : MA(hold, top - pk, pk);
            float t = sl * bend(lin2db(pk) - th, 4.0f);
            gr = MA(t > gr ? at : rl, t - gr, gr);
            float g1 = db2lin(-gr), dg = (g1 - g) * 0.125f;
            for (int j = i; j < i + 8; j++) {
                g += dg;
                float w = lv * MA(mx, g - 1.0f, 1.0f);
                buf[2 * j] = MA(w, u[j], buf[2 * j]), buf[2 * j + 1] = MA(w, v[j], buf[2 * j + 1]);
                lv += d[4 + k], mx += d[0];
            }
            g = g1, th += 8.0f * d[1 + k];
        }
        ST.g[k] = g, ST.pk[k] = pk;
    }
}
