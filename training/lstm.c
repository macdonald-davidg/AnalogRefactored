/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Forward and backward pass of the amps' small recurrent network on a PC, many short clips side by side (one lane each), with cheap curves the GPU library does not have.
 * gcc -O3 -march=native -ffast-math -fopenmp -shared -fPIC; used by fit.py.
 * Rows of a gate block: [i] f g o (without i when tied: i = 1 - f). Units may be split into groups that do not see each other's state.
 * curves: gates 0 logistic, 1 straight line cut at 0 and 1: 0.5 + 0.2 a, 2 smooth step 0.5 + u (0.75 - 0.25 u u) with u = a / 3.5 cut at -1 and 1;  others 0 tanh, 1 cubic u (1.5 - 0.5 u u) with u = a / 1.75 cut at -1 and 1, 2 straight line cut at -1 and 1 */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <xmmintrin.h>
#define FLUSH _mm_setcsr(_mm_getcsr() | 0x8040)                       /* tiny numbers count as zero, in every thread: a fading gradient is five times slower otherwise */
#define L 16
typedef float v[L] __attribute__((aligned(64)));
#define EACH for (int l = 0; l < L; l++)
static float mixin = 1;                                             /* 0: the smooth originals, 1: the cheap curves; training fades from one to the other */
void blend(float m) { mixin = m; }
static float tie = 0;                                               /* with four rows: 0 the input gate is its own, 1 it is 1 - f (then its row can go); training fades over */
void tied(float m) { tie = m; }
/* logistic and tanh to about 1e-6, in a form the compiler turns into eight at a time */
static inline float ex(float x)
{
    x = x < -30 ? -30 : x > 30 ? 30 : x;
    float t = x * 1.44269504f, n = floorf(t + 0.5f), r = (t - n) * 0.69314718f; union { int i; float f; } u; u.i = ((int)n + 127) << 23;
    return u.f * (1 + r * (1 + r * (0.5f + r * (0.16666667f + r * (0.04166667f + r * 0.00833333f)))));
}
static inline float lg(float x) { return 1 / (1 + ex(-x)); }
static inline float th(float x) { return 2 * lg(2 * x) - 1; }
static inline float cl(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
static inline void gate(int k, const float *restrict a, float *restrict y)
{
    if (k == 1) EACH y[l] = cl(0.5f + 0.2f * a[l], 0, 1);
    else if (k == 2) EACH { float u = cl(a[l] * (1 / 3.5f), -1, 1); y[l] = 0.5f + u * (0.75f - 0.25f * u * u); }
    if (k == 0 || mixin < 1) { const float m = k ? mixin : 0; if (!k) EACH y[l] = 0; EACH y[l] = m * y[l] + (1 - m) * lg(a[l]); }
}
static inline void curve(int k, const float *restrict a, float *restrict y)
{
    if (k == 1) EACH { float u = cl(a[l] * (1 / 1.75f), -1, 1); y[l] = u * (1.5f - 0.5f * u * u); }
    else if (k == 2) EACH y[l] = cl(a[l], -1, 1);
    if (k == 0 || mixin < 1) { const float m = k ? mixin : 0; if (!k) EACH y[l] = 0; EACH y[l] = m * y[l] + (1 - m) * th(a[l]); }
}
/* d: gradient at the output, turned into the gradient at the input; beyond a cut only what pulls back towards the slope passes (a little), so that no unit stays stuck */
#define PAST(u, lo, hi, in) ((u) > (hi) ? (d[l] > 0 ? 0.02f : 0) : (u) < (lo) ? (d[l] < 0 ? 0.02f : 0) : (in))
static inline void dgate(int k, const float *restrict a, float *restrict d)
{
    v s; EACH s[l] = 0;
    if (k == 1) EACH { float u = 0.5f + 0.2f * a[l]; s[l] = PAST(u, 0, 1, 0.2f); }
    else if (k == 2) EACH { float u = a[l] * (1 / 3.5f); s[l] = PAST(u, -1, 1, (0.75f / 3.5f) * (1 - u * u)); }
    if (k == 0 || mixin < 1) { const float m = k ? mixin : 0; EACH { float y = lg(a[l]); s[l] = m * s[l] + (1 - m) * y * (1 - y); } }
    EACH d[l] *= s[l];
}
static inline void dcurve(int k, const float *restrict a, float *restrict d)
{
    v s; EACH s[l] = 0;
    if (k == 1) EACH { float u = a[l] * (1 / 1.75f); s[l] = PAST(u, -1, 1, (1.5f / 1.75f) * (1 - u * u)); }
    else if (k == 2) EACH s[l] = PAST(a[l], -1, 1, 1);
    if (k == 0 || mixin < 1) { const float m = k ? mixin : 0; EACH { float y = th(a[l]); s[l] = m * s[l] + (1 - m) * (1 - y * y); } }
    EACH d[l] *= s[l];
}
/* T steps, H units in G groups, B lanes (a multiple of 16). W: R*H rows of H/G weights, wx: R*H, base: R*H x B, x: T x B, h: T x H x B (out).
 * s0/h0: H x B starting state, replaced by the last one. keep: room for backward, T x (R+2) x H x B floats, or NULL; each block of lanes keeps its part together */
typedef float V __attribute__((vector_size(32), aligned(32)));
typedef float U __attribute__((vector_size(32), aligned(4)));
#define LD(p) (*(const U *)(p))
#define P2 (L / 8)
#define FT 32                                                       /* backward: steps gathered before the weights' gradient is added up */
void fwd(int T, int H, int G, int R, int B, int kg, int kf, int kc, int ks, const float *W, const float *wx, const float *base, const float *x, float *h0, float *s0, float *hh, float *keep)
{
    int n = H / G, Q = R * H, f = R - 3; size_t K = (R + 2) * H * L;
#pragma omp parallel for schedule(static, 1)
    for (int b = 0; b < B; b += L) {
        FLUSH;
        v h[H], s[H], loc[(R + 2) * H], bb[Q], z[4], t; float *kp = keep ? keep + (size_t)b * T * (R + 2) * H : 0;
        for (int j = 0; j < H; j++) memcpy(h[j], h0 + j * B + b, sizeof(v)), memcpy(s[j], s0 + j * B + b, sizeof(v));
        for (int r = 0; r < Q; r++) memcpy(bb[r], base + r * B + b, sizeof(v));
        for (int i = 0; i < T; i++) {
            v *a = kp ? (v *)(kp + i * K) : loc; const float *xi = x + (size_t)i * B + b;
            for (int r = 0; r < Q; r += 2)
                for (int q = 0; q < L; q += 16) {
                    V X0 = LD(xi + q), X1 = LD(xi + q + 8), a0 = LD(bb[r] + q) + wx[r] * X0, a1 = LD(bb[r] + q + 8) + wx[r] * X1, b0 = LD(bb[r + 1] + q) + wx[r + 1] * X0, b1 = LD(bb[r + 1] + q + 8) + wx[r + 1] * X1;
                    const float *w = W + r * n, *y = W + (r + 1) * n; const v *g = h + r % H / n * n, *e = h + (r + 1) % H / n * n;
                    if (g == e) for (int j = 0; j < n; j++) { V p = LD(g[j] + q), k = LD(g[j] + q + 8); a0 += w[j] * p, a1 += w[j] * k, b0 += y[j] * p, b1 += y[j] * k; }
                    else for (int j = 0; j < n; j++) a0 += w[j] * LD(g[j] + q), a1 += w[j] * LD(g[j] + q + 8), b0 += y[j] * LD(e[j] + q), b1 += y[j] * LD(e[j] + q + 8);
                    *(U *)(a[r] + q) = a0, *(U *)(a[r] + q + 8) = a1, *(U *)(a[r + 1] + q) = b0, *(U *)(a[r + 1] + q + 8) = b1;
                }
            for (int j = 0; j < H; j++) {
                if (R == 4) gate(kg, a[j], z[0]);
                gate(kf, a[f * H + j], z[f]); curve(kc, a[(f + 1) * H + j], z[f + 1]); gate(kg, a[(f + 2) * H + j], z[f + 2]);
                if (R == 4 && tie > 0) EACH z[0][l] = (1 - tie) * z[0][l] + tie * (1 - z[1][l]);
                if (kp) memcpy(a[R * H + j], s[j], sizeof(v)), memcpy(a[(R + 1) * H + j], h[j], sizeof(v));
                if (R == 4) EACH s[j][l] = z[f][l] * s[j][l] + z[0][l] * z[f + 1][l]; else EACH s[j][l] = z[f][l] * s[j][l] + (1 - z[f][l]) * z[f + 1][l];
                curve(ks, s[j], t); EACH h[j][l] = z[f + 2][l] * t[l];
                memcpy(hh + ((size_t)i * H + j) * B + b, h[j], sizeof(v));
            }
        }
        for (int j = 0; j < H; j++) memcpy(h0 + j * B + b, h[j], sizeof(v)), memcpy(s0 + j * B + b, s[j], sizeof(v));
    }
}
static inline float hsum(V a) { float s = 0; for (int i = 0; i < 8; i++) s += a[i]; return s; }
/* dh: gradient at h, T x H x B; adds into gW, gwx (summed over the lanes) and gbase (per lane) */
void bwd(int T, int H, int G, int R, int B, int kg, int kf, int kc, int ks, const float *W, const float *x, const float *keep, const float *dh, float *gW, float *gwx, float *gbase)
{
    int n = H / G, Q = R * H, f = R - 3; size_t K = (R + 2) * H * L;
#pragma omp parallel for schedule(static, 1)
    for (int b = 0; b < B; b += L) {
        FLUSH;
        v dn[H], ds[H], gb[Q], (*D)[Q] = aligned_alloc(64, sizeof(v) * Q * FT); const v *kp = (const v *)(keep + (size_t)b * T * (R + 2) * H); float gw[Q * n], gx[Q];
        memset(dn, 0, sizeof dn); memset(ds, 0, sizeof ds); memset(gb, 0, sizeof gb); memset(gw, 0, sizeof gw); memset(gx, 0, sizeof gx);
        for (int i = T - 1; i >= 0; i--) {
            const v *k = (const v *)((const float *)kp + i * K); v *da = D[i % FT];
            for (int j = 0; j < H; j++) {
                const float *af = k[f * H + j], *ag = k[(f + 1) * H + j], *ao = k[(f + 2) * H + j], *sp = k[R * H + j], *de = dh + ((size_t)i * H + j) * B + b;
                v zi, zf, zg, zo, s, t, d, u; gate(kf, af, zf); curve(kc, ag, zg); gate(kg, ao, zo);
                if (R == 4) { gate(kg, k[j], zi); EACH zi[l] = (1 - tie) * zi[l] + tie * (1 - zf[l]); } else EACH zi[l] = 1 - zf[l];
                EACH s[l] = zf[l] * sp[l] + zi[l] * zg[l]; curve(ks, s, t);
                EACH d[l] = de[l] + dn[j][l]; EACH u[l] = d[l] * zo[l]; dcurve(ks, s, u); EACH u[l] += ds[j][l];
                float *restrict o = da[(f + 2) * H + j]; EACH o[l] = d[l] * t[l]; dgate(kg, ao, o);
                float *restrict g = da[(f + 1) * H + j]; EACH g[l] = u[l] * zi[l]; dcurve(kc, ag, g);
                float *restrict ff = da[f * H + j]; if (R == 4) { EACH ff[l] = u[l] * (sp[l] - tie * zg[l]); float *restrict ii = da[j]; EACH ii[l] = (1 - tie) * u[l] * zg[l]; dgate(kg, k[j], ii); } else EACH ff[l] = u[l] * (sp[l] - zg[l]);
                dgate(kf, af, ff); EACH ds[j][l] = u[l] * zf[l];
            }
            for (int j = 0; j < H; j += 2) {                        /* back through the weights: W' da */
                int g = j / n; V a0 = {0}, a1 = {0}, b0 = {0}, b1 = {0}; int j1 = j + 1, same = j1 / n == g;
                for (int c = 0; c < R; c++)
                    for (int r = c * H + g * n; r < c * H + g * n + n; r++) { const V p = LD(da[r]), q = LD(da[r] + 8); float w = W[r * n + j % n]; a0 += w * p, a1 += w * q; if (same) { float y = W[r * n + j1 % n]; b0 += y * p, b1 += y * q; } }
                if (!same) for (int c = 0; c < R; c++) for (int r = c * H + (g + 1) * n; r < c * H + (g + 2) * n; r++) { float y = W[r * n + j1 % n]; b0 += y * LD(da[r]), b1 += y * LD(da[r] + 8); }
                *(U *)dn[j] = a0, *(U *)(dn[j] + 8) = a1, *(U *)dn[j1] = b0, *(U *)(dn[j1] + 8) = b1;
            }
            if (i % FT == 0) {
                int e = i + FT < T ? i + FT : T;
                for (int r = 0; r < Q; r++) {
                    int g0 = r % H / n * n; V q0 = {0}, q1 = {0}, z = {0};
                    for (int m = i; m < e; m++) { V p = LD(D[m - i][r]), q = LD(D[m - i][r] + 8); const float *xi = x + (size_t)m * B + b; q0 += p, q1 += q, z += p * LD(xi) + q * LD(xi + 8); }
                    *(U *)gb[r] += q0, *(U *)(gb[r] + 8) += q1, gx[r] += hsum(z);
                    for (int j = 0; j < n; j += 4) {
                        V s[4] = { {0} }; int w = n - j < 4 ? n - j : 4;
                        for (int m = i; m < e; m++) { V p = LD(D[m - i][r]), q = LD(D[m - i][r] + 8); const v *hp = (const v *)((const float *)kp + m * K) + (R + 1) * H + g0 + j; for (int c = 0; c < w; c++) s[c] += p * LD(hp[c]) + q * LD(hp[c] + 8); }
                        for (int c = 0; c < w; c++) gw[r * n + j + c] += hsum(s[c]);
                    }
                }
            }
        }
#pragma omp critical
        for (int r = 0; r < Q; r++) { gwx[r] += gx[r]; for (int j = 0; j < n; j++) gW[r * n + j] += gw[r * n + j]; }
        for (int r = 0; r < Q; r++) memcpy(gbase + r * B + b, gb[r], sizeof(v));
        free(D);
    }
}
/* the filter behind the network: y = f * u, both T x B; and its gradients */
void fir(int T, int B, int K, const float *f, const float *restrict u, float *restrict y)
{
#pragma omp parallel for schedule(static)
    for (int b = 0; b < B; b += L)
        for (int i = 0; i < T; i++) {
            V a = {0}, c = {0};
            for (int k = 0; k < K && k <= i; k++) { const float *q = u + (size_t)(i - k) * B + b; a += f[k] * LD(q), c += f[k] * LD(q + 8); }
            *(U *)(y + (size_t)i * B + b) = a, *(U *)(y + (size_t)i * B + b + 8) = c;
        }
}
void firb(int T, int B, int K, const float *f, const float *restrict u, const float *restrict d, float *restrict du, float *restrict df)
{
#pragma omp parallel for schedule(static)
    for (int b = 0; b < B; b += L) {
        FLUSH;
        V s[K]; memset(s, 0, sizeof s);
        for (int i = 0; i < T; i++) {
            V a = {0}, c = {0}; const V p = LD(d + (size_t)i * B + b), r = LD(d + (size_t)i * B + b + 8);
            for (int k = 0; k < K && k < T - i; k++) { const float *q = d + (size_t)(i + k) * B + b; a += f[k] * LD(q), c += f[k] * LD(q + 8); }
            for (int k = 0; k < K && k <= i; k++) { const float *q = u + (size_t)(i - k) * B + b; s[k] += p * LD(q) + r * LD(q + 8); }
            *(U *)(du + (size_t)i * B + b) = a, *(U *)(du + (size_t)i * B + b + 8) = c;
        }
#pragma omp critical
        for (int k = 0; k < K; k++) df[k] += hsum(s[k]);
    }
}
