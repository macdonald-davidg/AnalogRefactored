/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Endless sweeps (MOD slot): phaser, filter and flanger that seem to rise or fall for ever, after R. Shepard's endless scale (1964). Our own design.
 * Mode 0 phaser: eight notches, evenly spaced by the ear, all move the same way; each is born at one end without depth, is deepest in the middle and vanishes at the other.
 * Mode 1 filter: the same with peaks. Mode 2 flanger: three combs that shrink (or grow) and take over from each other. */
#include "../sdk/fx.h"
enum { P_RATE, P_DIR, P_MODE, P_DEPTH, P_WIDTH, P_FEED, P_STEREO, P_MIX, P_LEVEL, P_SYNC, NK };
#define NB 8
#define DL 2048
static struct { float z[2][NB][2], fb[2], par[4], g[2][NB][3], hp[2]; } ST;
static float line[2][DL];
static struct { uint32_t w, ph; int clean, mode, fresh; float mo; } S;

static void wipe(void)
{
    zero((float *)(void *)&ST, offsetof(__typeof__(ST), par) / 4);
    ST.hp[0] = ST.hp[1] = 0.0f;
    zero(&line[0][0], 2 * DL);
    S.clean = 1, S.fresh = 1;
}
static void aim(const float *p, float *q)
{
    float lv = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f), m = k01(p[P_MIX]);
    q[0] = lv * (1.0f - m), q[1] = lv * m, q[2] = 0.0f, q[3] = clampf(p[P_FEED], -100.0f, 100.0f) * 0.0085f;
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    S.w = 0, S.ph = 0, S.mode = (int)(clampf(params[P_MODE], 0.0f, 2.0f) + 0.5f), S.mo = 1.0f;
    zero(&ST.g[0][0][0], 2 * NB * 3);
    wipe();
    aim(params, ST.par);
}
/* place 0..1 on the way, by band and side */
INL float place(int k, int side, float st, int n) { uint32_t p = S.ph + (uint32_t)k * (0xffffffffu / (uint32_t)n) + (side ? (uint32_t)(st * (float)(0x40000000u / (uint32_t)n)) : 0u); return (float)(p >> 8) * 5.9604645e-8f; }
INL float hill(float x) { float s = x * (1.0f - x) * 4.0f; return s * s * (3.0f - 2.0f * s); }          /* 0 at both ends, 1 in the middle, no corners */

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
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e5f))
        ctl(params, beat);
    S.clean = 0;
    float q[4], o[4], d[4];
    aim(params, q);
    for (int i = 0; i < 4; i++)
        o[i] = ST.par[i], ST.par[i] = MA(0.15f, q[i] - o[i], o[i]), d[i] = (ST.par[i] - o[i]) * (1.0f / N);
    /* one turn of Rate: every notch has taken the place of the next */
    float hz = rate_hz(params[P_RATE], params[P_SYNC] >= 0.5f, *beat, 0.01f, 10.0f);
    uint32_t dph = turns(hz, N / FS);
    dph /= S.mode == 2 ? 3u : (uint32_t)NB;
    S.ph += params[P_DIR] >= 0.5f ? 0u - dph : dph;
    int mode = (int)(clampf(params[P_MODE], 0.0f, 2.0f) + 0.5f);
    float m0 = S.mo, m1 = mode != S.mode ? clampf(m0 - 0.2f, 0.0f, 1.0f) : clampf(m0 + 0.2f, 0.0f, 1.0f), dm = (m1 - m0) * (1.0f / N);          /* another mode: the effect goes out and in */
    S.mo = m1;
    float dep = k01(params[P_DEPTH]), st = k01(params[P_STEREO]), wd = k01(params[P_WIDTH]);
    static float x[2][N], y[2][N];
    for (int i = 0; i < N; i++)
        x[0][i] = clampf(buf[2 * i], -8.0f, 8.0f), x[1][i] = clampf(buf[2 * i + 1], -8.0f, 8.0f);
    for (int s = 0; s < 2; s++) {
        float fb = ST.fb[s], f0 = o[3];
        if (S.mode < 2) {
            /* every band a trapezoidal filter; coefficients in a straight line over the block */
            float g[NB][3], dg[NB][3], r = S.mode ? 0.07f + 0.5f * wd : 0.2f + 0.9f * wd, dry = S.mode ? 1.0f - 0.8f * dep : 0.0f, up = S.mode ? 1.0f : 1.0f + 0.55f * dep;
            for (int k = 0; k < NB; k++) {
                float at = place(k, s, st, NB), hz_ = 60.0f * dsp_exp2(7.6f * at), a, b, h = hill(at), t[3];
                dsp_sincos(DSP_PI * hz_ / FS, &a, &b);
                float gg = a / b;
                t[0] = gg, t[1] = r, t[2] = S.mode ? h * dep * 1.8f : -h * dep * 0.985f;          /* notch: takes the band away; peak: adds it, 15 dB */
                /* a band that starts again at the other end does so without depth: its old place is not blended */
                int jump = S.fresh || t[0] > 3.0f * ST.g[s][k][0] || ST.g[s][k][0] > 3.0f * t[0];
                for (int j = 0; j < 3; j++) {
                    g[k][j] = jump ? t[j] : ST.g[s][k][j];
                    dg[k][j] = (t[j] - g[k][j]) * (1.0f / 16.0f);
                    ST.g[s][k][j] = t[j];
                }
                if (jump)
                    ST.z[s][k][0] = ST.z[s][k][1] = 0.0f, g[k][2] = 0.0f, dg[k][2] = t[2] * (1.0f / 16.0f);
            }
            for (int i = 0; i < N; i += 4) {
                float a1[NB], a2[NB], m[NB];
                for (int k = 0; k < NB; k++) {
                    a1[k] = 1.0f / MA(g[k][0], g[k][0] + g[k][1], 1.0f), a2[k] = g[k][0] * a1[k], m[k] = g[k][2] * g[k][1];
                    for (int j = 0; j < 3; j++)
                        g[k][j] += dg[k][j];
                }
                for (int j = i; j < i + 4; j++) {
                    float v = MA(f0, fb, x[s][j]), u = v * dry;      /* the notches one behind the other, the peaks side by side */
                    f0 += d[3];
                    for (int k = 0; k < NB; k++) {
                        float *z = ST.z[s][k], v3 = v - z[1], v1 = MA(a1[k], z[0], a2[k] * v3), v2 = MA(a2[k], z[0], MA(g[k][0] * a2[k], v3, z[1]));
                        z[0] = 2.0f * v1 - z[0], z[1] = 2.0f * v2 - z[1];
                        if (S.mode)
                            u = MA(m[k], v1, u);
                        else
                            v = MA(m[k], v1, v);
                    }
                    v = S.mode ? u : v;
                    fb = v / fsqrt(1.0f + 0.02f * v * v);
                    y[s][j] = v * up;
                }
            }
        } else {
            float da[3], dd[3], ga[3], dga[3];
            for (int k = 0; k < 3; k++) {
                float at = place(k, s, st, 3), to = 20.0f + 330.0f * dsp_exp2(-4.5f * at) * 1.045f, h = hill(at) * dep;
                int jump = S.fresh || to > 3.0f * ST.g[s][k][0] || ST.g[s][k][0] > 3.0f * to;
                da[k] = jump ? to : ST.g[s][k][0], dd[k] = (to - da[k]) * (1.0f / N);
                ga[k] = jump ? 0.0f : ST.g[s][k][1], dga[k] = (h - ga[k]) * (1.0f / N);
                ST.g[s][k][0] = to, ST.g[s][k][1] = h;
            }
            for (int i = 0; i < N; i++) {
                float sum = 0.0f;
                line[s][(S.w + (uint32_t)i) & (DL - 1)] = MA(f0, fb, x[s][i]);
                f0 += d[3];
                for (int k = 0; k < 3; k++)
                    sum = MA(ga[k], tap(line[s], DL - 1, S.w + (uint32_t)i + 1, da[k]), sum), da[k] += dd[k], ga[k] += dga[k];
                fb = sum / fsqrt(1.0f + 0.02f * sum * sum);
                y[s][i] = 0.75f * (x[s][i] + sum);
            }
        }
        ST.fb[s] = fb;
    }
    S.w += N, S.fresh = 0;
    for (int i = 0; i < N; i++) {
        float w = o[1] * m0, dr = o[0] + o[1] * (1.0f - m0);
        buf[2 * i] = MA(dr, x[0][i], w * y[0][i]), buf[2 * i + 1] = MA(dr, x[1][i], w * y[1][i]);
        o[0] += d[0], o[1] += d[1], m0 += dm;
    }
    if (mode != S.mode && m1 <= 0.0f) {
        S.mode = mode;
        wipe();
        S.clean = 0;
    }
}
