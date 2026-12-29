/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Three effects for the bass guitar, our own design, by behaviour and not from a circuit.
 * -D PREAMP (PRE slot): a clean preamplifier with a middle one can tune. Model 0 Clear: only a soft ceiling. 1 Tube: bends one half of the wave more than the other. 2 Iron: a transformer; the lows
 *   reach its limit first and swell. Shape draws the usual curve at one stroke: lows up, low mids down, a little top. Saturation at twice the rate.
 * -D SPLIT (DST slot): the sound parted at Split (fourth order, adds up flat). The lows stay clean and are held level by a slow compressor; only the highs are driven, at four times the rate:
 *   0 Warm, 1 Hard, 2 Fuzz (a gate to its end), 3 Upper (the wave folded, an octave up on top).
 * -D HOLD (PRE slot): a compressor that hears the lows more than the pick: level from the mean power, not from peaks. Punch lets the start of a note through. */
#include "../sdk/fx.h"
#include "half.h"
#if defined(PREAMP)
enum { P_DRIVE, P_BASS, P_MID, P_MIDHZ, P_TREBLE, P_SHAPE, P_MODEL, P_LOCUT, P_BLEND, P_LEVEL, NK };
enum { K_DRV, K_BL, K_LV, NS };
#elif defined(SPLIT)
enum { P_DRIVE, P_VOICE, P_SPLIT, P_LOWS, P_HIGHS, P_HOLD, P_TONE, P_BITE, P_BLEND, P_LEVEL, NK };
enum { K_DRV, K_LO, K_HI, K_BL, K_LV, NS };
#else
enum { P_COMP, P_RATIO, P_ATT, P_REL, P_PUNCH, P_HEAR, P_BLEND, P_LEVEL, NK };
enum { K_TH, K_MK, K_BL, K_LV, NS };
#endif
#define NZ 9
static struct { float z[NZ][2], u1[10], d1[10], u2[6], d2[6], k[NS], dc, lp, env, gr, g, pk, hold, x1; } ST;
static struct { float at[NK]; bq_t k[NZ]; int clean, kind, turn; } S;

static void aim(const float *p, float *q)
{
#if defined(PREAMP)
    q[K_DRV] = dsp_exp2(k01(p[P_DRIVE]) * 5.0f - 1.0f), q[K_BL] = k01(p[P_BLEND]);
#elif defined(SPLIT)
    q[K_DRV] = dsp_exp2(k01(p[P_DRIVE]) * 6.0f + 1.0f), q[K_LO] = 0.02f * clampf(p[P_LOWS], 0.0f, 100.0f), q[K_HI] = 0.02f * clampf(p[P_HIGHS], 0.0f, 100.0f), q[K_BL] = k01(p[P_BLEND]);
#else
    float c = k01(p[P_COMP]), s = 1.0f - 1.0f / clampf(p[P_RATIO], 1.0f, 20.0f);
    q[K_TH] = -8.0f - 32.0f * c, q[K_MK] = db2lin(0.62f * s * 0.5f * 32.0f * c), q[K_BL] = k01(p[P_BLEND]);
#endif
    q[K_LV] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
}
static __attribute__((unused)) void glide(const float *p, int all)                          /* the filters follow their knobs, a share of the way in each block */
{
#if defined(PREAMP) || defined(SPLIT)
    static const float lo[NK] = {
#if defined(PREAMP)
        0.0f, 0.0f, 0.0f, 150.0f, 0.0f, 0.0f, 0.0f, 20.0f, 0.0f, 0.0f }, hi[NK] = { 100.0f, 100.0f, 100.0f, 2000.0f, 100.0f, 100.0f, 2.0f, 150.0f, 100.0f, 100.0f };
#else
        0.0f, 0.0f, 80.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f }, hi[NK] = { 100.0f, 3.0f, 800.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f, 100.0f };
#endif
    int moved = all;
    for (int i = 0; i < NK; i++) {
        float to = clampf(p[i], lo[i], hi[i]), d = to - S.at[i], e = d < 0.0f ? -d : d;
        if (all || d != 0.0f)
            moved = 1, S.at[i] = all || e < 0.0005f * hi[i] ? to : MA(0.12f, d, S.at[i]);
    }
    if (!moved)
        return;
    const float *a = S.at;
#if defined(PREAMP)
    float sh = 0.01f * a[P_SHAPE];
    bq_high(&S.k[0], a[P_LOCUT], 0.70710678f, FS);
    bq_peak(&S.k[1], 48.0f, 0.55f, 0.3f * (a[P_BASS] - 50.0f), FS);
    bq_peak(&S.k[2], a[P_MIDHZ], 0.8f, 0.3f * (a[P_MID] - 50.0f), FS);
    bq_peak(&S.k[3], 7000.0f, 0.45f, 0.32f * (a[P_TREBLE] - 50.0f), FS);
    bq_peak(&S.k[4], 420.0f, 0.5f, -13.0f * sh, FS);
    bq_peak(&S.k[5], 70.0f, 0.7f, 5.0f * sh, FS);
#else
    float f = a[P_SPLIT];
    bq_low(&S.k[0], f, 0.70710678f, FS), bq_high(&S.k[1], f, 0.70710678f, FS);
    bq_low(&S.k[2], 900.0f * dsp_exp2(0.036f * a[P_TONE]), 0.70710678f, FS);
    bq_peak(&S.k[3], 1400.0f, 0.7f, 0.15f * (a[P_BITE] - 50.0f), FS);          /* before the drive up, behind it half of that */
    bq_peak(&S.k[4], 1400.0f, 0.7f, 0.08f * (a[P_BITE] - 50.0f), FS);
#endif
#else
    (void)p, (void)all;
#endif
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    zero((float *)(void *)&ST, sizeof(ST) / 4);
    aim(params, ST.k);
    ST.g = 1.0f;
#if defined(PREAMP)
    S.kind = (int)(clampf(params[P_MODEL], 0.0f, 2.0f) + 0.5f);
    glide(params, 1);
#elif defined(SPLIT)
    S.kind = (int)(clampf(params[P_VOICE], 0.0f, 3.0f) + 0.5f);
    glide(params, 1);
#endif
    S.turn = 0, S.clean = 1;
}
INL float bend(float v) { return v / fsqrt(MA(v, v, 1.0f)); }          /* soft, never beyond 1 */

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
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e5f)) {
        ctl(params, 0);
        S.clean = 0;
    }
    float q[NS], o[NS], d[NS], x[N], y[N];
    aim(params, q);
    for (int i = 0; i < NS; i++)
        o[i] = ST.k[i], ST.k[i] = MA(0.15f, q[i] - o[i], o[i]), d[i] = (ST.k[i] - o[i]) * (1.0f / N);
    for (int i = 0; i < N; i++)
        x[i] = clampf(buf[2 * i], -8.0f, 8.0f);
#if defined(PREAMP) || defined(SPLIT)
#ifdef PREAMP
    const int want = (int)(clampf(params[P_MODEL], 0.0f, 2.0f) + 0.5f);
#else
    const int want = (int)(clampf(params[P_VOICE], 0.0f, 3.0f) + 0.5f);
#endif
    float m0 = 1.0f, m1 = 1.0f;                                     /* another model: out in one block, in with the next */
    if (S.turn)
        S.kind = want, S.turn = 0, m0 = 0.0f;
    else if (want != S.kind)
        S.turn = 1, m1 = 0.0f;
    const int kind = S.kind;
    glide(params, 0);
    m1 = (m1 - m0) * (1.0f / N);
#endif
#if defined(PREAMP)
    float u[2 * N], dr = o[K_DRV], dd = 0.5f * d[K_DRV], lp = ST.lp;
    if (S.at[P_LOCUT] > 20.5f)
        bq_block(&S.k[0], ST.z[0], x, N);
    for (int i = 0; i < N; i++)
        y[i] = x[i];
    for (int i = 0; i < N; i++)
        u[i] = y[i];
    up2(ST.u1, hb_a, HB_A, u, N);
    const float hold = 1.0f - 0.0089f;                              /* 125 Hz at twice the rate */
    for (int i = 0; i < 2 * N; i++) {
        float v = u[i], g = dr;
        if (kind == 0)
            v = 1.8f * bend(v * g * 0.5555556f) / g;
        else if (kind == 1) {
            float w = v * g * 1.3f + 0.35f;                         /* off its middle: even harmonics */
            v = (bend(w) - 0.330350f) * 0.9f / (g * 0.65f + 0.2f);
        } else {
            lp = MA(1.0f - hold, v - lp, lp);
            float w = v - lp, l = lp * g * 1.7f;                    /* a core fills with the time a half wave lasts: the lows bend first */
            v = bend(l) * (0.75f / (g * 0.8f + 0.2f)) * 1.3f + 1.8f * bend(w * g * 0.4f) / g;
        }
        u[i] = v, dr += dd;
    }
    ST.lp = lp;
    down2(ST.d1, hb_a, HB_A, u, N);
    for (int i = 0; i < N; i++)
        x[i] = u[i];
    bq_two(&S.k[1], ST.z[1], &S.k[2], ST.z[2], x, N), bq_two(&S.k[3], ST.z[3], &S.k[4], ST.z[4], x, N), bq_block(&S.k[5], ST.z[5], x, N);
    for (int i = 0; i < N; i++) {
        ST.dc = MA(0.0009f, x[i] - ST.dc, ST.dc);
        float v = (x[i] - ST.dc) * m0;
        v = o[K_LV] * MA(o[K_BL], v - y[i], y[i]);
        buf[2 * i] = buf[2 * i + 1] = v;
        m0 += m1, o[K_BL] += d[K_BL], o[K_LV] += d[K_LV];
    }
#elif defined(SPLIT)
    float u[4 * N], w[N], dr = o[K_DRV], dd = 0.25f * d[K_DRV];
    for (int i = 0; i < N; i++)
        y[i] = w[i] = x[i];
    bq_two(&S.k[0], ST.z[0], &S.k[0], ST.z[1], y, N);               /* lows */
    bq_two(&S.k[1], ST.z[2], &S.k[1], ST.z[3], w, N);               /* highs */
    for (int i = 0; i < N; i++)
        x[i] = y[i] + w[i];                                         /* the untouched sound for Blend, turned in phase as the two halves are: else it would fall into a hole at Split */
    bq_block(&S.k[3], ST.z[4], w, N);
    for (int i = 0; i < N; i++)
        u[i] = w[i];
    up2(ST.u1, hb_a, HB_A, u, N), up2(ST.u2, hb_b, HB_B, u, 2 * N);
    float x1 = ST.x1;
    for (int i = 0; i < 4 * N; i++) {
        float v = u[i] * dr;
        if (kind == 0)
            v = (bend(v * 0.7f + 0.3f) - 0.287348f) * 0.75f;
        else if (kind == 1)
            v = 0.8f * ftanh(v * 1.2f);
        else if (kind == 2) {
            float a = v < 0.0f ? -v : v;
            a = a > 0.06f ? a - 0.06f : 0.0f;                       /* the end of a note breaks up and stops */
            a = a / (a + 0.18f), v = v < 0.0f ? -0.78f * a : 0.7f * a;
        } else {
            float a = v < 0.0f ? -v : v;                            /* rectified, its mean taken off: twice the pitch */
            x1 = MA(0.0015f, a - x1, x1);
            v = 0.8f * ftanh(MA(1.6f, a - x1, 0.5f * v));
        }
        u[i] = v, dr += dd;
    }
    ST.x1 = x1;
    down2(ST.d2, hb_b, HB_B, u, 2 * N), down2(ST.d1, hb_a, HB_A, u, N);
    bq_two(&S.k[4], ST.z[5], &S.k[2], ST.z[6], u, N), bq_block(&S.k[2], ST.z[7], u, N);
    /* the lows, held level: mean power over 40 ms, up to 12 dB back */
    const float hl = k01(params[P_HOLD]), at = sec_pole(0.012f, 16.0f / FS), rl = sec_pole(0.25f, 16.0f / FS), av = sec_pole(0.04f, 16.0f / FS), mk = db2lin(7.0f * hl);
    float gr = ST.gr, env = ST.env, g = ST.g;
    for (int s = 0; s < N; s += 16) {
        float p = 0.0f;
        for (int i = s; i < s + 16; i++)
            p = MA(y[i], y[i], p);
        env = MA(av, 0.0625f * p - env, env);
        float over = MA(0.5f, lin2db(env + 1e-9f), MA(18.0f, hl, 10.0f)), t = over > 0.0f ? 0.8f * hl * over : 0.0f;
        gr = MA(t > gr ? at : rl, t - gr, gr);
        float to = db2lin(-gr) * mk, dg = (to - g) * 0.0625f;
        for (int i = s; i < s + 16; i++) {
            float dry = x[i], v = MA(o[K_LO] * g, y[i], o[K_HI] * m0 * (u[i] - (ST.dc = MA(0.002f, u[i] - ST.dc, ST.dc))) * 0.26f);
            v = o[K_LV] * MA(o[K_BL], v - dry, dry);
            buf[2 * i] = buf[2 * i + 1] = v;
            g += dg, m0 += m1;
            for (int k = K_LO; k < NS; k++)
                o[k] += d[k];
        }
        g = to;
    }
    ST.gr = gr, ST.env = env, ST.g = g;
#else
    const float hear = 0.45f + 0.5f * (1.0f - k01(params[P_HEAR])), at = sec_pole(clampf(params[P_ATT], 1.0f, 200.0f) * 1e-3f, 16.0f / FS), rl = sec_pole(clampf(params[P_REL], 50.0f, 2000.0f) * 1e-3f, 16.0f / FS);
    const float av = sec_pole(0.02f, 16.0f / FS), s_ = 1.0f - 1.0f / clampf(params[P_RATIO], 1.0f, 20.0f), punch = 9.0f * k01(params[P_PUNCH]), cl = hz_pole(250.0f), fq = sec_pole(0.02f, 16.0f / FS), fs_ = sec_pole(0.12f, 16.0f / FS);
    float env = ST.env, gr = ST.gr, g = ST.g, lp = ST.lp, a1 = ST.pk, a2 = ST.hold, th = o[K_TH];
    for (int s = 0; s < N; s += 16) {
        float p = 0.0f;
        for (int i = s; i < s + 16; i++) {
            lp = MA(cl, x[i] - lp, lp);
            float v = MA(hear, x[i] - lp, lp);                      /* what lies above 250 Hz counts less */
            p = MA(v, v, p);
        }
        p *= 0.0625f, env = MA(av, p - env, env);
        float l = 0.5f * lin2db(env + 1e-9f) + 3.0f, over = l - th, t = over <= -5.0f ? 0.0f : over >= 5.0f ? s_ * over : s_ * (over + 5.0f) * (over + 5.0f) * 0.05f;
        gr = MA(t > gr ? at : rl, t - gr, gr);
        a1 = MA(p > a1 ? 0.7f : fq, p - a1, a1), a2 = MA(fs_, p - a2, a2);          /* a new note: the quick level stands above the slow one */
        float k = a1 > 2.0f * a2 && a1 > 1e-6f ? 1.0f - 2.0f * a2 / a1 : 0.0f, give = punch * k;
        give = give > gr ? gr : give;
        float to = db2lin(give - gr), dg = (to - g) * 0.0625f;
        for (int i = s; i < s + 16; i++) {
            float v = x[i] * g * o[K_MK];
            v = 1.5f * bend(v * 0.6666667f);
            buf[2 * i] = buf[2 * i + 1] = o[K_LV] * MA(o[K_BL], v - x[i], x[i]);
            g += dg;
            for (int j = K_MK; j < NS; j++)
                o[j] += d[j];
        }
        g = to, th += 16.0f * d[K_TH];
    }
    ST.env = env, ST.gr = gr, ST.g = g, ST.lp = lp, ST.pk = a1, ST.hold = a2;
    (void)y;
#endif
}
