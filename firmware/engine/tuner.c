/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The tuner. Two steps: the normalised square difference (McLeod) finds the period, an eighth and twentieth of the work per call; then the phase of the fundamental between windows that lie apart gives the pitch itself.
 * It works at 5.5 kHz and needs little enough to run beside the effects, so "Playing" uses the same measurement as the other modes. */
#include "engine.h"
enum { RING = 4096, W = 400, MAXLAG = 224, STEPS = 28 };
static float x[RING], line8[96 + N], nsdf[MAXLAG + 2]; static int xn, step, base, valid, last_n; static double w0, energy; static float show, prev; static float dc_x, dc_y, dc2_x, dc2_y; static pitch_t now; static int good, bad, silent;
/* decimation by 8: 96 taps, flat to 1.9 kHz, 80 dB down from 3.6 kHz */
#include "gen/tuner_fir.h"

float e_log2(float v) { union { float f; uint32_t u; } q = { v }; int e = (int)(q.u >> 23) - 127; q.u = (q.u & 0x7fffff) | 0x3f800000; double m = q.f; if (m > 1.41421356) { m *= .5; e++; } double z = (m - 1) / (m + 1), y = z * z; return (float)(e + 2.8853900817779268 * z * (1 + y * (1. / 3 + y * (.2 + y * (1. / 7 + y * (1. / 9 + y / 11)))))); }
static float exp2_(float v) { int i = (int)(v + (v < 0 ? -.5f : .5f)); float f = (v - (float)i) * .69314718f; union { uint32_t u; float f; } q = { (uint32_t)(127 + i) << 23 }; return q.f * (1 + f * (1 + f * (.5f + f * (1.f / 6 + f * (1.f / 24 + f * (1.f / 120 + f / 720)))))); }
static double sin_(double a) { double y = a * a; return a * (1 - y / 6 * (1 - y / 20 * (1 - y / 42 * (1 - y / 72 * (1 - y / 110 * (1 - y / 156 * (1 - y / 210))))))); }
static double cos_(double a) { double s = sin_(a * .5); return 1 - 2 * s * s; }
static float angle(float im, float re) {                                                       /* angle, in turns */
    float a = absf(im), b = absf(re), z = a < b ? a / b : b / (a > 1e-30f ? a : 1e-30f), y = z * z; float r = z * (0.159154824f + y * (-0.0530456069f + y * (0.0317403944f + y * (-0.0221098437f + y * (0.0152814398f + y * (-0.00881417031f + y * (0.00342323187f + y * (-0.000630273866f))))))));
    if (a >= b) r = .25f - r; if (re < 0) r = .5f - r; return im < 0 ? -r : r;
}
#define X(i) x[(i) & (RING - 1)]
static float ph[3]; static int fn, fd;                                                    /* phases of the three windows, their length and distance */
static void window(int k, int end, int n, double f) {                                         /* Hann window of n samples before `end`, against a wave of frequency f that runs on through all windows */
    double w = 6.283185307179586 * f; int s = end - n; double a = f * (double)(s - last_n); a -= (double)(int)a; a = (a < -.5 ? a + 1 : a) * 6.283185307179586; float c = (float)cos_(a), q = (float)sin_(a), cw = (float)cos_(w), sw = (float)sin_(w); double h = 6.283185307179586 / n; float hc = 1, hs = 0, chh = (float)cos_(h), sh = (float)sin_(h), re = 0, im = 0;
    for (int i = 0; i < n; i++) { float v = X(s + i) * (1 - hc); re += v * c; im -= v * q; float t = c * cw - q * sw; q = q * cw + c * sw; c = t; t = hc * chh - hs * sh; hs = hs * chh + hc * sh; hc = t; }
    ph[k] = angle(im, re);
}
static float wrap1(float a) { return a - (float)(int)(a + (a < 0 ? -.5f : .5f)); }

/* the curve between its points (it holds nothing above 2.7 kHz): 16 of them, Hann-weighted sinc in steps of 1/8 */
static float between(int i, int e) { const float *w = SINC[e]; float v = 0; if (i > 6 && i < MAXLAG - 8) { const float *n = nsdf + i - 7; for (int j = 0; j < 16; j += 4) v += w[j] * n[j] + w[j + 1] * n[j + 1] + w[j + 2] * n[j + 2] + w[j + 3] * n[j + 3]; return v; } for (int j = 0; j < 16; j++) { int k = i - 7 + j; if (k < 0) k = -k; if (k <= MAXLAG) v += w[j] * nsdf[k]; } return v; }
static float peak(int i, float *h) {                                                         /* the highest place within a step of i */
    float v[9]; int b = 1; for (int j = 0; j < 9; j++) { int q = 2 * j - 8 + 8 * i; v[j] = between(q >> 3, q & 7); } for (int j = 1; j < 8; j++) if (v[j] > v[b]) b = j;
    float a = v[b - 1], c = v[b + 1], d = a - 2 * v[b] + c, m = d < -1e-9f ? .5f * (a - c) / d : 0; m = m > 1 ? 1 : m < -1 ? -1 : m; *h = v[b] - .25f * (a - c) * m; return (float)i + ((float)(b - 4) + m) * .25f;
}

static void result(float f) {
    f *= 5512.5f; float c = 12 * e_log2(f / 440.f);
    if (good && absf(c - prev) > .5f) { if (++bad < 2) return; good = 0; }                     /* one stray value does not count */
    bad = 0; if (!good || absf(c - show) > .03f || good < 4) show = c; else show += (c - show) * .3f; prev = c; if (good < 99) good++; silent = 0;
}

void e_tuner(const float *in, int n, int ref) {
    (void)n; float *l8 = line8; for (int i = 0; i < 96; i++) l8[i] = l8[i + N]; for (int i = 0; i < N; i++) l8[96 + i] = in[2 * i];
    for (int i = 8; i <= N; i += 8) { const float *p = l8 + i, *q = p + 95, *f = FIR, *e = f + 48; float s = 0; do { s += f[0] * (p[0] + q[0]) + f[1] * (p[1] + q[-1]) + f[2] * (p[2] + q[-2]) + f[3] * (p[3] + q[-3]); p += 4; q -= 4; f += 4; } while (f != e); float y = s - dc_x + .977f * dc_y; dc_x = s; dc_y = y; float z = y - dc2_x + .977f * dc2_y; dc2_x = y; dc2_y = z; X(xn) = z; xn++; }
    if (step < STEPS) {
        if (!step) { base = xn - W - MAXLAG - 2; double e = 0; for (int i = 0; i < W; i++) { float v = X(base + i); e += (double)(v * v); } energy = 2 * e; nsdf[0] = 1; }
        int per = MAXLAG / STEPS; for (int t = step * per + 1; t <= (step + 1) * per; t++) {
            float s = 0; int a = base & (RING - 1), b = (base + t) & (RING - 1); if (a + W + MAXLAG < RING && b + W < RING) { const float *p = x + a, *q = x + b; for (int i = 0; i < W; i += 4) s += p[i] * q[i] + p[i + 1] * q[i + 1] + p[i + 2] * q[i + 2] + p[i + 3] * q[i + 3]; } else for (int i = 0; i < W; i++) s += X(base + i) * X(base + t + i);
            float o = X(base + t - 1), z = X(base + t + W - 1); energy += (double)(z * z - o * o); nsdf[t] = energy > 1e-12 ? (float)(2 * (double)s / energy) : 0;
        }
        step++; if (step < STEPS) return;
        valid = 0; if (energy > 2. * W * 1e-9) {                                               /* -90 dB */
            int t = 1; while (t < MAXLAG - 8 && nsdf[t] > 0) t++; float top = 0, h, p = 0, pp[8], ph8[8]; int c = 0; if (t < 2) t = 2;
            for (int i = t; i < MAXLAG - 8 && c < 8; i++) if (nsdf[i] > .4f && nsdf[i] >= nsdf[i - 1] && nsdf[i] >= nsdf[i + 1]) { pp[c] = peak(i, &h); ph8[c++] = h; if (h > top) top = h; }     /* the first eight peaks are enough: one of them is the period */
            if (top > .85f) for (int i = 0; i < c; i++) if (ph8[i] > .92f * top) { p = pp[i]; break; }
            if (p > 2) {
                float q = p; int k = 1; while (2 * q + 10 < MAXLAG) { float z = peak((int)(2 * q + .5f), &h); if (h < .7f * top) break; q = z; k *= 2; }      /* the peak at twice, four times ... the period says it more exactly */
                w0 = k / (double)q; valid = 1;
            }
        }
        if (valid) { fn = w0 > .03 ? 512 : w0 > .011 ? 768 : 1024; fd = fn / 2; last_n = xn; } return;
    }
    if (valid && step < STEPS + 3) { int k = step - STEPS; window(k, last_n - (k == 1 ? 24 : k == 2 ? fd : 0), fn, w0); step++; if (step < STEPS + 3) return; }
    step = 0;
    if (valid) { double d1 = (double)wrap1(ph[0] - ph[1]) * (1. / 24), d2; float w = wrap1(ph[0] - ph[2]); double guess = d1 * fd; int k = (int)(guess - (double)w + (guess - (double)w < 0 ? -.5 : .5)); d2 = ((double)w + k) / fd; if (d1 < .006 && d1 > -.006) result((float)(w0 + d2)); else valid = 0; }
    if (!valid && ++silent > 4) good = 0;
    float r = 12 * e_log2((float)ref / 440.f), c = show - r; int k = (int)(c + (c < 0 ? -.5f : .5f)); pitch_t p; p.ok = good >= 2; p.cents = (c - (float)k) * 100; p.hz = 440 * exp2_(show * (1.f / 12)); int s = ((k % 12) + 12) % 12, mid = 69 + k;
    static const char nm[] = "AABCCDDEFFGG"; static const uint8_t sh[] = { 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 1 }; p.note = (uint8_t)nm[s]; p.sharp = sh[s]; p.octave = (uint8_t)(mid / 12 - 1); now = p;
    RF(TUNE_OUT, 0) = p.hz; R8(TUNE_OUT, 4) = p.note; R8(TUNE_OUT, 5) = p.octave; R8(TUNE_OUT, 6) = p.octave; R8(TUNE_OUT, 7) = p.sharp; RF(TUNE_OUT, 8) = p.cents; R8(TUNE_OUT, 12) = p.ok;
}
void tuner_now(pitch_t *p) { *p = now; }
