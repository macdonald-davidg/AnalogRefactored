/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Brit Fuzz. Our own code. (Mk1.5 and MkII are in Round Fuzz, fuzz.c.)
 *
 * Circuit and part values: brf_parts.h is generated from it.
 *
 * Knobs (DSP index order): Fuzz (MkI: Attack), Volume, Tone 0..100 (MkIII only; up is darker, as on the pedal); Guitar and Pickup as in fuzz.c; then
 *   Bias 1 k   collector resistor of the stage before the last;  Bias 3 k  of the last one (MkIII: its supply resistor)
 *   hFE 1-2, hFE 3, Leak 1-2, Leak 3   the transistors
 *   In nF      input capacitor;  Couple nF  capacitor into the last transistor;  Supply V  3..18, 0 = 9 V
 * At 0 a mod knob leaves the part as the version has it.
 *
 * Model: as fuzz.c (all transistors at once, Ebers-Moll with both junctions, companion Newton, everything relative to the operating
 * point). The circuits are chains: each part is eliminated towards the last transistor and passes on a Thevenin source. The large
 * coupling capacitors are kept as a voltage behind 1 / (2C/T), not as a current: with 25 uF the currents' float32 digits would run out.
 * MkI: emitter follower b1 e1, C2, stage b2 c, C3, stage b3 c3. MkIII: compound pair b1 e1 e2 c, C3 + Fuzz pot, stage b3 c3 with the diode.
 * 4x oversampling. PNP computed as NPN with the signal turned over. Units: V, mA, kOhm, uF, ms. */
#include <stddef.h>
#include "brit_fuzz_parts.h"
#include "../sdk/drive.h"

#ifndef BRF_OS_LOG2
#define BRF_OS_LOG2 2
#endif
#define LGMAX BRF_OS_LOG2
#define OS (1 << LGMAX)
#define NP 15
#define NMAX 64
#ifndef MAXIT
#define MAXIT 12
#endif
#ifndef EXTRA
#define EXTRA 400                                                    /* iterations beyond the first that a block may spend before "good enough" gets wider */
#endif
#ifndef FHASTE
#define FHASTE 1.5f
#endif
#ifndef FTOL2
#define FTOL2 0.6f                                                  /* from the second iteration on */
#endif
#define LN2 0.693147180559945f
#define KT (1.442695040888963f / VT)                                /* log2(e) / Vt */
#define KD (KT / DIO_N)
#ifndef FTOL
#define FTOL 0.3f
#endif
#ifndef YOFF
#define YOFF -15.0f                                               /* log2 mA: a junction that carries less need not converge */
#endif
#ifndef FROOM
#define FROOM -7.0f
#endif
#ifndef XTOP
#define XTOP 14.0f                                                /* log2 mA: more no junction here can carry; above it no start and no step, and never out of fexp2's range */
#endif
#define UPRED (0.5f * VT)

enum { P_FUZZ, P_VOL, P_TONE, P_VER, P_GTR, P_PU, P_B1, P_B3, P_H1, P_H3, P_L1, P_L3, P_CIN, P_CK, P_VCC };
/* capacitors kept as currents, i = g v - s: pickup, its inductance, input, collector-base x3, emitter 2; as voltages: couplings, output */
enum { S_T, S_L, S_IN, S_M1, S_M2, S_M3, S_E, X_1, X_2, X_T, X_O, NS };
enum { V_B1, V_E1, V_2, V_C, V_B3, V_C3, NV };                      /* nodes; V_2: base 2 (MkI) or emitter 2 (MkIII) */

typedef struct { float cf, cr, cr1; } bjt;                          /* 1/bf, 1/br, 1 + 1/br */
typedef struct { float g[NV], gm1, gm2, gm3, r1, r2, dio; } lin;    /* node loads, collector-base, coupling resistances, diode Is */
typedef struct { float x, y, hb, hc, g1, kc, jb, jc; } tl;          /* a transistor linearised: ib = hb u + hc w - jb, ic = g1 u - kc w - jc */

static struct {
    float p[NP];
    float s[NS], g[NS];                                             /* states and 2C/T */
    float u[6], w[6];                                               /* junction voltages: the next start, the last solution */
    float top[6];                                                   /* the junction voltage at XTOP */
    float la[6];                                                    /* log2(junction current) at the bias */
    float ib0[3], ic0[3], id0;                                      /* currents at the bias */
    float bias[NV];
    bjt q[3];
    lin l;
    float eg, ga, igt, grl, kl, gi0, gin;                           /* source */
    float nc[3], nt[3], no[3], out[3];                              /* output network: load, two capacitor voltages, output by c3, X_T, X_O */
    int ver, k3, extra;
    float up[LGMAX][2 * HB_N + 2], dn[LGMAX][2 * HB_N + 2];
    float x[NMAX * OS];
} S;

__attribute__((used)) const uint16_t brf_layout[4] = { sizeof(S), offsetof(__typeof__(S), s), NS, 1 << BRF_OS_LOG2 };

INL void popt(float v, float lo, float hi, float scale, float *out)  /* a mod knob; 0 keeps the part */
{
    if (v > 0.0f)
        *out = clampf(v, lo, hi) * scale;
}

INL float pot(float r) { return r > PW ? r : PW; }
INL float inv0(float r) { return r > 0.0f ? 1.0f / r : 0.0f; }     /* a conductance; 0: the part is not there */

INL float flog2(float x)                         /* log2, x > 0, within 0.01 */
{
    uint32_t b = dsp_bits(x);
    float m = dsp_float((b & 0x7FFFFFu) | 0x3F800000u);
    return (float)((int32_t)(b >> 23) - 128) + MA(MA(-0.34484843f, m, 2.02466578f), m, -0.67487759f);
}

INL float maxf(float a, float b)                 /* one instruction on the M7; a NaN loses */
{
#ifdef __arm__
    __asm__("vmaxnm.f32 %0, %0, %1" : "+t"(a) : "t"(b));
    return a;
#else
    return a > b ? a : b;
#endif
}

INL float minf(float a, float b)
{
#ifdef __arm__
    __asm__("vminnm.f32 %0, %0, %1" : "+t"(a) : "t"(b));
    return a;
#else
    return a < b ? a : b;
#endif
}

INL float ex(float a) { return fexp2(maxf(a, -120.0f)); }

/* The next junction voltage where the solved one is not to be trusted (rare, so one copy, out of the way). Climbing an exponential: only by the logarithm of the step, free up to
 * 2^FROOM mA. Coming down from far up one: the solved step is all but -n Vt whatever the distance; what is missing from it says how far down it really is. a: exponent at u */
static __attribute__((noinline)) float far_off(float u, float w, float a, float d)
{
    if (d < 0.0f)
        return u + VT * LN2 * flog2(maxf(1.0f + d, 1e-5f));
    float room = maxf((FROOM - a) * (1.0f / (KT * VT)), 0.0f);
    return d > room + 1.5f ? u + VT * (room + flog2(1.0f + d - room) * LN2) : w;
}

/* next junction voltage: the solved one, but for the cases above, and never beyond top */
INL float limit(float u, float w, float a, float top)
{
    float d = (w - u) * (1.0f / VT);
    if (__builtin_expect(d > 1.5f || (d < -0.9f && d > -1.0001f && a > FROOM), 0))
        w = far_off(u, w, a, d);
    return minf(w, top);
}

/* Is the linearisation good enough? d: the step from it; x: exponent there; w, la: voltage and exponent offset now. */
INL int still(float d, float x, float w, float la, const float tol)
{
    if (__builtin_fabsf(d) < tol)
        return 1;
    return x < YOFF && MA(w, KT, la) < YOFF;
}

/* The next step starts at the solution or (line) where the last two solutions point, but not far up an exponential. */
INL void next(int i, float w, const int line)
{
    float d = line ? w - S.w[i] : 0.0f;
    if (line)
        S.w[i] = w;
    S.u[i] = w - maxf(-d, -UPRED);
}

INL tl tran(const int i, float u, float w, const bjt q, const float *la, const float *ib0, const float *ic0)
{
    const float k2 = KT * LN2;
    tl t;
    t.x = MA(u, KT, la[2 * i]);
    t.y = MA(w, KT, la[2 * i + 1]);
    float e1 = ex(t.x), e2 = ex(t.y), g2 = e2 * k2;
    t.g1 = e1 * k2;
    t.hb = q.cf * t.g1;
    t.hc = q.cr * g2;
    t.kc = q.cr1 * g2;
    t.jb = MA(t.hb, u, t.hc * w) - (MA(q.cf, e1, q.cr * e2) - ib0[i]);
    t.jc = MA(t.g1, u, -t.kc * w) - (MA(-q.cr1, e2, e1) - ic0[i]);
    return t;
}

/* Solve the nodes v for the load currents j (into each node from outside) and the coupling capacitors' voltages x1, x2. */
INL int solve(const lin *l, const float *restrict j, float x1, float x2, const float *restrict ib0, const float *restrict ic0, float id0,
              float *restrict v, const int k3, const int maxit)
{
    float *u = S.u;
    const float *la = S.la;
    const bjt q0 = S.q[0], q1 = S.q[1], q2 = S.q[2];
    const float *top = S.top;
    const float bot = (l->dio - XTOP) * (1.0f / KD);                /* the diode's */
    float u0 = minf(u[0], top[0]), w0 = minf(u[1], top[1]), u1 = minf(u[2], top[2]), w1 = minf(u[3], top[3]), u2 = minf(u[4], top[4]), w2 = minf(u[5], top[5]);
    if (k3)
        u2 = maxf(u2, bot);
    float tol = FTOL * VT;
    for (int it = 1;; it++) {
        tl a = tran(0, u0, w0, q0, la, ib0, ic0), b = tran(1, u1, w1, q1, la, ib0, ic0), c = tran(2, u2, w2, q2, la, ib0, ic0);
        float Rb = j[V_B1] + a.jb, Re = j[V_E1] - a.jb - a.jc, Rx, Rc, ibb, iee, ix, A, r, t0, t1, m, p, q;
        if (k3) {
            float bc = -a.hc - l->gm1, ec = a.hc - a.kc - b.hc - l->gm2, xc = b.hc - b.kc, ee = l->g[V_E1] + a.hb + a.g1 + b.hb + b.hc + l->gm2;
            float ce = b.g1 - a.g1 - b.kc - l->gm2, cc = l->g[V_C] + a.kc + b.kc + l->gm1 + l->gm2;
            Re += b.jb;
            Rx = j[V_2] - b.jb - b.jc;
            Rc = j[V_C] + a.jc + b.jc;
            ibb = 1.0f / (l->g[V_B1] + a.hb + a.hc + l->gm1);       /* b1 out */
            m = (a.hb + a.g1 + a.hc - a.kc) * ibb;
            ee = MA(-m, a.hb, ee);
            ec = MA(m, bc, ec);
            Re = MA(m, Rb, Re);
            m = (a.g1 - a.kc - l->gm1) * ibb;
            ce = MA(m, a.hb, ce);
            cc = MA(-m, bc, cc);
            Rc = MA(-m, Rb, Rc);
            t0 = b.hb + b.g1 + b.hc - b.kc;                         /* e2 out */
            ix = 1.0f / (l->g[V_2] + b.hb + b.g1);
            m = b.hb * ix;
            ee = MA(-m, t0, ee);
            ec = MA(m, xc, ec);
            Re = MA(m, Rx, Re);
            m = b.g1 * ix;
            ce = MA(-m, t0, ce);
            cc = MA(m, xc, cc);
            Rc = MA(m, Rx, Rc);
            iee = 1.0f / ee;                                        /* e1 out */
            m = ce * iee;
            A = MA(-m, ec, cc);
            r = MA(-m, Re, Rc);
            p = bc;
            q = ec;
            t1 = xc;
        } else {
            ibb = 1.0f / (l->g[V_B1] + a.hb + a.hc);                /* the follower: b1 out */
            m = (a.hb + a.g1 + a.hc - a.kc) * ibb;
            iee = 1.0f / (l->g[V_E1] + a.g1 + MA(-m, a.hb, a.hb));
            Re = MA(m, Rb, Re);
            t0 = 1.0f / (iee + l->r1);                              /* its Thevenin source through C2 */
            t1 = MA(iee, Re, -x1);
            ix = 1.0f / (l->g[V_2] + b.hb + b.hc + l->gm2 + t0);    /* second stage: b2 out */
            Rx = MA(t0, t1, j[V_2] + b.jb);
            p = b.hc + l->gm2;
            q = 0.0f;
            m = (b.g1 - b.kc - l->gm2) * ix;
            A = MA(m, p, l->g[V_C] + b.kc + l->gm2);
            r = MA(-m, Rx, j[V_C] + b.jc);
        }
        /* the last transistor, driven from r / A - x2 behind 1 / A + r2 */
        float iA = 1.0f / A, gs = 1.0f / (iA + l->r2), es = MA(iA, r, -x2), bb = l->g[V_B3] + c.hb + c.hc + l->gm3 + gs, xd = 0.0f;
        float R3 = MA(gs, es, j[V_B3] + c.jb), n = c.hc + l->gm3, R4 = j[V_C3] + c.jc;
        if (k3) {                                                   /* the diode conducts when b3 goes below ground */
            xd = MA(-u2, KD, l->dio);
            float e = ex(xd), gd = e * (KD * LN2);
            bb += gd;
            R3 += MA(gd, u2, e - id0);
        }
        float ib = 1.0f / bb, f = (c.g1 - c.kc - l->gm3) * ib, vd = MA(-f, R3, R4) / MA(f, n, l->g[V_C3] + c.kc + l->gm3);
        float vb = ib * MA(n, vd, R3), vc = iA * MA(-gs, es - vb, r), v0, v1, v2, n0, o0, n1, o1;
        if (k3) {
            v1 = iee * MA(-q, vc, Re);
            v2 = ix * MA(-t1, vc, MA(t0, v1, Rx));
            v0 = ibb * MA(-p, vc, MA(a.hb, v1, Rb));
            n0 = v0 - v1;
            o0 = v0 - vc;
            n1 = v1 - v2;
            o1 = v1 - vc;
        } else {
            v2 = ix * MA(p, vc, Rx);
            v1 = iee * MA(-t0, t1 - v2, Re);
            v0 = ibb * MA(a.hb, v1, Rb);
            n0 = v0 - v1;
            o0 = v0;
            n1 = v2;
            o1 = v2 - vc;
        }
        float o2 = vb - vd, d2 = vb - u2;
        int ok = still(n0 - u0, a.x, n0, la[0], tol) && still(o0 - w0, a.y, o0, la[1], tol) && still(n1 - u1, b.x, n1, la[2], tol)
                 && still(o1 - w1, b.y, o1, la[3], tol) && still(d2, c.x, vb, la[4], tol) && still(o2 - w2, c.y, o2, la[5], tol);
        if (k3)
            ok = ok && (__builtin_fabsf(d2) < tol || (xd < YOFF && MA(-vb, KD, l->dio) < YOFF));
        if (ok || it == maxit || !(__builtin_fabsf(vd) < 1e5f)) {   /* run away or not a number: proc starts it anew */
            v[V_B1] = v0;
            v[V_E1] = v1;
            v[V_2] = v2;
            v[V_C] = vc;
            v[V_B3] = vb;
            v[V_C3] = vd;
            next(0, n0, 1);
            next(1, o0, 1);
            next(2, n1, 1);
            next(3, o1, 1);
            next(4, vb, 1);
            next(5, o2, 1);
            return it;
        }
        tol = maxit != MAXIT ? tol : --S.extra < 0 ? FHASTE * VT : FTOL2 * VT;
        u0 = limit(u0, n0, a.x, top[0]);
        w0 = limit(w0, o0, a.y, top[1]);
        u1 = limit(u1, n1, b.x, top[2]);
        w1 = limit(w1, o1, b.y, top[3]);
        float t = limit(u2, vb, c.x, top[4]);
        if (k3 && vb < u2) {                                        /* down into the diode; its slope is n times flatter */
            t = d2 * (-1.0f / VT);
            t = __builtin_expect(t > 1.5f, 0) ? -far_off(-u2, -vb, xd, t) : vb;
        } else if (k3 && __builtin_expect(d2 > 0.9f * DIO_N * VT && d2 < 1.0001f * DIO_N * VT && xd > FROOM, 0)) {
            t = u2 - DIO_N * (far_off(0.0f, 0.0f, 0.0f, d2 * (-1.0f / (DIO_N * VT))));     /* and out of it from far in */
        }
        u2 = k3 ? maxf(t, bot) : t;
        w2 = limit(w2, o2, c.y, top[5]);
    }
}

static void transistor(bjt *q, float h, float leak)
{
    float d = leak - GE_IS, br = (h + 1.0f) * GE_IS / (d > 0.05f * GE_IS ? d : 0.05f * GE_IS);
    q->cf = 1.0f / h;
    q->cr = 1.0f / br;
    q->cr1 = 1.0f + q->cr;
}

/* The operating point: the same solver without capacitors, in absolute voltages. r: parts; g2: what the Attack pot leaves at base 2 */
static __attribute__((noinline)) void bias_point(const float *r, float vcc, float ga)
{
    lin l;
    float j[NV], ib0[3], ic0[3];
    int k3 = S.k3;
    for (int i = 0; i < NV; i++)
        j[i] = 0.0f;
    l.gm1 = l.gm2 = l.gm3 = 0.0f;
    l.r1 = l.r2 = 1e9f;
    l.dio = DIO_L;
    l.g[V_B1] = 1.0f / r[M_RB1] + inv0(r[M_RT1]);
    j[V_B1] = vcc * inv0(r[M_RT1]);
    l.g[V_E1] = 1.0f / r[M_RE1];
    l.g[V_2] = ga;
    j[V_2] = vcc * inv0(r[M_RT2]);
    l.g[V_C] = 1.0f / r[M_RC2];
    j[V_C] = vcc * l.g[V_C];
    l.g[V_B3] = inv0(r[M_RB3]);
    float gs = inv0(r[M_RS]), gt = gs + inv0(r[M_RG]), vt = k3 ? vcc * gs / gt : vcc;
    l.g[V_C3] = 1.0f / (r[M_RC3] + (k3 ? 1.0f / gt : 0.0f));
    j[V_C3] = vt * l.g[V_C3];
    for (int i = 0; i < 3; i++) {
        S.la[2 * i] = S.la[2 * i + 1] = GE_LIS;
        S.top[2 * i] = S.top[2 * i + 1] = (XTOP - S.la[2 * i]) * (1.0f / KT);
        S.u[2 * i] = S.w[2 * i] = (-4.0f - GE_LIS) * (1.0f / KT);   /* the same start every time: no trace of the last preset */
        S.u[2 * i + 1] = S.w[2 * i + 1] = 0.0f;
        ib0[i] = GE_IS * (S.q[i].cf + S.q[i].cr);
        ic0[i] = -GE_IS * S.q[i].cr;
    }
    if (!k3)
        S.top[1] += vcc, S.la[1] = GE_LIS - KT * vcc;                                /* Q1's collector is the supply: the solver takes it as 0 */
    for (int n = 0; n < 4; n++)                                     /* the last ones polish: a step below UTOL is still a step */
        solve(&l, j, 0.0f, 0.0f, ib0, ic0, DIO_IS, S.bias, k3, 80);
    const float *v = S.bias;
    S.u[0] = v[V_B1] - v[V_E1];
    S.u[1] = v[V_B1] - (k3 ? v[V_C] : 0.0f);
    S.u[2] = k3 ? v[V_E1] - v[V_2] : v[V_2];
    S.u[3] = (k3 ? v[V_E1] : v[V_2]) - v[V_C];
    S.u[4] = v[V_B3];
    S.u[5] = v[V_B3] - v[V_C3];
    S.l.dio = MA(-v[V_B3], KD, DIO_L);
    S.id0 = ex(S.l.dio);
    for (int i = 0; i < 6; i++) {
        S.la[i] = MA(S.u[i], KT, S.la[i]);
        S.top[i] = (XTOP - S.la[i]) * (1.0f / KT);
        S.u[i] = S.w[i] = 0.0f;
    }
    for (int i = 0; i < 3; i++) {
        float e1 = ex(S.la[2 * i]), e2 = ex(S.la[2 * i + 1]);
        S.ib0[i] = MA(S.q[i].cf, e1, S.q[i].cr * e2);
        S.ic0[i] = MA(-S.q[i].cr1, e2, e1);
    }
}

static void clear(void)
{
    for (int l = 0; l < LGMAX; l++)
        for (int i = 0; i < 2 * HB_N + 2; i++)
            S.up[l][i] = S.dn[l][i] = 0.0f;
}

static void stamp(float a[4][7], int i, int k, float g)
{
    a[i][i] += g;
    a[k][k] += g;
    a[i][k] -= g;
    a[k][i] -= g;
}

/* The passive network after the last collector: nodes m, t (Tone pot's top), w (its wiper), o (its bottom), solved once for its three
 * drives: the collector and the two capacitors' voltages. */
static __attribute__((noinline)) void network(const float *r, float tone, float vol, float gt, float go)
{
    float a[4][7];
    int k3 = S.k3;
    for (int i = 0; i < 4; i++)
        for (int k = 0; k < 7; k++)
            a[i][k] = 0.0f;
    float lo = pot(r[M_PV] * vol), hi = pot(r[M_PV] * (1.0f - vol)), d;
    lo = lo * RAMP / (lo + RAMP);
    a[3][3] = 1.0f / r[M_RO] + go;                                  /* CO from the collector to o */
    a[3][4] = go;
    a[3][6] = -go;
    if (k3) {
        float g3 = 1.0f / r[M_RC3];
        a[0][0] = g3 + 1.0f / r[M_RS] + 1.0f / r[M_RG];
        a[0][4] = g3;
        stamp(a, 0, 1, gt);                                         /* CT: i = gt (m - t - x) */
        a[0][5] = gt;
        a[1][5] = -gt;
        stamp(a, 1, 2, 1.0f / pot(r[M_PA] * (1.0f - tone)));
        stamp(a, 2, 3, 1.0f / pot(r[M_PA] * tone));
        d = 1.0f / (r[M_RW] + hi + lo);
        a[2][2] += d;
        d *= lo;
    } else {
        a[0][0] = a[1][1] = 1.0f;
        stamp(a, 2, 3, 1.0f / r[M_RW]);
        a[2][2] += 1.0f / (hi + lo) + inv0(r[M_RL]);
        d = lo / (hi + lo);
    }
    for (int i = 0; i < 4; i++) {                                   /* Gauss-Jordan; diagonally dominant */
        float q = 1.0f / a[i][i];
        for (int k = i; k < 7; k++)
            a[i][k] *= q;
        for (int m = 0; m < 4; m++)
            if (m != i) {
                float f = a[m][i];
                for (int k = i; k < 7; k++)
                    a[m][k] = MA(-f, a[i][k], a[m][k]);
            }
    }
    float g3 = 1.0f / r[M_RC3];
    for (int k = 0; k < 3; k++) {
        const float dc = k == 0 ? 1.0f : 0.0f, dx = k == 2 ? 1.0f : 0.0f;
        S.nc[k] = g3 * (dc - (k3 ? a[0][4 + k] : 0.0f)) + go * (dc - a[3][4 + k] - dx);     /* current out of the collector */
        S.nt[k] = 2.0f * (a[0][4 + k] - a[1][4 + k]) - (k == 1 ? 1.0f : 0.0f);
        S.no[k] = 2.0f * (dc - a[3][4 + k]) - dx;
        S.out[k] = -r[M_OUT] * d * a[2][4 + k];
    }
}

static void design(const float *p, int full)
{
    int ver = (int)(clampf(p[P_VER], 0.0f, (float)(N_VER - 1)) + 0.5f), pu = (int)(clampf(p[P_PU], 0.0f, 2.0f) + 0.5f);
    float r[M_N], vcc = 9.0f;
    for (int i = 0; i < M_N; i++)
        r[i] = brf_parts[ver][i];
    int k3 = r[M_K3] > 0.0f;
    popt(p[P_B1], 0.1f, 1000.0f, 1.0f, &r[M_RC2]);
    popt(p[P_B3], 0.1f, 1000.0f, 1.0f, &r[k3 ? M_RS : M_RC3]);
    popt(p[P_H1], 10.0f, 1000.0f, 1.0f, &r[M_H1]);
    popt(p[P_H1], 10.0f, 1000.0f, 1.0f, &r[M_H2]);
    popt(p[P_H3], 10.0f, 1000.0f, 1.0f, &r[M_H3]);
    popt(p[P_L1], 1.0f, 1000.0f, 1e-3f, &r[M_L1]);
    popt(p[P_L1], 1.0f, 1000.0f, 1e-3f, &r[M_L2]);
    popt(p[P_L3], 1.0f, 1000.0f, 1e-3f, &r[M_L3]);
    popt(p[P_CIN], 1.0f, 20000.0f, 1e-3f, &r[M_CIN]);
    popt(p[P_CK], 1.0f, 50000.0f, 1e-3f, &r[M_CK2]);
    popt(p[P_VCC], 3.0f, 18.0f, 1.0f, &vcc);
    const float g2 = 2.0f * FS_KHZ * (float)(1 << BRF_OS_LOG2);  /* 2 / T, per ms */
    transistor(&S.q[0], r[M_H1], r[M_L1]);
    transistor(&S.q[1], r[M_H2], r[M_L2]);
    transistor(&S.q[2], r[M_H3], r[M_L3]);
    if (ver != S.ver) {                                             /* another circuit: start at rest */
        full = 1;
        clear();
    }
    S.ver = ver;
    S.k3 = k3;

    /* source: the guitar's volume pot scales the pickup's impedance by x^2 and adds its own */
    const float *q = brf_pickups[pu];
    float x = taper_log(p[P_GTR]);
    x = x > 1e-3f ? x : 1e-3f;
    float x2 = x * x, gl = q[1] > 0.0f ? 1.0f / (g2 * q[1] * x2) : 1e6f, atk = clampf(p[P_FUZZ], 0.0f, 100.0f) * 0.01f;
    float g[NS] = { q[2] / x2 * g2, 0.0f, r[M_CIN] * g2, (CCB + (k3 ? r[M_CF] : 0.0f)) * g2, CCB * g2, CCB * g2, k3 ? r[M_CK1] * g2 : 0.0f,
                    r[M_CK1] * g2, r[M_CK2] * g2, r[M_CT] * g2, r[M_CO] * g2 };
    for (int i = 0; i < NS; i++) {                                  /* a part change keeps the signal on the capacitors; the bias moves without a sound */
        S.s[i] = full || (i < X_1 && !(S.g[i] > 0.0f)) ? 0.0f : i < X_1 ? S.s[i] * (g[i] / S.g[i]) : S.s[i];
        S.g[i] = g[i];
    }
    float ga = r[M_RA];
    if (!k3)
        ga += 1.0f / (inv0(r[M_RP]) + 1.0f / pot(r[M_PA] * atk));
    ga = 1.0f / ga + inv0(r[M_RT2]);
    bias_point(r, vcc, ga);

    S.eg = -x;
    S.grl = 1.0f / (q[0] * x2 + 1.0f / gl);
    S.kl = S.grl / gl;
    S.s[S_L] = q[1] > 0.0f && !full ? S.s[S_L] : 0.0f;
    S.igt = 1.0f / (S.grl + g[S_T] + (q[1] > 0.0f ? 1.0f / (q[3] * x2) : 0.0f));
    S.ga = 1.0f / (S.igt + pot(x * (1.0f - x) * q[3]));             /* pickup and pot, then the input capacitor */
    float iq = 1.0f / (S.ga + g[S_IN]);
    S.gi0 = iq * g[S_IN];
    S.gin = g[S_IN] * S.ga * iq;

    lin *l = &S.l;
    l->gm1 = k3 ? g[S_M1] : 0.0f;
    l->gm2 = g[S_M2];
    l->gm3 = g[S_M3];
    l->r1 = 1.0f / g[X_1];
    l->r2 = 1.0f / g[X_2] + (k3 ? pot(r[M_PF] * (1.0f - atk)) : 0.0f);
    l->g[V_B1] = S.gin + 1.0f / r[M_RB1] + inv0(r[M_RT1]) + (k3 ? 0.0f : g[S_M1]);
    l->g[V_E1] = 1.0f / r[M_RE1];
    l->g[V_2] = ga + g[S_E];
    l->g[V_C] = 1.0f / r[M_RC2];
    l->g[V_B3] = inv0(r[M_RB3]);
    network(r, clampf(p[P_TONE], 0.0f, 100.0f) * 0.01f, taper_log(p[P_VOL]), g[X_T], g[X_O]);
    l->g[V_C3] = S.nc[0];
}

static void restart(const float *params)
{
    for (int i = 0; i < NP; i++)
        S.p[i] = params[i];
    clear();
    design(params, 1);
}

void ctl(const float *params, const uint32_t *word)
{
    (void)word;
    restart(params);
}

#ifdef FUZZ_COUNT
int fuzz_its[MAXIT + 1];
#endif

INL void run(float *restrict x, int n, const int k3)
{
    const float eg = S.eg, ga = S.ga, igt = S.igt, grl = S.grl, kl = S.kl, gi0 = S.gi0, iq = S.gi0 / S.g[S_IN], kh = 2.0f * kl - 1.0f;
    const float gt2 = 2.0f * S.g[S_T], gn = S.g[S_IN], gm1 = 2.0f * S.g[S_M1], gm2 = 2.0f * S.g[S_M2], gm3 = 2.0f * S.g[S_M3], gE2 = 2.0f * S.g[S_E];
    const float r1 = 2.0f * S.l.r1, r2 = 2.0f / S.g[X_2], ir2 = 1.0f / S.l.r2, ge1 = S.l.g[V_E1];
    const float c1 = S.nc[1], c2 = S.nc[2], t0 = S.nt[0], t1 = S.nt[1], t2 = S.nt[2], o0 = S.no[0], o1 = S.no[1], o2 = S.no[2];
    const float y0 = S.out[0], y1 = S.out[1], y2 = S.out[2];
    float s[NS], v[NV], j[NV];
    (void)r1; (void)ge1; (void)gE2;
    for (int i = 0; i < NS; i++)
        s[i] = S.s[i];
    j[V_E1] = 0.0f;
    for (int i = 0; i < n; i++) {
        float jt = s[S_T] - kl * s[S_L], E = MA(eg, x[i], -igt * jt), h = iq * MA(ga, E, s[S_IN]), ji = MA(gn, h, -s[S_IN]);
        float xt = s[X_T], xo = s[X_O];
        j[V_B1] = ji + s[S_M1];
        if (k3) {
            j[V_E1] = s[S_M2];
            j[V_2] = s[S_E];
            j[V_C] = -s[S_M1] - s[S_M2];
        } else {
            j[V_2] = s[S_M2];
            j[V_C] = -s[S_M2];
        }
        j[V_B3] = s[S_M3];
        j[V_C3] = -MA(c1, xt, MA(c2, xo, s[S_M3]));
        int its = solve(&S.l, j, s[X_1], s[X_2], S.ib0, S.ic0, S.id0, v, k3, MAXIT);
        (void)its;
#ifdef FUZZ_COUNT
        fuzz_its[its]++;
#endif
        float vb = v[V_B1], vq = MA(gi0, vb, h), vt = igt * MA(ga, eg * x[i] - igt * jt - vq, jt), vd = v[V_C3];
        s[S_L] = MA(2.0f * grl, vt, kh * s[S_L]);
        s[S_T] = MA(gt2, vt, -s[S_T]);
        s[S_IN] = MA(2.0f * gn, vq - vb, -s[S_IN]);
        if (k3) {
            s[S_M1] = MA(gm1, vb - v[V_C], -s[S_M1]);
            s[S_M2] = MA(gm2, v[V_E1] - v[V_C], -s[S_M2]);
            s[S_E] = MA(gE2, v[V_2], -s[S_E]);
            s[X_2] = MA(r2 * ir2, v[V_C] - v[V_B3] - s[X_2], s[X_2]);
        } else {
            s[S_M1] = MA(gm1, vb, -s[S_M1]);
            s[S_M2] = MA(gm2, v[V_2] - v[V_C], -s[S_M2]);
            s[X_1] = MA(2.0f, v[V_E1] - v[V_2], -s[X_1]);
            s[X_2] = MA(2.0f, v[V_C] - v[V_B3], -s[X_2]);
        }
        s[S_M3] = MA(gm3, v[V_B3] - vd, -s[S_M3]);
        s[X_T] = MA(t0, vd, MA(t1, xt, t2 * xo));
        s[X_O] = MA(o0, vd, MA(o1, xt, o2 * xo));
        x[i] = MA(y0, vd, MA(y1, xt, y2 * xo));
    }
    for (int i = 0; i < NS; i++)
        S.s[i] = s[i];
}

static __attribute__((noinline)) void run_one(float *restrict x, int n) { run(x, n, 0); }
static __attribute__((noinline)) void run_three(float *restrict x, int n) { run(x, n, 1); }

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key,
          const uint8_t *restrict enable)
{
    (void)key;
    if (*enable == 0)
        return;
    int part = 0;
    for (int i = 0; i < NP; i++) {
        part |= dsp_bits(params[i]) != dsp_bits(S.p[i]);
        S.p[i] = params[i];
    }
    if (part)
        design(params, 0);
    float *x = S.x;
    int m = n > NMAX ? NMAX : n;
    for (int i = 0; i < m; i++)
        x[i] = clampf(buf[2 * i], -8.0f, 8.0f);
    const int lg = BRF_OS_LOG2;
    S.extra = EXTRA;
    up2(S.up[0], hb_coef, HB_N, x, m);
    for (int l = 1; l < lg; l++)
        up2(S.up[l], hb_coef2, HB_N2, x, m << l);
    if (S.k3)
        run_three(x, m << lg);
    else
        run_one(x, m << lg);
    for (int l = lg - 1; l > 0; l--)
        down2(S.dn[l], hb_coef2, HB_N2, x, m << l);
    down2(S.dn[0], hb_coef, HB_N, x, m);
    int bad = 0;
    for (int i = 0; i < m; i++) {
        float o = x[i];
        bad |= !(o < 1e4f && o > -1e4f);
        o = clampf(o, -8.0f, 8.0f);              /* safety: 18 dB over full scale */
        buf[2 * i] = o;
        buf[2 * i + 1] = o;
    }
    if (bad) {
        restart(params);
        for (uint32_t i = 0; i < 2u * n; i++)
            buf[i] = 0.0f;
    }
}
