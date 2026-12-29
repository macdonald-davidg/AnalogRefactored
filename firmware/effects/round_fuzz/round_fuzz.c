/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Round Fuzz. Our own code.
 *
 * Circuit and part values: fuzz_parts.h is generated from it.
 *
 * Knobs (DSP index order): Fuzz, Volume 0..100; then
 *   Guitar    the guitar's volume pot, 100 = full up
 *   Pickup    what drives the pedal: 0 a buffer (1 kOhm), 1 single coil, 2 humbucker. The GP-200's input does not load the guitar;
 *             Out Ohm  the small one that sets the output level
 *   hFE 1, hFE 2, Leak uA   the two transistors: gain; leakage (germanium only)
 *   In nF     input capacitor;  Fuzz uF  capacitor on the Fuzz pot;  C-B pF  collector-base capacitance of both transistors
 *   Supply V  3..18, 0 = 9 V. At 0 a mod knob leaves the part as the version has it.
 *
 * Model, per oversampled step, trapezoidal rule: all transistors solved together, Ebers-Moll with both junctions (so they cut off,
 * saturate and leak), node voltages b1 c1 e2 c2 and, for the MkII, b0 c0. The companion-model Newton of SPICE: linearise at the
 * junction voltages, solve the nodes, limit the junctions' steps. Everything linear is folded into one load per node.
 * All voltages are relative to the operating point, which design() finds with the same solver: small signals then keep their
 * float32 digits. 4x oversampling, 8x with a silicon Q2. PNP circuits are computed as NPN with the signal turned over. Volume and output capacitor belong to c2's load.
 * proc compares the live knobs every block. Units: V, mA, kOhm, uF, ms. */
#include <stddef.h>
#include "round_fuzz_parts.h"
#include "../sdk/drive.h"

#ifndef FUZZ_OS_LOG2
#define FUZZ_OS_LOG2 2
#endif
#define LGMAX (FUZZ_OS_LOG2 + 1)                                    /* a silicon Q2 has the hardest edges: twice the rate */
#define OS (1 << LGMAX)
#define NP 15
#define NMAX 64
#define MAXIT 12
#ifndef MORE
#define MORE 24                                                    /* steps of the second try, from the state at rest */
#endif
#define LN2 0.693147180559945f
#define KT (1.442695040888963f / VT)                                /* log2(e) / Vt */
#ifndef FTOL
#define FTOL 0.15f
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
#ifndef RHO
#define RHO 0.95f                                                 /* the MkII's capacitors are integrated with a little damping (1: the plain trapezoidal rule): when its first transistor saturates, the plain rule
                                                                   * flips the nodes by volts from step to step; */
#endif
#define RO (pre ? RHO : 1.0f)
#define UTOL (FTOL * VT)
#define UPRED (0.5f * VT)

enum { P_FUZZ, P_VOL, P_VER, P_GTR, P_PU, P_B1, P_B2, P_RO, P_H1, P_H2, P_LEAK, P_CIN, P_CE, P_CB, P_VCC };
enum { S_T, S_L, S_Q, S_IN, S_K, S_E, S_O, S_M0, S_M1, S_M2, NS };  /* capacitors: i = g v - s; S_L the pickup's inductance */
enum { V_B0, V_C0, V_B1, V_C1, V_E2, V_C2, NV };                    /* nodes */

typedef struct { float cf, cr, cr1, cf1; } bjt;                     /* 1/bf, 1/br, 1 + 1/br, 1 + 1/bf */

typedef struct {                                                    /* the linear part: load conductance of each node */
    float gi, gk, g[NV], gf, gm0, gm1, gm2;
} lin;

static struct {
    float p[NP];
    float s[NS], g[NS];                                             /* states and 2C/T */
    float u[6], w[6];                                               /* junction voltages: be, bc of Q0, Q1, Q2: the next start, the last solution */
    float top[6];                                                   /* the junction voltage at XTOP */
    float la[6];                                                    /* log2(junction current) at the bias */
    float ib0[3], ic0[3];                                           /* transistor currents at the bias */
    float bias[NV];                                                 /* the operating point, absolute */
    bjt q[3];
    lin l;
    float sg, eg, ga, igt, grl, kl, iq, gi0, gin;                   /* source */
    float ge1, kw, iwe, g2, km, gco, kv, ko;                        /* Fuzz pot, output */
    int ver, pre, lg;                                               /* version; is it a MkII; log2 of the oversampling */
    float up[LGMAX][2 * HB_N + 2], dn[LGMAX][2 * HB_N + 2];
    float x[NMAX * OS];
} S;

__attribute__((used)) const uint16_t fuzz_layout[4] = { sizeof(S), offsetof(__typeof__(S), s), NS, 1 << FUZZ_OS_LOG2 };

INL void popt(float v, float lo, float hi, float scale, float *out)  /* a mod knob; 0 keeps the part */
{
    if (v > 0.0f)
        *out = clampf(v, lo, hi) * scale;
}

INL float pot(float r) { return r > PW ? r : PW; }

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
INL int still(float d, float x, float w, float la)
{
    if (__builtin_fabsf(d) < UTOL)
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

/* Solve the nodes v for the load currents j (what flows into each node from outside), starting at the junction voltages in S.u. */
INL int solve(const lin *l, const float *restrict j, const float *restrict ib0, const float *restrict ic0, float *restrict v,
              const int pre, const int maxit)
{
    float *u = S.u;
    const float *la = S.la;
    const float k2 = KT * LN2;
    const bjt q0 = S.q[0], q1 = S.q[1], q2 = S.q[2];
    const float *top = S.top;
    float u0 = minf(u[0], top[0]), w0 = minf(u[1], top[1]), u1 = minf(u[2], top[2]), w1 = minf(u[3], top[3]), u2 = minf(u[4], top[4]), w2 = minf(u[5], top[5]);
    for (int it = 1;; it++) {
        float gin = l->gi, jin = j[V_B1], a00 = 0.0f, a01 = 0.0f, r0 = 0.0f, i11 = 0.0f, r1 = 0.0f, t = 0.0f, x0 = 0.0f, y0 = 0.0f;
        if (pre) {                                                  /* the MkII's first transistor, eliminated towards b1 */
            x0 = MA(u0, KT, la[0]);
            y0 = MA(w0, KT, la[1]);
            float e1 = ex(x0), e2 = ex(y0), g1 = e1 * k2, g2 = e2 * k2, a10, a11;
            float ib = MA(q0.cf, e1, q0.cr * e2) - ib0[0], ic = MA(-q0.cr1, e2, e1) - ic0[0];
            float hb = q0.cf * g1, hc = q0.cr * g2, kc = q0.cr1 * g2;
            a00 = l->g[V_B0] + hb + hc;
            a01 = -l->gm0 - hc;
            a10 = g1 - kc - l->gm0;
            a11 = l->g[V_C0] + kc;
            r0 = j[V_B0] - ib + MA(hb, u0, hc * w0);
            r1 = j[V_C0] - ic + MA(g1, u0, -kc * w0);
            t = 1.0f / a00;
            float f = a10 * t;
            i11 = 1.0f / MA(-f, a01, a11);
            r1 = MA(-f, r0, r1);
            jin += l->gk * i11 * r1;
            gin = MA(-l->gk * i11, l->gk, gin);
        }
        float x1 = MA(u1, KT, la[2]), y1 = MA(w1, KT, la[3]), x2 = MA(u2, KT, la[4]), y2 = MA(w2, KT, la[5]);
        float e1 = ex(x1), e2 = ex(y1), f1 = ex(x2), f2 = ex(y2), g1 = e1 * k2, g2 = e2 * k2, h1 = f1 * k2, h2 = f2 * k2;
        float hb = q1.cf * g1, hc = q1.cr * g2, kc = q1.cr1 * g2, nb = q2.cf * h1, nc = q2.cr * h2, mc = q2.cr1 * h2, ke = q2.cf1 * h1;
        /* currents with the linearisation taken off: Norton sources */
        float jb1 = MA(hb, u1, hc * w1) - (MA(q1.cf, e1, q1.cr * e2) - ib0[1]), jc1 = MA(g1, u1, -kc * w1) - (MA(-q1.cr1, e2, e1) - ic0[1]);
        float jb2 = MA(nb, u2, nc * w2) - (MA(q2.cf, f1, q2.cr * f2) - ib0[2]), jc2 = MA(h1, u2, -mc * w2) - (MA(-q2.cr1, f2, f1) - ic0[2]);
        float Rb = jin + jb1, Rc = j[V_C1] + jc1 + jb2, Re = j[V_E2] - jb2 - jc2, Rd = j[V_C2] + jc2;
        float bb = gin + hb + hc, bc = -l->gm1 - hc, be = -l->gf, cb = g1 - kc - l->gm1, cc = l->g[V_C1] + kc + nb + nc, ce = -nb;
        float cd = -l->gm2 - nc, eb = be, ec = h2 - ke, ee = l->g[V_E2] + ke, ed = -h2, dc = h1 - mc - l->gm2, de = -h1, dd = l->g[V_C2] + mc;
        float id = 1.0f / dd, m = cd * id;                          /* c2 out */
        cc = MA(-m, dc, cc);
        ce = MA(-m, de, ce);
        Rc = MA(-m, Rd, Rc);
        m = ed * id;
        ec = MA(-m, dc, ec);
        ee = MA(-m, de, ee);
        Re = MA(-m, Rd, Re);
        float ib = 1.0f / bb;                                       /* b1 out */
        m = cb * ib;
        cc = MA(-m, bc, cc);
        ce = MA(-m, be, ce);
        Rc = MA(-m, Rb, Rc);
        m = eb * ib;
        ec = MA(-m, bc, ec);
        ee = MA(-m, be, ee);
        Re = MA(-m, Rb, Re);
        float det = 1.0f / MA(cc, ee, -ce * ec), vc = det * MA(Rc, ee, -ce * Re), ve = det * MA(cc, Re, -ec * Rc);
        float vb = ib * (MA(-bc, vc, Rb) - be * ve), vd = id * (MA(-dc, vc, Rd) - de * ve);
        float n1 = vb, o1 = vb - vc, n2 = vc - ve, o2 = vc - vd, d1 = n1 - u1, d2 = n2 - u2, c1 = o1 - w1, c2 = o2 - w2, n0 = 0.0f, o0 = 0.0f;
        int ok = still(d1, x1, n1, la[2]) && still(c1, y1, o1, la[3]) && still(d2, x2, n2, la[4]) && still(c2, y2, o2, la[5]);
        if (pre) {
            float c0 = i11 * MA(l->gk, vb, r1), b0 = t * MA(-a01, c0, r0);
            v[V_B0] = b0;
            v[V_C0] = c0;
            n0 = b0;
            o0 = b0 - c0;
            ok = ok && still(n0 - u0, x0, n0, la[0]) && still(o0 - w0, y0, o0, la[1]);
        }
        if (ok || it >= maxit || !(__builtin_fabsf(vd) < 1e5f)) {   /* run away or not a number: proc starts it anew */
            if (pre && !ok && maxit <= MORE && __builtin_fabsf(vd) < 1e5f)
                return 0;                                           /* while playing: the last solution stays, and the caller decides (a wrong one would charge the capacitors, and they ring it up) */
            v[V_B1] = vb;
            v[V_C1] = vc;
            v[V_E2] = ve;
            v[V_C2] = vd;
            if (pre) {
                next(0, n0, pre);
                next(1, o0, pre);
            }
            next(2, n1, pre);
            next(3, o1, pre);
            next(4, n2, pre);
            next(5, o2, pre);
            return it;
        }
        u1 = limit(u1, n1, x1, top[2]);
        w1 = limit(w1, o1, y1, top[3]);
        u2 = limit(u2, n2, x2, top[4]);
        w2 = limit(w2, o2, y2, top[5]);
        if (pre) {
            u0 = limit(u0, n0, x0, top[0]);
            w0 = limit(w0, o0, y0, top[1]);
        }
    }
}

/* one copy for the rare calls: the operating point, and a second try while playing */
static __attribute__((noinline)) int solve_slow(const lin *l, const float *j, const float *ib0, const float *ic0, float *v, int pre, int maxit) { return solve(l, j, ib0, ic0, v, pre, maxit); }

static int transistor(bjt *q, float ge, float h, float leak)   /* 1 germanium, 0 silicon */
{
    const float is = GE_IS;
    float br = SI_BR;
    if (ge > 0.0f) {
        float d = leak - is;
        br = (h + 1.0f) * is / (d > 0.05f * is ? d : 0.05f * is);
    }
    q->cf = 1.0f / h;
    q->cr = 1.0f / br;
    q->cf1 = 1.0f + q->cf;
    q->cr1 = 1.0f + q->cr;
    return ge > 0.0f;
}

/* The operating point: the same solver without capacitors, in absolute voltages. */
static __attribute__((noinline)) void bias_point(const int *ge, float vcc, float r1, float r23, float rf, float pf)
{
    lin l;
    float j[NV], ib0[3], ic0[3];
    l.gk = l.gm0 = l.gm1 = l.gm2 = 0.0f;
    l.gf = l.gi = 1.0f / rf;
    l.g[V_B0] = 1.0f / PRB;
    l.g[V_C0] = 1.0f / PRC;
    l.g[V_C1] = 1.0f / r1;
    l.g[V_E2] = 1.0f / pf + l.gf;
    l.g[V_C2] = 1.0f / r23;
    j[V_B0] = j[V_B1] = j[V_E2] = 0.0f;
    j[V_C0] = vcc * l.g[V_C0];
    j[V_C1] = vcc * l.g[V_C1];
    j[V_C2] = vcc * l.g[V_C2];
    for (int i = 0; i < 3; i++) {
        float is = ge[i] ? GE_IS : SI_IS, a = ge[i] ? GE_LIS : SI_LIS;
        S.la[2 * i] = S.la[2 * i + 1] = a;
        S.top[2 * i] = S.top[2 * i + 1] = (XTOP - S.la[2 * i]) * (1.0f / KT);
        S.u[2 * i] = S.w[2 * i] = (-4.0f - a) * (1.0f / KT);        /* the same start every time: no trace of the last preset */
        S.u[2 * i + 1] = S.w[2 * i + 1] = 0.0f;
        ib0[i] = is * (S.q[i].cf + S.q[i].cr);
        ic0[i] = -is * S.q[i].cr;
    }
    for (int n = 0; n < 3; n++)                                     /* the last ones polish: a step below UTOL is still a step */
        solve_slow(&l, j, ib0, ic0, S.bias, 1, 80);
    S.u[0] = S.bias[V_B0];
    S.u[1] = S.bias[V_B0] - S.bias[V_C0];
    S.u[2] = S.bias[V_B1];
    S.u[3] = S.bias[V_B1] - S.bias[V_C1];
    S.u[4] = S.bias[V_C1] - S.bias[V_E2];
    S.u[5] = S.bias[V_C1] - S.bias[V_C2];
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

static void design(const float *p, int full)
{
    int ver = (int)(clampf(p[P_VER], 0.0f, (float)(N_VER - 1)) + 0.5f), pu = (int)(clampf(p[P_PU], 0.0f, 2.0f) + 0.5f);
    float r[M_N], vcc = 9.0f;
    for (int i = 0; i < M_N; i++)
        r[i] = fuzz_parts[ver][i];
    int ge[3];
    popt(p[P_B1], 1.0f, 1000.0f, 1.0f, &r[M_R1]);
    popt(p[P_B2], 0.1f, 1000.0f, 1.0f, &r[M_R2]);
    popt(p[P_RO], 10.0f, 10000.0f, 1e-3f, &r[M_R3]);
    popt(p[P_H1], 10.0f, 1000.0f, 1.0f, &r[M_H1]);
    popt(p[P_H2], 10.0f, 1000.0f, 1.0f, &r[M_H2]);
    popt(p[P_LEAK], 1.0f, 1000.0f, 1e-3f, &r[M_L1]);
    popt(p[P_LEAK], 1.0f, 1000.0f, 1e-3f, &r[M_L2]);
    popt(p[P_CIN], 1.0f, 20000.0f, 1e-3f, &r[M_CIN]);
    popt(p[P_CE], 0.1f, 200.0f, 1.0f, &r[M_CE]);
    popt(p[P_CB], 1.0f, 5000.0f, 1e-6f, &r[M_CB1]);
    popt(p[P_CB], 1.0f, 5000.0f, 1e-6f, &r[M_CB2]);
    popt(p[P_VCC], 3.0f, 18.0f, 1.0f, &vcc);
    int pre = r[M_PRE] > 0.0f, lg = r[M_GE2] > 0.0f ? FUZZ_OS_LOG2 : LGMAX;
    const float g2 = 2.0f * FS_KHZ * (float)(1 << lg);              /* 2 / T, per ms */
    ge[0] = transistor(&S.q[0], 1.0f, PH, PL);
    ge[1] = transistor(&S.q[1], r[M_GE1], r[M_H1], r[M_L1]);
    ge[2] = transistor(&S.q[2], r[M_GE2], r[M_H2], r[M_L2]);
    S.sg = r[M_SG];

    /* source: the guitar's volume pot scales the pickup's impedance by x^2 and adds its own */
    const float *q = fuzz_pickups[pu];
    float x = taper_log(p[P_GTR]);
    x = x > 1e-3f ? x : 1e-3f;
    float x2 = x * x, gl = q[1] > 0.0f ? 1.0f / (g2 * q[1] * x2) : 1e6f;
    float g[NS] = { q[2] / x2 * g2, 0.0f, pre ? PC1 * g2 : 0.0f, (pre ? PC2 : r[M_CIN]) * g2, PC3 * g2, r[M_CE] * g2, r[M_CO] * g2,
                    PCB * g2, r[M_CB1] * g2, r[M_CB2] * g2 };
    static const uint8_t DAMP[6] = { S_IN, S_K, S_M0, S_M1, S_M2, S_Q };
    for (int i = 0; i < 6; i++)
        g[DAMP[i]] *= 0.5f + 0.5f * RO;                             /* C / (theta T), theta = 1 / (1 + RHO) */
    float iw = (1.0f - taper_log(100.0f - clampf(p[P_FUZZ], 0.0f, 100.0f)));    /* reverse log: part of the pot that CE bridges */
    float rb = pot(r[M_PF] * iw), rt = pot(r[M_PF] * (1.0f - iw));

    bias_point(ge, vcc, r[M_R1], r[M_R2] + r[M_R3], r[M_RF], rb + rt);
    if (ver != S.ver) {                                             /* another circuit, perhaps another rate: start at rest */
        full = 1;
        clear();
    }
    for (int i = 0; i < NS; i++) {                                  /* a part change keeps the signal on the capacitors; the bias moves without a sound */
        S.s[i] = full || !(S.g[i] > 0.0f) ? 0.0f : S.s[i] * (g[i] / S.g[i]);
        S.g[i] = g[i];
    }
    S.pre = pre;
    S.lg = lg;
    S.ver = ver;

    /* EMF e = x u -> pickup (R + L) || C || pot -> series pot -> node q (MkII: C1) -> input capacitor -> base */
    S.eg = x * S.sg;
    S.grl = 1.0f / (q[0] * x2 + 1.0f / gl);
    S.kl = S.grl / gl;
    S.s[S_L] = q[1] > 0.0f && !full ? S.s[S_L] : 0.0f;
    S.igt = 1.0f / (S.grl + g[S_T] + (q[1] > 0.0f ? 1.0f / (q[3] * x2) : 0.0f));
    S.ga = 1.0f / (S.igt + x * (1.0f - x) * q[3]);
    S.iq = 1.0f / (S.ga + g[S_Q] + g[S_IN]);
    S.gi0 = S.iq * g[S_IN];                                         /* v_q = iq (ga E + s1 + sin) + gi0 v_b */
    S.gin = g[S_IN] * (S.ga + g[S_Q]) * S.iq;

    /* Fuzz pot: e2 -> rt -> wiper (rb || CE); c2 -> R2 -> output tap (R3 to the supply, CO -> Volume pot) */
    S.ge1 = 1.0f / rt;
    S.iwe = 1.0f / (S.ge1 + 1.0f / rb + g[S_E]);
    S.kw = S.ge1 * S.iwe;
    float vl = taper_log(p[P_VOL]), lo = pot(r[M_PV] * vl), hi = pot(r[M_PV] * (1.0f - vl));
    lo = lo * RAMP / (lo + RAMP);
    S.gco = 1.0f / (hi + lo + 1.0f / g[S_O]);
    S.ko = 1.0f / g[S_O];
    S.kv = lo * FUZZ_OUT * S.sg;
    S.g2 = 1.0f / r[M_R2];
    S.km = 1.0f / (S.g2 + 1.0f / r[M_R3] + S.gco);

    lin *l = &S.l;
    l->gf = 1.0f / r[M_RF];
    l->gm0 = g[S_M0];
    l->gm1 = g[S_M1];
    l->gm2 = g[S_M2];
    l->gk = pre ? g[S_K] : 0.0f;
    l->gi = l->gf + l->gm1 + (pre ? g[S_K] : S.gin);
    l->g[V_B0] = S.gin + 1.0f / PRB + l->gm0;
    l->g[V_C0] = 1.0f / PRC + l->gm0 + l->gk;
    l->g[V_C1] = 1.0f / r[M_R1] + l->gm1 + l->gm2;
    l->g[V_E2] = S.ge1 * (1.0f - S.kw) + l->gf;
    l->g[V_C2] = S.g2 * (1.0f - S.g2 * S.km) + l->gm2;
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

static __attribute__((noinline)) int again(const float *j, float *v, int pre)
{
    for (int i = 0; i < 6; i++)
        S.u[i] = 0.0f;
    return solve_slow(&S.l, j, S.ib0, S.ic0, v, pre, MORE) ? MAXIT : 0;
}

INL void run(float *restrict x, int n, const int pre)
{
    const float eg = S.eg, ga = S.ga, igt = S.igt, grl = S.grl, kl = S.kl, iq = S.iq, gi0 = S.gi0, kw = S.kw, iwe = S.iwe, ge1 = S.ge1, g2 = S.g2;
    const float kh = 2.0f * kl - 1.0f, km = S.km, gco = S.gco, ko = S.ko, kv = S.kv;
    const float gt2 = 2.0f * S.g[S_T], gq2 = (1.0f + RO) * S.g[S_Q], gn = S.g[S_IN], gk = S.g[S_K], gE2 = 2.0f * S.g[S_E], gm0 = S.g[S_M0];
    const float gm1 = S.g[S_M1], gm2 = S.g[S_M2];
    float s[NS], v[NV], j[NV];
    for (int i = 0; i < NS; i++)
        s[i] = S.s[i];
    for (int i = 0; i < NV; i++)
        v[i] = 0.0f;
    for (int i = 0; i < n; i++) {
        float jt = s[S_T] - kl * s[S_L], E = MA(eg, x[i], -igt * jt), h = iq * (MA(ga, E, s[S_Q]) + s[S_IN]), ji = MA(gn, h, -s[S_IN]);
        float hw = iwe * s[S_E], jo = gco * ko * s[S_O], hm = km * jo;
        j[V_C1] = s[S_M2] - s[S_M1];
        j[V_E2] = ge1 * hw;
        j[V_C2] = MA(g2, hm, -s[S_M2]);
        if (pre) {
            j[V_B0] = ji + s[S_M0];
            j[V_C0] = s[S_K] - s[S_M0];
            j[V_B1] = s[S_M1] - s[S_K];
        } else {
            j[V_B1] = ji + s[S_M1];
        }
        int its = solve(&S.l, j, S.ib0, S.ic0, v, pre, MAXIT);
        if (pre && __builtin_expect(!its, 0)) {
            its = again(j, v, pre);
#ifdef FUZZ_COUNT
            if (!its)
                fuzz_its[0]++;
#endif
            if (!its) {                                             /* no solution: this step is left out */
                x[i] = i ? x[i - 1] : 0.0f;
                continue;
            }
        }
#ifdef FUZZ_COUNT
        fuzz_its[its]++;
#endif
        float vb = pre ? v[V_B0] : v[V_B1], vq = MA(gi0, vb, h);
        float vt = igt * MA(ga, eg * x[i] - igt * jt - vq, jt);     /* across the pickup */
        s[S_L] = MA(2.0f * grl, vt, kh * s[S_L]);
        s[S_T] = MA(gt2, vt, -s[S_T]);
        s[S_Q] = MA(gq2, vq, -RO * s[S_Q]);
        s[S_IN] = MA((1.0f + RO) * gn, vq - vb, -RO * s[S_IN]);
        if (pre) {
            s[S_K] = MA((1.0f + RO) * gk, v[V_C0] - v[V_B1], -RO * s[S_K]);
            s[S_M0] = MA((1.0f + RO) * gm0, v[V_B0] - v[V_C0], -RO * s[S_M0]);
        }
        s[S_M1] = MA((1.0f + RO) * gm1, v[V_B1] - v[V_C1], -RO * s[S_M1]);
        s[S_M2] = MA((1.0f + RO) * gm2, v[V_C1] - v[V_C2], -RO * s[S_M2]);
        s[S_E] = MA(gE2, MA(kw, v[V_E2], hw), -s[S_E]);
        float io = MA(gco, MA(km * g2, v[V_C2], hm), -jo);
        s[S_O] = MA(2.0f, io, s[S_O]);
        x[i] = io * kv;
    }
    for (int i = 0; i < NS; i++)
        S.s[i] = s[i];
}

static __attribute__((noinline)) void run_pair(float *restrict x, int n) { run(x, n, 0); }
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
    const int lg = S.lg;
    up2(S.up[0], hb_coef, HB_N, x, m);
    for (int l = 1; l < lg; l++)
        up2(S.up[l], hb_coef2, HB_N2, x, m << l);
    if (S.pre)
        run_three(x, m << lg);
    else
        run_pair(x, m << lg);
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
