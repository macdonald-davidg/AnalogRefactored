/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Phasers (MOD slot). Our own code.
 four stages around transconductance amplifiers, 30k in / 27k back / 6n8; each passes bass at 0.9, inverted; mix through 30k and 27k; Color feeds the last stage back
 *   over 3k3, 4k7, 27k and 100n to the input behind 100k. The loss of level with Color is made up (the reissue tried the same).
 * Phasor II: 6n8 against a photocell with 220k across it, six times; feedback over the pot, 8k2 / 4k7 / 3n3, twice taken; behind 470n (68 Hz). The amplifier in front turns the sound over and the output takes
 *   the difference: dry and wet add. Lamp and photocells: lamp.h.
 *   Its sweep from the oscillator of the drawing: 33u loaded and emptied evenly; three junctions and 100 ohms make a current of the voltage; two transistors turn it round at .62 mA and at .6 V over 16k
 *   with Color (.038 mA), 9.9k without (.061 mA); a quarter for each amplifier, 19.2 per volt, 1k under 27k and 27k: 3876 Hz a mA, so 235 (145 with Color) to 2400 Hz, even in octaves, slower at the top.
 * ten stages, 10n each: 1, 2, 9 and 10 stand still (20k, 796 Hz), 3 to 8 move (photocell beside 100k). The Intensity switch puts 15k from stage 9 back into stage 3 (our Feedback, 100 is the switch)
 *   and 3k9 beside the 6k2 at the lamps' transistors (Depth 40; Depth 100 is the switch the other way). Oscillator: 15u loaded over the Speed pot between a third and two thirds of the supply, so its wave
 *   bends; the lamps' current follows from two transistors in a row and 20 ohms: 0.5 to 3.3 mA. Photocells: 30k at 1 mA, 5k at 10 mA, 2.5 ms, 35 ms back (data sheet of the VTL5C3, one of the types the drawing names).
 *   Ours: where the trimmer stands (Center).
 * The loop around the stages is solved exactly in every sample, so the peaks stay where the parts put them. */
#include "../sdk/fx.h"
#include "lamp.h"
enum { P_RATE, P_DEPTH, P_FEED, P_MODEL, P_STAGES, P_CENTER, P_CAP, P_SHAPE, P_MIX, P_STEREO, P_LEVEL, P_SYNC, NK };
#define MAXS 12
enum { K_FB, K_DRY, K_WET, K_LV, K_FC, NS };
static struct { float x1[2][MAXS], y1[2][MAXS], fh[2], fl[2], hp[2], hx[2], lx[2], oc[2]; } ST;
static struct { float k[NS]; uint32_t ph; int clean, stages, mute, model; } S;

static void aim(const float *p, int model, float *q)
{
    float f = clampf(p[P_FEED], -100.0f, 100.0f) * 0.01f, m = k01(p[P_MIX]), d = m < 0.5f ? 1.0f : 2.0f - 2.0f * m, w = 2.0f * m;                                /* all wet: made as loud as the mix */
    q[K_LV] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f) * (1.0f - 0.45f * f * f);
    if (model == 0) {
        q[K_FB] = 0.91f * f;                                        /* gain round the loop where the stages pass all */
        q[K_DRY] = 0.5f * d, q[K_WET] = 0.5556f * w;
    } else if (model == 1) {
        q[K_FB] = f < 0.0f ? -dual_feed(-f, 8.2f) : dual_feed(f, 8.2f);
        q[K_DRY] = 0.5f * d, q[K_WET] = 0.5f * w;
    } else if (model == 3) {
        q[K_FB] = 0.66666667f * f;                                  /* 10k / 15k */
        q[K_DRY] = 0.5f * d, q[K_WET] = 0.5f * w;
    } else {
        q[K_FB] = 0.93f * f;
        q[K_DRY] = 0.5f * d, q[K_WET] = 0.5f * w;
    }
    q[K_LV] *= 1.4f;
    q[K_FC] = 0.0f;
}
static void wipe(void) { zero((float *)(void *)&ST, offsetof(__typeof__(ST), oc) / 4); S.clean = 1; }
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    S.ph = 0, S.mute = 0;
    S.model = (int)(clampf(params[P_MODEL], 0.0f, 3.0f) + 0.5f);
    S.stages = 0;
    aim(params, S.model, S.k);
    ST.oc[0] = ST.oc[1] = 0.0f;
    wipe();
}
void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    (void)key;
    if (n != N)
        return;
    if (!*enable) {
        if (!S.clean)
            wipe();
        return;
    }
    int start = S.clean;
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e4f)) {
        ctl(params, beat);
        start = 1, S.clean = 0;
    }
    int model = (int)(clampf(params[P_MODEL], 0.0f, 3.0f) + 0.5f), stages = model == 0 ? 4 : model == 1 ? 6 : model == 3 ? 10 : 2 * (int)(clampf(params[P_STAGES], 2.0f, 12.0f) * 0.5f + 0.5f);
    float q[NS], o[NS], st[NS], g0 = 1.0f, g1 = 1.0f;
    if (S.stages == 0 || start)
        S.stages = stages, S.model = model;
    if (stages != S.stages || model != S.model)                     /* out in one block, change, in again */
        S.mute = 2;
    if (S.mute == 2)
        g1 = 0.0f, S.mute = 1;
    else if (S.mute == 1) {
        S.stages = stages, S.model = model, S.mute = 0;
        wipe();
        S.clean = 0;
        g0 = 0.0f;
        aim(params, S.model, S.k);
    }
    stages = S.stages, model = S.model;
    aim(params, model, q);
    for (int i = 0; i < NS; i++)
        o[i] = S.k[i], S.k[i] = MA(0.25f, q[i] - o[i], o[i]), st[i] = (S.k[i] - o[i]) * (1.0f / N);

    static const float mid_[4] = { 830.0f, 620.0f, 700.0f, 700.0f }, span_[4] = { 2.45f, 2.4f, 2.6f, 0.0f };      /* Hz, octaves to each side */
    float hz = rate_hz(params[P_RATE], params[P_SYNC] >= 0.5f, *beat, 0.03f, 12.0f), sh = k01(params[P_SHAPE]), sp = span_[model] * k01(params[P_DEPTH]);
    float mid = flog2(mid_[model] * 100.0f / clampf(params[P_CAP], 25.0f, 400.0f)) + (clampf(params[P_CENTER], 0.0f, 100.0f) - 50.0f) * 0.04f, w1 = dsp_exp2(sp), w0 = 1.0f / w1;
    float capk = 100.0f / clampf(params[P_CAP], 25.0f, 400.0f), swing = k01(params[P_DEPTH]), still = 0.0f;
    if (model == 3) {
        float s, c;
        dsp_sincos(DSP_PI * clampf(795.8f * capk, 20.0f, 14000.0f) / FS, &s, &c);
        still = (c - s) / (c + s);
    }
    S.ph += turns(hz, N / FS);
    for (int c = 0; c < 2; c++) {
        uint32_t ph = S.ph + (c ? turns(k01(params[P_STEREO]) * 0.4999f, 1.0f) : 0u);
        float x = (float)(int32_t)ph * 4.6566e-10f, tri = 2.0f * (x < 0.0f ? -x : x) - 1.0f;
        /* Shape 0: even in octaves; 100: even in hertz, lingers at the top */
        float lin = flog2(w0 + (w1 - w0) * 0.5f * (tri + 1.0f)), oc = mid + sp * tri + sh * (lin - sp * tri), a = ST.oc[c], up = 0.6f, down = 0.6f;
        if (model == 0) {
            float fb = k01(params[P_FEED]), u = -0.0935f - 0.0197f * fb + (0.1184f + 0.0197f * fb) * swing * tri, l = u * 11.0f;       /* .0777 ln I + .1 I = u */
            for (int k = 0; k < 3; k++) {
                float i = dsp_exp2(1.44269504f * l);
                l -= (0.0777f * l + 0.1f * i - u) / (0.0777f + 0.1f * i);
            }
            oc = 11.9203f + 1.44269504f * l + flog2(capk) + (clampf(params[P_CENTER], 0.0f, 100.0f) - 50.0f) * 0.04f;
        }
        if (model == 1) {
            oc = dual_lamp(0.275f + 0.0055f * (clampf(params[P_CENTER], 0.0f, 100.0f) - 50.0f) + 0.275f * swing * wave(ph)) + flog2(capk);
            up = 0.16f, down = 0.06f;                               /* photocells: quick to light, slow to dark */
        }
        if (model == 3) {
            float e = 4.0f * (1.0f - dsp_exp2(-0.5f * (tri + 1.0f))) - 1.0f, u, l;             /* the capacitor's voltage, -1 .. 1; the way down is the same upside down */
            e = x < 0.0f ? -(4.0f * (1.0f - dsp_exp2(-0.5f * (1.0f - tri))) - 1.0f) : e;
            u = 0.0495f + 0.036f * (1.0f - swing) + 0.076f * swing * e + 0.004f * (clampf(params[P_CENTER], 0.0f, 100.0f) - 50.0f);
            l = u * 13.0f;                                          /* 2 VT ln I + 20 ohms I = u, V and mA */
            l = l > 1.2f ? 1.2f : l;
            for (int k = 0; k < 4; k++) {
                float i = dsp_exp2(1.44269504f * l);
                l -= (0.0517f * l + 0.02f * i - u) / (0.0517f + 0.02f * i);
            }
            oc = flog2(159.155f * 100.0f * capk * (0.01f + 0.0333333f * dsp_exp2(0.9f * 1.44269504f * l)));             /* 1 / (2 pi 10n (100k beside the cell)) */
            up = 0.44f, down = 0.12f;
        }
        if (start || !(a > 1.0f))
            a = oc;
        float b = a + (oc > a ? up : down) * (oc - a);
        ST.oc[c] = b;
        float f0 = clampf(dsp_exp2(a), 20.0f, 14000.0f), f1 = clampf(dsp_exp2(b), 20.0f, 14000.0f), s, co;
        dsp_sincos(DSP_PI * f0 / FS, &s, &co);
        float t0 = s / co, p0 = (1.0f - t0) / (1.0f + t0);
        dsp_sincos(DSP_PI * f1 / FS, &s, &co);
        float t1 = s / co, p1 = (1.0f - t1) / (1.0f + t1), p = p0, dp = (p1 - p0) * (1.0f / N);
        float fb = o[K_FB], dry = o[K_DRY], wet = o[K_WET], lv = o[K_LV] * g0, dlv = (S.k[K_LV] * g1 - lv) * (1.0f / N), fh = ST.fh[c], fl = ST.fl[c];
        const float er = model == 0 ? 0.05f : 0.0f;                 /* half the loss of a stage at the bass end */
        const float hc = model == 1 ? 0.0096f : 0.0025f, lc = model == 1 ? 0.9f : 1.0f;
        float *restrict x1 = ST.x1[c], *restrict y1 = ST.y1[c];
        if (model == 3) {
            const float z = still;
            float *restrict q1 = x1, *restrict q2 = y1;
            for (int i = 0; i < N; i++) {
                float in = clampf(buf[2 * i + c], -8.0f, 8.0f), v, y, A = 1.0f, B = 0.0f, u, tap9;
                fh = MA(0.00484f, in - fh, fh), v = in - fh;        /* 10n into 470k */
                in = v;
                y = MA(z, v + q2[0], -q1[0]), q1[0] = v, q2[0] = y, v = y;
                y = MA(z, v + q2[1], -q1[1]), q1[1] = v, q2[1] = y, v = y;
#pragma GCC unroll 6
                for (int j = 3; j < 9; j++) {                       /* stages 4 to 9 seen from stage 3's output: A u + B */
                    float k = j < 8 ? p : z;
                    B = MA(k, B + q2[j], -q1[j]), A *= k;
                }
                y = MA(p, v + q2[2], -q1[2]), q1[2] = v, q2[2] = y;
                u = MA(0.5f * fb, y + v, y);                        /* 15k at the inverting input: more gain for the stage, minus stage 9 */
                u = MA(-fb, B, u) / MA(fb, A, 1.0f);
                v = 2.2f * ftanh(u * 0.45454545f);
#pragma GCC unroll 6
                for (int j = 3; j < 9; j++)
                    y = MA(j < 8 ? p : z, v + q2[j], -q1[j]), q1[j] = v, q2[j] = y, v = y;
                tap9 = v;
                y = MA(z, tap9 + q2[9], -q1[9]), q1[9] = tap9, q2[9] = y;
                buf[2 * i + c] = lv * MA(dry, in, wet * y);
                p += dp, fb += st[K_FB], dry += st[K_DRY], wet += st[K_WET], lv += dlv;
            }
            ST.fh[c] = fh;
            continue;
        }
        for (int i = 0; i < N; i++) {
            float in = clampf(buf[2 * i + c], -8.0f, 8.0f), e = er * (1.0f - p), k = p + e, h = e - 1.0f, A = 1.0f, B = 0.0f, u, v;
#pragma GCC unroll 12
            for (int j = 0; j < stages; j++) {
                float r = MA(p, y1[j], h * x1[j]);
                B = MA(k, B, r);
                A *= k;
            }
            /* loop: coupling capacitor (its past in fh), pole of 3n3 (in fl); u = in + fb (lc ((1 - hc) y - fh) + rest) */
            float gl = fb * lc * (1.0f - hc), re = fb * ((1.0f - lc) * fl - lc * (1.0f - hc) * fh);
            u = (in + gl * B + re) / (1.0f - gl * A);
            u = 3.0f * ftanh(u * 0.33333333f);
            v = u;
            for (int j = 0; j < stages; j++) {
                float y = MA(k, v, MA(p, y1[j], h * x1[j]));
                x1[j] = v, y1[j] = y;
                v = y;
            }
            float hv = (1.0f - hc) * (v - fh);
            fh = MA(hc, v - fh, fh);
            fl = MA(lc, hv - fl, fl);
            buf[2 * i + c] = lv * MA(dry, model == 0 ? u : in, wet * (model == 1 ? hv : v));
            p += dp, fb += st[K_FB], dry += st[K_DRY], wet += st[K_WET], lv += dlv;
        }
        ST.fh[c] = fh, ST.fl[c] = fl;
    }
}
