/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Spring: tube-driven spring reverb for the GP-200 RVB slot. Our own code.
 *
 * Knobs (DSP index order).
 *
 * Electronics (44.1 kHz, no oversampling: what the tubes add above 16 kHz never reaches the spring):
 *   6G15: 12AT7 (10k of its 110k load tapped), Dwell pot, 12AT7 with bare cathode, 2.2 nF, 6V6; Combo: 500 pF, two 12AT7
 *   halves in parallel. Tubes are static curves (tables.h) with the grid conducting above the cathode. The tank's drive coil is an
 *   inductor: the tube's current reaches it through L / rp and no faster than the supply voltage allows.
 *   6G15 recovery: 12AX7, Tone pot 100k with 10 nF, 250 pF into the 250k Mixer whose other end is the dry signal, solved as one circuit.
 *   So, as in the box, turning Mixer up also takes treble out of the dry signal. Combo: dry signal untouched, wet through 3 nF.
 * Springs (11.025 kHz): one waveguide per spring.
 *   The output is taken after the first pass, the second pass closes the loop:
 *   echoes at 1, 3, 5... passes, each more bent than the last. Not modelled: the weak fast waves above the corner frequency.
 * Tables, constants and sources. The knobs Smear (an all-pass in the loop, for the joint and unevenness
 * of real springs), Wobble and Width are ours, not taken from a measured tank.
 *
 * Off: with Trail the springs ring on under the dry signal; without, the block passes the samples untouched. */
#include <stddef.h>
#include "../sdk/drive.h"
#include "tables.h"

#define FS 44100.0f
#define N 64
#define M (N / 4)
#define FL (FS / 4)
#define NSP 3
#define NSEC 80                                                     /* most all-pass sections per pass */
#define DL 1024
#define JL 512
#define BASE_MS 0.45f                                               /* flat delay left to the all-pass chain */
#define PATH_MS 0.62f                                               /* delay of the rate changes and filters around the springs */
#define BMAX 0.455f                                                 /* the wave number where the chain stops: 98 % of the corner */
#define SLOW __attribute__((section(".bss.sdram")))
enum { P_MIX, P_DWELL, P_TONE, P_UNIT, P_TANK, P_DECAY, P_DAMP, P_LEN, P_CORNER, P_CHIRP, P_SMEAR, P_WOBBLE, P_WIDTH, P_TRAIL, NK };

typedef struct {
    float a[NSEC][2];                                               /* sections of one pass */
    float s1[NSEC + 1][2], s2[NSEC + 1][2];                         /* their states: way out, way back */
    float d1[DL], d2[DL], j[JL];
    float w1[2], w2[2];                                             /* fractional delays (Wobble) */
    float lp[4], dmp, in[4];                                        /* loop corner and damping; corner filter in front */
    dsp_biquad kin[2], klp;
    float g, p, eta, rnd;
    int ns, n1, n2, nj;
} spring_t;

static SLOW spring_t T[NSP];
static SLOW struct {
    float p[NK];
    float dn1[2 * HB_HI_N + 2], dn2[2 * HB_LO_N + 2], ul[2 * HB_LO_N + 2], uh[2 * HB_HI_N + 2], vl[2 * HB_LO_N + 2], vh[2 * HB_HI_N + 2];
    float vc, il, dc;                                               /* coupling cap, coil current, its mean */
    float r[2][4];                                                  /* recovery networks, left and right */
    float mix, wid, dry, feed;                                      /* smoothed */
    uint32_t seed;
    int at, nsp, clean;
} S;
static struct { float x[N], l[N], r[N], v[M], f[M]; } W;            /* scratch */
static struct { float a11, a12, a21, a22, b11, b12, b21, b22, c1, c2, cs, cd; } R;
static struct { float k_lr, up, dn, hp, src, pre, gain, lpt; } Q;

__attribute__((used)) const uint32_t layout[6] = { offsetof(spring_t, s1), offsetof(spring_t, kin), sizeof(spring_t), offsetof(__typeof__(S), dn1), offsetof(__typeof__(S), mix), sizeof(S) };

INL float look(const float *t, float lo, float inv, float x)
{
    float u = clampf((x - lo) * inv, 0.0f, 63.9999f);
    int i = (int)u;
    return MA(u - (float)i, t[i + 1] - t[i], t[i]);
}

static void zero(float *x, uint32_t n)
{
    for (uint32_t i = 0; i < n; i++) {
        x[i] = 0.0f;
        __asm__ volatile("" : : "r"(x) : "memory");                 /* no memset call */
    }
}

static void silence(void)
{
    for (int k = 0; k < NSP; k++) {
        zero(&T[k].s1[0][0], (offsetof(spring_t, kin) - offsetof(spring_t, s1)) / 4);
        T[k].rnd = 0.0f;
    }
    zero(S.dn1, (offsetof(__typeof__(S), mix) - offsetof(__typeof__(S), dn1)) / 4);
    S.at = 0;
    S.clean = 1;
}

/* ---------------------------------------------------------------- knobs -> springs */
static void lowpass(dsp_biquad *k, float hz, float q)               /* bilinear, unity at 0 Hz */
{
    float s, c;
    dsp_sincos(DSP_PI * hz / FL, &s, &c);
    float g = s / c, n = 1.0f / (1.0f + g / q + g * g);
    k->b0 = k->b2 = g * g * n;
    k->b1 = 2.0f * k->b0;
    k->a1 = 2.0f * (g * g - 1.0f) * n;
    k->a2 = (1.0f - g / q + g * g) * n;
}

/* All-pass chain for one pass: section borders where the extra phase has grown by one turn. */
static int chain(float a[][2], float sec, float fc, float chirp)
{
    float cf = BASE_MS * 0.001f, sc = fc * (1.0f / WMAX), b = 0.0f, f0 = 0.0f, ex = sec * chirp * sc, cc = cf * sc;
    for (int n = 0; n < NSEC; n++) {
        float turn = (float)(n + 1), w = 0.0f;
        for (int i = 0; i < 5; i++) {                               /* Newton on turns(b) */
            float u = b * b, h = 1.0f / fsqrt(1.0f + u), e = (1.0f - u) * h, dw = (1.0f - 3.0f * u) * h - u * e * h * h;
            w = b * e;
            b = b - (ex * (b - w) + cc * w - turn) / (ex * (1.0f - dw) + cc * dw + 1e-3f);
            b = clampf(b, 0.0f, BMAX);
        }
        float f1 = w * sc;
        if (f1 - f0 < 0.5f)
            return n;
        float s, c, d = DSP_PI * (f1 - f0) / FL;                    /* half the band, rad */
        dsp_sincos(DSP_PI * (f1 + f0) / FL, &s, &c);
        float e = 5.6666667f * 0.5f * d * d * (1.0f - d * d * (1.0f / 12.0f)), r = 1.0f + e - fsqrt(e * (2.0f + e));
        a[n][0] = -2.0f * r * c;
        a[n][1] = r * r;
        f0 = f1;
        if (b >= BMAX - 1e-5f)
            return n + 1;
    }
    return NSEC;
}

static void loss(const float *p)
{
    float t60 = clampf(p[P_DECAY], 300.0f, 8000.0f) * 0.001f, damp = clampf(p[P_DAMP], 0.0f, 100.0f) * 0.01f, s, c;
    dsp_sincos(2.0f * DSP_PI * 3000.0f / FL, &s, &c);
    for (int k = 0; k < NSP; k++) {
        spring_t *t = &T[k];
        float trip = (float)(t->n1 + t->n2 + t->nj + 2) * (1.0f / FL) + 2.0f * BASE_MS * 0.001f + 1e-4f;
        t->g = dsp_exp2(-9.96578428f * trip / t60);
        /* one pole that makes 3 kHz die in a time shorter by 1 + 4 damp^2 */
        float q = dsp_exp2(-2.0f * 9.96578428f * trip / t60 * 4.0f * damp * damp), m = 1.0f - q;
        float h = 1.0f - q * c;
        t->p = m > 1e-6f ? (h - fsqrt(h * h - m * m)) / m : 0.0f;
        t->eta = clampf(p[P_SMEAR], 0.0f, 100.0f) * 0.006f;
    }
}

static void springs(const float *p)
{
    int tk = (int)(clampf(p[P_TANK], 0.0f, 3.0f) + 0.5f);
    float len = clampf(p[P_LEN], 50.0f, 150.0f) * 0.01f, cor = clampf(p[P_CORNER], 50.0f, 125.0f) * 0.01f, chirp = clampf(p[P_CHIRP], 0.0f, 150.0f) * 0.01f;
    S.nsp = tanks[tk].n;
    for (int k = 0; k < NSP; k++) {
        spring_t *t = &T[k];
        float ms = tanks[tk].ms[k] * len, fc = clampf(tanks[tk].corner[k] * cor, 1000.0f, 4900.0f);
        int ns = chain(t->a, ms * 0.001f, fc, chirp);
        for (int i = ns + 1; i <= NSEC; i++)
            t->s1[i][0] = t->s1[i][1] = t->s2[i][0] = t->s2[i][1] = 0.0f;
        t->ns = ns;
        float one = ms * (FL * 0.001f), base = BASE_MS * (FL * 0.001f);
        t->nj = (int)(one * (0.31f + 0.045f * (float)k));
        t->n1 = (int)(one - base - PATH_MS * (FL * 0.001f) - 0.5f);
        t->n2 = (int)(one - base - 1.5f - 0.225f * FL / fc + 0.5f) - t->nj;
        lowpass(&t->kin[0], fc, 0.54119610f);
        lowpass(&t->kin[1], fc, 1.30656296f);
        lowpass(&t->klp, fc, 0.70710678f);
    }
}

/* ---------------------------------------------------------------- knobs -> electronics */
static void circuit(const float *p)
{
    int combo = p[P_UNIT] >= 0.5f;
    float t = clampf(p[P_TONE], 0.0f, 100.0f) * 0.01f, dw = clampf(p[P_DWELL], 0.0f, 100.0f), rp = combo ? S4_RP : S3_RP;
    Q.k_lr = 1.0f - dsp_exp2(-1.44269504f * rp / (COIL_H * FS));
    Q.up = (combo ? 390.0f : 245.0f) / (COIL_H * FS) * (53.3854f / 0.0396f);           /* supply across the coil; nominal drive = 1 */
    Q.dn = 3.0f * Q.up;
    Q.hp = rp / (57.0f * FS);
    Q.pre = combo ? 0.003f * dw * dw : dw * 0.01f;
    Q.gain = combo ? 0.060f : 0.066f;
    /* 6G15: Vs - Rs - (1-t)P - w; w - tP - 10 nF; w - 250 pF - 250k - dry. States: the two capacitor voltages */
    float r1 = 38300.0f + (1.0f - t) * 1e5f, r2 = t * 1e5f + 100.0f, r3 = 251000.0f, h = 0.5f / FS;
    float g1 = 1.0f / r1, g2 = 1.0f / r2, g3 = 1.0f / r3, g = 1.0f / (g1 + g2 + g3), h1 = h * g2 / 10e-9f, h2 = h * g3 / 250e-12f;
    float m11 = h1 * (g2 * g - 1.0f), m12 = h1 * g3 * g, m21 = h2 * g2 * g, m22 = h2 * (g3 * g - 1.0f);
    float s1 = h1 * g1 * g, d1 = h1 * g3 * g, s2 = h2 * g1 * g, d2 = h2 * (g3 * g - 1.0f);
    float i11 = 1.0f - m22, i12 = m12, i21 = m21, i22 = 1.0f - m11, det = 1.0f / (i11 * i22 - i12 * i21);
    i11 *= det, i12 *= det, i21 *= det, i22 *= det;                 /* (1 - h A)^-1 */
    R.a11 = i11 * (1.0f + m11) + i12 * m21, R.a12 = i11 * m12 + i12 * (1.0f + m22);
    R.a21 = i21 * (1.0f + m11) + i22 * m21, R.a22 = i21 * m12 + i22 * (1.0f + m22);
    R.b11 = i11 * s1 + i12 * s2, R.b12 = i11 * d1 + i12 * d2;       /* for u[n] + u[n-1]; inputs Vs, dry */
    R.b21 = i21 * s1 + i22 * s2, R.b22 = i21 * d1 + i22 * d2;
    R.c1 = g2 * g, R.c2 = g3 * g - 1.0f, R.cs = g1 * g, R.cd = g3 * g - 1.0f;
    Q.lpt = t > 0.995f ? 1.0f : 1.0f - dsp_exp2(-1.44269504f * 2.0f * DSP_PI * 900.0f * dsp_exp2(3.3f * t) / FS);
}

static void design(const float *p, int full)
{
    int ch = full, el = full, lo = full;
    for (int i = 0; i < NK; i++) {
        int d = dsp_bits(p[i]) != dsp_bits(S.p[i]);
        S.p[i] = p[i];
        ch |= d && (i == P_TANK || i == P_LEN || i == P_CORNER || i == P_CHIRP);
        lo |= d && (i == P_DECAY || i == P_DAMP || i == P_SMEAR);
        el |= d && (i == P_DWELL || i == P_TONE || i == P_UNIT);
    }
    if (ch)
        springs(p);
    if (ch || lo)
        loss(p);
    if (el)
        circuit(p);
}

/* ---------------------------------------------------------------- audio */
static void drive(float *restrict x, int combo)                    /* volts at the input -> coil current, nominal = 1 */
{
    const float dtc = combo ? 1.0f / (FS * 500e-12f) : 1.0f / (FS * 2.2e-9f), leak = combo ? 1e-6f : 1.0f / 220e3f;
    const float rs = (combo ? 40e3f : S2_ROUT) + dtc, top = combo ? S4_VK : S3_VK;
    const float gs = 1.0f / rs, go = 1.0f / (gs + leak), gc = 1.0f / (gs + leak + 1.0f / 2000.0f);
    float vc = S.vc, il = S.il, dc = S.dc;
    for (int i = 0; i < N; i++) {
        float v = x[i];
        if (combo)
            v = clampf(v * Q.pre, -110.0f, 90.0f);                  /* the preamp stage in front clips there */
        else
            v = look(s2, S2_LO, S2_STEP, Q.pre * look(s1, S1_LO, S1_STEP, v));
        float e = (v - vc) * gs, vg = e * go;
        if (vg > top)
            vg = (e + top * (1.0f / 2000.0f)) * gc;
        vc += (v - vc - vg) * gs * dtc;
        float it = combo ? look(s4, S4_LO, S4_STEP, vg) : look(s3, S3_LO, S3_STEP, vg);
        il += clampf(Q.k_lr * (it - il), -Q.dn, Q.up);
        dc += Q.hp * (il - dc);
        x[i] = il - dc;
    }
    S.vc = vc, S.il = il, S.dc = dc;
}

static void passes(float *restrict s, const float *restrict a, int ns, float *restrict x)
{
    for (int k = 0; k < ns; k++, s += 2, a += 2) {
        const float a1 = a[0], a2 = a[1];
        float x1 = s[0], x2 = s[1], y1 = s[2], y2 = s[3];
#pragma GCC unroll 4
        for (int i = 0; i < M; i += 2) {
            float u = x[i], y = MA(a2, u - y2, MA(a1, x1 - y1, x2));
            float v = x[i + 1], z = MA(a2, v - y1, MA(a1, u - y, x1));
            x[i] = y, x[i + 1] = z;
            x2 = u, x1 = v, y2 = y, y1 = z;
        }
        s[0] = x1, s[1] = x2;
    }
    s[0] = x[M - 1], s[1] = x[M - 2];
}

static void ring(spring_t *t, const float *restrict in, float wob)  /* adds nothing; leaves the output in W.v */
{
    float *restrict v = W.v, *restrict f = W.f;
    int at = S.at;
    /* Wobble: each pass is lengthened by 1 + w samples through a first-order all-pass, w a slow random walk */
    S.seed = S.seed * 1664525u + 1013904223u;
    t->rnd += 0.0035f * ((float)(int32_t)S.seed * 4.6566e-10f * 14.0f - t->rnd);
    float w = clampf(t->rnd * wob, -0.75f, 0.75f), eta = -w / (2.0f + w);
    for (int i = 0; i < M; i++) {                                   /* end of the first pass: the output */
        float x = t->d1[(at + i - t->n1) & (DL - 1)], y = MA(eta, x - t->w1[1], t->w1[0]);
        t->w1[0] = x, t->w1[1] = y;
        v[i] = f[i] = y;
    }
    passes(&t->s2[0][0], &t->a[0][0], t->ns, f);
    for (int i = 0; i < M; i++) {
        float x = t->d2[(at + i - t->n2) & (DL - 1)], y = MA(eta, x - t->w2[1], t->w2[0]);
        t->w2[0] = x, t->w2[1] = y;
        t->d2[(at + i) & (DL - 1)] = f[i];
        float o = t->j[(at + i - t->nj) & (JL - 1)], q = MA(-t->eta, y, o);
        t->j[(at + i) & (JL - 1)] = MA(t->eta, q, y);
        q = t->g * dsp_tdf2_run(&t->klp, (dsp_tdf2 *)&t->lp[0], q);
        t->dmp = MA(t->p, t->dmp - q, q);
        float u = dsp_tdf2_run(&t->kin[1], (dsp_tdf2 *)&t->in[2], dsp_tdf2_run(&t->kin[0], (dsp_tdf2 *)&t->in[0], in[i]));
        f[i] = u + t->dmp;
    }
    passes(&t->s1[0][0], &t->a[0][0], t->ns, f);
    for (int i = 0; i < M; i++)
        t->d1[(at + i) & (DL - 1)] = f[i];
}

INL float net(float *restrict z, float vs, float vd)                /* 6G15: tone, 250 pF, mixer; -> voltage across the mixer pot */
{
    float us = vs + z[2], ud = vd + z[3];
    float a = MA(R.a11, z[0], MA(R.a12, z[1], MA(R.b11, us, R.b12 * ud))), b = MA(R.a21, z[0], MA(R.a22, z[1], MA(R.b21, us, R.b22 * ud)));
    z[0] = a, z[1] = b, z[2] = vs, z[3] = vd;
    return MA(R.c1, a, MA(R.c2, b, MA(R.cs, vs, R.cd * vd)));
}

INL int sane(const float *x, int n, float lim)
{
    int ok = 1;
    for (int i = 0; i < n; i++)
        ok &= x[i] < lim && x[i] > -lim;
    return ok;
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    silence();
    S.seed = 1;
    design(params, 1);
    S.mix = clampf(params[P_MIX], 0.0f, 100.0f) * 0.01f;
    S.wid = clampf(params[P_WIDTH], 0.0f, 100.0f) * 0.01f;
    S.dry = S.feed = 0.0f;
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable)
{
    (void)key;
    int on = *enable != 0, trail = params[P_TRAIL] >= 0.5f;
    if (n != N)
        return;
    if (!on && !trail) {
        if (!S.clean)
            silence();
        S.dry = S.feed = 0.0f;
        return;
    }
    design(params, 0);
    S.clean = 0;
    int combo = params[P_UNIT] >= 0.5f;
    float *restrict x = W.x, *restrict l = W.l, *restrict r = W.r;
    /* 6 ms ramps for switching and for Mix and Width */
    float feed = S.feed, dfeed = ((on ? 1.0f : 0.0f) - feed) * (0.25f / N);
    for (int i = 0; i < N; i++) {
        x[i] = clampf(0.5f * (buf[2 * i] + buf[2 * i + 1]), -8.0f, 8.0f) * feed;
        feed += dfeed;
    }
    S.feed = feed;
    if (!sane(S.dn1, (offsetof(__typeof__(S), mix) - offsetof(__typeof__(S), dn1)) / 4, 1e5f)) {
        silence();                                                  /* something not finite got in: start over */
        S.clean = 0;
    }
    drive(x, combo);
    down2(S.dn1, hb_hi, HB_HI_N, x, N / 2);
    down2(S.dn2, hb_lo, HB_LO_N, x, M);
    float wob = clampf(params[P_WOBBLE], 0.0f, 100.0f) * 0.01f, wid = S.wid;
    S.wid += 0.25f * (clampf(params[P_WIDTH], 0.0f, 100.0f) * 0.01f - wid);
    for (int i = 0; i < M; i++)
        l[i] = r[i] = 0.0f;
    for (int k = 0; k < S.nsp; k++) {
        ring(&T[k], x, wob);
        float side = k == 0 ? wid : k == S.nsp - 1 ? -wid : 0.0f, gl = Q.gain * (1.0f + side), gr = Q.gain * (1.0f - side);
        if (S.nsp == 3)
            gl *= 0.8165f, gr *= 0.8165f;
        for (int i = 0; i < M; i++) {
            l[i] = MA(gl, W.v[i], l[i]);
            r[i] = MA(gr, W.v[i], r[i]);
        }
    }
    S.at = (S.at + M) & (DL - 1);
    if (!(sane(l, M, 1e4f) && sane(r, M, 1e4f))) {
        silence();
        S.clean = 0;
        for (int i = 0; i < M; i++)
            l[i] = r[i] = 0.0f;
    }
    up2(S.ul, hb_lo, HB_LO_N, l, M);
    up2(S.uh, hb_hi, HB_HI_N, l, N / 2);
    up2(S.vl, hb_lo, HB_LO_N, r, M);
    up2(S.vh, hb_hi, HB_HI_N, r, N / 2);

    float mix = S.mix, dmix = (clampf(params[P_MIX], 0.0f, 100.0f) * 0.01f - mix) * (0.25f / N);
    float dry = S.dry, ddry = ((on && !combo ? 1.0f : 0.0f) - dry) * (0.25f / N);
    for (int i = 0; i < N; i++) {
        float a = buf[2 * i], b = buf[2 * i + 1], p, q;
        if (combo) {
            float *z = S.r[0];                                      /* 3 nF into 138k, then Tone as a plain treble cut */
            z[0] = MA(0.05323f, l[i] - z[0], z[0]);
            z[1] = MA(0.05323f, r[i] - z[1], z[1]);
            z[2] = MA(Q.lpt, l[i] - z[0] - z[2], z[2]);
            z[3] = MA(Q.lpt, r[i] - z[1] - z[3], z[3]);
            p = z[2], q = z[3];
        } else {
            p = net(S.r[0], l[i], clampf(a, -64.0f, 64.0f) * dry);
            q = net(S.r[1], r[i], clampf(b, -64.0f, 64.0f) * dry);
        }
        buf[2 * i] = MA(mix, p, a);
        buf[2 * i + 1] = MA(mix, q, b);
        mix += dmix;
        dry += ddry;
    }
    S.mix = mix;
    S.dry = dry;
}
