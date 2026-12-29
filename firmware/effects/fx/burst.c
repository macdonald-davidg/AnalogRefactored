/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Reverbs that are not rooms (RVB slot), our own design. The sound is spread by four all-passes a side and read back at 40 scattered places (random signs, both sides
 * different) whose loudness follows a curve, not a decay:
 *   Mode 0 gated: even, then cut off, as the drum reverbs of the 1980s; 1 reverse: grows and stops; 2 bloom: grows, and the end is fed back through a slow wander into
 *   the start, so that chords swell into a long cloud.
 * Time is the length of the curve, Shape bends it, Repeat feeds the end back (bloom always does a little). */
#include "../sdk/fx.h"
enum { P_MIX, P_MODE, P_TIME, P_SHAPE, P_FEED, P_PRE, P_DENS, P_MOD, P_LOCUT, P_HICUT, P_WIDTH, P_TRAIL, NK };
#define TL 65536
#define AL 1024
#define NT 40
static SLOW struct { two_t line[2][TL / 2]; } BIG;                 /* in half precision (fx.h): eighty places are read from the slow memory for every block */
static struct { float ap[2][5][AL + 72]; } QUICK;                   /* in the chip's own memory; + 72: see verb.c */
#define LONGN (sizeof(BIG) / 4)
#define BIGN (LONGN + sizeof(QUICK) / 4)
static struct { float cut[2], hc[4], fb[2], lp[2], wet, dry, feed, wid, rep, df, at; } ST;
static struct { float key[4]; uint32_t w, ph, clean; int off, fade; float len; } S;
static struct { float g[2][NT]; uint32_t d[2][NT]; } C;
static struct { float x[2][N], o[2][N]; } W;

static void wipe(uint32_t some)
{
    uint32_t k = BIGN - S.clean < some ? BIGN - S.clean : some;
    if (S.clean < LONGN) {
        uint32_t m = LONGN - S.clean < k ? LONGN - S.clean : k;
        zero((float *)(void *)&BIG + S.clean, m);
        S.clean += m, k -= m;
    }
    zero((float *)(void *)&QUICK + (S.clean - LONGN), k);
    S.clean += k;
}
static void design(const float *p)
{
    int mo = (int)(clampf(p[P_MODE], 0.0f, 2.0f) + 0.5f);
    float len = clampf(p[P_TIME], 60.0f, 1200.0f) * (FS * 0.001f), pre = clampf(p[P_PRE], 0.0f, 200.0f) * (FS * 0.001f), sh = k01(p[P_SHAPE]);
    uint32_t seed = 11;
    for (int c = 0; c < 2; c++) {
        float e = 0.0f;
        for (int k = 0; k < NT; k++) {                              /* one place in each fortieth of the time, anywhere inside it */
            float u = ((float)k + 0.5f + 0.48f * noise(&seed)) * (1.0f / NT), g;
            if (mo == 0)
                g = dsp_exp2(-3.0f * sh * u);
            else
                g = dsp_exp2((1.0f + 4.0f * sh) * flog2(u + 0.01f));
            if (mo == 2)
                g *= u > 0.8f ? (1.0f - u) * 5.0f : 1.0f;           /* no hard end */
            e += g * g;
            C.g[c][k] = noise(&seed) < 0.0f ? -g : g;
            C.d[c][k] = ((uint32_t)(pre + u * len) + 2) & ~1u;
        }
        e = 1.0f / fsqrt(e + 1e-9f);
        for (int k = 0; k < NT; k++)
            C.g[c][k] *= e;
    }
    S.len = clampf(pre + (mo == 2 ? 0.75f : 1.0f) * len, 200.0f, TL - 200.0f);
    for (int i = 0; i < 4; i++)
        S.key[i] = p[P_MODE + i];
    S.key[3] = p[P_PRE];
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    S.w = 0, S.ph = 0, S.clean = 0, S.off = 0, S.fade = 0;
    wipe(BIGN);
    design(params);
    ST.at = S.len;
    float m = k01(params[P_MIX]);
    ST.dry = m < 0.5f ? 1.0f : 2.0f - 2.0f * m, ST.wet = m < 0.5f ? 2.0f * m : 1.0f, ST.wid = k01(params[P_WIDTH]);
    ST.df = 0.7f * k01(params[P_DENS]);
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    int on = *enable != 0;
    if (n != N)
        return;
    if (!on && params[P_TRAIL] < 0.5f) {
        if (!S.off)
            zero((float *)(void *)&ST, offsetof(__typeof__(ST), wet) / 4), S.off = 1, S.clean = 0;
        wipe(6000);
        ST.feed = 0.0f;
        return;
    }
    if (S.off)
        wipe(BIGN), S.off = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e6f))
        ctl(params, 0);
    float e0 = 1.0f, e1 = 1.0f;                                     /* a new curve: out, change, in */
    int moved = dsp_bits(params[P_MODE]) != dsp_bits(S.key[0]) || dsp_bits(params[P_TIME]) != dsp_bits(S.key[1]) || dsp_bits(params[P_SHAPE]) != dsp_bits(S.key[2]) || dsp_bits(params[P_PRE]) != dsp_bits(S.key[3]);
    if (S.fade == 1)
        design(params), S.fade = 0, e0 = 0.0f, ST.at = S.len;
    else if (moved)
        e1 = 0.0f, S.fade = 1;
    int mo = (int)(clampf(S.key[0], 0.0f, 2.0f) + 0.5f);
    float feed = ST.feed, dfe = ((on ? 1.0f : 0.0f) - feed) * (0.25f / N), rep = ST.rep, dr = (0.92f * k01(params[P_FEED]) + (mo == 2 ? 0.07f : 0.0f) - rep) * (0.25f / N), df = ST.df, ddf = (0.7f * k01(params[P_DENS]) - df) * (0.1f / N);
    uint32_t w = S.w;
    static const int an[2][5] = { { 113, 241, 401, 617, 883 }, { 131, 223, 433, 587, 919 } };
    S.ph += turns(0.37f, N / FS);
    float at = S.len + 40.0f * k01(params[P_MOD]) * wave(S.ph), a0 = ST.at, da = clampf((at - a0) * (0.1f / N), -0.02f, 0.02f);
    for (int c = 0; c < 2; c++) {
        float f = feed, r = rep, lp = ST.lp[c], hp = ST.fb[c], a = a0;
        float *restrict x = W.x[c];
        const two_t *restrict l = BIG.line[c ^ 1];                  /* the end of one side starts the other again */
        static float t[128];
        for (uint32_t j = (w - (uint32_t)a - 8u) & ~1u, e = j + N + 16; j != e; j += 2)
            two_get(&l[(j & (TL - 1)) >> 1], &t[j & 127], &t[(j & 127) + 1]);
        taps(t, 127, w, a, da, x, N);
        for (int i = 0; i < N; i++) {
            float v = x[i];
            lp = MA(0.45f, v - lp, lp), hp = MA(0.012f, lp - hp, hp);
            x[i] = MA(f, clampf(buf[2 * i + c], -8.0f, 8.0f), r * 3.0f * ftanh((lp - hp) * 0.33333333f));
            f += dfe, r += dr;
        }
        ST.lp[c] = lp, ST.fb[c] = hp;
        for (int k = 0; k < 5; k++) {
            float *q = QUICK.ap[c][k], h = df;
            uint32_t j = w & (AL - 1), p = (j - (uint32_t)an[c][k]) & (AL - 1);
            for (int i = 0; i < N;) {                               /* in pieces without a turn of the ring in them */
                uint32_t z = AL - (j > p ? j : p), m = (uint32_t)(N - i) < z ? (uint32_t)(N - i) : z, t = m;
                const float *restrict a_ = q + p;
                float *restrict b = q + j, *restrict y = x + i;
                for (; t >= 4; t -= 4, a_ += 4, b += 4, y += 4) {   /* four side by side; Density glides in steps of four samples */
                    float o0 = a_[0], o1 = a_[1], o2 = a_[2], o3 = a_[3], v0 = MA(h, o0, y[0]), v1 = MA(h, o1, y[1]), v2 = MA(h, o2, y[2]), v3 = MA(h, o3, y[3]);
                    b[0] = v0, b[1] = v1, b[2] = v2, b[3] = v3;
                    y[0] = MA(-h, v0, o0), y[1] = MA(-h, v1, o1), y[2] = MA(-h, v2, o2), y[3] = MA(-h, v3, o3);
                    h += 4.0f * ddf;
                }
                for (; t; t--) {
                    float o = *a_++, v = MA(h, o, *y);
                    *b++ = v, *y++ = MA(-h, v, o);
                    h += ddf;
                }
                i += (int)m, j = (j + m) & (AL - 1), p = (p + m) & (AL - 1);
            }
        }
        uint32_t base = w & (TL - 1);
        for (uint32_t i = 0; i < N; i += 2)
            two_put(&BIG.line[c][(base + i) >> 1], x[i], x[i + 1]);
    }
    ST.at = MA(da, N, a0), ST.feed = MA(dfe, N, feed), ST.rep = MA(dr, N, rep), ST.df = MA(ddf, N, df);
    for (int c = 0; c < 2; c++) {
        float *restrict y = W.o[c];
        for (int i = 0; i < N; i++)
            y[i] = 0.0f;
        for (int k = 0; k < NT; k += 4) {                           /* four places at a time: y is fetched and stored once for all */
            static two_t over[4][N / 2];
            const two_t *q[4];
            for (int t = 0; t < 4; t++) {
                const two_t *l = BIG.line[t == 3 ? c ^ 1 : c];
                uint32_t j = ((w - C.d[c][k + t]) & (TL - 1)) >> 1;
                q[t] = l + j;
                if (j > (TL - N) / 2) {                             /* over the end of the line */
                    for (uint32_t i = 0; i < N / 2; i++)
                        over[t][i].u = l[(j + i) & (TL / 2 - 1)].u;
                    q[t] = over[t];
                }
            }
            const two_t *restrict a = q[0], *restrict b = q[1], *restrict d = q[2], *restrict e = q[3];
            const float *g = C.g[c] + k, g0 = g[0], g1 = g[1], g2 = g[2], g3 = g[3];
            for (int i = 0; i < N; i += 2) {
                float a0, a1, b0, b1, d0, d1, f0, f1, y0 = y[i], y1 = y[i + 1];
                two_get(a++, &a0, &a1), two_get(b++, &b0, &b1), two_get(d++, &d0, &d1), two_get(e++, &f0, &f1);
                y0 = MA(g0, a0, y0), y1 = MA(g0, a1, y1), y0 = MA(g1, b0, y0), y1 = MA(g1, b1, y1);
                y0 = MA(g2, d0, y0), y1 = MA(g2, d1, y1), y0 = MA(g3, f0, y0), y1 = MA(g3, f1, y1);
                y[i] = y0, y[i + 1] = y1;
            }
        }
    }
    float m = k01(params[P_MIX]), wet = ST.wet, dwet = ((m < 0.5f ? 2.0f * m : 1.0f) - wet) * (0.25f / N), dry = ST.dry, dd = ((!on || m < 0.5f ? 1.0f : 2.0f - 2.0f * m) - dry) * (0.25f / N), wid = ST.wid, dw = (k01(params[P_WIDTH]) - wid) * (0.25f / N);
    float lo = hz_pole(clampf(params[P_LOCUT], 20.0f, 1000.0f)), hi = hz_pole(clampf(params[P_HICUT], 1000.0f, 16000.0f)), c0 = ST.cut[0], c1 = ST.cut[1], h0 = ST.hc[0], h1 = ST.hc[1], h2 = ST.hc[2], h3 = ST.hc[3], de = (e1 - e0) * (1.0f / N);
    for (int i = 0; i < N; i++) {
        float L = W.o[0][i] * e0, R = W.o[1][i] * e0;
        c0 = MA(lo, L - c0, c0), c1 = MA(lo, R - c1, c1);
        h0 = MA(hi, L - c0 - h0, h0), h1 = MA(hi, R - c1 - h1, h1);
        h2 = MA(hi, h0 - h2, h2), h3 = MA(hi, h1 - h3, h3);
        float mid = 0.5f * (h2 + h3), s = 0.5f * (h2 - h3) * wid;
        buf[2 * i] = MA(dry, buf[2 * i], wet * (mid + s));
        buf[2 * i + 1] = MA(dry, buf[2 * i + 1], wet * (mid - s));
        wid += dw, wet += dwet, dry += dd, e0 += de;
    }
    ST.cut[0] = c0, ST.cut[1] = c1, ST.hc[0] = h0, ST.hc[1] = h1, ST.hc[2] = h2, ST.hc[3] = h3, ST.wet = wet, ST.dry = dry, ST.wid = wid;
    S.w = w + N;
}
