/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Lo-fi (MOD slot): a sampler of the 1980s and a worn record in one. Converter with its own rate and word length, input drive, warble, crackle and hiss that follow
 * nothing but a knob, and the narrow band of a small speaker. Our own design. */
#include "../sdk/fx.h"
enum { P_MIX, P_RATE, P_BITS, P_DRIVE, P_IMAGE, P_WARBLE, P_NOISE, P_CRACK, P_LOCUT, P_HICUT, P_LEVEL, NK };
#define DL 2048
static SLOW float dl[DL];
static struct { float lo[2], hi[3], aa[4], held, was, ph, par[8], dep, nz, ck; } ST;
static struct { uint32_t w, s1, s2, a, b; int clean; } S;

static void aim(const float *p, float *q)
{
    float m = k01(p[P_MIX]), l = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
    q[0] = l * (m < 0.5f ? 1.0f : 2.0f - 2.0f * m), q[1] = l * (m < 0.5f ? 2.0f * m : 1.0f), q[2] = db2lin(0.3f * clampf(p[P_DRIVE], 0.0f, 100.0f)), q[3] = k01(p[P_IMAGE]);
    q[4] = 0.02f * k01(p[P_NOISE]) * k01(p[P_NOISE]), q[5] = 0.5f * k01(p[P_CRACK]);
    q[6] = hz_pole(clampf(p[P_LOCUT], 20.0f, 1000.0f)), q[7] = hz_pole(clampf(p[P_HICUT], 1000.0f, 16000.0f));
}
static void start(const float *p)
{
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    zero(dl, DL);
    aim(p, ST.par);
    ST.dep = k01(p[P_WARBLE]);
    S.w = S.a = S.b = 0, S.s1 = 1, S.s2 = 7, S.clean = 1;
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
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f)) {
        start(params);
        S.clean = 0;
    }
    float q[8], g[8], d[8];
    aim(params, q);
    for (int i = 0; i < 8; i++)
        g[i] = ST.par[i], ST.par[i] = MA(0.2f, q[i] - g[i], g[i]), d[i] = (ST.par[i] - g[i]) * (1.0f / N);
    float rate = clampf(params[P_RATE], 1000.0f, 44100.0f), step = rate / FS, bits = clampf(params[P_BITS], 2.0f, 16.0f), lv = dsp_exp2(bits - 1.0f), inv = 1.0f / lv, aa = rate > 40000.0f ? 1.0f : hz_pole(0.42f * rate);
    aa = aa > 1.0f ? 1.0f : aa;
    float comp = 1.0f / (1.0f + 0.35f * (ST.par[2] - 1.0f));
    S.a += turns(0.55f, N / FS), S.b += turns(6.3f, N / FS);
    float want = k01(params[P_WARBLE]), dep0 = ST.dep, dep1 = MA(0.05f, want - dep0, dep0);
    /* slow swing of a bent record, small fast flutter: up to 12 cents and 5 cents */
    float len = 700.0f + dep1 * (550.0f * wave(S.a) + 14.0f * wave(S.b)), l0 = ST.nz == 0.0f ? len : ST.nz, l1 = MA(0.2f, clampf(len - l0, -10.0f, 10.0f), l0), dlen = (l1 - l0) * (1.0f / N);
    ST.dep = dep1, ST.nz = l1;
    float ph = ST.ph, held = ST.held, was = ST.was, ck = ST.ck;
    for (int i = 0; i < N; i++) {
        float dry = clampf(buf[2 * i], -8.0f, 8.0f), x;
        uint32_t w = S.w + (uint32_t)i;
        dl[w & (DL - 1)] = dry;
        x = tap(dl, DL - 1, w, l0);
        l0 += dlen;
        float h = noise(&S.s1);
        x = MA(g[4], h, x);
        uint32_t r = S.s2 = S.s2 * 1664525u + 1013904223u;          /* now and then a click with its own height */
        if ((r >> 12) < 90u)
            ck = noise(&S.s1);
        x = MA(g[5] * 0.4f, ck, x);
        ck *= 0.72f;
        x = ftanh(x * g[2]);
        ST.aa[0] = MA(aa, x - ST.aa[0], ST.aa[0]), ST.aa[1] = MA(aa, ST.aa[0] - ST.aa[1], ST.aa[1]);
        ph += step;
        if (ph >= 1.0f) {
            ph -= 1.0f;
            was = held;
            float u = ST.aa[1] * lv, v = u + (u < 0.0f ? -0.5f : 0.5f);
            held = (float)(int32_t)v * inv;
        }
        float y = MA(ph, held - was, was);                          /* smooth between samples; Image: the bare steps with their mirrored highs */
        y = MA(g[3], held - y, y) * comp;
        ST.lo[0] = MA(g[6], y - ST.lo[0], ST.lo[0]), y -= ST.lo[0];
        ST.lo[1] = MA(g[6], y - ST.lo[1], ST.lo[1]), y -= ST.lo[1];
        ST.hi[0] = MA(g[7], y - ST.hi[0], ST.hi[0]), ST.hi[1] = MA(g[7], ST.hi[0] - ST.hi[1], ST.hi[1]);
        buf[2 * i] = buf[2 * i + 1] = MA(g[0], dry, g[1] * ST.hi[1]);
        for (int k = 0; k < 8; k++)
            g[k] += d[k];
    }
    S.w += N;
    ST.ph = ph, ST.held = held, ST.was = was, ST.ck = ck;
}
