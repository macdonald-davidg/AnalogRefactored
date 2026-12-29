/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The junction solver of net.h for one arrangement of ports, third form (net_newton.h, net_fast.h came before): it solves for the ports' currents
 * instead of their voltages. For modules written by circuits/kit.py. Our own code.
 *
 * v = p + K j (the linear part) and j = f(v). A port's linearisation at u is j = g v + (f - g u), so (1/g - K) j = p - u + f/g: K never changes
 * from sample to sample, only the diagonal does. Every row is scaled by its own g, so g = 0 (a junction that is off) needs no special case and each port one division.
 * u and v are not voltages but the exponents of the junctions' laws (log2 of the current; a JFET: its overdrive): net_finish has folded slopes and offsets into K, D, E and p0,
 * so a junction reads its exponent as it stands. The bias search still counts in volts; hence k, la, lb in the laws below, which are 1, 0 and the pair's sum while playing.
 * CK, CP, CMASK, CTYPE as in net_fast.h. CIDLE: how many ports at the end are junctions that are mostly off (a transistor's collector side); whether one conducts is
 * known from the starting point, so the short system or the whole one is solved, never a repair of one by the other.
 * CMID: so many of them, the first ones, conduct often: a third size of the system, with them and without the rest.
 * NET_OPSOFF: among the idle ports there are op-amp outputs too (CA), idle between their supply limits. All ports may be idle: then the stage is linear until one of them wakes.
 * Rare cases go to the shared code below: halved steps, then a walk from the last sample's solution. net_left limits it per block. */
#ifndef GP_NET_CUR_H
#define GP_NET_CUR_H
static int net_left;
#ifndef NET_TIGHT                                                   /* 1: smaller, a few percent slower; 2: smaller again, and slow while a transistor saturates (CSMALL: that for one arrangement) */
#define NET_TIGHT 0
#endif
#ifndef CEASY
#define CEASY 1
#endif
#ifndef CLOOSE
#define CLOOSE 0.6f
#endif
#ifndef CWALK
#define CWALK 24
#endif
#ifndef NET_EXTRA                                                   /* how many iterations beyond the first a block may spend before "good enough" gets wider: a chord that begins makes most samples want two or three */
#define NET_EXTRA 1200
#endif
#ifndef CFTOL
#define CFTOL 0.05f                                                 /* V: a FET that moves by less is linear enough; its error is the square of this against the pinch-off voltage */
#endif
#ifndef NOHOLD
#define CHOLD                                                       /* a sample without a solution keeps the last one's currents */
#endif
#ifndef CAGAIN
#define CAGAIN 16                                                   /* so many iterations more from the state at rest, when those from the last solution found nothing: a circuit that snaps from one state into another has no way there from the old one */
#endif
#ifndef NET_LAST                                                    /* and how many more until a sample gets two and no more, solved or not: the bound of what a block can cost */
#define NET_LAST 400
#endif
#ifndef CHASTE
#define CHASTE 1.5f                                                 /* then: times n Vt. Asked only where the usual test has failed */
#endif
static int net_extra;
#ifdef NET_SKIP
#define NET_LATE || net_extra < -NET_LAST
#else
#define NET_LATE
#endif
#ifndef NET_CALL                                                    /* or INL, or static __attribute__((noinline)): kit.py takes the fastest */
#define NET_CALL static
#endif
#ifndef COFFMAX
#define COFFMAX 0
#endif
#ifdef NET_OPSOFF                                                   /* does an idle port want to conduct at n (exponents k n + la, lb - k n)? */
#define CWAKE(c, i, ty, n, lim) (!(MA(n, (c)->k[i], (c)->la[i]) < (lim)) || ((ty) == CA && !(MA(-(n), (c)->k[i], (c)->lb[i]) < (lim))))
#else
#define CWAKE(c, i, ty, n, lim) (!(MA(n, (c)->k[i], (c)->la[i]) < (lim)))
#endif
#define CNONE (-45.0f + CSHIFT)                                                /* log2 mA: an exponential below this is not even computed */

/* slope g and current f (from the bias) of a port at u; x, y: its exponents. While playing: slope 1, offset 0 */
INL void net_play(const port_t *restrict c, const int i, const int ty, float u, float *restrict x, float *restrict y, float *restrict g, float *restrict f)
{
    *x = u;
    *y = 0.0f;
    if (ty == CF) {
        float o = cmax(u, 0.0f);
        *x = c->la[i] * o;
        *f = MA(*x, o, -c->f0[i]);
        *g = 2.0f * *x;
    } else if (ty == CV) {
        *x = 0.0f;
        *g = c->la[i];
        *f = MA(*g, u, -c->f0[i]);
    } else if (ty == CA) {
        *y = c->lb[i] - u;
        float e = u > CNONE ? cexpn(u) : 0.0f, h = *y > CNONE ? cexpn(*y) : 0.0f;
        *g = (e + h) * CLN2;
        *f = e - h - c->f0[i];
    } else {
        float e = cexpn(u);
        *g = e * CLN2;
        *f = e - c->f0[i];
    }
}

/* is the linearisation at u good enough at n? */
INL int net_near(const port_t *restrict c, const int i, const int ty, float u, float n, float x, float y, float tol)
{
    float d = n - u, k = c->k[i];
    if (ty == CV)
        return n == n;
    if (ty == CF)
        return __builtin_fabsf(d) < tol * (CFTOL / (CTOL * CLOG2E)) || (u + c->lb[i] < 0.0f && n + c->lb[i] < 0.0f);
    return __builtin_fabsf(d * k) < tol || (x < COFF && MA(n, k, c->la[i]) < COFF && (ty != CA || (y < COFF && MA(-n, k, c->lb[i]) < COFF)));
}

INL float net_lim(const port_t *restrict c, const int i, const int ty, float u, float n, float x, float y)
{
    return ty >= CF ? n : ty == CA && n < u ? -climit(-u, -n, y, c->k[i]) : climit(u, n, x, c->k[i]);
}

/* the open voltages without the idle ports' share: now those ports count */
INL void net_open(const port_t *restrict c, const float *restrict p, float *restrict o, const int np)
{
#pragma GCC unroll 1
    for (int i = 0; i < np; i++)
        o[i] = p[i] - c->pi[i];
}

#pragma GCC push_options
#pragma GCC optimize("Os")                                          /* the rare cases: small, not fast */
/* net_play for the bias search too: slope g and current f (from the bias) of a port at u */
static __attribute__((noinline)) void net_law(const port_t *restrict c, const int i, const int ty, float u, float *restrict g, float *restrict f)
{
    if (ty == CF) {                                                 /* half a parabola */
        float o = cmax(c->lb[i] + u, 0.0f);
        *g = 2.0f * c->la[i] * o;
        *f = MA(c->la[i] * o, o, -c->f0[i]);
    } else if (ty == CV) {                                          /* la: the conductance now, mS */
        *g = c->la[i];
        *f = MA(*g, u, -c->f0[i]);
    } else {
        float k = c->k[i], e, h = 0.0f;
        e = cexp0(MA(u, k, c->la[i]));
        if (ty == CA)
            h = cexp0(MA(-u, k, c->lb[i]));
        *g = (e + h) * (k * CLN2);
        *f = e - h - c->f0[i];
    }
}

/* The quick test said no: is the solution n good enough after all (a junction that is off may move freely)? If not, u becomes the next start.
 * Ports q..np-1 were left out as idle: they have to stay so */
static __attribute__((noinline)) int net_next(const port_t *restrict c, const uint8_t *restrict ty, const int q, const int np, float *restrict u, const float *restrict n, float tol)
{
    int ok = 1;
    float w[NET_P];
    if (tol < 0.0f)                                                 /* from net_any: strict */
        tol = -tol;
    else if (--net_extra < 0)
        tol = CHASTE * CLOG2E;
    for (int i = 0; i < np; i++) {
        float x = MA(u[i], c->k[i], c->la[i]), y = MA(-u[i], c->k[i], c->lb[i]);
        ok = ok && (i < q ? net_near(c, i, ty[i], u[i], n[i], x, y, tol) : !CWAKE(c, i, ty[i], n[i], COFF));
        w[i] = net_lim(c, i, ty[i], u[i], n[i], x, y);
    }
    for (int i = 0; i < np && !ok; i++)
        u[i] = w[i];
    return ok;
}

/* The rare cases calculate in double precision: at rest a node that hangs on junctions alone makes entries of 1e7 kOhm in K, and small differences of them count.
 * They read K from W.k0. */
#define MD(a, b, c) __builtin_fma((a), (b), (c))
static void net_wide(const port_t *restrict c, const int np)
{
    for (int i = 0; i < np; i++)
        for (int k = 0; k < np; k++)
            W.k0[i][k] = c->K[i][k];
}

/* one step, any np ports. n: the solution, j: its currents, lim: where to go next. Returns 1 if n is good */
static __attribute__((noinline)) int net_any(const port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict p, const float *restrict u,
                                             float *restrict j, float *restrict n, float *restrict lim)
{
    double S[NET_P][NET_P], t[NET_P], b[NET_P], z[NET_P];
    float g, f;
    for (int i = 0; i < np; i++) {
        b[i] = (double)p[i] - (double)u[i];
        for (int k = 0; k < np; k++)
            S[i][k] = W.k0[i][k];
    }
    for (int i = 0; i < np; i++) {
        net_law(c, i, ty[i], u[i], &g, &f);
        double d = 1.0 / MD(-(double)g, S[i][i], 1.0);
        t[i] = (double)g * d;
        z[i] = MD(t[i], b[i], (double)f * d);
        for (int r = i + 1; r < np; r++) {
            double m = S[r][i] * t[i];
            b[r] = MD(S[r][i], z[i], b[r]);
            for (int k = i + 1; k < np; k++)
                S[r][k] = MD(m, S[i][k], S[r][k]);
        }
    }
    for (int i = np - 1; i >= 0; i--) {
        double s = 0.0;
        for (int k = i + 1; k < np; k++)
            s = MD(S[i][k], z[k], s);
        z[i] = MD(t[i], s, z[i]);
        j[i] = (float)z[i];
    }
    for (int i = 0; i < np; i++) {
        double s = (double)p[i];
        for (int k = 0; k < np; k++)
            s = MD(W.k0[i][k], z[k], s);
        n[i] = (float)s;
        lim[i] = u[i];
    }
    return net_next(c, ty, np, np, lim, n, -0.15f * CLOG2E);
}

/* how far u is from solving the equations: the sum of the squares of u - p - K f(u); f: the currents at u; e: p would have to be this (or 0) */
static __attribute__((noinline)) float net_miss(const port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict p, const float *restrict u, float *restrict f,
                                                float *restrict e)
{
    float t = 0.0f;
    for (int i = 0; i < np; i++) {
        float g;
        net_law(c, i, ty[i], u[i], &g, &f[i]);
    }
    for (int i = 0; i < np; i++) {
        double d = (double)u[i];
        for (int k = 0; k < np; k++)
            d = MD(-W.k0[i][k], (double)f[k], d);
        if (e)
            e[i] = (float)d;
        float q = (float)(d - (double)p[i]);
        t = MA(q, q, t);
    }
    return t;
}

/* The usual path failed at u: slow and safe steps, then the walk. live: not the search for the bias. n: the solution, j its currents. Returns 1 if solved;
 * if not, the best estimate */
static __attribute__((noinline)) int net_rescue(const port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict po, float *restrict u,
                                                float *restrict j, float *restrict n, const int live)
{
    float w[NET_P], f[NET_P], q[NET_P], b[NET_P], o[NET_P], p[NET_P], t = 0.0f, h = 0.125f;
    if (live)
        net_wide(c, np);
#ifdef CHOLD
    if (live && net_left <= 0)
        goto hold;
#endif
    for (int i = 0; i < np; i++)
        p[i] = live ? po[i] - c->pi[i] : po[i];
    for (int it = CSLOW; it < (live ? CMAXIT : 60); it++) {         /* along Newton's direction, halved until the equations are missed by less */
        float a = 1.0f, m = net_miss(c, ty, np, p, u, f, 0);
        if (live && --net_left <= 0)
            break;
        if (net_any(c, ty, np, p, u, j, n, w))
            return 1;
        for (int k = 0; k < 14; k++, a *= 0.5f) {
            for (int i = 0; i < np; i++)
                w[i] = MA(a, n[i] - u[i], u[i]);
            if (net_miss(c, ty, np, p, w, f, 0) < m)
                break;
        }
        for (int i = 0; i < np; i++)
            u[i] = w[i];
    }
    if (!live)
        return net_any(c, ty, np, p, u, j, n, w);
    for (int i = 0; i < np; i++)
        b[i] = c->w[i];
    net_miss(c, ty, np, p, b, f, o);                                /* o: the open voltages the last solution belongs to */
    for (int k = 0; k < CWALK && t < 1.0f && net_left > 0; k++) {
        float e = t + h < 1.0f ? t + h : 1.0f;
        int ok = 0;
        for (int i = 0; i < np; i++) {
            q[i] = MA(e, p[i] - o[i], o[i]);
            w[i] = b[i];
        }
        for (int it = 0; it < 8 && !ok; it++, net_left--) {
            float z[NET_P];
            for (int i = 0; i < np; i++)
                z[i] = w[i];
            ok = net_any(c, ty, np, q, z, j, n, w);
        }
        if (ok) {
            t = e;
            h *= 1.5f;
            for (int i = 0; i < np; i++)
                b[i] = n[i];
        } else {
            h *= 0.25f;
        }
    }
    if (t >= 1.0f)
        return 1;
#ifdef CHOLD                                                        /* the last solution's currents once more: a wrong guess up an exponential would throw the capacitors far off */
hold:
    for (int i = 0; i < np; i++) {
        float g;
        n[i] = live ? c->w[i] : u[i];
        net_law(c, i, ty[i], n[i], &g, &j[i]);
    }
#else
    net_miss(c, ty, np, p, u, j, 0);
    for (int i = 0; i < np; i++)
        n[i] = u[i];
#endif
    return 0;
}

/* iteration number it has failed: go on? After CSLOW of them from the state at rest: a circuit that snaps from one state into another has no way there from the old one */
static __attribute__((noinline)) int net_more(const port_t *restrict c, float *restrict u, const int np, const int it)
{
    if (net_extra < -NET_LAST && it > 1) {                          /* the block's time is up: no search any more */
        net_left = 0;
        return 0;
    }
    if (it == CSLOW) {
        if (net_left <= 0)
            return 0;
        net_left -= 4;                                              /* about what it costs, in slow iterations */
        for (int i = 0; i < np; i++)
            u[i] = c->r[i];
    }
    return it < CSLOW + CAGAIN;
}

/* the rest voltages: start at c->u, end in v, c->w and c->u */
static __attribute__((noinline)) void net_bias(port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict p, float *restrict v)
{
    float j[NET_P], u[NET_P], w[NET_P];
    int ok = 0;
    for (int i = 0; i < np; i++)
        w[i] = c->u[i];
    for (int it = 0; it < CSLOW && !ok; it++) {
        for (int i = 0; i < np; i++)
            u[i] = w[i];
        ok = net_any(c, ty, np, p, u, j, v, w);
    }
    if (!ok)
        net_rescue(c, ty, np, p, u, j, v, 0);
    for (int i = 0; i < np; i++)
        c->w[i] = v[i];
}
#pragma GCC pop_options
#endif

static const uint8_t CPT(CK, mask)[CP][CP] = CMASK;                 /* bit 0: entries of K that can differ from zero; bit 1: those the elimination fills */
#define CNZ(i, k) (CPT(CK, mask)[i][k] & 1)
#define CFL(i, k) (CPT(CK, mask)[i][k] & 2)
static const uint8_t CPT(CK, type)[CP] = CTYPE;

#ifndef CMANY_
#define CMANY_
INL int net_many(const uint8_t *m, const int q)
{
    int n = 0;
#pragma GCC unroll 16
    for (int k = 0; k < q; k++)
        n += m[k] & 1;
    return n > 3;
}
#endif
#define CMANY(i, q) net_many(CPT(CK, mask)[i], q)
/* one step over the first q ports (the others carry their rest current's opposite: pi). Returns 1 if the solution n, j is good; else u is the next start */
INL int CPT(CK, step)(const port_t *restrict c, const float *restrict p, float *restrict u, float *restrict j, float *restrict n, const int q, const float tol)
{
    float S[CP][CP], x[CP], y[CP], t[CP], b[CP], w[CP], h[CP], a = 0.0f;
#pragma GCC unroll 16
    for (int i = 0; i < q; i++) {
        b[i] = p[i] - u[i];
    }
#pragma GCC unroll 16
    for (int i = 0; i < q; i++) {
        float g, f, s = c->K[i][i];
        net_play(c, i, CPT(CK, type)[i], u[i], &x[i], &y[i], &g, &f);
#pragma GCC unroll 16
        for (int k = 0; k < i; k++)                                 /* row i, up to the diagonal: the pivots before it */
            if (CFL(i, k)) {
                float o = CNZ(i, k) ? c->K[i][k] : 0.0f;
#pragma GCC unroll 16
                for (int l = 0; l < k; l++)
                    if (CFL(i, l) && CFL(l, k))
                        o = MA(S[i][l], S[l][k], o);
                b[i] = MA(o, j[k], b[i]);
                S[i][k] = o * t[k];
                s = CFL(k, i) ? MA(S[i][k], S[k][i], s) : s;
            }
#pragma GCC unroll 16
        for (int k = i + 1; k < q; k++)                             /* and beyond it */
            if (CFL(i, k)) {
                float o = CNZ(i, k) ? c->K[i][k] : 0.0f;
#pragma GCC unroll 16
                for (int l = 0; l < i; l++)
                    if (CFL(i, l) && CFL(l, k))
                        o = MA(S[i][l], S[l][k], o);
                S[i][k] = o;
            }
        float d = 1.0f / MA(-g, s, 1.0f);
        t[i] = g * d;
        j[i] = MA(t[i], b[i], f * d);
        if (CMANY(i, q)) {
            h[i] = d;
            w[i] = MA(f, s, b[i]);
        }
    }
#pragma GCC unroll 16
    for (int i = q - 2; i >= 0; i--) {
        float s = 0.0f;
        int any = 0;
#pragma GCC unroll 16
        for (int k = i + 1; k < q; k++)
            if (CFL(i, k)) {
                s = any ? MA(S[i][k], j[k], s) : S[i][k] * j[k];
                any = 1;
            }
        if (any)
            j[i] = MA(t[i], s, j[i]);
        if (any && CMANY(i, q))
            w[i] += s;
    }
#pragma GCC unroll 16
    for (int i = 0; i < q; i++) {
        float s = p[i];
        if (CMANY(i, q)) {                                          /* how far the port moves, from the elimination: the same as the row of K below, for less */
            s = MA(h[i], w[i], u[i]);
        } else {
#pragma GCC unroll 16
            for (int k = 0; k < q; k++)
                if (CNZ(i, k))
                    s = MA(c->K[i][k], j[k], s);
        }
        n[i] = s;
        if (CPT(CK, type)[i] == CV)
            continue;
        s = COFFMAX && CPT(CK, type)[i] == CJ ? cmax(s, COFF) - cmax(u[i], COFF) : s - u[i];      /* a junction that stays off may move freely */
        if (CPT(CK, type)[i] == CF)
            s *= CTOL * CLOG2E / CFTOL;
        a = MA(s, s, a);
    }
#ifdef CIDLE
    if (q < CP) {
#pragma GCC unroll 16
        for (int i = q; i < CP; i++) {
            float s = p[i];
#pragma GCC unroll 16
            for (int k = 0; k < q; k++)
                if (CNZ(i, k))
                    s = MA(c->K[i][k], j[k], s);
            n[i] = s;
#ifdef NET_OPSOFF
            if (__builtin_expect(!(s < COFF) || (CPT(CK, type)[i] == CA && !(c->lb[i] - s < COFF)), 0))
#else
            if (__builtin_expect(!(s < COFF), 0))
#endif
                a = 1e30f;                                          /* it wants to conduct */
        }
    }
#endif
    if (a < tol * tol)                                              /* all at once; a NaN fails */
        return 1;
#ifdef NET_SKIP                                                     /* the block's time is up: one step a sample, and the search goes on in the next one */
    if (net_extra < -NET_LAST) {
#pragma GCC unroll 16
        for (int i = 0; i < CP; i++)
            u[i] = net_lim(c, i, CPT(CK, type)[i], u[i], n[i], u[i], c->lb[i] - u[i]);
        return 0;
    }
#endif
#if !NET_TIGHT
    int ok = q == CP || a < 1e29f;
#pragma GCC unroll 16
    for (int i = 0; i < q; i++)
        ok = ok && net_near(c, i, CPT(CK, type)[i], u[i], n[i], x[i], y[i], tol);
    if (ok)
        return 1;
#endif
    return net_next(c, CPT(CK, type), q, CP, u, n, tol);
}

#ifdef CMID
static __attribute__((noinline)) int CPT(CK, some)(const port_t *restrict c, const float *restrict p, float *restrict u, float *restrict j, float *restrict n, const float tol)
{
    float o[CP];
#pragma GCC unroll 16
    for (int i = 0; i < CP; i++) {
        float s = p[i];
#pragma GCC unroll 16
        for (int k = CP - CIDLE; k < CP - CIDLE + CMID; k++)        /* these count now */
            if (CNZ(i, k))
                s = MA(c->K[i][k], c->f0[k], s);
        o[i] = s;
    }
    return CPT(CK, step)(c, o, u, j, n, CP - CIDLE + CMID, tol);
}
#endif

#ifdef CIDLE
static __attribute__((noinline)) int CPT(CK, whole)(const port_t *restrict c, const float *restrict p, float *restrict u, float *restrict j, float *restrict n, const float tol)
{
#if NET_TIGHT > 1 || defined CSMALL
    float w[CP], o[CP];
    (void)tol;
    net_open(c, p, o, CP);
    net_wide(c, CP);
    if (net_any(c, CPT(CK, type), CP, o, u, j, n, w))
        return 1;
    for (int i = 0; i < CP; i++)
        u[i] = w[i];
    return 0;
#else
    float o[CP];
    net_open(c, p, o, CP);
    return CPT(CK, step)(c, o, u, j, n, CP, tol);
#endif
}
#endif

/* The ports' currents j for the open voltages p. Returns 0 if there is no solution. The idle ports' currents are whole ones, not from the bias (net_fstep has the rest of them as a constant),
 * and count only if the result has bit 8 or is 0 */
NET_CALL int CK(port_t *restrict c, const float *restrict p, float *restrict j)
{
    float u[CP], n[CP];
    int ok = 0, it = 1, on = 0;
#pragma GCC unroll 16
    for (int i = 0; i < CP; i++)
        u[i] = c->u[i];
    for (;; it++) {
        const float tol = it > CEASY NET_LATE ? CLOOSE * CLOG2E : CTOL * CLOG2E;    /* a sample that fights: near is good enough */
#ifdef CIDLE
        on = 0;
#ifdef CMID
#pragma GCC unroll 16
        for (int i = CP - CIDLE; i < CP - CIDLE + CMID; i++)
            on |= u[i] >= COFF - 4.0f;
#pragma GCC unroll 16
        for (int i = CP - CIDLE + CMID; i < CP; i++)
#else
#pragma GCC unroll 16
        for (int i = CP - CIDLE; i < CP; i++)                       /* lower than the limit for leaving it out: else a small current could flip for ever */
#endif
#ifdef CMID
#define COTHERS 2 *
#else
#define COTHERS
#endif
#ifdef NET_OPSOFF
            on |= COTHERS (u[i] >= COFF - 4.0f || (CPT(CK, type)[i] == CA && c->lb[i] - u[i] >= COFF - 4.0f));
#else
            on |= COTHERS (u[i] >= COFF - 4.0f);
#endif
#ifdef CMID
        ok = on == 1 ? CPT(CK, some)(c, p, u, j, n, tol) :
#else
        ok =
#endif
             __builtin_expect(on, 0) ? CPT(CK, whole)(c, p, u, j, n, tol) : CPT(CK, step)(c, p, u, j, n, CP - CIDLE, tol);
#else
        ok = CPT(CK, step)(c, p, u, j, n, CP, tol);
#endif
        if (__builtin_expect(ok, 1))
            break;
#ifdef NET_SKIP
        if (net_extra < -NET_LAST) {
            for (int i = 0; i < CP; i++)
                c->u[i] = u[i];
            return 0;
        }
#endif
        if (!net_more(c, u, CP, it))
            break;
    }
    if (__builtin_expect(!ok, 0)) {
        ok = net_rescue(c, CPT(CK, type), CP, p, u, j, n, 1);
        it = ok ? CMAXIT : 0;
        on = 2;
    }
#ifdef NET_COUNT
    net_its[it < 63 ? it : 63]++;
#endif
#ifdef CIDLE
    if (__builtin_expect(on, 0)) {
#pragma GCC unroll 16
        for (int i = CP - CIDLE; i < CP; i++)
#ifdef CMID
            j[i] = on == 1 && i >= CP - CIDLE + CMID ? 0.0f : j[i] + c->f0[i];
#else
            j[i] += c->f0[i];
#endif
        it |= it ? 256 : 0;
    }
#else
    (void)on;
#endif
#pragma GCC unroll 16
    for (int i = 0; i < CP; i++) {                                  /* start the next sample where the last two point, not far up an exponential */
        float d = n[i] - c->w[i];
        c->w[i] = n[i];
        if (CPT(CK, type)[i] < CF)
            d = cmin(d, 0.5f * CLOG2E);
        if (CPT(CK, type)[i] == CA)
            d = cmax(d, -0.5f * CLOG2E);
        c->u[i] = n[i] + d;
    }
    if (__builtin_expect(!ok, 0))
#ifdef CHOLD
        for (int i = 0; i < CP; i++)
            c->u[i] = c->r[i];                                      /* look elsewhere next time: from rest */
#else
        for (int i = 0; i < CP; i++) {
            c->u[i] = net_left > 0 ? c->r[i] : n[i];                  /* look elsewhere next time: from rest; or, when only the time was short, go on from here */
            if (net_left > 0)
                c->w[i] = c->r[i];
        }
#endif
    return it;
}
#undef CK
#undef CP
#undef CMANY
#undef CTYPE
#undef CIDLE
#undef CMID
#undef COTHERS
#undef CSMALL
#undef CNZ
#undef CFL
#undef CMASK

#ifndef GP_NET_CSTEP
#define GP_NET_CSTEP
typedef int (*netcur_t)(port_t *restrict, const float *restrict, float *restrict);
#ifdef NET_SKIP                                                     /* for a circuit of one stage */
static float net_last;
#endif
/* net_step of net.h for circuits with many zeros. tap: a second node's voltage, tl, tq, to: its L, Q, O; see net_finish. zd, zc, za: rows of bits, which D, C, A entries exist; ze, zb: which E, B; zl, zq: L, Q; ni: idle ports at the end */
INL float net_ftap(net_t *restrict c, float in, float *restrict tap, const uint32_t tl, const uint32_t tq, const int to, const int nm, const int np, const netcur_t newton, const uint32_t *zd, const uint32_t *zc,
                    const uint32_t *za, const uint32_t ze, const uint32_t zb, const uint32_t zl, const uint32_t zq, const int zo, const int ni)
{
    float p[NET_P], f[NET_P], x[NET_M], y = zo ? c->O * in : 0.0f;
    const int na = np - ni;
    int on = 0;
#ifdef NET_TAP
    float t = to ? c->To * in : 0.0f;
#else
    (void)tl, (void)tq, (void)to;
    (void)tap;
#endif
#pragma GCC unroll 32
    for (int m = 0; m < nm; m++)
        x[m] = c->x[m];
    if (np) {
#pragma GCC unroll 16
        for (int i = 0; i < np; i++) {
            float s = ze >> i & 1 ? MA(c->E[i], in, c->j.p0[i]) : c->j.p0[i];
#pragma GCC unroll 32
            for (int m = 0; m < nm; m++)
                if (zd[i] >> m & 1)
                    s = MA(c->D[i][m], x[m], s);
            p[i] = s;
        }
        const int ok = newton(&c->j, p, f);
        on = ok == 0 || ok & 256;
        if (__builtin_expect(ok == 0, 0)) {
            if (++c->fails >= CSTUCK) {
                for (int m = 0; m < nm; m++)
                    c->x[m] = 0.0f;
                c->fails = 0;
#ifdef NET_TAP
                if (tl | tq)
                    *tap = 0.0f;
#endif
                return 0.0f;
            }
#ifdef NET_SKIP                                                     /* a circuit that snaps: a step without a solution is left out, else the held currents make spikes far beyond the supply */
            return net_last;
#endif
        } else {
            c->fails = 0;
        }
    }
#pragma GCC unroll 32
    for (int m = 0; m < nm; m++) {
        const int idle = ni && zc[m] >> na;
        float s = zb >> m & 1 ? (idle ? MA(c->B[m], in, c->ci[m]) : c->B[m] * in) : idle ? c->ci[m] : 0.0f;
#pragma GCC unroll 32
        for (int k = 0; k < nm; k++)
            if (za[m] >> k & 1)
                s = MA(c->A[m][k], x[k], s);
#pragma GCC unroll 16
        for (int k = 0; k < na; k++)
            if (zc[m] >> k & 1)
                s = MA(c->C[m][k], f[k], s);
        c->x[m] = s;
        if (zl >> m & 1)
            y = MA(c->L[m], x[m], y);
    }
#pragma GCC unroll 16
    for (int k = 0; k < na; k++)
        if (zq >> k & 1)
            y = MA(c->Q[k], f[k], y);
    if (ni && zq >> na)
        y += c->cq;
    if (ni && __builtin_expect(on, 0))                              /* a transistor saturates */
    {
#pragma GCC unroll 32
        for (int m = 0; m < nm; m++) {
            float s = c->x[m];
#pragma GCC unroll 16
            for (int k = na; k < np; k++)
                if (zc[m] >> k & 1)
                    s = MA(c->C[m][k], f[k], s);
            if (zc[m] >> na)
                c->x[m] = s;
        }
#pragma GCC unroll 16
        for (int k = na; k < np; k++) {
            if (zq >> k & 1)
                y = MA(c->Q[k], f[k], y);
#ifdef NET_TAP
            if (tq >> k & 1)
                t = MA(c->Qt[k], f[k], t);
#endif
        }
    }
#ifdef NET_TAP
#pragma GCC unroll 32
    for (int m = 0; m < nm; m++)
        if (tl >> m & 1)
            t = MA(c->Lt[m], x[m], t);
#pragma GCC unroll 16
    for (int k = 0; k < na; k++)
        if (tq >> k & 1)
            t = MA(c->Qt[k], f[k], t);
    if (ni && tq >> na)
        t += c->cqt;
    if (tl | tq)
        *tap = t;
#endif
#ifdef NET_SKIP
    net_last = y;
#endif
    return y;
}
#define net_fstep(c, in, ...) net_ftap(c, in, 0, 0u, 0u, 0, __VA_ARGS__)
#endif
