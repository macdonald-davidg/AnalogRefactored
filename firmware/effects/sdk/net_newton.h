/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The junction solver of net.h for one arrangement of ports. Include after defining CK (its name), CP (number of ports) and
 * CTYPE (their types); may be included several times. One copy serves every circuit with the same ports, and the bias search.
 *   CZERO  optional: entries of K that are zero in these circuits, as a brace list of CP rows (1 = always zero): they are not computed
 *   CIDLE  optional: the last port is a junction that is mostly off (a transistor's collector junction). While it is, it is left out of
 *          the equations and only watched.
 * The method is circuit.h's: companion form, logarithmic step limiting. */
#ifdef CZERO
static const uint8_t CPT(CK, zero)[CP][CP] = CZERO;
#define CNZ(i, j) (!CPT(CK, zero)[i][j])
#else
#define CNZ(i, j) 1
#endif
static const uint8_t CPT(CK, type)[CP] = CTYPE;

/* one linearisation and solution over the first q ports; x, y: exponents, f, g: slope and Norton source */
INL void CPT(CK, solve)(const port_t *restrict c, const float *restrict p, const float *restrict u, float *restrict x, float *restrict y,
                        float *restrict g, float *restrict r, float *restrict n, const int q)
{
    float M[CP][CP], f[CP];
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
                M[i][j] = 0.0f;
            }
        }
        if (q < CP && CNZ(i, CP - 1))
            s = MA(-c->K[i][CP - 1], c->f0[CP - 1], s);             /* the idle junction: no current */
        n[i] = s;
    }
#pragma GCC unroll 16
    for (int i = 0; i < q; i++) {                                   /* eliminate; the junctions' own resistances keep the diagonal above 1 */
        float t = M[i][i] = 1.0f / M[i][i];
#pragma GCC unroll 16
        for (int j = i + 1; j < q; j++) {
            if (i > 0 || CNZ(j, i)) {
                float m = M[j][i] * t;
#pragma GCC unroll 16
                for (int k = i + 1; k < q; k++)
                    if (i > 0 || CNZ(i, k))
                        M[j][k] = MA(-m, M[i][k], M[j][k]);
                n[j] = MA(-m, n[i], n[j]);
            }
        }
    }
#pragma GCC unroll 16
    for (int i = q - 1; i >= 0; i--) {
#pragma GCC unroll 16
        for (int j = i + 1; j < q; j++)
            if (i > 0 || CNZ(i, j))
                n[i] = MA(-M[i][j], n[j], n[i]);
        n[i] *= M[i][i];
    }
}

/* Is the linearisation good enough at n? */
INL int CPT(CK, still)(const port_t *restrict c, const float *restrict u, const float *restrict x, const float *restrict y, const float *restrict n, const int q)
{
    int ok = 1;
#pragma GCC unroll 16
    for (int i = 0; i < q; i++) {
        float d = n[i] - u[i];
        if (CPT(CK, type)[i] == CF)
            ok = ok && (__builtin_fabsf(d) < 0.02f || (u[i] + c->lb[i] < 0.0f && n[i] + c->lb[i] < 0.0f));
        else
            ok = ok && (__builtin_fabsf(d * c->k[i]) < CTOL * CLOG2E || (x[i] < COFF && MA(n[i], c->k[i], c->la[i]) < COFF
                && (CPT(CK, type)[i] != CA || (y[i] < COFF && MA(-n[i], c->k[i], c->lb[i]) < COFF))));
    }
    return ok;
}

/* how far u is from solving the equations: the sum of the squares of u - p - K f(u); f: the currents at u */
static __attribute__((noinline)) float CPT(CK, miss)(const port_t *restrict c, const float *restrict p, const float *restrict u, float *restrict f)
{
    float t = 0.0f;
    for (int i = 0; i < CP; i++) {
        float o = cmax(c->lb[i] + u[i], 0.0f), a = MA(u[i], c->k[i], c->la[i]), b = MA(-u[i], c->k[i], c->lb[i]);
        if (CPT(CK, type)[i] == CF)
            f[i] = MA(c->la[i] * o, o, -c->f0[i]);
        else
            f[i] = cexp2(a < 40.0f ? a : 40.0f) - (CPT(CK, type)[i] == CA ? cexp2(b < 40.0f ? b : 40.0f) : 0.0f) - c->f0[i];
    }
    for (int i = 0; i < CP; i++) {
        float d = u[i] - p[i];
        for (int j = 0; j < CP; j++)
            d = MA(-c->K[i][j], f[j], d);
        t = MA(d, d, t);
    }
    return t;
}

/* One slow and safe step: from u along Newton's direction, halved until the equations are missed by less. */
static __attribute__((noinline)) void CPT(CK, hard)(const port_t *restrict c, const float *restrict p, float *restrict u, float *restrict x,
                                                    float *restrict y, float *restrict g, float *restrict r, float *restrict n)
{
    float w[CP], f[CP], a = 1.0f, m = CPT(CK, miss)(c, p, u, f);
    CPT(CK, solve)(c, p, u, x, y, g, r, n, CP);
    for (int k = 0; k < 14; k++, a *= 0.5f) {
        for (int i = 0; i < CP; i++)
            w[i] = MA(a, n[i] - u[i], u[i]);
        if (CPT(CK, miss)(c, p, w, f) < m)
            break;
    }
    for (int i = 0; i < CP; i++)
        u[i] = w[i];
}

/* The ports' voltages v for the open voltages p; fo: their currents */
static __attribute__((noinline)) int CK(port_t *restrict c, const float *restrict p, float *restrict v, float *restrict fo, int maxit)
{
    float u[CP], x[CP], y[CP], g[CP], r[CP], n[CP];
#pragma GCC unroll 16
    for (int i = 0; i < CP; i++)
        u[i] = c->u[i];
    for (int it = 1;; it++) {
        int ok;
#ifdef CIDLE
        const int L = CP - 1;
        x[L] = MA(u[L], c->k[L], c->la[L]);
        if (__builtin_expect(x[L] < COFF, 1)) {
            CPT(CK, solve)(c, p, u, x, y, g, r, n, L);
            float s = MA(-c->K[L][L], c->f0[L], p[L]);
#pragma GCC unroll 16
            for (int j = 0; j < L; j++)
                if (CNZ(L, j))
                    s = MA(c->K[L][j], MA(g[j], n[j], r[j]), s);
            n[L] = s;
            g[L] = 0.0f;
            r[L] = -c->f0[L];
            ok = MA(s, c->k[L], c->la[L]) < COFF && CPT(CK, still)(c, u, x, y, n, L);
        } else
#endif
        {
            CPT(CK, solve)(c, p, u, x, y, g, r, n, CP);
            ok = CPT(CK, still)(c, u, x, y, n, CP);
        }
        if (ok || it == maxit) {
#ifdef NET_COUNT
            net_its[ok ? it : 0]++;
#endif
            if (__builtin_expect(!ok, 0)) {                         /* no solution found: go on from the best estimate, not from an extrapolation */
                CPT(CK, miss)(c, p, u, r);
                for (int i = 0; i < CP; i++) {
                    n[i] = u[i];
                    g[i] = 0.0f;
                }
            }
#pragma GCC unroll 16
            for (int i = 0; i < CP; i++) {
                v[i] = n[i];
                fo[i] = MA(g[i], n[i], r[i]);
                float d = n[i] - c->w[i];                           /* start the next sample where the last two point, not far up an exponential */
                c->w[i] = n[i];
                c->u[i] = CPT(CK, type)[i] == CF ? n[i] + d : n[i] + clampf(d, CPT(CK, type)[i] == CA ? -0.5f * CVT : -1e9f, 0.5f * CVT);
                if (__builtin_expect(!ok, 0))
                    c->u[i] = c->w[i] = 0.0f;                       /* and look elsewhere next time: from rest */
            }
            return ok ? it : 0;
        }
        if (__builtin_expect(it >= CSLOW, 0)) {                     /* a stage with feedback leaving a rail: the plain iteration may flip for ever */
            CPT(CK, hard)(c, p, u, x, y, g, r, n);
            continue;
        }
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
}
#undef CK
#undef CP
#undef CTYPE
#undef CZERO
#undef CIDLE
#undef CNZ
