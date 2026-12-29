/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Flangers and choruses (MOD slot): one to three bucket-brigade lines with their own sweeps, stereo. Our own code.
 * -D FLANGE: 5k6 over 470 + 4k7 | 47n in front of the line (treble up 21 dB), the networks behind it
 *   that take it back, Feedback into the op-amp's other input through 5.5n, the trimmer at the edge of whistling. The clock's capacitor charges evenly up to the sweep's voltage, so the delay is so many ms a
 *   volt and the sweep even in time, not in octaves; .6 ms a volt and .15 ms are OUR CHOICE inside its trimmer (.3 to 1.1). Full Range: a triangle of 1.2 to 6.2 V; the Filter Matrix stands at 1.04 V times
 *   1 to 7.7 by the same pot (our Manual, the other way round). Depth goes from the one to the other, ours.
 *   1 a wide flanger of our own design: treble up eight times from 800 Hz (200 and 25 us), a round limiter, the dry sound taken behind it, the line, both together, treble down again. Feedback goes back into
 *   the limiter through 5.2 kHz and over 40 Hz, up to .93 of what would howl; below zero line and loop are turned over. The clock runs evenly in hertz, 18 to 700 kHz for 512 stages: 14.2 to .37 ms, so the
 *   sweep rushes at the long end and hangs in the jet at the short one. At full Depth Manual does nothing.
 *   2 tape flanger through zero: the dry signal is delayed too, the sweep passes it; by behaviour.
 *   106: treble up 21 dB (R33 R34 C14), limiter with two diodes behind 27k (table MX_V), SAD1024 with its halves in series, filters of 12.7 and 7.9 kHz,
 *   treble down again; Regen over 100n, 15n and 120k into the limiter. Clock: Manual and the triangle (3.05 .. 12.8 V) meet at the Width pot; 1M, 22k, 10u and two transistors make a current of it,
 *   even in octaves and squeezed at the top by the last base; it empties 47p, two rounds a clock, 1024 stages: 0.53 to 16 ms. The 10u hold the sweep back (0.2 s), so fast speeds sway less, as there.
 *   Clock trimmer and the time to reload from two units measured at the line, 29 to 960 and 32 to 965 kHz (builders' reports): 6.4 uA through 470k, .33 us; that makes .53 to 16 ms.
 *   Ours: 10p of wiring, gain of the transistors 420 (their group: 420 to 800), level trimmer at 0.9 (it is set by ear).
 * -D CHORUS: 22k | 6n8 over 10k and 7.4 kHz in front of the MN3002, 1.4 kHz and 11 kHz behind it; the diagram's clock
 *   of 5 to 16 us makes 1.3 to 4.1 ms, a triangle for the chorus, a sine of 6.5 / 11 of it for the vibrato. Width: dry left and wet right, its two jacks.
 *   treble up and down again (33k, 6k8, 10n), filters of 5.2 and 5.7 kHz, wet through 27k beside dry through 22k. Clock: a CD4047 whose 100p run
 *   through 39k down to the sweep's voltage, so the delay is 1024 x 39k x 108p x ln((1.5 V+ - v) / (.5 V+ - v)): 5.5 to 8.4 ms at full Depth, 4.7 ms at none; Depth's pot and 10u hold fast sweeps back.
 *   3 Tri: three lines a third of a turn apart, two waves at once, by behaviour. */
#include "../sdk/fx.h"
#ifdef FLANGE
#include "sweep_net.h"
enum { P_RATE, P_DEPTH, P_FEED, P_MANUAL, P_MODEL, P_MIX, P_TONE, P_STEREO, P_LEVEL, P_SYNC, NK };
#define LINES 1
#define NMODEL 4.0f
#else
enum { P_RATE, P_DEPTH, P_MODEL, P_MIX, P_DELAY, P_TONE, P_DRIVE, P_WIDTH, P_LEVEL, P_SYNC, NK };
#define LINES 3
#define NMODEL 4.0f
#endif
#define DL 4096
enum { K_FB, K_DRY, K_WET, K_LV, K_X, NS };
static struct { float z[2][8], hp[2], fb[2][N], d[2][LINES], dz, pre; float net[2][10], sh[2], hc[2], col[2]; float mx[2][8]; } ST;
static float line[2][DL];
static struct { float k[NS], tone, u[2]; uint32_t w, ph, ph2; bq_t f, g[4]; int clean, model, mute, kind; } S;
#ifndef FLANGE
static struct { float x[N], y[N], t[N]; } W;
#endif

static void aim(const float *p, int model, float *q)
{
    float m = k01(p[P_MIX]);
    q[K_DRY] = m < 0.5f ? 1.0f : 2.0f - 2.0f * m, q[K_WET] = m < 0.5f ? 2.0f * m : 1.0f;
    q[K_LV] = 0.02f * clampf(p[P_LEVEL], 0.0f, 100.0f);
#ifdef FLANGE
    float f = clampf(p[P_FEED], -100.0f, 100.0f) * 0.01f;
    q[K_FB] = 0.93f * f;
    q[K_WET] *= model == 2 ? -1.0f : 1.0f;
    q[K_LV] *= 0.75f;
    q[K_X] = 1.0f;
#else
    q[K_FB] = k01(p[P_WIDTH]);                                      /* here: the width */
    if (model == 1)
        q[K_DRY] = 0.0f, q[K_WET] = 1.0f;
    q[K_WET] *= model == 3 ? 0.62f : model == 2 ? 0.8066f : 1.0f;                                       /* 22k / 27k, follower */
    q[K_LV] *= model == 1 ? 1.0f : 0.8f;
    q[K_X] = dsp_exp2(k01(p[P_DRIVE]) * 4.0f);
#endif
}
static void one(bq_t *k, float num, float den)                      /* (1 + num s) / (1 + den s), time constants */
{
    float a = 2.0f * FS * num, b = 2.0f * FS * den, n = 1.0f / (1.0f + b);
    k->b0 = (1.0f + a) * n, k->b1 = (1.0f - a) * n, k->b2 = 0.0f, k->a1 = (1.0f - b) * n, k->a2 = 0.0f;
}
#ifndef FLANGE
static void two(bq_t *k, float num, float d1, float d2)             /* the same over (1 + d1 s) (1 + d2 s) */
{
    float a = 2.0f * FS * num, b = 2.0f * FS * d1, c = 2.0f * FS * d2, n = 1.0f / ((1.0f + b) * (1.0f + c));
    k->b0 = (1.0f + a) * n, k->b1 = 2.0f * n, k->b2 = (1.0f - a) * n;
    k->a1 = ((1.0f - b) * (1.0f + c) + (1.0f + b) * (1.0f - c)) * n, k->a2 = (1.0f - b) * (1.0f - c) * n;
}
#endif
static void wipe(void)
{
    zero((float *)(void *)&ST, offsetof(__typeof__(ST), d) / 4);
    zero(&line[0][0], 2 * DL);
    ST.dz = ST.pre = 0.0f;
    zero(&ST.net[0][0], 26 + 16);
    S.clean = 1;
}
void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    S.w = S.ph = S.ph2 = 0, S.tone = -1.0f, S.mute = 0, S.kind = -1;
    S.model = (int)(clampf(params[P_MODEL], 0.0f, 3.0f) + 0.5f);
    aim(params, S.model, S.k);
    for (int c = 0; c < 2; c++)
        for (int l = 0; l < LINES; l++)
            ST.d[c][l] = 0.0f;
    wipe();
}
#ifdef FLANGE
#define MX_G 0.882f                                                /* 100p across 100k */
static const float MX_V[65] = {                                      /* the limiter's output over 16 J; J: currents times 100k. 27k and one diode either way beside 100k */
    0.000000f, 0.033066f, 0.065981f, 0.098595f, 0.130634f, 0.161656f, 0.191085f, 0.218394f, 0.243345f, 0.266052f, 0.286842f, 0.306087f, 0.324116f,
    0.341190f, 0.357509f, 0.373224f, 0.388449f, 0.403270f, 0.417755f, 0.431957f, 0.445917f, 0.459669f, 0.473240f, 0.486654f, 0.499928f, 0.513078f,
    0.526118f, 0.539059f, 0.551910f, 0.564681f, 0.577377f, 0.590006f, 0.602573f, 0.615084f, 0.627542f, 0.639951f, 0.652315f, 0.664637f, 0.676920f,
    0.689166f, 0.701378f, 0.713558f, 0.725707f, 0.737828f, 0.749922f, 0.761991f, 0.774035f, 0.786057f, 0.798057f, 0.810037f, 0.821997f, 0.833938f,
    0.845862f, 0.857768f, 0.869659f, 0.881534f, 0.893394f, 0.905240f, 0.917072f, 0.928891f, 0.940698f, 0.952492f, 0.964275f, 0.976046f, 0.987807f };
INL float knee(const float *restrict t, float end, float j)          /* a table of 64 steps, straight on behind its end */
{
    float a = 16.0f * (j < 0.0f ? -j : j), v;
    if (a < 64.0f) {
        int k = (int)a;
        v = MA(a - (float)k, t[k + 1] - t[k], t[k]);
    } else
        v = MA(end, a - 64.0f, t[64]);
    return j < 0.0f ? -v : v;
}
#define mx_lim(j) knee(MX_V, 0.0115148f, j)
/* the clock's transistors: u is ln of the last one's current in uA (its base voltage over VT), i the current through 1M in uA. -> what is left over for the 10u */
INL float mx_node(float u, float i)
{
    float d = LN2 * flog2(6.384f + 1.175f * (u - 1.854f));
    d = LN2 * flog2(6.384f + 1.175f * (u - d));                      /* the transistor wired as a diode, fed by the trimmer (4.4 V over 595k) and through 22k */
    return i - 1.175f * (u - d) - dsp_exp2(1.44269504f * u) * (1.0f / 420.0f);
}
#endif
INL float tri(uint32_t ph) { float x = (float)(int32_t)ph * 4.6566e-10f; return 2.0f * (x < 0.0f ? -x : x) - 1.0f; }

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
    int model = (int)(clampf(params[P_MODEL], 0.0f, NMODEL - 1) + 0.5f);
    float g0 = 1.0f, g1 = 1.0f, q[NS], o[NS], st[NS];
    if (start)
        S.model = model, S.mute = 0;
    if (model != S.model && S.mute == 0)
        g1 = 0.0f, S.mute = 1;
    else if (S.mute == 1) {
#ifdef FLANGE
        wipe(), S.clean = 0;
#endif
        S.model = model, S.mute = 0, start = 1;
        g0 = 0.0f;
        aim(params, model, S.k);
    }
    model = S.model;
    aim(params, model, q);
    for (int i = 0; i < NS; i++)
        o[i] = S.k[i], S.k[i] = MA(0.2f, q[i] - o[i], o[i]), st[i] = (S.k[i] - o[i]) * (1.0f / N);
    float tone = clampf(params[P_TONE], 0.0f, 100.0f);
    if (tone != S.tone || S.kind != model) {
        float d = tone - S.tone;
        if (S.kind != model)
            S.tone = tone, S.kind = model;
        S.tone = !(S.tone >= 0.0f) || start || (d < 0.1f && d > -0.1f) ? tone : MA(0.15f, d, S.tone);
        bq_low(&S.f, 2000.0f * dsp_exp2(0.028f * S.tone), 0.7071f, FS);
#ifdef FLANGE
        if (model == 1)
            one(&S.f, 0.0f, 20e-6f * dsp_exp2(-0.028f * (S.tone - 70.0f))), bq_low(&S.g[1], 5200.0f, 0.7071f, FS), one(&S.g[2], 200e-6f, 25e-6f), one(&S.g[3], 25e-6f, 200e-6f);
        if (model == 3) {
            float t = dsp_exp2(0.028f * (S.tone - 70.0f)), hi = 12704.0f * t;                   /* 70 as built */
            bq_low(&S.g[0], hi > 18000.0f ? 18000.0f : hi, 2.07f, FS), bq_low(&S.g[1], 7919.0f * t, 0.6151f, FS), one(&S.g[2], 363e-6f, 33e-6f), one(&S.g[3], 33e-6f, 363e-6f);
        }
#else
        float t = dsp_exp2(0.028f * (S.tone - 65.0f)), hi = 11384.0f * t;                      /*65 as built */
        if (model == 2)
            bq_low(&S.g[0], 5226.0f * t, 1.957f, FS), two(&S.g[1], 398e-6f, 68e-6f, 8.28e-6f), two(&S.g[2], 68e-6f, 398e-6f, 44.9e-6f), bq_low(&S.g[3], 5722.0f * t, 1.445f, FS);
        else
            bq_low(&S.g[0], 7397.0f * t, 0.787f, FS), one(&S.g[1], 149.6e-6f, 47.46e-6f), one(&S.g[2], 0.0f, 111.5e-6f), bq_low(&S.g[3], hi > 17000.0f ? 17000.0f : hi, 0.812f, FS);
#endif
    }
    float hz = rate_hz(params[P_RATE], params[P_SYNC] >= 0.5f, *beat, 0.03f, 15.0f), dep = k01(params[P_DEPTH]), to[2][LINES];
    S.ph += turns(hz, N / FS);
    S.ph2 += turns(hz * 7.3f > 9.0f ? 9.0f : hz * 7.3f, N / FS);
#ifdef FLANGE
    const float vm = 1.036f + 6.907f * (1.0f - k01(params[P_MANUAL])), still = vm > 7.2f ? 7.2f : vm;      /* Filter Matrix: 1 + 100k over 15k; the LM324 ends at 7.2 V */
    float man = k01(params[P_MANUAL]), off = 0.0f;
    for (int c = 0; c < 2; c++) {
        float x = tri(S.ph + (c ? turns(k01(params[P_STEREO]) * 0.4999f, 1.0f) : 0u));
        if (model == 2)                                             /* 0 .. 8 ms against a dry signal 4 ms late, or wherever Manual puts it */
            to[c][0] = 70.0f + 176.4f * clampf(2.0f * man + dep * wave((uint32_t)(int32_t)(x * 1073741823.0f)), 0.0f, 2.0f), off = 247.4f;
        else if (model == 0)
            to[c][0] = 44.1f * MA(0.6f, MA(dep, MA(2.5f, x, 3.72f) - still, still), 0.15f);
        else if (model == 3) {
            float m = man, r = 1.0f / (100.0f + 50.0f * m * (1.0f - m)), v = (15.0f * m * r + 0.0319149f) / (r + 0.00425532f), i, u = S.u[c];
            v = MA(dep, 7.925f + 4.875f * x - v, v), i = v - 0.6f;                              /* uA through 1M */
            if (start) {                                            /* at rest at once */
                float a = -3.0f, b = 10.0f;
                for (int k = 0; k < 18; k++)
                    u = 0.5f * (a + b), *(mx_node(u, i) > 0.0f ? &a : &b) = u;
            } else
                u = clampf(MA(0.005614f, mx_node(u, i), u), -3.0f, 10.0f);
            S.u[c] = u;
            to[c][0] = 44.1f * (0.3412f + 472.8f * dsp_exp2(-1.44269504f * u));
        } else {
            float u = MA(dep, 0.5f + 0.5f * x - man, man);          /* 512 stages: 256 rounds of the clock in kHz */
            to[c][0] = 44.1f * 256.0f / (18.0f + 682.0f * u);
        }
        to[c][0] = to[c][0] < 5.0f ? 6.0f : to[c][0] + 1.0f;        /* the line is read one sample later than d says */
    }
#else
    float dl = clampf(params[P_DELAY], 25.0f, 400.0f) * 0.01f, sc = 0.0f;
    if (model == 2) {                                               /* 180k, 68k, 82k at the integrator, 120k and 470k at the comparator: .87 .. 2.68 V, .45 of a round up, .55 down */
        float x = (float)S.ph * 2.3283064e-10f, t = x < 0.45f ? x * 2.2222222f : (1.0f - x) * 1.8181818f, rp = 10.0f * dep * (1.0f - dep), v = dep * (0.87f + 1.813f * t), u = ST.d[1][0], l;
        l = LN2 * flog2((12.0f - u) / (4.0f - u));
        v += rp * 8.0f / (39.0f * l + rp);                          /* the clock's own current through the pot */
        u = start ? v : MA(1.4512f / (1.4512f + 10.0f * rp), v - u, u);
        ST.d[1][0] = u = clampf(u, 0.0f, 3.2f);
        sc = 1024e-3f * 39.0f * 0.108f * LN2 * flog2((12.0f - u) / (4.0f - u));
    }
    for (int c = 0; c < 2; c++)
        for (int l = 0; l < LINES; l++) {
            float a, b;
            if (model == 0)
                a = 2.69f, b = 1.41f * dep * tri(S.ph);
            else if (model == 1)
                a = 2.69f, b = 0.83f * dep * wave(S.ph);
            else if (model == 2)
                a = sc, b = 0.0f;
            else {
                uint32_t p3 = 1431655765u * (uint32_t)l;
                a = 8.0f + 1.5f * (float)l, b = dep * (2.6f * wave(S.ph + p3) + 0.22f * wave(S.ph2 + p3));
            }
            to[c][l] = clampf(a * dl, 0.6f, 60.0f) * 44.1f + b * 44.1f * (dl < 1.0f ? dl : 1.0f);
        }
#endif
    float lvl = o[K_LV] * g0, dlv = (S.k[K_LV] * g1 - lvl) * (1.0f / N);
#ifdef CHORUS
    int lines = model == 3 ? 3 : 1;
    float wid = o[K_FB], dwid = st[K_FB];
    static float out[LINES][N];
    float *restrict x = W.x, kx = o[K_X], g = dsp_exp2(-0.8f * flog2(o[K_X])), dg = (dsp_exp2(-0.8f * flog2(S.k[K_X])) - g) * (1.0f / N);
    for (int i = 0; i < N; i++) {                                   /* one line is fed by both sides, as a mono pedal */
        for (int c = 0; c < 2; c++) {
            float u = clampf(buf[2 * i + c], -8.0f, 8.0f) * kx;
            u = u + 0.06f * u * (u > 0.0f ? (u > 3.0f ? 3.0f : u) : (u < -3.0f ? 3.0f : -u));
            buf[2 * i + c] = 2.0f * ftanh(u * 0.5f) * g;
        }
        x[i] = 0.5f * (buf[2 * i] + buf[2 * i + 1]);
        kx += st[K_X], g += dg;
    }
    const bq_t *f0 = model < 3 ? &S.g[0] : &S.f, *f1 = model < 3 ? &S.g[2] : &S.f, *f2 = model < 3 ? &S.g[3] : &S.f;
    bq_block(f0, ST.z[0], x, N);
    if (model < 3)
        bq_block(&S.g[1], ST.z[0] + 6, x, N);
    float cp = ST.mx[0][0], ex = ST.mx[0][1];
    for (int i = 0; i < N; i++) {
        float u = x[i];
        if (model == 3)                                             /* the Tri-Stereo Chorus has an NE570 round each line: half the decibels on the way */
            u = clampf(u * 0.4f / (cp + 1e-3f), -4.0f, 4.0f), cp = MA(1.0f / 441.0f, (u < 0.0f ? -u : u) - cp, cp);
        line[0][(S.w + (uint32_t)i) & (DL - 1)] = 1.6f * ftanh(u * 0.625f);
    }
    for (int l = 0; l < lines; l++) {
        float d = start || ST.d[0][l] < 1.0f ? to[0][l] : ST.d[0][l], dd = clampf((to[0][l] - d) * (1.0f / N), -0.4f, 0.4f);
        ST.d[0][l] = taps(line[0], DL - 1, S.w + 1, d, dd, out[l], N);
    }
    float *restrict a = W.y, *restrict b = W.t;
    for (int i = 0; i < N; i++)                                     /* a: what both sides get; b: what they differ by */
        if (lines == 3)
            ex = MA(1.0f / 441.0f, (out[1][i] < 0.0f ? -out[1][i] : out[1][i]) - ex, ex), out[0][i] *= 2.5f * ex, out[1][i] *= 2.5f * ex, out[2][i] *= 2.5f * ex, a[i] = out[0][i] + out[1][i] + out[2][i], b[i] = 1.3f * MA(dwid, (float)i, wid) * (out[0][i] - out[2][i]);
        else
            a[i] = out[0][i], b[i] = 0.0f;
    ST.mx[0][0] = cp, ST.mx[0][1] = ex;
    bq_block(f1, ST.z[0] + 2, a, N);
    bq_block(f2, ST.z[0] + 4, a, N);
    if (lines == 3)
        bq_block(&S.f, ST.z[0] + 6, b, N), bq_block(&S.f, ST.z[1], b, N);
    float dry = o[K_DRY], wet = o[K_WET], one = lines == 1 && model != 1 ? 1.0f : 0.0f, h0 = ST.hp[0], hk = model == 2 ? 0.0017f : 0.0085f;
    for (int i = 0; i < N; i++) {
        float w = a[i], v = b[i], sp = one * MA(dwid, (float)i, wid);
        h0 = MA(hk, w - h0, h0);                                    /* 60 Hz; */
        w -= model == 1 ? 0.0f : h0;
        /* one line: */
        buf[2 * i] = lvl * (dry * buf[2 * i] * (1.0f + 0.3f * sp) + wet * (w * (1.0f - sp) + v));
        buf[2 * i + 1] = lvl * (dry * buf[2 * i + 1] * (1.0f - 0.0f * sp) + wet * (w * (1.0f + 0.3f * sp) - v));
        dry += st[K_DRY], wet += st[K_WET], lvl += dlv;
    }
    ST.hp[0] = h0;
#else
    float dz = start ? off : ST.dz, ddz = (off - dz) * (1.0f / N);
    for (int c = 0; c < 2; c++) {
        float d = start || ST.d[c][0] < 1.0f ? to[c][0] : ST.d[c][0], dd = clampf(((model & 1 ? 1.0f : 0.5f) * (to[c][0] - d)) * (1.0f / N), -0.7f, 0.7f), f = ST.fb[c][0], fb = o[K_FB], dry = o[K_DRY], wet = o[K_WET], lv = lvl, u = dz, hp = ST.hp[c];
        const int tape = model == 2;                                /* both sounds come off the same kind of tape: no filter between them */
        const float b0 = tape ? 1.0f : S.f.b0, b1 = tape ? 0.0f : S.f.b1, b2 = tape ? 0.0f : S.f.b2, a1 = tape ? 0.0f : S.f.a1, a2 = tape ? 0.0f : S.f.a2;
        float z1 = ST.z[c][0], z2 = ST.z[c][1];
        float *restrict l = line[c];
        if (model == 0) {                               /*v second op-amp, y the line, o output, col the top of Color */
            float *restrict q0 = ST.net[c], sh = ST.sh[c], hc = ST.hc[c], col = ST.col[c];
            for (int i = 0; i < N; i++) {
                uint32_t w = S.w + (uint32_t)i;
                float y = tap(l, DL - 1, w + 1, d), r = MA(b0, y, z1), x = clampf(buf[2 * i + c], -8.0f, 8.0f), e;       /* read before this sample is written: the loop is as long as the line */
                z1 = MA(b1, y, MA(-a1, r, z2));
                z2 = MA(b2, y, -a2 * r);
                col = MA(M_D[3], r, col);
                for (int k = 0; k < 5; k++)
                    col = MA(M_BV[k], q0[k], MA(M_BL[k], q0[5 + k], col));
                e = fb * col;
                hc = MA(0.0403924f, e - hc, hc), e -= hc;           /* 5.5n into 100k */
                float t = e - x, k = MA(0.36086f, t - sh, sh);      /* the shelf 1.083 .. 11.9: poles at 7.9 kHz, zero at 720 Hz */
                sh = 2.0f * k - sh;
                float v = MA(1.0832f, MA(10.0f, t - k, t), e);
                v = 1.8f * ftanh(v * 0.55555556f);
                l[w & (DL - 1)] = v;
                float o = MA(M_D[0], v, M_D[1] * r);
                col = M_D[2] * v;
                for (int k = 0; k < 5; k++) {                       /* one state for each pole and input */
                    float a = q0[k], b = q0[5 + k];
                    o = MA(M_OV[k], a, MA(M_OL[k], b, o));
                    q0[k] = MA(M_A[k], a, v), q0[5 + k] = MA(M_A[k], b, r);
                }
                buf[2 * i + c] = lv * MA(wet, -3.35f * o, (dry - wet) * x);
                d += dd, fb += st[K_FB], dry += st[K_DRY], wet += st[K_WET], lv += dlv;
            }
            ST.sh[c] = sh, ST.hc[c] = hc, ST.col[c] = col;
            ST.z[c][0] = z1, ST.z[c][1] = z2, ST.d[c][0] = d;
            continue;
        }
        if (model == 1) {                                           /* wide: a treble up, b behind the limiter, r the line, C the same or turned over, e Feedback */
            float *restrict q = ST.mx[c], fa = fb < 0.0f ? -fb : fb, sg = q[5];
            const bq_t up = S.g[2], dn = S.g[3], g = S.g[1];
            float zu = q[0], zd = q[1], h1 = q[2], h2 = q[3], h = q[4], want = params[P_FEED] < 0.0f ? -1.0f : 1.0f, ds, fd = st[K_FB];
            sg = start ? want : sg, ds = (MA(0.3f, want - sg, sg) - sg) * (1.0f / N), fd = fb < 0.0f ? -fd : fd;
            for (int i = 0; i < N; i++) {
                uint32_t w = S.w + (uint32_t)i;
                float x = clampf(buf[2 * i + c], -8.0f, 8.0f), a, b, y, r, C, e, t;
                y = tap(l, DL - 1, w + 1, d);
                r = MA(b0, y, z1), z1 = MA(b1, y, -a1 * r);
                C = r * sg;
                t = MA(g.b0, C, h1), h1 = MA(g.b1, C, MA(-g.a1, t, h2)), h2 = MA(g.b2, C, -g.a2 * t);
                h = MA(0.0057f, t - h, h);                          /* 40 Hz */
                e = fa * (t - h);
                a = MA(up.b0, x, zu), zu = MA(up.b1, x, -up.a1 * a), a = clampf(a, -6.0f, 6.0f);
                b = 1.3f * ftanh((a + e) * 0.76923077f);
                l[w & (DL - 1)] = 1.8f * ftanh(b * 0.55555556f);
                t = MA(dry, b, wet * C);
                x = MA(dn.b0, t, zd), zd = MA(dn.b1, t, -dn.a1 * x);
                buf[2 * i + c] = lv * x;
                d += dd, fa += fd, dry += st[K_DRY], wet += st[K_WET], lv += dlv, sg += ds;
            }
            q[0] = zu, q[1] = zd, q[2] = h1, q[3] = h2, q[4] = h, q[5] = sg;
            ST.z[c][0] = z1, ST.d[c][0] = d;
            continue;
        }
        if (model == 3) {                                           /*xe treble up, v limiter, y line, r behind its filters */
            float *restrict q = ST.mx[c];
            const bq_t up = S.g[2], dn = S.g[3], h = S.g[0], g = S.g[1];
            float zu = q[0], zd = q[1], hc = q[2], lo = q[3], lx = q[4], h1 = q[5], h2 = q[6], r;
            for (int i = 0; i < N; i++) {
                uint32_t w = S.w + (uint32_t)i;
                float x = clampf(buf[2 * i + c], -8.0f, 8.0f), xe = MA(up.b0, x, zu), v, y, t, o;
                zu = MA(up.b1, x, -up.a1 * xe), xe = clampf(xe, -6.0f, 6.0f);
                y = tap(l, DL - 1, w + 1, d);                       /* read before this sample is written (d > 5): the loop is as long as the line */
                t = MA(h.b0, y, h1), h1 = MA(h.b1, y, MA(-h.a1, t, h2)), h2 = MA(h.b2, y, -h.a2 * t);
                o = MA(g.b0, t, z1), z1 = MA(g.b1, t, MA(-g.a1, o, z2)), z2 = MA(g.b2, t, -g.a2 * o);
                r = clampf(0.9f * o, -8.0f, 8.0f);                  /* the level trimmer */
                hp = MA(0.0142f, r - hp, hp);                       /* 100n into 50k, 15n into 120k */
                v = mx_lim(MA(0.66666667f, xe, MA(0.89606742f * fb, r - hp, hc)));               /* .833 of it at full Regen */
                hc = 2.0f * MX_G * v - hc;
                lo = MA(0.5312f, v + lx, -0.0624f * lo), lx = v;    /* 1k, 10n */
                l[w & (DL - 1)] = 1.8f * ftanh(lo * 0.55555556f);
                t = MA(dn.b0, r, zd), zd = MA(dn.b1, r, -dn.a1 * t);
                buf[2 * i + c] = lv * MA(dry, x, wet * 1.8292683f * t);
                d += dd, fb += st[K_FB], dry += st[K_DRY], wet += st[K_WET], lv += dlv;
            }
            q[0] = zu, q[1] = zd, q[2] = hc, q[3] = lo, q[4] = lx, q[5] = h1, q[6] = h2;
            ST.z[c][0] = z1, ST.z[c][1] = z2, ST.hp[c] = hp, ST.d[c][0] = d;
            continue;
        }
        for (int i = 0; i < N; i++) {
            uint32_t w = S.w + (uint32_t)i;
            float x = clampf(buf[2 * i + c], -8.0f, 8.0f), y = tap(l, DL - 1, w + 1, d), r = MA(b0, y, z1);
            z1 = MA(b1, y, MA(-a1, r, z2));
            z2 = MA(b2, y, -a2 * r);
            hp = MA(0.0085f, r - hp, hp);
            f = r - hp;                                             /* no bass round the loop */
            l[w & (DL - 1)] = 1.8f * ftanh((x + fb * f) * 0.55555556f);
            float t = u > 5.0f ? tap(l, DL - 1, w + 1, u) : x;
            buf[2 * i + c] = lv * MA(dry, t, wet * r);
            d += dd, u += ddz, fb += st[K_FB], dry += st[K_DRY], wet += st[K_WET], lv += dlv;
        }
        ST.z[c][0] = z1, ST.z[c][1] = z2, ST.hp[c] = hp, ST.fb[c][0] = f, ST.d[c][0] = d;
    }
    ST.dz = off;
#endif
    S.w += N;
}
