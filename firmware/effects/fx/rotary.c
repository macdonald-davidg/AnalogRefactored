/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Rotary speaker (MOD slot): horn and drum turning at their own speeds in front of two microphones each. Our own design after the physics of the cabinet.
 * the curve of its 12AU7 pair and two 6550 with 390k back to their grids, even on both sides (K_amp, worked out in rotary.py), then 7.8 uF and 3.2 mH
 * for the horn, 5.2 mH and 12.5 uF for the bass speaker: 12 dB an octave at 1007 and 624 Hz into 16 ohms -> each rotor: the mouth's distance to the microphone changes the delay (Doppler), its angle the loudness and the brightness.
 * One wall reflection per rotor, half a turn away. Rotors speed up and slow down with their own inertia: the horn in about a second, the drum in several.
 * Speeds and run-up times of the cabinet it follows: horn 44 / 402 turns a minute, up in 1.8 s, down in 2.4 s; drum 42 / 372, 7 s and 5.5 s. The drum only changes the
 * loudness, and only from 200 Hz on (C. Henricksen, 1981): below, its waves are longer than the scoop. */
#include "../sdk/fx.h"
#include "rotary.h"
enum { P_SPEED, P_MIX, P_DRIVE, P_BAL, P_SLOW, P_FAST, P_INERT, P_DIST, P_WIDTH, P_DEPTH, P_TONE, P_LEVEL, NK };
#define DL 1024
static struct { float hz[2], lp[2], hp[2], y[2][4], room[2], par[8], up[12], dn[12]; } ST;
static struct { float hn[DL], dr[DL], v[2 * N], a[N]; } B;
static struct { uint32_t w, ph[2]; bq_t lo, hi; int clean; } S;
static const float hb[10] = { 0.0248394507f, 0.0948048085f, 0.198003097f, 0.319422563f, 0.445310385f, 0.565936357f, 0.676369701f, 0.775922618f, 0.867153707f, 0.95508803f };

static void targets(const float *p, float *hz)
{
    int sp = (int)(clampf(p[P_SPEED], 0.0f, 2.0f) + 0.5f);
    float s = clampf(p[P_SLOW], 25.0f, 300.0f) * 0.01f, f = clampf(p[P_FAST], 25.0f, 200.0f) * 0.01f;
    hz[0] = sp == 0 ? 0.733f * s : sp == 1 ? 6.7f * f : 0.0f;
    hz[1] = sp == 0 ? 0.7f * s : sp == 1 ? 6.2f * f : 0.0f;
}
static void knobs(const float *p, float *q)
{
    q[0] = k01(p[P_MIX]), q[1] = dsp_exp2(k01(p[P_DRIVE]) * 5.0f), q[2] = k01(p[P_BAL]), q[3] = clampf(p[P_DIST], 10.0f, 150.0f) * 0.01f;
    q[4] = k01(p[P_WIDTH]), q[5] = clampf(p[P_DEPTH], 0.0f, 150.0f) * 0.01f, q[6] = hz_pole(2000.0f * dsp_exp2(2.4f * k01(p[P_TONE]))), q[7] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
}
static void wipe(void)
{
    zero((float *)(void *)&ST.lp, (offsetof(__typeof__(ST), par) - offsetof(__typeof__(ST), lp)) / 4);
    zero(ST.up, 24);
    zero(B.hn, 2 * DL);
    S.clean = 1;
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    S.w = 0, S.ph[0] = 0, S.ph[1] = 0x20000000u;
    wipe();
    targets(params, ST.hz);
    knobs(params, ST.par);
    bq_low(&S.lo, 624.3f, 0.7845f, FS), bq_high(&S.hi, 1007.4f, 0.79f, FS);
}

/* one rotor, both microphones; radius and distance in metres */
static void rotor(const float *restrict line, int r, const float *restrict q0, const float *restrict q1, float radius, float bright, float dark, float gain0, float gain1, float *restrict out)
{
    float *restrict z = ST.y[r];
    uint32_t ph0 = S.ph[r], dph = turns(ST.hz[r] * (1.0f / N), N / FS);
    for (int m = 0; m < 2; m++) {
        float wide = 0.05f + 0.45f * q0[4];                         /* angle between the microphones, up to half a turn */
        uint32_t off = (uint32_t)(wide * 0.5f * 4294967296.0f) * (m ? 1u : 0xffffffffu), ph = ph0;
        float d[2], g[2], b[2], l[2];
        for (int e = 0; e < 2; e++) {                               /* start and end of the block */
            const float *q = e ? q1 : q0;
            float c = wave(ph + off + 0x40000000u), dist = q[3], rr = radius * q[5];
            float far = fsqrt(dist * dist + rr * rr - 2.0f * dist * rr * c + 1e-6f);
            d[e] = 8.0f + (far - dist + rr) * (FS / 343.0f);
            float a = 0.5f + 0.5f * c, near = dist / (far + 0.05f), dep = clampf(q[5], 0.0f, 1.0f);
            g[e] = (e ? gain1 : gain0) * (1.0f + dep * (near * (0.35f + 0.65f * a) - 1.0f));      /* 0.35: what still arrives from behind */
            b[e] = dark + (bright - dark) * (1.0f - dep * (1.0f - a));
            l[e] = 8.0f + (2.0f * (1.0f + dist) - rr * wave(ph + off - 0x40000000u)) * (FS / 343.0f);
            ph = ph0 + dph * N;
        }
        float D = d[0], G = g[0], K = b[0], R = l[0], dd = (d[1] - d[0]) * (1.0f / N), dg = (g[1] - g[0]) * (1.0f / N), dk = (b[1] - b[0]) * (1.0f / N), dr = (l[1] - l[0]) * (1.0f / N), y0 = z[2 * m], y1 = z[2 * m + 1], lo = ST.room[m], G0 = r ? 0.62f * gain0 : 0.0f, dG = 0.62f * (gain1 - gain0) * (1.0f / N), gw = 0.12f * gain0, dw = 0.12f * (gain1 - gain0) * (1.0f / N);
        static float X[N], R_[N];
        taps(line, DL - 1, S.w + 1, D, dd, X, N);
        taps(line, DL - 1, S.w + 1, R, dr, R_, N);
        for (int i = 0; i < N; i++) {
            float x = X[i], w = R_[i];
            y0 = MA(K, x - y0, y0);
            y1 = MA(0.25f, w - y1, y1);
            if (r) {                                                /* the lowest notes pass the drum evenly */
                lo = MA(0.0281f, y0 - lo, lo);
                out[2 * i + m] += MA(G, y0 - lo, MA(G0, lo, gw * y1));
            } else
                out[2 * i + m] += MA(G, y0, gw * y1);
            G += dg, K += dk, G0 += dG, gw += dw;
        }
        z[2 * m] = y0, z[2 * m + 1] = y1;
        if (r)
            ST.room[m] = lo;
    }
    S.ph[r] = ph0 + dph * N;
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
    S.clean = 0;
    if (!sane((const float *)(const void *)&ST, sizeof(ST) / 4, 1e5f)) {
        ctl(params, 0);
        S.clean = 0;
    }
    float want[2], q0[8], q1[8], in = 1.0f / clampf(params[P_INERT], 10.0f, 300.0f) * 100.0f;
    targets(params, want);
    const float tau[2][2] = { { 0.6f, 0.8f }, { 2.33f, 1.83f } };    /* seconds, faster / slower; horn, drum: a third of the whole way's time */
    for (int r = 0; r < 2; r++)
        ST.hz[r] += (want[r] - ST.hz[r]) * clampf(in * (N / FS) / tau[r][want[r] < ST.hz[r]], 0.0f, 1.0f);
    knobs(params, q1);
    for (int i = 0; i < 8; i++) {
        q0[i] = ST.par[i];
        ST.par[i] = q1[i] = MA(0.2f, q1[i] - q0[i], q0[i]);
    }
    float *restrict v = B.v, *restrict a = B.a;
    for (int i = 0; i < N; i++)
        v[i] = 0.5f * (clampf(buf[2 * i], -8.0f, 8.0f) + clampf(buf[2 * i + 1], -8.0f, 8.0f));
    up2(ST.up, hb, 5, v, N);
    float dr = q0[1], ddr = (q1[1] - q0[1]) * (0.5f / N);
    const float s = frsqrt(q0[1]), ds = (frsqrt(q1[1]) - s) * (0.5f / N), unit = 1.0f / (12.0f * K_amp[1]);
    for (int i = 0; i < 2 * N; i++) {                               /* 1.5 V between the tubes' grids for a signal of 1 at Drive 0: our choice */
        float x = 12.0f * v[i] * dr, y = x < 0.0f ? -x : x, f;
        y = y > 47.99f ? 47.99f : y;
        int k = (int)y;
        f = MA(y - (float)k, K_amp[k + 1] - K_amp[k], K_amp[k]) * MA((float)i, ds, s) * unit;
        v[i] = x < 0.0f ? -f : f;
        dr += ddr;
    }
    down2(ST.dn, hb, 5, v, N);
    for (int i = 0; i < N; i++)
        a[i] = v[i];
    bq_block(&S.lo, ST.lp, v, N), bq_block(&S.hi, ST.hp, a, N);
    for (int i = 0; i < N; i++)
        B.dr[(S.w + (uint32_t)i) & (DL - 1)] = v[i], B.hn[(S.w + (uint32_t)i) & (DL - 1)] = a[i];
    static float o[2 * N];
    zero(o, 2 * N);
    float bal = q1[2];
    rotor(B.hn, 0, q0, q1, 0.19f, q1[6], 0.35f * q1[6], 1.6f * q0[2], 1.6f * bal, o);
    rotor(B.dr, 1, q0, q1, 0.03f, 0.35f, 0.16f, 2.0f * (1.0f - q0[2]), 2.0f * (1.0f - bal), o);
    S.w += N;
    float mx = q0[0], dm = (q1[0] - q0[0]) * (1.0f / N), lv = q0[7], dl = (q1[7] - q0[7]) * (1.0f / N);
    for (int i = 0; i < N; i++) {
        float wet = mx < 0.5f ? 2.0f * mx : 1.0f, dry = mx < 0.5f ? 1.0f : 2.0f - 2.0f * mx;
        buf[2 * i] = lv * MA(dry, buf[2 * i], wet * o[2 * i]);
        buf[2 * i + 1] = lv * MA(dry, buf[2 * i + 1], wet * o[2 * i + 1]);
        mx += dm, lv += dl;
    }
}
