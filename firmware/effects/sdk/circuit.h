/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A small general circuit solver for GP-200 pedal models (first user: range.c). Our own code.
 *
 * Include it once per separate circuit, after defining
 *   CK  name prefix         CN  number of nodes (1..CN; 0 is ground) plus one row per ideal op-amp
 *   CM  capacitors + inductors          CP  nonlinear ports
 *   CTYPE  a brace list of CP port types: CJ junction, CA antiparallel pair of equal junctions, CF one side of a JFET
 * It then provides the type CK_t and the functions CK_begin, _res, _rail, _in, _cap, _ind, _bjt, _dio, _pair, _jfet, _opamp, _finish, _step.
 *
 * Method. Nodal analysis with trapezoidal companions. Every nonlinear element is a scalar function f of ONE voltage: a bipolar
 * transistor (Ebers-Moll, both junctions) is two exponentials, a symmetrical square-law JFET two half parabolas, a diode one
 * exponential. All that is linear is folded into matrices once per knob move, in double precision:
 *     v = D x + E in + K f(v),   x' = A x + B in + C f(v),   out = L x + O in + P f(v)
 * and each sample needs only the CP by CP Newton iteration for v (companion form, logarithmic step limiting, as in fuzz.c).
 * States x are voltages: i = g (v - x) for a capacitor, x' = 2 v - x; an inductor has the opposite sign.
 * Everything is relative to the operating point, which _finish finds with the same iteration (capacitors open).
 * Units: V, mA, kOhm, uF, kH, ms.
 */
#ifndef GP_CIRCUIT_H
#define GP_CIRCUIT_H
#include <stddef.h>
#include "drive.h"

#define CVT 0.02585f
#define CLN2 0.693147180559945f
#define CLOG2E 1.442695040888963f
#define CKT (CLOG2E / CVT)
#define CMAXIT 12
#ifndef CTOL
#define CTOL 0.15f                                                  /* converged: step below this times n Vt */
#endif
#define COFF -15.0f                                                 /* log2 mA: a junction that carries less need not converge */
#define CROOM -7.0f                                                 /* log2 mA: below this a junction may step freely */
#define CPT(a, b) CPT_(a, b)
#define CPT_(a, b) a##_##b
#define CF_(n) CPT(CK, n)
enum { CJ, CA, CF };

INL float cmax(float a, float b)                 /* one instruction on the M7; a NaN loses */
{
#ifdef __arm__
    __asm__("vmaxnm.f32 %0, %0, %1" : "+t"(a) : "t"(b));
    return a;
#else
    return a > b ? a : b;
#endif
}

INL float cexp2(float a) { return fexp2(cmax(a, -120.0f)); }

INL float clog2(float x)                         /* log2, x > 0, within 0.01 */
{
    uint32_t b = dsp_bits(x);
    float m = dsp_float((b & 0x7FFFFFu) | 0x3F800000u);
    return (float)((int32_t)(b >> 23) - 128) + MA(MA(-0.34484843f, m, 2.02466578f), m, -0.67487759f);
}

static double clog2d(double x)                   /* log2 of a part value, to float accuracy */
{
    int e = 0;
    while (x < 1.0) { x *= 2.0; e--; }
    while (x >= 2.0) { x *= 0.5; e++; }
    double t = (x - 1.0) / (x + 1.0), u = t * t, s = 0.0;
    for (int k = 21; k > 0; k -= 2)
        s = s * u + 1.0 / k;
    return (double)e + 2.0 * t * s * 1.4426950408889634;
}

/* next junction voltage: the solved one, but climbing an exponential only by the logarithm of the step. a: exponent at u; k: slope */
INL float climit(float u, float w, float a, float k)
{
    float d = (w - u) * (k * CLN2);
    if (__builtin_expect(d > 1.5f, 0)) {
        float room = cmax((CROOM - a) * CLN2, 0.0f);
        if (d > room + 1.5f)
            return u + (room + clog2(1.0f + d - room) * CLN2) / (k * CLN2);
    }
    return w;
}
#endif

typedef struct {
    float A[CM][CM], B[CM], C[CM][CP], D[CP][CM], E[CP], K[CP][CP], L[CM], O, P[CP];
    float k[CP], la[CP], lb[CP], f0[CP];                            /* slope, exponents (JFET: -, overdrive), current at the bias */
    float x[CM], u[CP], w[CP];                                      /* states; next start; last solution */
    /* the netlist, collected between _begin and _finish */
    double G[CN][CN], g[CM], sg[CM], gt, vr[CN], vin[CN], inj[CN][CP], is[CP];
    double lu[CN][CN], rh[CN][CM + CP + 1], K0[CP][CP], e0[CP], vb[CP], dcs;
    int16_t ca[CM], cb[CM], pa[CP], pb[CP], n;                      /* n: next free op-amp row */
    int16_t its;
} CF_(t);

static const uint8_t CF_(ty)[CP] = CTYPE;

/* gt: 2/T per ms, nn: number of true nodes */
static void CF_(begin)(CF_(t) *restrict c, double gt, int nn)
{
    for (int i = 0; i < CN; i++) {
        for (int j = 0; j < CN; j++)
            c->G[i][j] = 0.0;
        for (int j = 0; j < CP; j++)
            c->inj[i][j] = 0.0;
        c->vr[i] = c->vin[i] = 0.0;
    }
    c->gt = gt;
    c->n = (int16_t)nn;
}

static void CF_(st)(double (*G)[CN], int a, int b, double g)
{
    if (a) G[a - 1][a - 1] += g;
    if (b) G[b - 1][b - 1] += g;
    if (a && b) {
        G[a - 1][b - 1] -= g;
        G[b - 1][a - 1] -= g;
    }
}

__attribute__((unused)) static void CF_(res)(CF_(t) *c, int a, int b, float r)          /* r <= 0: no such part */
{
    if (r > 0.0f)
        CF_(st)(c->G, a, b, 1.0 / (double)r);
}

__attribute__((unused)) static void CF_(rail)(CF_(t) *c, int a, float v, float r)       /* to a supply of v volts */
{
    if (r > 0.0f) {
        CF_(st)(c->G, a, 0, 1.0 / (double)r);
        c->vr[a - 1] += (double)v / (double)r;
    }
}

__attribute__((unused)) static void CF_(in)(CF_(t) *c, int a, float gain, float r)      /* the input signal, times gain, behind r */
{
    CF_(st)(c->G, a, 0, 1.0 / (double)r);
    c->vin[a - 1] += (double)gain / (double)r;
}

__attribute__((unused)) static void CF_(cap)(CF_(t) *c, int k, int a, int b, float v)
{
    c->ca[k] = (int16_t)a;
    c->cb[k] = (int16_t)b;
    c->g[k] = (double)v * c->gt;
    c->sg[k] = 1.0;
}

__attribute__((unused)) static void CF_(ind)(CF_(t) *c, int k, int a, int b, float v)
{
    c->ca[k] = (int16_t)a;
    c->cb[k] = (int16_t)b;
    c->g[k] = 1.0 / ((double)v * c->gt);
    c->sg[k] = -1.0;
}

static void CF_(port)(CF_(t) *c, int k, int a, int b, double is, float slope)
{
    c->pa[k] = (int16_t)a;
    c->pb[k] = (int16_t)b;
    c->is[k] = is;
    c->k[k] = slope;
}

INL void CF_(put)(CF_(t) *c, int a, int k, double v)
{
    if (a)
        c->inj[a - 1][k] += v;
}

/* ports k (base-emitter) and k + 1 (base-collector) */
__attribute__((unused)) static void CF_(bjt)(CF_(t) *c, int k, int cc, int b, int e, float is, float bf, float br)
{
    double f = 1.0 / (double)bf, r = 1.0 / (double)br;
    CF_(port)(c, k, b, e, (double)is, CKT);
    CF_(port)(c, k + 1, b, cc, (double)is, CKT);
    CF_(put)(c, b, k, -f);
    CF_(put)(c, cc, k, -1.0);
    CF_(put)(c, e, k, 1.0 + f);
    CF_(put)(c, b, k + 1, -r);
    CF_(put)(c, cc, k + 1, 1.0 + r);
    CF_(put)(c, e, k + 1, -1.0);
}

__attribute__((unused)) static void CF_(dio)(CF_(t) *c, int k, int a, int b, float is, float n)      /* also a pair, if the port's type is CA */
{
    CF_(port)(c, k, a, b, (double)is, CKT / n);
    CF_(put)(c, a, k, -1.0);
    CF_(put)(c, b, k, 1.0);
}

/* N-channel, id = beta ((vgs - vto)+^2 - (vgd - vto)+^2); ports k, k + 1; no gate current */
__attribute__((unused)) static void CF_(jfet)(CF_(t) *c, int k, int d, int g, int s, float beta, float vto)
{
    CF_(port)(c, k, g, s, (double)beta, -vto);
    CF_(port)(c, k + 1, g, d, (double)beta, -vto);
    CF_(put)(c, d, k, -1.0);
    CF_(put)(c, s, k, 1.0);
    CF_(put)(c, d, k + 1, 1.0);
    CF_(put)(c, s, k + 1, -1.0);
}

/* ideal: v(p) = v(m) through whatever current the output needs; vo: its output at p = m may not be asked for */
__attribute__((unused)) static void CF_(opamp)(CF_(t) *c, int p, int m, int o)
{
    int r = c->n++;
    if (p) c->G[r][p - 1] += 1.0;
    if (m) c->G[r][m - 1] -= 1.0;
    if (o) c->G[o - 1][r] += 1.0;
}

/* Gauss with partial pivoting on lu, nr right-hand sides in rh */
static void CF_(gauss)(CF_(t) *restrict c, int nr)
{
    for (int i = 0; i < CN; i++) {
        int p = i;
        double m = __builtin_fabs(c->lu[i][i]);
        for (int j = i + 1; j < CN; j++)
            if (__builtin_fabs(c->lu[j][i]) > m) {
                m = __builtin_fabs(c->lu[j][i]);
                p = j;
            }
        if (p != i) {
            for (int j = i; j < CN; j++) {
                double t = c->lu[i][j]; c->lu[i][j] = c->lu[p][j]; c->lu[p][j] = t;
            }
            for (int j = 0; j < nr; j++) {
                double t = c->rh[i][j]; c->rh[i][j] = c->rh[p][j]; c->rh[p][j] = t;
            }
        }
        double q = m > 1e-30 ? 1.0 / c->lu[i][i] : 0.0;
        for (int j = i + 1; j < CN; j++) {
            double f = c->lu[j][i] * q;
            if (f != 0.0) {
                for (int k = i + 1; k < CN; k++)
                    c->lu[j][k] = __builtin_fma(-f, c->lu[i][k], c->lu[j][k]);
                for (int k = 0; k < nr; k++)
                    c->rh[j][k] = __builtin_fma(-f, c->rh[i][k], c->rh[j][k]);
            }
        }
        c->lu[i][i] = q;
    }
    for (int i = CN - 1; i >= 0; i--)
        for (int k = 0; k < nr; k++) {
            double s = c->rh[i][k];
            for (int j = i + 1; j < CN; j++)
                s = __builtin_fma(-c->lu[i][j], c->rh[j][k], s);
            c->rh[i][k] = s * c->lu[i][i];
        }
}

INL double CF_(at)(const CF_(t) *c, int a, int b, int k)            /* voltage from a to b caused by right-hand side k */
{
    return (a ? c->rh[a - 1][k] : 0.0) - (b ? c->rh[b - 1][k] : 0.0);
}

/* The ports' voltages v for the open voltages p; fo: their currents */
INL int CF_(newton)(CF_(t) *restrict c, const float *restrict p, float *restrict v, float *restrict fo, const float (*restrict K)[CP], const int maxit)
{
    float u[CP];
#pragma GCC unroll 16
    for (int i = 0; i < CP; i++)
        u[i] = c->u[i];
    for (int it = 1;; it++) {
        float x[CP], y[CP], f[CP], g[CP], M[CP][CP], r[CP], n[CP];
#pragma GCC unroll 16
        for (int i = 0; i < CP; i++) {
            y[i] = 0.0f;
            if (CF_(ty)[i] == CF) {                                 /* half a parabola */
                float o = cmax(c->lb[i] + u[i], 0.0f);
                x[i] = c->la[i] * o;
                f[i] = MA(x[i], o, -c->f0[i]);
                g[i] = 2.0f * x[i];
            } else {
                x[i] = MA(u[i], c->k[i], c->la[i]);
                float e = cexp2(x[i]), q = e;
                if (CF_(ty)[i] == CA) {
                    y[i] = MA(-u[i], c->k[i], c->lb[i]);
                    float h = cexp2(y[i]);
                    q += h;
                    e -= h;
                }
                f[i] = e - c->f0[i];
                g[i] = q * (c->k[i] * CLN2);
            }
            r[i] = MA(-g[i], u[i], f[i]);                           /* Norton source */
        }
#pragma GCC unroll 16
        for (int i = 0; i < CP; i++) {
            float s = p[i];
#pragma GCC unroll 16
            for (int j = 0; j < CP; j++) {
                s = MA(K[i][j], r[j], s);
                M[i][j] = MA(-K[i][j], g[j], i == j ? 1.0f : 0.0f);
            }
            n[i] = s;
        }
#pragma GCC unroll 16
        for (int i = 0; i < CP; i++) {                              /* eliminate; the junctions' own resistances keep the diagonal above 1 */
            float q = M[i][i] = 1.0f / M[i][i];
#pragma GCC unroll 16
            for (int j = i + 1; j < CP; j++) {
                float m = M[j][i] * q;
#pragma GCC unroll 16
                for (int k = i + 1; k < CP; k++)
                    M[j][k] = MA(-m, M[i][k], M[j][k]);
                n[j] = MA(-m, n[i], n[j]);
            }
        }
#pragma GCC unroll 16
        for (int i = CP - 1; i >= 0; i--) {
#pragma GCC unroll 16
            for (int j = i + 1; j < CP; j++)
                n[i] = MA(-M[i][j], n[j], n[i]);
            n[i] *= M[i][i];
        }
        int ok = 1;
#pragma GCC unroll 16
        for (int i = 0; i < CP; i++) {
            float d = n[i] - u[i];
            int q;
            if (CF_(ty)[i] == CF) {
                q = __builtin_fabsf(d) < 0.02f || (u[i] + c->lb[i] < 0.0f && n[i] + c->lb[i] < 0.0f);
            } else {
                q = __builtin_fabsf(d * c->k[i]) < CTOL * CLOG2E || (x[i] < COFF && MA(n[i], c->k[i], c->la[i]) < COFF
                    && (CF_(ty)[i] != CA || (y[i] < COFF && MA(-n[i], c->k[i], c->lb[i]) < COFF)));
            }
            ok = ok && q;
        }
        if (ok || it == maxit) {
#pragma GCC unroll 16
            for (int i = 0; i < CP; i++) {
                v[i] = n[i];
                fo[i] = MA(g[i], n[i], r[i]);
                float d = n[i] - c->w[i];                           /* start the next sample where the last two point, not far up an exponential */
                c->w[i] = n[i];
                c->u[i] = CF_(ty)[i] == CF ? n[i] + d : n[i] + clampf(d, CF_(ty)[i] == CA ? -0.5f * CVT : -1e9f, 0.5f * CVT);
            }
            return it;
        }
#pragma GCC unroll 16
        for (int i = 0; i < CP; i++) {
            if (CF_(ty)[i] == CF)
                u[i] = n[i];
            else if (CF_(ty)[i] == CA && n[i] < u[i])
                u[i] = -climit(-u[i], -n[i], y[i], c->k[i]);
            else
                u[i] = climit(u[i], n[i], x[i], c->k[i]);
        }
    }
}

/* exponents and currents at the port voltages vb (absolute) */
static void CF_(offset)(CF_(t) *restrict c, const double *vb)
{
    for (int i = 0; i < CP; i++) {
        double v = vb ? vb[i] : 0.0;
        if (CF_(ty)[i] == CF) {
            c->la[i] = (float)c->is[i];
            c->lb[i] = (float)(v + (double)c->k[i]);
            float o = cmax(c->lb[i], 0.0f);
            c->f0[i] = vb ? c->la[i] * o * o : 0.0f;
        } else {
            double l = clog2d(c->is[i]);
            c->la[i] = (float)(l + v * (double)c->k[i]);
            c->lb[i] = (float)(l - v * (double)c->k[i]);
            c->f0[i] = vb ? cexp2(c->la[i]) - (CF_(ty)[i] == CA ? cexp2(c->lb[i]) : 0.0f) : CF_(ty)[i] == CA ? 0.0f : (float)c->is[i];
        }
        c->u[i] = c->w[i] = 0.0f;
    }
}

static __attribute__((noinline)) void CF_(rest)(CF_(t) *restrict c)  /* the operating point */
{
    float K[CP][CP], p[CP], v[CP], f[CP];
    double dv[CP];
    CF_(offset)(c, 0);
    for (int i = 0; i < CP; i++) {
        dv[i] = 0.0;
        if (CF_(ty)[i] == CJ && i + 1 < CP && c->pa[i] == c->pa[i + 1])
            c->u[i] = c->w[i] = (-4.0f - c->la[i]) / c->k[i];       /* a transistor: start with some base-emitter voltage */
        p[i] = (float)c->e0[i];
        for (int j = 0; j < CP; j++)
            K[i][j] = (float)c->K0[i][j];
    }
    for (int n = 0; n < 5; n++) {                                   /* the last ones polish */
        for (int i = 0; i < CP; i++)
            c->u[i] = c->w[i];
        CF_(newton)(c, p, v, f, (const float (*)[CP])K, 60);
    }
    for (int i = 0; i < CP; i++)
        dv[i] = (double)v[i];
    for (int i = 0; i < CP; i++)
        c->vb[i] = dv[i];
}

/* out: the output node, times gain. full: forget the signal; otherwise it stays on the capacitors and the bias moves without a sound. */
static __attribute__((noinline)) void CF_(finish)(CF_(t) *restrict c, int out, float gain, int full)
{
    double s = 0.0, w = 1.0;                                        /* has anything changed that moves the operating point? */
    for (int pass = 0; pass < 2; pass++) {
        const int nr = pass ? CM + CP + 1 : CP + 1, q = pass ? CM : 0;
        for (int i = 0; i < CN; i++) {
            for (int j = 0; j < CN; j++)
                c->lu[i][j] = c->G[i][j];
            for (int j = 0; j < CP; j++)
                c->rh[i][q + j] = c->inj[i][j];
            c->rh[i][q + CP] = pass ? c->vin[i] : c->vr[i];
        }
        for (int m = 0; m < CM; m++)
            CF_(st)(c->lu, c->ca[m], c->cb[m], pass ? c->g[m] : c->sg[m] > 0.0 ? 1e-7 : 1e6);
        if (pass) {
            for (int m = 0; m < CM; m++) {
                for (int i = 0; i < CN; i++)
                    c->rh[i][m] = 0.0;
                if (c->ca[m]) c->rh[c->ca[m] - 1][m] += c->sg[m] * c->g[m];
                if (c->cb[m]) c->rh[c->cb[m] - 1][m] -= c->sg[m] * c->g[m];
            }
        } else {
            for (int i = 0; i < CN; i++)
                for (int j = 0; j < CN; j++, w = w * 1.0000001 + 0.37)
                    s += c->lu[i][j] * w;
            for (int i = 0; i < CN; i++, w += 0.7)
                s += c->vr[i] * w;
            for (int i = 0; i < CP; i++, w += 0.7) {
                s += (c->is[i] * 1e3 + (double)c->k[i]) * w;
                for (int j = 0; j < CN; j++, w += 0.7)
                    s += c->inj[j][i] * w;
            }
            if (s == c->dcs && !full)
                continue;
            c->dcs = s;
        }
        CF_(gauss)(c, nr);
        if (!pass) {
            for (int i = 0; i < CP; i++) {
                for (int j = 0; j < CP; j++)
                    c->K0[i][j] = CF_(at)(c, c->pa[i], c->pb[i], j);
                c->e0[i] = CF_(at)(c, c->pa[i], c->pb[i], CP);
            }
            CF_(rest)(c);
            CF_(offset)(c, c->vb);
        }
    }
    for (int i = 0; i < CP; i++) {
        for (int m = 0; m < CM; m++)
            c->D[i][m] = (float)CF_(at)(c, c->pa[i], c->pb[i], m);
        for (int j = 0; j < CP; j++)
            c->K[i][j] = (float)CF_(at)(c, c->pa[i], c->pb[i], CM + j);
        c->E[i] = (float)CF_(at)(c, c->pa[i], c->pb[i], CM + CP);
    }
    for (int m = 0; m < CM; m++) {
        for (int j = 0; j < CM; j++)
            c->A[m][j] = (float)(2.0 * CF_(at)(c, c->ca[m], c->cb[m], j) - (m == j ? c->sg[m] : 0.0));
        for (int j = 0; j < CP; j++)
            c->C[m][j] = (float)(2.0 * CF_(at)(c, c->ca[m], c->cb[m], CM + j));
        c->B[m] = (float)(2.0 * CF_(at)(c, c->ca[m], c->cb[m], CM + CP));
        c->L[m] = gain * (float)CF_(at)(c, out, 0, m);
        if (full)
            c->x[m] = 0.0f;
    }
    for (int j = 0; j < CP; j++)
        c->P[j] = gain * (float)CF_(at)(c, out, 0, CM + j);
    c->O = gain * (float)CF_(at)(c, out, 0, CM + CP);
}

/* one sample */
INL float CF_(step)(CF_(t) *restrict c, float in)
{
    float p[CP], v[CP], f[CP], x[CM], y = c->O * in;
#pragma GCC unroll 32
    for (int m = 0; m < CM; m++)
        x[m] = c->x[m];
#pragma GCC unroll 16
    for (int i = 0; i < CP; i++) {
        float s = c->E[i] * in;
#pragma GCC unroll 32
        for (int m = 0; m < CM; m++)
            s = MA(c->D[i][m], x[m], s);
        p[i] = s;
    }
    c->its = (int16_t)CF_(newton)(c, p, v, f, (const float (*)[CP])c->K, CMAXIT);
#pragma GCC unroll 32
    for (int m = 0; m < CM; m++) {
        float s = c->B[m] * in;
#pragma GCC unroll 32
        for (int j = 0; j < CM; j++)
            s = MA(c->A[m][j], x[j], s);
#pragma GCC unroll 16
        for (int j = 0; j < CP; j++)
            s = MA(c->C[m][j], f[j], s);
        c->x[m] = s;
        y = MA(c->L[m], x[m], y);
    }
#pragma GCC unroll 16
    for (int j = 0; j < CP; j++)
        y = MA(c->P[j], f[j], y);
    return y;
}
#undef CK
#undef CN
#undef CM
#undef CP
#undef CTYPE
