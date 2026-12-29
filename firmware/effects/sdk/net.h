/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A general circuit solver for GP-200 pedal models, second form (first user: blues.c). Our own code.
 *
 * The method is circuit.h's (read its header): everything linear is folded into matrices in double precision when a knob moves, each
 * sample iterates only on the junction voltages. circuit.h makes a full copy of itself per circuit; here one builder serves all circuits
 * of a module, so that a pedal of several stages fits the slot. circuit.h stays as it is for range.c.
 *
 * Define before including: NET_N nodes plus ideal op-amps, NET_M capacitors and inductors, NET_P ports (the largest circuit's).
 * Then include net_newton.h once per arrangement of ports. In design(): net_begin, the parts, net_finish; per sample net_step.
 * States x are voltages: i = g (v - x), x' = 2 v - x; an inductor has the opposite sign. Units: V, mA, kOhm, uF, kH, ms.
 */
#ifndef GP_NET_H
#define GP_NET_H
#include <stddef.h>
#include "drive.h"

#define CVT 0.02585f
#define CLN2 0.693147180559945f
#define CLOG2E 1.442695040888963f
#define CKT (CLOG2E / CVT)
#ifndef CMAXIT
#define CMAXIT 24                                                   /* a rare worst case; one or two are usual */
#endif
#ifdef NET_RESCUE
#define CSTUCK 48
#else
#define CSTUCK 3
#endif
#ifndef CSLOW
#define CSLOW 5                                                     /* from this iteration on, slow and safe steps */
#endif
#ifndef CTOL
#ifdef NET_CUR
#define CTOL 0.3f                                                   /* the error after such a step is its square: 60 dB and more below the sound */
#endif
#endif
#ifndef CTOL
#define CTOL 0.15f                                                  /* converged: step below this times n Vt */
#endif
#ifdef NET_CUR                                                      /* its work on a knob move lies in the SDRAM, where size does not matter */
#define NET_COLD __attribute__((noinline, optimize("O2")))
#else
#define NET_COLD __attribute__((noinline))
#endif
#ifdef NET_CUR
#define CSHIFT -4.179927997f                                        /* exponents carry log2 of cexpn's factor */
#else
#define CSHIFT 0.0f
#endif
#define COFF (-15.0f + CSHIFT)                                      /* log2 mA: a junction that carries less need not converge */
#define CROOM (-7.0f + CSHIFT)                                      /* log2 mA: below this a junction may step freely */
#define CPT(a, b) CPT_(a, b)
#define CPT_(a, b) a##_##b
enum { CJ, CA, CF, CV };                                            /* port types: junction, antiparallel pair, one side of a JFET; a conductance that the module changes as it plays */

INL float cmax(float a, float b)                 /* one instruction on the M7; a NaN loses */
{
#ifdef __arm__
    __asm__("vmaxnm.f32 %0, %0, %1" : "+t"(a) : "t"(b));
    return a;
#else
    return a > b ? a : b;
#endif
}

#ifdef NET_RESCUE
INL float cmin(float a, float b)                 /* the same, the smaller one */
{
#ifdef __arm__
    __asm__("vminnm.f32 %0, %0, %1" : "+t"(a) : "t"(b));
    return a;
#else
    return a < b ? a : b;
#endif
}

INL float cexp2(float a) { return fexp2(cmax(cmin(a, 100.0f), -120.0f)); }       /* a far overshoot stays a number */
#else
INL float cexp2(float a) { return fexp2(cmax(a, -120.0f)); }
#endif

#ifdef NET_CUR
/* 2^(x - CSHIFT), x at least -120 and not far above 100, relative error 7.5e-05: rounds to the nearest integer by adding a large number, which leaves it in the low bits;
 * the cubic as a product, its leading factor is in CSHIFT */
INL float cexpn(float x)
{
    x = cmax(x, -120.0f);
    float z = x + 12582912.0f, f = x - (z - 12582912.0f);
    float p = (f + 2.33833902f) * (f * (f + 2.05904595f) + 7.75077248f);
    return dsp_float(dsp_bits(p) + (dsp_bits(z) << 23));
}
static __attribute__((noinline, optimize("Os"))) float cexp0(float x) { return cexpn(cmin(x, 100.0f)); }
                                                                                   /* the currents at rest: the same function as while playing, or silence is not silent */
#else
#define cexp0 cexp2
#endif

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

typedef struct {
    float K[NET_P][NET_P], k[NET_P], la[NET_P], lb[NET_P], f0[NET_P];   /* slope, exponents (JFET: -, overdrive), current at the bias */
    float u[NET_P], w[NET_P];                                       /* next start; last solution */
#ifdef NET_CUR
    float pi[NET_P];                                                /* what the idle ports' missing rest currents do */
    float r[NET_P], p0[NET_P], ko[NET_P];                           /* u at rest; that and pi, for the open voltages; the junction's slope */
#elif defined NET_RESCUE
    float pl[NET_P];                                                /* the open voltages it belongs to */
#endif
} port_t;
#ifdef NET_CUR
static void net_bias(port_t *restrict, const uint8_t *restrict, const int, const float *restrict, float *restrict);
#endif
#ifdef NET_COUNT
int net_its[64];                                                    /* how often each number of iterations was used; [0]: no solution */
#endif
#ifdef NET_CUR
typedef int newton_t;                                               /* net_cur.h: how many ports are not idle */
#else
typedef int (*newton_t)(port_t *restrict, const float *restrict, float *restrict, float *restrict, int);
#endif

typedef struct {
    float A[NET_M][NET_M], B[NET_M], C[NET_M][NET_P], D[NET_P][NET_M], E[NET_P], L[NET_M], O, Q[NET_P], x[NET_M];
    port_t j;
#ifdef NET_TAP
    float Lt[NET_M], Qt[NET_P], To, cqt;                            /* a second output */
#endif
#ifdef NET_CUR
    float ci[NET_M], cq;                                            /* what the idle ports' missing rest currents do to the states and the output */
#endif
    float P[NET_P];                                                 /* saturation currents, to notice a change */
    float K0[NET_P][NET_P + 1], vb[NET_P];                          /* what the junctions see at rest; their rest voltages */
    uint32_t hash;
    int fails;                                                      /* samples in a row without a solution */
#ifdef NET_MODAL
    float T[NET_M][NET_M];                                          /* a capacitor's voltage is sum(T[m][k] x[k]): see net_modes */
#endif
#ifdef NET_TURN
    float t[NET_M + NET_P + 1][NET_M + NET_P + 1], tg;              /* see net_turn */
#endif
} net_t;

static struct {                                                     /* the builder: one netlist at a time */
    double G[NET_N][NET_N], g[NET_M], gt, vr[NET_N], vin[NET_N], inj[NET_N][NET_P], is[NET_P];
#ifdef NET_S
    int32_t ns, sh[NET_S][2];                                       /* frozen capacitors */
#endif
    float sg[NET_M], k[NET_P];
    int8_t ca[NET_M], cb[NET_M], pa[NET_P], pb[NET_P], ty[NET_P];
#ifdef NET_RESCUE
    int8_t be[NET_P];                                               /* a base-emitter junction, for the first guess */
#endif
    int n, m, p;
    union {
        double lu[NET_N][NET_N];
#ifdef NET_CUR
        double k0[NET_P][NET_P];                                    /* K for the rare cases, see net_cur.h; made anew before each use */
#endif
#ifdef NET_MODAL
        struct {                                                    /* net_modes: the new A; from voltages to states, and back; what goes into the states */
            double S[NET_M][NET_M], F[NET_M][NET_M], H[NET_M][NET_M], Z[NET_M][NET_P + 1];
        };
#endif
    };
    double rh[NET_N][NET_M + NET_P + 1];
} W;

#ifdef NET_RESCUE
#pragma GCC push_options
#pragma GCC optimize("Os")                                         /* knob moves only: small, not fast */
#endif
/* gt: 2/T per ms; nn: number of true nodes, 1..nn; 0 is ground */
static void net_begin(double gt, int nn)
{
    uint32_t *q = (uint32_t *)(void *)&W;
    for (unsigned i = 0; i < offsetof(__typeof__(W), lu) / 4; i++)
        q[i] = 0;
    W.gt = gt;
    W.n = nn;
}

static void net_st(double (*G)[NET_N], int a, int b, double g)
{
    if (a) G[a - 1][a - 1] += g;
    if (b) G[b - 1][b - 1] += g;
    if (a && b) {
        G[a - 1][b - 1] -= g;
        G[b - 1][a - 1] -= g;
    }
}

__attribute__((noinline, unused)) static void net_res(int a, int b, float r)    /* r <= 0: no such part */
{
    if (r > 0.0f)
        net_st(W.G, a, b, 1.0 / (double)r);
}

__attribute__((noinline, unused)) static void net_rail(int a, float v, float r) /* to a supply of v volts */
{
    if (r > 0.0f) {
        net_res(a, 0, r);
        W.vr[a - 1] += (double)v / (double)r;
    }
}

/* the input signal, times gain, on a direct voltage of dc volts, behind a very small resistance */
__attribute__((unused)) static void net_in(int a, float gain, float dc)
{
    net_rail(a, dc, 1e-6f);
    W.vin[a - 1] += (double)gain * 1e6;
}

__attribute__((noinline, unused)) static void net_cap(int a, int b, float v)    /* v 0: no such part, but it keeps its number */
{
    int k = W.m++;
    W.ca[k] = (int8_t)a;
    W.cb[k] = (int8_t)b;
    W.g[k] = (double)v * W.gt;
    W.sg[k] = 1.0f;
}

#ifdef NET_S
/* a capacitor so large that its voltage stays at the bias: open for the bias, a wire for the signal, and no state */
__attribute__((noinline, unused)) static void net_short(int a, int b, float v)
{
    if (v > 0.0f) {
        W.sh[W.ns][0] = a;
        W.sh[W.ns++][1] = b;
    }
}
#endif

__attribute__((unused)) static void net_ind(int a, int b, float v)
{
    net_cap(a, b, v);
    W.g[W.m - 1] = 1.0 / W.g[W.m - 1];
    W.sg[W.m - 1] = -1.0f;
}

static int net_port(int ty, int a, int b, float is, float slope)
{
    int k = W.p++;
    W.ty[k] = (int8_t)ty;
    W.pa[k] = (int8_t)a;
    W.pb[k] = (int8_t)b;
    W.is[k] = (double)is;
    W.k[k] = slope;
    return k;
}

static void net_put(int a, int k, double v)
{
    if (a)
        W.inj[a - 1][k] += v;
}

/* two ports: base-emitter, base-collector. pol 1 NPN, -1 PNP */
__attribute__((unused)) static void net_bjt(int pol, int c, int b, int e, float is, float bf, float br)
{
    double f = pol / (double)bf, r = pol / (double)br, o = pol;
    int k = net_port(CJ, pol > 0 ? b : e, pol > 0 ? e : b, is, CKT);
    net_port(CJ, pol > 0 ? b : c, pol > 0 ? c : b, is, CKT);
    net_put(b, k, -f);
    net_put(c, k, -o);
    net_put(e, k, o + f);
    net_put(b, k + 1, -r);
    net_put(c, k + 1, o + r);
    net_put(e, k + 1, -o);
}

__attribute__((unused)) static void net_dio(int ty, int a, int b, float is, float n)    /* CJ one diode, CA a pair */
{
    int k = net_port(ty, a, b, is, CKT / n);
    net_put(a, k, -1.0);
    net_put(b, k, 1.0);
}

/* N-channel JFET that stays in saturation: one port, id = beta (vgs - vto)+^2 */
__attribute__((unused)) static void net_jsat(int d, int g, int s, float beta, float vto)
{
    int k = net_port(CF, g, s, beta, -vto);
    net_put(d, k, -1.0);
    net_put(s, k, 1.0);
}

__attribute__((unused)) static void net_opamp(int p, int m, int o)  /* ideal: v(p) = v(m) through whatever current the output needs */
{
    int r = W.n++;
    if (p) W.G[r][p - 1] += 1.0;
    if (m) W.G[r][m - 1] -= 1.0;
    if (o) W.G[o - 1][r] += 1.0;
}

static NET_COLD void net_gauss(int nr)             /* with partial pivoting; nr right-hand sides */
{
    const int n = W.n;
    for (int i = 0; i < n; i++) {
        int p = i;
        double m = __builtin_fabs(W.lu[i][i]);
        for (int j = i + 1; j < n; j++)
            if (__builtin_fabs(W.lu[j][i]) > m) {
                m = __builtin_fabs(W.lu[j][i]);
                p = j;
            }
        if (p != i) {
            for (int j = i; j < n; j++) {
                double t = W.lu[i][j]; W.lu[i][j] = W.lu[p][j]; W.lu[p][j] = t;
            }
            for (int j = 0; j < nr; j++) {
                double t = W.rh[i][j]; W.rh[i][j] = W.rh[p][j]; W.rh[p][j] = t;
            }
        }
        double q = m > 1e-30 ? 1.0 / W.lu[i][i] : 0.0;
        for (int j = i + 1; j < n; j++) {
            double f = W.lu[j][i] * q;
            if (f != 0.0) {
                for (int k = i + 1; k < n; k++)
                    W.lu[j][k] = __builtin_fma(-f, W.lu[i][k], W.lu[j][k]);
                for (int k = 0; k < nr; k++)
                    W.rh[j][k] = __builtin_fma(-f, W.rh[i][k], W.rh[j][k]);
            }
        }
        W.lu[i][i] = q;
    }
    for (int i = n - 1; i >= 0; i--) {
        for (int j = i + 1; j < n; j++) {
            double f = W.lu[i][j];
            if (f != 0.0)
                for (int k = 0; k < nr; k++)
                    W.rh[i][k] = __builtin_fma(-f, W.rh[j][k], W.rh[i][k]);
        }
        for (int k = 0; k < nr; k++)
            W.rh[i][k] *= W.lu[i][i];
    }
}

static __attribute__((noinline)) float net_at(int a, int b, int k, double s)    /* s times the voltage from a to b caused by right-hand side k */
{
    return (float)(s * ((a ? W.rh[a - 1][k] : 0.0) - (b ? W.rh[b - 1][k] : 0.0)));
}

static void net_solve(int ac)                                       /* right-hand sides: ports, then ac ? input, capacitors : supplies */
{
    for (int i = 0; i < W.n; i++) {
        for (int j = 0; j < W.n; j++)
            W.lu[i][j] = W.G[i][j];
        for (int j = 0; j < W.p; j++)
            W.rh[i][j] = W.inj[i][j];
        W.rh[i][W.p] = ac ? W.vin[i] : W.vr[i];
        for (int m = 0; m < W.m; m++)
            W.rh[i][W.p + 1 + m] = 0.0;
    }
    for (int m = 0; m < W.m; m++) {
        int a = W.ca[m], b = W.cb[m];
        double s = (double)W.sg[m] * W.g[m];
#ifdef NET_TURN
        if (m >= NET_M - 2)
            s = 1.0;
#endif
        net_st(W.lu, a, b, ac ? W.g[m] : W.sg[m] > 0.0f ? 1e-7 : 1e6);
        if (a) W.rh[a - 1][W.p + 1 + m] += s;
        if (b) W.rh[b - 1][W.p + 1 + m] -= s;
    }
#ifdef NET_S
    for (int i = 0; i < W.ns; i++)
        if (ac)
            net_st(W.lu, W.sh[i][0], W.sh[i][1], 1e6);
        else
            net_st(W.lu, W.sh[i][0], W.sh[i][1], 1e-7);
#endif
    net_gauss(ac ? W.p + 1 + W.m : W.p + 1);
}

static void net_offset(port_t *c, const float *vb)                  /* exponents and currents at the port voltages vb (absolute), or for a cold start */
{
    for (int i = 0; i < W.p; i++) {
        double v = vb ? (double)vb[i] : 0.0;
        c->k[i] = W.k[i];
        if (W.ty[i] == CF) {
            c->la[i] = (float)W.is[i];
            c->lb[i] = (float)(v + (double)W.k[i]);
            float o = cmax(c->lb[i], 0.0f);
            c->f0[i] = vb ? c->la[i] * o * o : 0.0f;
        } else if (W.ty[i] == CV) {
            c->la[i] = (float)W.is[i];
            c->lb[i] = 0.0f;
            c->f0[i] = (float)(W.is[i] * v);
        } else {
            double l = clog2d(W.is[i]);
#ifdef NET_CUR
            l += (double)CSHIFT;
#endif
            c->la[i] = (float)(l + v * (double)W.k[i]);
            c->lb[i] = (float)(l - v * (double)W.k[i]);
            c->f0[i] = vb ? cexp0(c->la[i]) - (W.ty[i] == CA ? cexp0(c->lb[i]) : 0.0f) : W.ty[i] == CA ? 0.0f : (float)W.is[i];
        }
        c->u[i] = c->w[i] = 0.0f;
#if defined NET_RESCUE && !defined NET_CUR
        c->pl[i] = 0.0f;
#endif
    }
}

#ifdef NET_TURN
/* One pot that moves all the time (a wah under the foot) and carries no direct current: a full build takes twice as long as a block of sound. So the matrices are built once with the pot in its middle; another position
 * is then a matter of two conductances, exactly, by the formula for a change of rank two. The two halves of its track are entered as the last two "capacitors", of no size: that way the matrices already say what a current
 * through either does and what voltage it sees. g0, g1: the halves' conductances; anew: the matrices have just been built, tg being both conductances then. */
static __attribute__((noinline)) void net_turn(net_t *restrict c, float g0, float g1, int anew)
{
    enum { X = NET_M - 2, Y = NET_M - 1, Z = NET_M + NET_P };
    for (int i = 0; anew && i <= Z; i++)
        for (int k = 0; k <= Z; k++) {
            const int p = i - NET_M, q = k - NET_M;
            c->t[i][k] = q < 0 ? (p < 0 ? c->A[i][k] : p < NET_P ? c->D[p][k] : c->L[k]) : q < NET_P ? (p < 0 ? c->C[i][q] : p < NET_P ? c->j.K[p][q] : c->Q[q]) : p < 0 ? c->B[i] : p < NET_P ? c->E[p] : c->O;
        }
    float d0 = 0.5f * (g0 - c->tg), d1 = 0.5f * (g1 - c->tg), a = MA(c->t[X][X] + 1.0f, d0, 1.0f), b = c->t[X][Y] * d1, e = c->t[Y][X] * d0, f = MA(c->t[Y][Y] + 1.0f, d1, 1.0f), q = -1.0f / MA(a, f, -(b * e));
    d0 *= q;
    d1 *= q;
    for (int i = 0; i <= Z; i++) {
        const int p = i - NET_M;
        const float r0 = c->t[i][X] * d0, r1 = c->t[i][Y] * d1, u = r0 * f - r1 * e, w = r1 * a - r0 * b;
        float y[NET_M + NET_P + 1];
        for (int k = 0; k <= Z; k++)
            y[k] = MA(u, c->t[X][k], MA(w, c->t[Y][k], c->t[i][k]));
        float *l = p < 0 ? c->A[i] : p < NET_P ? c->D[p] : c->L, *m = p < 0 ? c->C[i] : p < NET_P ? c->j.K[p] : c->Q;
        for (int k = 0; k < NET_M; k++)
            l[k] = y[k];
        for (int k = 0; k < NET_P; k++)
            m[k] = y[NET_M + k];
        *(p < 0 ? &c->B[i] : p < NET_P ? &c->E[p] : &c->O) = y[Z];
    }
}
#endif

#ifdef NET_MODAL
/* Other states for the same circuit. With each capacitor's voltage times the root of its conductance, a network of resistors and capacitors has a symmetric A, and turning the axes to its
 * eigenvectors leaves nothing of A but its diagonal: each state is one time constant of the circuit, and depends on no other. Exact, not an approximation; n * n products fewer per sample.
 * Capacitors that hang together both ways form a group; one whose A is not symmetric (a loop through an op-amp) stays as it was, and so does what goes one way from group to group.
 * Householder's reduction to three diagonals, then QL steps with shifts: a third of the time of Jacobi's rotations on a knob move. The code lies in the SDRAM (build/effects.py, COLD). */
static double net_root(double x)
{
#ifdef __arm__
    __asm__("vsqrt.f64 %P0, %P1" : "=w"(x) : "w"(x));
    return x;
#else
    return __builtin_sqrt(x);
#endif
}

static NET_COLD void net_axes(const int8_t *restrict at, const int n)   /* W.S among the states at[]: its eigenvectors go into W.F and W.H, and only its diagonal stays */
{
    double a[NET_M][NET_M], d[NET_M], e[NET_M];
    uint32_t in = 0;
    if (n > NET_M)
        __builtin_unreachable();                                   /* for the compiler's warnings */
    for (int i = 0; i < n; i++)
        for (int j = 0; j < n; j++) {
            a[i][j] = W.S[at[i]][at[j]];
            W.S[at[i]][at[j]] = 0.0;
        }
    for (int i = n - 1; i > 0; i--) {
        const int l = i - 1;
        double h = 0.0, f = 0.0, g;
        for (int k = 0; k < l; k++)
            h = __builtin_fma(a[i][k], a[i][k], h);
        e[i] = a[i][l];
        if (h < 1e-26) {                                            /* three diagonals here already */
            d[i] = 0.0;
            continue;
        }
        h = __builtin_fma(a[i][l], a[i][l], h);
        g = a[i][l] > 0.0 ? -net_root(h) : net_root(h);
        e[i] = g;
        h = __builtin_fma(-a[i][l], g, h);
        a[i][l] -= g;
        const double o = 1.0 / h;
        for (int j = 0; j <= l; j++) {
            a[j][i] = a[i][j] * o;
            g = 0.0;
            for (int k = 0; k <= j; k++)
                g = __builtin_fma(a[j][k], a[i][k], g);
            for (int k = j + 1; k <= l; k++)
                g = __builtin_fma(a[k][j], a[i][k], g);
            e[j] = g * o;
            f = __builtin_fma(e[j], a[i][j], f);
        }
        g = f * 0.5 * o;
        for (int j = 0; j <= l; j++) {
            const double u = a[i][j], v = e[j] = __builtin_fma(-g, u, e[j]);
            for (int k = 0; k <= j; k++)
                a[j][k] = __builtin_fma(-u, e[k], __builtin_fma(-v, a[i][k], a[j][k]));
        }
        d[i] = h;
    }
    d[0] = 0.0;
    for (int i = 0; i < n; i++) {
        if (d[i] != 0.0)
            for (int j = 0; j < i; j++) {
                double g = 0.0;
                for (int k = 0; k < i; k++)
                    g = __builtin_fma(a[i][k], a[k][j], g);
                for (int k = 0; k < i; k++)
                    a[k][j] = __builtin_fma(-g, a[k][i], a[k][j]);
            }
        d[i] = a[i][i];
        a[i][i] = 1.0;
        for (int j = 0; j < i; j++)
            a[i][j] = a[j][i] = 0.0;
    }
    for (int i = 1; i < n; i++)
        e[i - 1] = e[i];
    e[n - 1] = 0.0;
    for (int l = 0; l < n; l++)
        for (int it = 0; it < 30; it++) {
            int m = l, i;
            while (m < n - 1 && __builtin_fabs(e[m]) > 1e-13)
                m++;
            if (m == l)
                break;
            double g = (d[l + 1] - d[l]) / (2.0 * e[l]), r = net_root(__builtin_fma(g, g, 1.0)), s = 1.0, c = 1.0, p = 0.0;
            g = d[m] - d[l] + e[l] / (g + (g < 0.0 ? -r : r));
            for (i = m - 1; i >= l; i--) {
                double f = s * e[i], b = c * e[i];
                e[i + 1] = r = net_root(__builtin_fma(f, f, g * g));
                if (r == 0.0) {
                    d[i + 1] -= p;
                    e[m] = 0.0;
                    break;
                }
                r = 1.0 / r;
                s = f * r;
                c = g * r;
                g = d[i + 1] - p;
                r = __builtin_fma(d[i] - g, s, 2.0 * c * b);
                p = s * r;
                d[i + 1] = g + p;
                g = __builtin_fma(c, r, -b);
                for (int k = 0; k < n; k++) {                       /* two columns turn */
                    f = a[k][i + 1];
                    b = a[k][i];
                    a[k][i + 1] = __builtin_fma(s, b, c * f);
                    a[k][i] = __builtin_fma(c, b, -(s * f));
                }
            }
            if (i >= l)
                continue;
            d[l] -= p;
            e[l] = g;
            e[m] = 0.0;
        }
    for (int i = 0; i < n; i++) {
        const int m = at[i];
        const double f = W.F[m][m], h = W.H[m][m];
        for (int j = 0; j < n; j++) {
            W.F[m][at[j]] = f * a[i][j];
            W.H[m][at[j]] = h * a[i][j];
        }
        W.S[m][m] = d[i];
        in |= 1u << m;
    }
    for (int x = 0; x < 2 * W.m; x++) {                             /* what goes one way, from group to group: rows, then columns */
        const int o = x >> 1, row = x & 1;
        if (in >> o & 1)
            continue;
        double y[NET_M], any = 0.0;
        for (int m = 0; m < n; m++) {
            y[m] = row ? W.S[o][at[m]] : W.S[at[m]][o];
            any += __builtin_fabs(y[m]);
        }
        if (any < 1e-12)
            continue;
        for (int j = 0; j < n; j++) {
            double t = 0.0;
            for (int m = 0; m < n; m++)
                t = __builtin_fma(y[m], a[m][j], t);
            *(row ? &W.S[o][at[j]] : &W.S[at[j]][o]) = t;
        }
    }
}

static NET_COLD void net_into(double *restrict x, int step, const double (*restrict M)[NET_M])     /* a row (or a column, step) times M */
{
    double y[NET_M];
    for (int j = 0; j < W.m; j++) {
        y[j] = 0.0;
        for (int m = 0; m < W.m; m++)
            y[j] = __builtin_fma(x[m * step], M[m][j], y[j]);
    }
    for (int j = 0; j < W.m; j++)
        x[j * step] = y[j];
}

/* W.F, W.H, W.S and W.Z from W.rh as net_solve(1) left it */
static __attribute__((noinline)) void net_modes(void)
{
    const int in = W.p + 1, n = W.m;
    int8_t of[NET_M];                                               /* the group of a capacitor; one that stays as it was: -1 - its number */
    double h[NET_M];
    for (int m = 0; m < n; m++) {
        h[m] = net_root(W.g[m] + 1e-20);                            /* no such part: its state is nothing, but comes back when the part does */
        of[m] = (int8_t)m;
        for (int k = 0; k < n; k++)
            W.F[m][k] = W.H[m][k] = 0.0;
        W.F[m][m] = h[m];
        W.H[m][m] = 1.0 / h[m];
    }
    for (int m = 0; m < n; m++) {
        const int a = W.ca[m], b = W.cb[m];
        for (int k = 0; k < in + n; k++) {
            double v = 2.0 * ((a ? W.rh[a - 1][k] : 0.0) - (b ? W.rh[b - 1][k] : 0.0));
            if (k < in)
                W.Z[m][k] = v;
            else
                W.S[m][k - in] = v * h[m] * W.H[k - in][k - in];
        }
    }
    for (int m = 0; m < n; m++)                                     /* who hangs together with whom, both ways; the lowest number names the group */
        for (int k = 0; k < m; k++) {
            const double p = W.S[m][k], q = W.S[k][m];
            const int same = __builtin_fabs(p - q) < 1e-9;
            if (W.g[m] <= 0.0 || W.g[k] <= 0.0 || __builtin_fabs(p) < 1e-12 || __builtin_fabs(q) < 1e-12 ||          /* a part that a version leaves out belongs to nobody */ !(same || (__builtin_fabs(p) > 1e-8 && __builtin_fabs(q) > 1e-8)))
                continue;
            int u = of[m], v = of[k], w = (u | v) >> 31 | -!same;   /* -1: not symmetric */
            u ^= u >> 31;
            v ^= v >> 31;
            w ^= u < v ? u : v;
            for (int i = 0; i < n; i++) {
                const int o = of[i] ^ of[i] >> 31;
                if (o == u || o == v)
                    of[i] = (int8_t)w;
            }
        }
    for (int m = 0; m < n; m++) {
        int8_t at[NET_M];
        int k = 0;
        for (int i = m; i < n; i++)
            if (of[i] == m)
                at[k++] = (int8_t)i;
        int ok = k > 1;                                             /* two that go one way may have come together through a third: then the group stays as it was */
        for (int i = 0; i < k; i++)
            for (int j = 0; j < i; j++)
                ok &= __builtin_fabs(W.S[at[i]][at[j]] - W.S[at[j]][at[i]]) < 1e-9;
        if (ok)
            net_axes(at, k);
    }
    for (int k = 0; k < in; k++)
        net_into(&W.Z[0][k], NET_P + 1, W.F);
}
#endif

#ifdef NET_TAP
static int net_tap;                                                 /* the node of the second output, for the next net_finish */
#endif
#ifdef NET_CUR
/* s times the voltage from a to b caused by each state */
static __attribute__((noinline)) void net_sees(float *restrict to, int a, int b, double s)
{
    double y[NET_M];
    y[0] = 0.0;                                                     /* for the compiler: a stage without a capacitor */
    for (int m = 0; m < W.m; m++)
        y[m] = s * ((a ? W.rh[a - 1][W.p + 1 + m] : 0.0) - (b ? W.rh[b - 1][W.p + 1 + m] : 0.0));
#ifdef NET_MODAL
    net_into(y, 1, W.H);
#endif
    for (int m = 0; m < W.m; m++)
        to[m] = (float)y[m];
}
#endif

/* out: the output node, times gain. full: forget the signal; otherwise it stays on the capacitors and the bias moves without a sound.
 * guess: rest voltages of the ports to start the search from (a high loop gain needs a close guess), or 0. */
static __attribute__((noinline)) void net_finish(net_t *restrict c, newton_t newton, int out, float gain, int full, const float *guess)
{
    uint32_t h = dsp_bits(gain);
    const uint32_t *q = (const uint32_t *)(const void *)&W;         /* the same netlist as before: nothing to do */
    for (unsigned i = 0; i < offsetof(__typeof__(W), lu) / 4; i++)
        h = (h ^ q[i]) * 16777619u;
    for (int i = 0; i < W.p; i++)
        h = (h ^ dsp_bits(W.k[i])) * 16777619u;
    if (full)
        for (int m = 0; m < W.m; m++)
            c->x[m] = 0.0f;
#ifndef NET_TURN                                                    /* there the matrices are not as built */
    if (h == c->hash && !full)
        return;
#endif
    c->hash = h;
    int moved = full, np = W.p, in = W.p;
    if (np) {                                                       /* the operating point, if the junctions see a difference */
        float K0[NET_P][NET_P + 1];
        net_solve(0);
        for (int i = 0; i < np; i++)
            for (int j = 0; j <= np; j++) {
                float v = net_at(W.pa[i], W.pb[i], j, 1.0), o = c->K0[i][j];
#ifdef NET_CUR
                if (j < np)
                    W.k0[i][j] = (W.pa[i] ? W.rh[W.pa[i] - 1][j] : 0.0) - (W.pb[i] ? W.rh[W.pb[i] - 1][j] : 0.0);
#endif
                K0[i][j] = v;
                moved |= !(__builtin_fabsf(v - o) <= 2e-5f * (1.0f + __builtin_fabsf(o)));
            }
        for (int i = 0; i < np; i++)
#ifdef NET_CUR
            moved |= dsp_bits((float)W.is[i]) != dsp_bits(c->P[i]) || dsp_bits(W.k[i]) != dsp_bits(c->j.ko[i]);
#else
            moved |= dsp_bits((float)W.is[i]) != dsp_bits(c->P[i]) || dsp_bits(W.k[i]) != dsp_bits(c->j.k[i]);
#endif
        if (moved) {
            float p[NET_P];
#ifndef NET_CUR
            float f[NET_P];
#endif
            net_offset(&c->j, 0);
            for (int i = 0; i < np; i++) {
                p[i] = K0[i][np];
                for (int j = 0; j < np; j++)
                    c->j.K[i][j] = c->K0[i][j] = K0[i][j];
                c->K0[i][np] = p[i];
                if (guess)
                    c->j.w[i] = guess[i];
#ifdef NET_RESCUE
                else if (W.be[i])
#else
                else if (W.ty[i] == CJ && i + 1 < np && W.pa[i] == W.pa[i + 1])
#endif
                    c->j.w[i] = (-4.0f + CSHIFT - c->j.la[i]) / W.k[i];      /* a transistor: start with some base-emitter voltage */
            }
#ifndef NBIAS
#define NBIAS 5
#endif
            for (int n = 0; n < NBIAS; n++) {                       /* the last ones polish */
                for (int i = 0; i < np; i++)
                    c->j.u[i] = c->j.w[i];
#ifdef NET_CUR
                net_bias(&c->j, (const uint8_t *)W.ty, np, p, c->vb);
#else
                newton(&c->j, p, c->vb, f, 60);
#endif
            }
            net_offset(&c->j, c->vb);
#ifdef NET_CUR
            for (int i = 0; i < np; i++) {                          /* from here on u is the junction's exponent (a JFET: its overdrive), so its slope is 1 and its offset 0 */
                port_t *j = &c->j;
                float r = W.ty[i] == CV ? 0.0f : W.ty[i] == CF ? j->lb[i] : j->la[i];
                j->ko[i] = W.k[i];
                j->k[i] = 1.0f;
                j->lb[i] = W.ty[i] >= CF ? 0.0f : r + j->lb[i];
                if (W.ty[i] < CF) {
                    j->la[i] = 0.0f;
                    j->f0[i] = cexp0(r) - (W.ty[i] == CA ? cexp0(j->lb[i] - r) : 0.0f);
                }
                j->u[i] = j->w[i] = j->r[i] = r;
            }
#endif
        }
    }
    net_solve(1);
#ifdef NET_MODAL
    double x[NET_M];
    net_modes();
    for (int m = 0; m < W.m; m++) {
        x[m] = 0.0;
        for (int k = 0; k < W.m && !full; k++)                      /* at a start T holds what the last effect left in this memory */
            x[m] = __builtin_fma((double)c->T[m][k], (double)c->x[k], x[m]);
    }
    net_into(x, 1, W.F);
    for (int m = 0; m < W.m; m++) {
        c->x[m] = (float)x[m];
        for (int k = 0; k < W.m; k++)
            c->T[m][k] = (float)W.H[m][k];
    }
#endif
    for (int i = 0; i < np; i++) {
        int a = W.pa[i], b = W.pb[i];
#ifdef NET_CUR
        const double k = W.ty[i] < CF ? (double)W.k[i] : 1.0;
#else
        const double k = 1.0;
#endif
        for (int j = 0; j < np; j++)
            c->j.K[i][j] = net_at(a, b, j, k);
        c->E[i] = net_at(a, b, in, k);
#ifdef NET_CUR
        net_sees(c->D[i], a, b, k);
#else
        for (int m = 0; m < W.m; m++)
            c->D[i][m] = net_at(a, b, in + 1 + m, k);
#endif
        c->P[i] = (float)W.is[i];
#ifdef NET_CUR
        c->j.pi[i] = 0.0f;
        for (int j = newton; j < np; j++)
            c->j.pi[i] -= c->j.K[i][j] * c->j.f0[j];
        c->j.p0[i] = c->j.r[i] + c->j.pi[i];
#endif
    }
    for (int m = 0; m < W.m; m++) {
#ifdef NET_MODAL
        for (int j = 0; j < W.m; j++)
            c->A[m][j] = (float)(W.S[m][j] - (m == j ? (double)W.sg[m] : 0.0));
        for (int j = 0; j < np; j++)
            c->C[m][j] = (float)W.Z[m][j];
        c->B[m] = (float)W.Z[m][in];
#else
        int a = W.ca[m], b = W.cb[m];
        for (int j = 0; j < W.m; j++)
            c->A[m][j] = net_at(a, b, in + 1 + j, 2.0) - (m == j ? W.sg[m] : 0.0f);
        for (int j = 0; j < np; j++)
            c->C[m][j] = net_at(a, b, j, 2.0);
        c->B[m] = net_at(a, b, in, 2.0);
#endif
#ifndef NET_CUR
        c->L[m] = net_at(out, 0, in + 1 + m, (double)gain);
#endif
    }
#ifdef NET_CUR
    net_sees(c->L, out, 0, (double)gain);
#endif
    for (int j = 0; j < np; j++)
        c->Q[j] = net_at(out, 0, j, (double)gain);
    c->O = net_at(out, 0, in, (double)gain);
#ifdef NET_TAP
    net_sees(c->Lt, net_tap, 0, 1.0);
    c->To = net_at(net_tap, 0, in, 1.0);
    c->cqt = 0.0f;
    for (int j = 0; j < np; j++) {
        c->Qt[j] = net_at(net_tap, 0, j, 1.0);
        if (j >= newton)
            c->cqt -= c->Qt[j] * c->j.f0[j];
    }
#endif
#ifdef NET_CUR
    c->cq = 0.0f;
    for (int j = newton; j < np; j++)
        c->cq -= c->Q[j] * c->j.f0[j];
    for (int m = 0; m < W.m; m++) {
        c->ci[m] = 0.0f;
        for (int j = newton; j < np; j++)
            c->ci[m] -= c->C[m][j] * c->j.f0[j];
    }
#endif
}

#ifdef NET_RESCUE
#pragma GCC pop_options
#endif
#ifndef NET_CUR
/* one sample; m, p, newton: this circuit's constants */
INL float net_step(net_t *restrict c, float in, const int nm, const int np, const newton_t newton)
{
    float p[NET_P], v[NET_P], f[NET_P], x[NET_M], y = c->O * in;
#pragma GCC unroll 32
    for (int m = 0; m < nm; m++)
        x[m] = c->x[m];
    if (np) {
#pragma GCC unroll 16
        for (int i = 0; i < np; i++) {
            float s = c->E[i] * in;
#pragma GCC unroll 32
            for (int m = 0; m < nm; m++)
                s = MA(c->D[i][m], x[m], s);
            p[i] = s;
        }
        if (__builtin_expect(newton(&c->j, p, v, f, CMAXIT) == 0, 0)) {
            if (++c->fails >= CSTUCK) {                                  /* stuck: this circuit starts again from rest (a click, not a hang) */
                for (int m = 0; m < nm; m++)
                    c->x[m] = 0.0f;
                c->fails = 0;
                return 0.0f;
            }
        } else {
            c->fails = 0;
        }
    }
    for (int m = 0; m < nm; m++) {
        float s = c->B[m] * in;
#pragma GCC unroll 32
        for (int j = 0; j < nm; j++)
            s = MA(c->A[m][j], x[j], s);
#pragma GCC unroll 16
        for (int j = 0; j < np; j++)
            s = MA(c->C[m][j], f[j], s);
        c->x[m] = s;
        y = MA(c->L[m], x[m], y);
    }
#pragma GCC unroll 16
    for (int j = 0; j < np; j++)
        y = MA(c->Q[j], f[j], y);
    return y;
}
#endif
#endif
