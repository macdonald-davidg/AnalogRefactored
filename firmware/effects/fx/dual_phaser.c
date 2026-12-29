/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Three more phasers (MOD slot). The stages and the exactly solved loop are those of phases.c. Our own code.
 * -D BIPH: two six-stage optical phasors, one behind the other or side by side, with two sweep generators; the second may follow the first or run
 *          against it. 6n8 and photocells with 220k beside them (lamp.h); feedback over 470n (106 Hz), the pot, 6k2 / 4k7 / 3n3, twice taken; dry and wet add through equal resistors.
 * -D ENVP: a phaser that the picking moves, up or down; a slow wave can be added. Listens to the clean guitar.
 * -D P45. The JFETs'
 *          own curve, which growls a little when driven, is left out; Phase has it. */
#include "../sdk/fx.h"
#include "lamp.h"
#if defined BIPH
enum { P_RATE, P_DEPTH, P_FEED, P_RATEB, P_DEPTHB, P_FEEDB, P_ROUTE, P_LINK, P_SHAPE, P_CENTER, P_MIX, P_LEVEL, P_SYNC, NK };
#define NP 4                                                        /* A left, A right, B left, B right */
#elif defined ENVP
enum { P_SENS, P_RANGE, P_ATT, P_REL, P_CENTER, P_STAGES, P_FEED, P_DEPTH, P_RATE, P_STEREO, P_MIX, P_LEVEL, NK };
#define NP 2
#else
enum { P_RATE, P_DEPTH, P_CAP, P_MIX, P_STEREO, P_LEVEL, P_SYNC, NK };
#define NP 2
#endif
#define MAXS 8
typedef struct { float x1[MAXS], y1[MAXS], fh, fl; } chain_t;
static struct { chain_t c[NP]; float oc[NP], k[8], env, on; } ST;
static struct { uint32_t ph[2]; int clean; } S;

static void aim(const float *p, float *q)
{
    float m = k01(p[P_MIX]);
    q[0] = m < 0.5f ? 0.5f : 1.0f - m, q[1] = m;
    q[2] = 0.028f * clampf(p[P_LEVEL], 0.0f, 100.0f);
    q[3] = q[4] = q[5] = q[6] = q[7] = 0.0f;
#if defined BIPH
    float a = k01(p[P_FEED]), b = k01(p[P_FEEDB]);
    q[3] = dual_feed(a, 6.2f), q[4] = dual_feed(b, 6.2f), q[5] = p[P_ROUTE] >= 0.5f ? 1.0f : 0.0f;
    q[2] *= 1.3f * (1.0f - 0.35f * a * a) * (1.0f - 0.35f * b * b);
#elif defined ENVP
    float f = clampf(p[P_FEED], -100.0f, 100.0f) * 0.01f;
    q[3] = 0.9f * f, q[2] *= 1.0f - 0.45f * f * f;
#endif
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    S.ph[0] = S.ph[1] = 0, S.clean = 1;
    aim(params, ST.k);
}

/* one row of stages with its loop: o = the mix of dry and wet. a, b: log2 of the corner at the start and end of the block */
static __attribute__((noinline)) void row(chain_t *restrict c, const int stages, float a, float b, float fb, float dfb, float dry, float ddry, float wet, float dwet, const float *restrict in, float *restrict o)
{
    float s, co;
    dsp_sincos(DSP_PI * clampf(dsp_exp2(a), 20.0f, 14000.0f) / FS, &s, &co);
    float t = s / co, p = (1.0f - t) / (1.0f + t);
    dsp_sincos(DSP_PI * clampf(dsp_exp2(b), 20.0f, 14000.0f) / FS, &s, &co);
    t = s / co;
    float dp = ((1.0f - t) / (1.0f + t) - p) * (1.0f / N), fh = c->fh, fl = c->fl;
#if defined BIPH
    const float hc = 0.015f, lc = 0.9f;
#else
    const float hc = 0.004f, lc = 0.9f;
#endif
    float *restrict x1 = c->x1, *restrict y1 = c->y1;
    for (int i = 0; i < N; i++) {
        float A = 1.0f, B = 0.0f, x = in[i], u, v;
        for (int j = 0; j < stages; j++) {
            float r = p * y1[j] - x1[j];
            B = MA(p, B, r), A *= p;
        }
        float gl = fb * lc * (1.0f - hc), re = fb * ((1.0f - lc) * fl - lc * (1.0f - hc) * fh);
        u = (x + gl * B + re) / (1.0f - gl * A);
        u = 3.0f * ftanh(u * 0.33333333f), v = u;
        for (int j = 0; j < stages; j++) {
            float y = MA(p, v, p * y1[j] - x1[j]);
            x1[j] = v, y1[j] = y, v = y;
        }
        float hv = (1.0f - hc) * (v - fh);
        fh = MA(hc, v - fh, fh), fl = MA(lc, hv - fl, fl);
#if defined BIPH
        o[i] = MA(dry, x, wet * hv);
#else
        o[i] = MA(dry, x, wet * v);
#endif
        p += dp, fb += dfb, dry += ddry, wet += dwet;
    }
    c->fh = fh, c->fl = fl;
}
INL float triangle(uint32_t ph) { float x = (float)(int32_t)ph * 4.6566e-10f; return 2.0f * (x < 0.0f ? -x : x) - 1.0f; }

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    (void)key, (void)beat;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            ctl(params, beat);
        return;
    }
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f))
        ctl(params, beat);
    int start = S.clean;
    S.clean = 0;
    float q[8], o[8], d[8], in[2][N], y[2][N], goal[NP];
    aim(params, q);
    for (int i = 0; i < 8; i++)
        o[i] = ST.k[i], ST.k[i] = MA(0.2f, q[i] - o[i], o[i]), d[i] = (ST.k[i] - o[i]) * (1.0f / N);
    for (int i = 0; i < N; i++)
        in[0][i] = clampf(buf[2 * i], -8.0f, 8.0f), in[1][i] = clampf(buf[2 * i + 1], -8.0f, 8.0f);
#if defined BIPH
    int sync = params[P_SYNC] >= 0.5f, link = (int)(clampf(params[P_LINK], 0.0f, 2.0f) + 0.5f);
    S.ph[0] += turns(rate_hz(params[P_RATE], sync, *beat, 0.03f, 25.0f), N / FS), S.ph[1] += turns(clampf(params[P_RATEB], 0.03f, 25.0f), N / FS);
    float sh = params[P_SHAPE] >= 0.5f ? 1.0f : 0.0f, mid = 0.275f + 0.0055f * (clampf(params[P_CENTER], 0.0f, 100.0f) - 50.0f);
    for (int g = 0; g < 2; g++) {
        uint32_t ph = g && !link ? S.ph[1] : S.ph[0];
        float w = wave(ph);
        w = sh > 0.0f && !(g && !link) ? (w > 0.0f ? 1.0f : -1.0f) : w;         /* the first generator has the square wave, as in the original */
        w = g && link == 2 ? -w : w;
        goal[2 * g] = goal[2 * g + 1] = dual_lamp(mid + 0.275f * w * k01(params[g ? P_DEPTHB : P_DEPTH]));
    }
#elif defined ENVP
    float pk = 0.0f;
    for (int i = 0; i < 2 * N; i++) {
        float a = clampf(key[i], -8.0f, 8.0f);
        a = a < 0.0f ? -a : a, pk = a > pk ? a : pk;
    }
    ST.env += sec_pole((pk > ST.env ? clampf(params[P_ATT], 1.0f, 500.0f) : clampf(params[P_REL], 10.0f, 3000.0f)) * 0.001f, N / FS) * (pk - ST.env);
    float e = ST.env * db2lin(0.48f * clampf(params[P_SENS], 0.0f, 100.0f) - 6.0f);
    e = 1.35f * e / (0.6f + e), e = e > 1.0f ? 1.0f : e;
    S.ph[0] += turns(clampf(params[P_RATE], 0.03f, 12.0f), N / FS);
    for (int c = 0; c < 2; c++)
        goal[c] = 6.6f + 0.045f * clampf(params[P_CENTER], 0.0f, 100.0f) + 0.045f * clampf(params[P_RANGE], -100.0f, 100.0f) * e + 1.5f * k01(params[P_DEPTH]) * triangle(S.ph[0] + (c ? turns(0.4999f * k01(params[P_STEREO]), 1.0f) : 0u));
#else
    S.ph[0] += turns(rate_hz(params[P_RATE], params[P_SYNC] >= 0.5f, *beat, 0.03f, 12.0f), N / FS);
    float low = 169.3f * 100.0f / clampf(params[P_CAP], 25.0f, 400.0f), dep = k01(params[P_DEPTH]);     /* JFET shut: 20k against 47n. The oscillator reaches the gate through 3.3M over 1M: half a volt; */
    for (int c = 0; c < 2; c++) {
        float w = 0.5f + 0.5f * triangle(S.ph[0] + (c ? turns(0.4999f * k01(params[P_STEREO]), 1.0f) : 0u));
        goal[c] = flog2(low * (1.0f + 21.8f * MA(dep, w - 0.35f, 0.35f)))          /* the JFET's conductance follows its gate evenly */;
    }
#endif
    float was[NP];
    for (int k = 0; k < NP; k++) {
        float a = start ? goal[k] : ST.oc[k];
#if defined BIPH
        float r = goal[k] > a ? 0.16f : 0.06f;                      /* photocells: quick to light, slow to dark */
#else
        float r = 0.5f;
#endif
        was[k] = a, ST.oc[k] = MA(r, goal[k] - a, a);
    }
#if defined BIPH
    float t[N], z[2][N];
    for (int s = 0; s < 2; s++) {                                   /* side by side: A left, B right; in a row: A, then B, on both sides */
        row(&ST.c[s], 6, was[s], ST.oc[s], o[3], d[3], o[0], d[0], o[1], d[1], in[s], y[s]);
        float r = o[5];
        for (int i = 0; i < N; i++)
            t[i] = MA(r, in[s][i] - y[s][i], y[s][i]), r += d[5];
        row(&ST.c[2 + s], 6, was[2 + s], ST.oc[2 + s], o[4], d[4], o[0], d[0], o[1], d[1], t, z[s]);
    }
    for (int i = 0; i < N; i++) {
        float r = o[5];
        /* 0.5 + 0.5 of a phasor passes 1; two in a row as well */
        buf[2 * i] = o[2] * MA(r, y[0][i] - z[0][i], z[0][i]), buf[2 * i + 1] = o[2] * z[1][i];
        o[2] += d[2], o[5] += d[5];
    }
#else
#if defined ENVP
    int st = 2 * (int)(clampf(params[P_STAGES], 2.0f, 8.0f) * 0.5f + 0.5f);
#else
    const int st = 2;
#endif
    for (int s = 0; s < 2; s++)
        row(&ST.c[s], st, was[s], ST.oc[s], o[3], d[3], o[0], d[0], o[1], d[1], in[s], y[s]);
    for (int i = 0; i < N; i++)
        buf[2 * i] = o[2] * y[0][i], buf[2 * i + 1] = o[2] * y[1][i], o[2] += d[2];
#endif
}
