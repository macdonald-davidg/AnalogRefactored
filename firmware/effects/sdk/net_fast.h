/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The junction solver of net.h for one arrangement of ports, for modules written by circuits/kit.py. As net_newton.h (its options CK, CP, CTYPE,
 * CIDLE: how many ports at the end are collector junctions, which are mostly off: they are left out of the equations and only watched, and
 * put back by net_border while they conduct), but only the usual path is written out per arrangement; every rare case goes to one shared piece of code below, which also has a
 * better last resort: it walks from the last sample's solution to the new one in small steps. The iterations a block may spend on rare cases
 * are limited (net_left): time out means the best estimate, and the next sample goes on from there. */
#ifndef GP_NET_FAST_H
#define GP_NET_FAST_H
static int net_left;
#ifndef CEASY
#define CEASY 2
#endif
#ifndef CLOOSE
#define CLOOSE 0.6f
#endif
#ifndef CWALK
#define CWALK 24
#endif

#ifndef NET_PLAIN                                                   /* a small slot and an easy circuit: no rescue, more plain steps */
/* linearise, solve, step-limit: the general form of solve/still/step below for np ports. Returns 1 if the solution n is good */
static __attribute__((noinline)) int net_any(const port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict p, const float *restrict u,
                                             float *restrict g, float *restrict r, float *restrict n, float *restrict lim)
{
    float M[NET_P][NET_P], x[NET_P], y[NET_P];
    int ok = 1;
    for (int i = 0; i < np; i++) {
        float f;
        y[i] = 0.0f;
        if (ty[i] == CF) {
            float o = cmax(c->lb[i] + u[i], 0.0f);
            x[i] = c->la[i] * o;
            f = MA(x[i], o, -c->f0[i]);
            g[i] = 2.0f * x[i];
        } else {
            x[i] = MA(u[i], c->k[i], c->la[i]);
            float e = cexp2(x[i]), h = 0.0f;
            if (ty[i] == CA) {
                y[i] = MA(-u[i], c->k[i], c->lb[i]);
                h = cexp2(y[i]);
            }
            g[i] = (e + h) * (c->k[i] * CLN2);
            f = e - h - c->f0[i];
        }
        r[i] = MA(-g[i], u[i], f);
    }
    for (int i = 0; i < np; i++) {
        float s = p[i];
        for (int j = 0; j < np; j++) {
            s = MA(c->K[i][j], r[j], s);
            M[i][j] = MA(-c->K[i][j], g[j], i == j ? 1.0f : 0.0f);
        }
        n[i] = s;
    }
    for (int i = 0; i < np; i++) {
        float t = M[i][i] = 1.0f / M[i][i];
        for (int j = i + 1; j < np; j++) {
            float m = M[j][i] * t;
            for (int k = i + 1; k < np; k++)
                M[j][k] = MA(-m, M[i][k], M[j][k]);
            n[j] = MA(-m, n[i], n[j]);
        }
    }
    for (int i = np - 1; i >= 0; i--) {
        for (int j = i + 1; j < np; j++)
            n[i] = MA(-M[i][j], n[j], n[i]);
        n[i] *= M[i][i];
    }
    for (int i = 0; i < np; i++) {
        float d = n[i] - u[i], w = n[i];
        if (ty[i] == CF) {
            ok = ok && (__builtin_fabsf(d) < 0.02f || (u[i] + c->lb[i] < 0.0f && n[i] + c->lb[i] < 0.0f));
        } else {
            ok = ok && (__builtin_fabsf(d * c->k[i]) < CTOL * CLOG2E || (x[i] < COFF && MA(n[i], c->k[i], c->la[i]) < COFF
                && (ty[i] != CA || (y[i] < COFF && MA(-n[i], c->k[i], c->lb[i]) < COFF))));
            w = ty[i] == CA && w < u[i] ? -climit(-u[i], -w, y[i], c->k[i]) : climit(u[i], w, x[i], c->k[i]);
        }
        lim[i] = w;
    }
    return ok;
}

#endif
/* Put conducting junctions back into a solution made without them. M: the factors of the q ports solved for; on: which of the others conduct;
 * n: that solution (all np ports), changed in place; their currents g n + r replace the rest current -f0. */
static __attribute__((noinline, unused)) void net_border(const port_t *restrict c, const float *restrict M, const int np, const int q, unsigned on,
                                                 const float *restrict g, const float *restrict r, float *restrict n)
{
    int id[NET_P], k = 0;
    float w[NET_P][NET_P], T[NET_P][NET_P], y[NET_P];
    for (int a = q; a < np; a++)
        if (on >> a & 1)
            id[k++] = a;
    for (int a = 0; a < k; a++) {                                   /* w: what a current through junction a does to the q ports */
        float *z = w[a];
        for (int i = 0; i < q; i++) {
            float s = c->K[i][id[a]];
            for (int j = 0; j < i; j++)
                s = MA(-M[i * np + j], z[j], s);
            z[i] = s;
        }
        for (int i = q - 1; i >= 0; i--) {
            float s = z[i];
            for (int j = i + 1; j < q; j++)
                s = MA(-M[i * np + j], z[j], s);
            z[i] = s * M[i * np + i];
        }
    }
    for (int b = 0; b < k; b++) {
        y[b] = n[id[b]];
        for (int a = 0; a < k; a++) {
            float s = c->K[id[b]][id[a]];
            for (int j = 0; j < q; j++)
                s = MA(c->K[id[b]][j] * g[j], w[a][j], s);
            T[b][a] = (a == b ? 1.0f : 0.0f) - s * g[id[a]];
            y[b] = MA(s, r[id[a]] + c->f0[id[a]], y[b]);
        }
    }
    for (int i = 0; i < k; i++)                                     /* a passive circuit: the diagonal stays above 1 */
        for (int j = i + 1; j < k; j++) {
            float m = T[j][i] / T[i][i];
            for (int a = i + 1; a < k; a++)
                T[j][a] = MA(-m, T[i][a], T[j][a]);
            y[j] = MA(-m, y[i], y[j]);
        }
    for (int i = k - 1; i >= 0; i--) {
        for (int j = i + 1; j < k; j++)
            y[i] = MA(-T[i][j], y[j], y[i]);
        y[i] /= T[i][i];
    }
    for (int a = 0; a < k; a++) {
        float d = MA(g[id[a]], y[a], r[id[a]]) + c->f0[id[a]];
        for (int j = 0; j < q; j++)
            n[j] = MA(w[a][j], d, n[j]);
        for (int b = q; b < np; b++) {                              /* the others, idle ones too */
            float s = c->K[b][id[a]];
            for (int j = 0; j < q; j++)
                s = MA(c->K[b][j] * g[j], w[a][j], s);
            if (!(on >> b & 1))
                n[b] = MA(s, d, n[b]);
        }
    }
    for (int a = 0; a < k; a++)
        n[id[a]] = y[a];
}

/* how far u is from solving the equations: the sum of the squares of u - p - K f(u); f: the currents at u */
static __attribute__((noinline)) float net_miss(const port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict p, const float *restrict u, float *restrict f)
{
    float t = 0.0f;
    for (int i = 0; i < np; i++) {
        float o = cmax(c->lb[i] + u[i], 0.0f), a = MA(u[i], c->k[i], c->la[i]), b = MA(-u[i], c->k[i], c->lb[i]);
        if (ty[i] == CF)
            f[i] = MA(c->la[i] * o, o, -c->f0[i]);
        else
            f[i] = cexp2(a < 40.0f ? a : 40.0f) - (ty[i] == CA ? cexp2(b < 40.0f ? b : 40.0f) : 0.0f) - c->f0[i];
    }
    for (int i = 0; i < np; i++) {
        float d = u[i] - p[i];
        for (int j = 0; j < np; j++)
            d = MA(-c->K[i][j], f[j], d);
        t = MA(d, d, t);
    }
    return t;
}

#ifdef NET_PLAIN
#define net_rescue(c, ty, np, p, u, g, r, n, maxit) 0
#else
/* The usual path failed at u: slow and safe steps, then the walk. n, g, r: the solution's linearisation. Returns 1 if solved */
static __attribute__((noinline)) int net_rescue(const port_t *restrict c, const uint8_t *restrict ty, const int np, const float *restrict p, float *restrict u,
                                                float *restrict g, float *restrict r, float *restrict n, int maxit)
{
    float w[NET_P], f[NET_P], q[NET_P], b[NET_P], t = 0.0f, h = 0.125f;
    const int live = maxit == CMAXIT;                               /* not the search for the bias */
    for (int it = CSLOW; it < maxit; it++) {                        /* along Newton's direction, halved until the equations are missed by less */
        float a = 1.0f, m = net_miss(c, ty, np, p, u, f);
        if (live && --net_left <= 0)
            break;
        if (net_any(c, ty, np, p, u, g, r, n, w))
            return 1;
        for (int k = 0; k < 14; k++, a *= 0.5f) {
            for (int i = 0; i < np; i++)
                w[i] = MA(a, n[i] - u[i], u[i]);
            if (net_miss(c, ty, np, p, w, f) < m)
                break;
        }
        for (int i = 0; i < np; i++)
            u[i] = w[i];
    }
    if (!live)
        return net_any(c, ty, np, p, u, g, r, n, w);
    for (int i = 0; i < np; i++)
        b[i] = c->w[i];
    for (int k = 0; k < CWALK && t < 1.0f && net_left > 0; k++) {
        float e = t + h < 1.0f ? t + h : 1.0f;
        int ok = 0;
        for (int i = 0; i < np; i++) {
            q[i] = MA(e, p[i] - c->pl[i], c->pl[i]);
            w[i] = b[i];
        }
        for (int it = 0; it < 8 && !ok; it++, net_left--) {
            float z[NET_P];
            for (int i = 0; i < np; i++)
                z[i] = w[i];
            ok = net_any(c, ty, np, q, z, g, r, n, w);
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
    return t >= 1.0f;
}
#endif
#endif

/* CMASK: which entries of K can differ from zero (bit 0) and which the elimination fills (bit 1), from the generator: ports in parts of the
 * circuit without a passive connection do not see each other's currents. */
static const uint8_t CPT(CK, mask)[CP][CP] = CMASK;
#define CNZ(i, j) (CPT(CK, mask)[i][j] & 1)
#define CFL(i, j) (CPT(CK, mask)[i][j] & 2)
static const uint8_t CPT(CK, type)[CP] = CTYPE;

/* one linearisation and solution over the first q ports; x, y: exponents, f, g: slope and Norton source */
INL void CPT(CK, solve)(const port_t *restrict c, const float *restrict p, const float *restrict u, float *restrict x, float *restrict y,
                        float *restrict g, float *restrict r, float *restrict n, float (*restrict M)[CP], const int q)
{
    float f[CP];
#pragma GCC unroll 16
    for (int i = 0; i < q; i++) {
        y[i] = 0.0f;
        if (CPT(CK, type)[i] == CF) {                               /* half a parabola */
            float o = cmax(c->lb[i] + u[i], 0.0f);
            x[i] = c->la[i] * o;
            f[i] = MA(x[i], o, -c->f0[i]);
            g[i] = 2.0f * x[i];
        } else {
            x[i] = MA(u[i], c->k[i], c->la[i]);
            float e = cexp2(x[i]), h = 0.0f;
            if (CPT(CK, type)[i] == CA) {
                y[i] = MA(-u[i], c->k[i], c->lb[i]);
                h = cexp2(y[i]);
            }
            g[i] = (e + h) * (c->k[i] * CLN2);
            f[i] = e - h - c->f0[i];
        }
        r[i] = MA(-g[i], u[i], f[i]);                               /* Norton source */
    }
#pragma GCC unroll 16
    for (int i = 0; i < q; i++) {
        float s = p[i];
#pragma GCC unroll 16
        for (int j = 0; j < q; j++) {
            if (CNZ(i, j)) {
                s = MA(c->K[i][j], r[j], s);
                M[i][j] = MA(-c->K[i][j], g[j], i == j ? 1.0f : 0.0f);
            } else {
                M[i][j] = i == j ? 1.0f : 0.0f;
            }
        }
#pragma GCC unroll 16
        for (int j = q; j < CP; j++)
            if (CNZ(i, j))
                s = MA(-c->K[i][j], c->f0[j], s);                   /* an idle junction: no current */
        n[i] = s;
    }
#pragma GCC unroll 16
    for (int i = 0; i < q; i++) {                                   /* eliminate; the junctions' own resistances keep the diagonal above 1 */
        float t = M[i][i] = 1.0f / M[i][i];
#pragma GCC unroll 16
        for (int j = i + 1; j < q; j++) {
            if (CFL(j, i)) {
                float m = M[j][i] * t;
#pragma GCC unroll 16
                for (int k = i + 1; k < q; k++)
                    if (CFL(i, k))
                        M[j][k] = MA(-m, M[i][k], M[j][k]);
                n[j] = MA(-m, n[i], n[j]);
                if (q < CP)
                    M[j][i] = m;
            } else if (q < CP) {
                M[j][i] = 0.0f;
            }
        }
    }
#pragma GCC unroll 16
    for (int i = q - 1; i >= 0; i--) {
#pragma GCC unroll 16
        for (int j = i + 1; j < q; j++)
            if (CFL(i, j))
                n[i] = MA(-M[i][j], n[j], n[i]);
        n[i] *= M[i][i];
    }
}

/* Is the linearisation good enough at n? */
INL int CPT(CK, still)(const port_t *restrict c, const float *restrict u, const float *restrict x, const float *restrict y, const float *restrict n, const int q, const float tol)
{
    int ok = 1;
#pragma GCC unroll 16
    for (int i = 0; i < q; i++) {
        float d = n[i] - u[i];
        if (CPT(CK, type)[i] == CF)
            ok = ok && (__builtin_fabsf(d) < 0.02f || (u[i] + c->lb[i] < 0.0f && n[i] + c->lb[i] < 0.0f));
        else
            ok = ok && (__builtin_fabsf(d * c->k[i]) < tol || (x[i] < COFF && MA(n[i], c->k[i], c->la[i]) < COFF
                && (CPT(CK, type)[i] != CA || (y[i] < COFF && MA(-n[i], c->k[i], c->lb[i]) < COFF))));
    }
    return ok;
}

/* The ports' voltages v for the open voltages p; fo: their currents */
static __attribute__((noinline)) int CK(port_t *restrict c, const float *restrict p, float *restrict v, float *restrict fo, int maxit)
{
    float u[CP], x[CP] = { 0 }, y[CP] = { 0 }, g[CP], r[CP], n[CP];
    int ok = 0, it = 1;
#pragma GCC unroll 16
    for (int i = 0; i < CP; i++)
        u[i] = c->u[i];
    for (;; it++) {
        const float tol = it > CEASY && maxit == CMAXIT ? CLOOSE * CLOG2E : CTOL * CLOG2E;    /* a sample that fights: near is good enough */
#ifdef CIDLE
        const int Q = CP - CIDLE;
        unsigned on = 0;
        float M[CP][CP];
        CPT(CK, solve)(c, p, u, x, y, g, r, n, M, Q);
#pragma GCC unroll 16
        for (int l = Q; l < CP; l++) {
            float s = p[l];
#pragma GCC unroll 16
            for (int j = 0; j < Q; j++)
                if (CNZ(l, j))
                    s = MA(c->K[l][j], MA(g[j], n[j], r[j]), s);
#pragma GCC unroll 16
            for (int j = Q; j < CP; j++)
                if (CNZ(l, j))
                    s = MA(-c->K[l][j], c->f0[j], s);
            n[l] = s;
            g[l] = 0.0f;
            r[l] = -c->f0[l];
            x[l] = MA(u[l], c->k[l], c->la[l]);
            if (__builtin_expect(x[l] >= COFF - 4.0f, 0)) {         /* lower than the limit for leaving it out below: else a small current could flip for ever */
                float e = cexp2(x[l]);
                on |= 1u << l;
                g[l] = e * (c->k[l] * CLN2);
                r[l] = MA(-g[l], u[l], e - c->f0[l]);
            }
        }
        if (__builtin_expect(on != 0, 0))
            net_border(c, &M[0][0], CP, Q, on, g, r, n);
        ok = 1;
#pragma GCC unroll 16
        for (int l = Q; l < CP; l++)
            ok = ok && (on >> l & 1 ? __builtin_fabsf((n[l] - u[l]) * c->k[l]) < tol || (x[l] < COFF && MA(n[l], c->k[l], c->la[l]) < COFF)
                                    : MA(n[l], c->k[l], c->la[l]) < COFF);
        ok = ok && CPT(CK, still)(c, u, x, y, n, Q, tol);
#else
        float M[CP][CP];
        CPT(CK, solve)(c, p, u, x, y, g, r, n, M, CP);
        ok = CPT(CK, still)(c, u, x, y, n, CP, tol);
#endif
        if (__builtin_expect(ok || it >= CSLOW, 1))
            break;
#pragma GCC unroll 16
        for (int i = 0; i < CP; i++) {
            float w = n[i];
            if (CPT(CK, type)[i] == CA && w < u[i])
                w = -climit(-u[i], -w, y[i], c->k[i]);
            else if (CPT(CK, type)[i] != CF)
                w = climit(u[i], w, x[i], c->k[i]);
            u[i] = w;
        }
    }
    if (__builtin_expect(!ok, 0)) {
        ok = net_rescue(c, CPT(CK, type), CP, p, u, g, r, n, maxit);
        it = ok ? maxit : 0;
        if (!ok) {                                                  /* no solution found: go on from the best estimate, not from an extrapolation */
            net_miss(c, CPT(CK, type), CP, p, u, r);
            for (int i = 0; i < CP; i++) {
                n[i] = u[i];
                g[i] = 0.0f;
            }
        }
    }
#ifdef NET_COUNT
    net_its[it < 63 ? it : 63]++;
#endif
#pragma GCC unroll 16
    for (int i = 0; i < CP; i++) {
        v[i] = n[i];
        fo[i] = MA(g[i], n[i], r[i]);
        float d = n[i] - c->w[i];                                   /* start the next sample where the last two point, not far up an exponential */
        c->pl[i] = p[i];
        c->w[i] = n[i];
        c->u[i] = CPT(CK, type)[i] == CF ? n[i] + d : n[i] + clampf(d, CPT(CK, type)[i] == CA ? -0.5f * CVT : -1e9f, 0.5f * CVT);
    }
    if (__builtin_expect(!ok && maxit == CMAXIT, 0))                /* (the search for the bias goes on from its best estimate) */
        for (int i = 0; i < CP; i++) {
            c->u[i] = net_left > 0 ? 0.0f : n[i];                   /* look elsewhere next time: from rest; or, when only the time was short, go on from here */
            if (net_left > 0)
                c->w[i] = 0.0f;
        }
    return it;
}
#undef CK
#undef CP
#undef CTYPE
#undef CIDLE
#undef CNZ
#undef CFL
#undef CMASK

#ifndef GP_NET_FSTEP
#define GP_NET_FSTEP
/* net_step of net.h for circuits with many zeros. zd, zc, za: rows of bits, which D, C, A entries exist; ze, zb: which E, B; zl, zq: L, Q */
INL float net_fstep(net_t *restrict c, float in, const int nm, const int np, const newton_t newton, const uint32_t *zd, const uint32_t *zc,
                    const uint32_t *za, const uint32_t ze, const uint32_t zb, const uint32_t zl, const uint32_t zq, const int zo)
{
    float p[NET_P], v[NET_P], f[NET_P], x[NET_M], y = zo ? c->O * in : 0.0f;
#pragma GCC unroll 32
    for (int m = 0; m < nm; m++)
        x[m] = c->x[m];
    if (np) {
#pragma GCC unroll 16
        for (int i = 0; i < np; i++) {
            float s = ze >> i & 1 ? c->E[i] * in : 0.0f;
#pragma GCC unroll 32
            for (int m = 0; m < nm; m++)
                if (zd[i] >> m & 1)
                    s = MA(c->D[i][m], x[m], s);
            p[i] = s;
        }
        if (__builtin_expect(newton(&c->j, p, v, f, CMAXIT) == 0, 0)) {
            if (++c->fails >= CSTUCK) {
                for (int m = 0; m < nm; m++)
                    c->x[m] = 0.0f;
                c->fails = 0;
                return 0.0f;
            }
        } else {
            c->fails = 0;
        }
    }
#pragma GCC unroll 32
    for (int m = 0; m < nm; m++) {
        float s = zb >> m & 1 ? c->B[m] * in : 0.0f;
#pragma GCC unroll 32
        for (int j = 0; j < nm; j++)
            if (za[m] >> j & 1)
                s = MA(c->A[m][j], x[j], s);
#pragma GCC unroll 16
        for (int j = 0; j < np; j++)
            if (zc[m] >> j & 1)
                s = MA(c->C[m][j], f[j], s);
        c->x[m] = s;
        if (zl >> m & 1)
            y = MA(c->L[m], x[m], y);
    }
#pragma GCC unroll 16
    for (int j = 0; j < np; j++)
        if (zq >> j & 1)
            y = MA(c->Q[j], f[j], y);
    return y;
}
#endif
