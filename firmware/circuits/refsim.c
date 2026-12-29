/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* A float64 circuit simulator on the PC: the reference that pedals made with kit.py are judged against. Our own code.
 *
 * The whole pedal is one netlist in absolute voltages, solved by nodal analysis with the trapezoidal rule and a damped Newton iteration on
 * all nodes to 1e-10 V, from its own operating point. It shares the device equations with sdk/net.h, but neither code nor method: net.h
 * runs the stages one after the other in float32, folds their linear parts into matrices and iterates on the junctions, relative to the bias.
 * Build: gcc -O2 -shared -fPIC. Units: V, mA, kOhm, uF, kH, ms.
 */
#include <math.h>
#include <stdlib.h>
#include <string.h>
#define N 96
#define E 200
#define VT 0.02585
enum { R, C, L, OPA, OPS, DIO, DPA, BJT, FET, OTA, DLY };
typedef struct { int t, a, b, c; double p[5]; } el;                 /* nodes: < 0 fixed: -1 ground, -2 IN, -3 - k rail k */
static double A[N][N], F[N], V[N], X[E], I0[E], rail[8], vin;
static double pg, Vo[N];                                            /* pseudo-transient: a conductance from every node to its last value */
static double *line[E]; static int lpos, llen[E];                   /* delay lines */
static int row[E], n;

static double v(int a) { return a >= 0 ? V[a] : a == -1 ? 0 : a == -2 ? vin : rail[-3 - a]; }
static void cur(int a, double i) { if (a >= 0) F[a] += i; }
static void jac(int r, int c, double g) { if (r >= 0 && c >= 0) A[r][c] += g; }
static void two(int a, int b, double g, double i) { cur(a, i); cur(b, -i); jac(a, a, g); jac(b, b, g); jac(a, b, -g); jac(b, a, -g); }
static double ex(double x) { return x < 60 ? exp(x) : exp(60) * (x - 59); }     /* only on the way to a solution */
static double dex(double x) { return x < 60 ? exp(x) : exp(60); }

static void load(const el *q, int m, double dt)                     /* dt 0: direct current */
{
    memset(A, 0, sizeof A); memset(F, 0, sizeof F);
    for (int k = 0; k < m; k++) {
        const el *e = q + k; double x = v(e->a) - v(e->b), g, i; const double *p = e->p;
        switch (e->t) {
        case R: two(e->a, e->b, 1 / p[0], x / p[0]); break;
        case C: g = dt ? 2 * p[0] / dt : 1e-9; two(e->a, e->b, g, dt ? g * (x - X[k]) - I0[k] : g * x); break;
        case L: g = dt ? dt / (2 * p[0]) : 1e6; two(e->a, e->b, g, dt ? g * (x + X[k]) + I0[k] : g * x); break;
        case OPA: case OPS:                                         /* a: +, b: -, c: output; its row says v+ = v- (+ a little, near the rails) */
            jac(e->c, row[k], 1); cur(e->c, V[row[k]]); F[row[k]] += x; jac(row[k], e->a, 1); jac(row[k], e->b, -1);
            if (e->t == OPS) {
                double u = v(e->c) - p[0], h = p[2], a = ex((u - p[1]) / h), b = ex((-u - p[1]) / h);
                F[row[k]] -= a - b; jac(row[k], e->c, -(dex((u - p[1]) / h) + dex((-u - p[1]) / h)) / h);
            }
            break;
        case DIO: i = p[0] * (ex(x / (p[1] * VT)) - 1); two(e->a, e->b, p[0] * dex(x / (p[1] * VT)) / (p[1] * VT) + 1e-12, i); break;
        case DPA: g = p[1] * VT; two(e->a, e->b, p[0] * (dex(x / g) + dex(-x / g)) / g, p[0] * (ex(x / g) - ex(-x / g))); break;
        case BJT: {                                                 /* a: c, b: b, c: e */
            double s = p[3], y1 = s * (v(e->b) - v(e->c)) / VT, y2 = s * (v(e->b) - v(e->a)) / VT, e1 = p[0] * ex(y1), e2 = p[0] * ex(y2);
            double g1 = p[0] * dex(y1) / VT, g2 = p[0] * dex(y2) / VT, bf = p[1], br = p[2];
            double ib = s * ((e1 - p[0]) / bf + (e2 - p[0]) / br), ic = s * (e1 - e2 - (e2 - p[0]) / br);
            double bb = g1 / bf + g2 / br, bc = -g2 / br, be = -g1 / bf, cb = g1 - g2 - g2 / br, cc = g2 + g2 / br, ce = -g1;
            cur(e->b, ib); cur(e->a, ic); cur(e->c, -ib - ic);
            jac(e->b, e->b, bb); jac(e->b, e->a, bc); jac(e->b, e->c, be); jac(e->a, e->b, cb); jac(e->a, e->a, cc); jac(e->a, e->c, ce);
            jac(e->c, e->b, -bb - cb); jac(e->c, e->a, -bc - cc); jac(e->c, e->c, -be - ce); break; }
        case DLY:                                                   /* a ideal bucket brigade: c follows a, llen samples later */
            jac(e->c, row[k], 1); cur(e->c, V[row[k]]); jac(row[k], e->c, 1); F[row[k]] += v(e->c);
            if (dt) F[row[k]] -= line[k][lpos % llen[k]]; else { F[row[k]] -= v(e->a); jac(row[k], e->a, -1); }
            break;
        case OTA: {                                                 /* a: +, b: -, c: output; p[0]: the node its bias current enters, a junction to ground of p[1] mA */
            int k0 = (int)p[0]; double y = v(k0) / VT, ib = p[1] * (ex(y) - 1), gb = p[1] * dex(y) / VT, t = tanh(x / (2 * VT)), u = ib * (1 - t * t) / (2 * VT);
            cur(k0, ib); jac(k0, k0, gb); cur(e->c, -ib * t); jac(e->c, k0, -gb * t); jac(e->c, e->a, -u); jac(e->c, e->b, u); break; }
        case FET: {                                                 /* a: d, b: g, c: s; p: beta, vto, sign */
            double s = p[2], o1 = s * (v(e->b) - v(e->c)) - p[1], o2 = s * (v(e->b) - v(e->a)) - p[1]; o1 = o1 > 0 ? o1 : 0; o2 = o2 > 0 ? o2 : 0;
            i = s * p[0] * (o1 * o1 - o2 * o2); double gg = 2 * p[0] * (o1 - o2), gs = -2 * p[0] * o1, gd = 2 * p[0] * o2;
            cur(e->a, i); cur(e->c, -i); jac(e->a, e->b, gg); jac(e->a, e->c, gs); jac(e->a, e->a, gd); jac(e->c, e->b, -gg); jac(e->c, e->c, -gs); jac(e->c, e->a, -gd); }
        }
    }
}

static int newton(const el *q, int m, double dt, int maxit)
{
    int it;
    for (it = 0; it < maxit; it++) {
        load(q, m, dt);
        double d[N], big = 0;
        for (int i = 0; i < n; i++) { d[i] = -F[i]; if (i < row[E - 1]) { A[i][i] += 1e-10 + pg; d[i] -= pg * (V[i] - Vo[i]); } }
        for (int i = 0; i < n; i++) {
            int p = i; for (int j = i + 1; j < n; j++) if (fabs(A[j][i]) > fabs(A[p][i])) p = j;
            if (p != i) { for (int k = i; k < n; k++) { double t = A[i][k]; A[i][k] = A[p][k]; A[p][k] = t; } double t = d[i]; d[i] = d[p]; d[p] = t; }
            if (A[i][i] == 0) return -1;
            for (int j = i + 1; j < n; j++) if (A[j][i] != 0) { double f = A[j][i] / A[i][i]; for (int k = i + 1; k < n; k++) A[j][k] -= f * A[i][k]; d[j] -= f * d[i]; }
        }
        for (int i = n - 1; i >= 0; i--) { for (int k = i + 1; k < n; k++) d[i] -= A[i][k] * d[k]; d[i] /= A[i][i]; }
#define DV(a) ((a) >= 0 ? d[a] : 0)
        double s = 1, lim = dt ? 0.08 : 0.03, w = 0;                /* a junction that conducts may climb this much; op-amp outputs near a rail likewise */
        for (int k = 0; k < m; k++) {
            const el *e = q + k; double u = 0, j = 0, h = VT;
            if (e->t == DIO || e->t == DPA) { u = DV(e->a) - DV(e->b); j = v(e->a) - v(e->b); h = e->p[1] * VT; if (e->t == DPA && u < 0) { u = -u; j = -j; } j += h * log(e->p[0] / 1e-6); }
            if (e->t == BJT) { double g = e->p[3], a = g * (DV(e->b) - DV(e->c)), b = g * (DV(e->b) - DV(e->a)); int f = a > b; u = f ? a : b; j = g * (v(e->b) - v(f ? e->c : e->a)) + VT * log(e->p[0] / 1e-6); }
            if (e->t == OTA) { u = DV((int)e->p[0]); j = v((int)e->p[0]) + h * log(e->p[1] / 1e-6); w = fabs(DV(e->a) - DV(e->b)); if (w * s > 0.05) s = 0.05 / w; }
            if (e->t == OPS) { u = DV(e->c); j = v(e->c) - e->p[0]; h = e->p[2]; if (u < 0) { u = -u; j = -j; } j -= e->p[1] - 14 * h; }
            if (e->t == FET) { u = fabs(DV(e->b) - DV(e->c)); w = 1.0; if (u * s > w) s = w / u; continue; }
            if (u > 0 && u * s + j > 0) { double room = j < 0 ? -j : 0; w = room + lim * h / VT; if (u * s > w) s = w / u; }
        }
        for (int i = 0; i < n; i++) { V[i] += s * d[i]; if (i < row[E - 1] && fabs(d[i]) > big) big = fabs(d[i]); }
        if (big < 1e-10) return it;
        if (dt && it > 60 && it % 40 == 39 && big < 1e-7) return it;
    }
    return -1;
}

/* Newton; where it fails (a circuit with positive feedback jumping to its other state), follow the circuit there as if every node had a small capacitor */
static int solve(const el *q, int m, double dt, int maxit)
{
    double S[N]; memcpy(S, V, sizeof S);
    if (newton(q, m, dt, maxit) >= 0) return 0;
    for (double start = 1; start < 2000; start *= 30) {
        memcpy(V, S, sizeof V); pg = start;
        for (int k = 0; k < 3000 && pg > 1e-9; k++) {
            double K[N]; memcpy(Vo, V, sizeof Vo); memcpy(K, V, sizeof K); int r = newton(q, m, dt, 60);
            if (r < 0) { memcpy(V, K, sizeof V); pg *= 4; } else pg *= r < 8 ? 0.6 : 1.1;
        }
        pg = 0; if (newton(q, m, dt, 400) >= 0) return 0;
    }
    pg = 0; return -1;
}

/* returns the number of samples that did not converge; dc: node voltages at rest */
int refsim(const el *q, int m, int nodes, const double *rails, int nr, const double *u, int len, double fs, int out, double *y, double *dc)
{
    double dt = 1000 / fs; int bad = 0; n = nodes;
    row[E - 1] = nodes;
    for (int k = 0; k < m; k++) if (q[k].t == OPA || q[k].t == OPS || q[k].t == DLY) row[k] = n++;
    memset(V, 0, sizeof V); vin = 0;
    for (int s = 1; s <= 200; s++) { for (int k = 0; k < nr; k++) rail[k] = rails[k] * s / 200; if (solve(q, m, 0, 3000) < 0) bad = 1000000; }
    for (int i = 0; i < nodes; i++) dc[i] = V[i];
    for (int k = 0; k < m; k++) { double x = v(q[k].a) - v(q[k].b); X[k] = x; I0[k] = q[k].t == L ? 1e6 * x : 0; }
    lpos = 0;
    for (int k = 0; k < m; k++) if (q[k].t == DLY) { llen[k] = (int)(q[k].p[0] / dt + 0.5); line[k] = malloc(sizeof(double) * llen[k]); for (int i = 0; i < llen[k]; i++) line[k][i] = v(q[k].a); }
    for (int s = 0; s < len; s++) {
        vin = u[s]; if (solve(q, m, dt, 300) < 0) bad++;
        for (int k = 0; k < m; k++) {
            double x = v(q[k].a) - v(q[k].b), g;
            if (q[k].t == C) { g = 2 * q[k].p[0] / dt; I0[k] = g * (x - X[k]) - I0[k]; X[k] = x; }
            if (q[k].t == L) { g = dt / (2 * q[k].p[0]); I0[k] = g * (x + X[k]) + I0[k]; X[k] = x; }
        }
        for (int k = 0; k < m; k++) if (q[k].t == DLY) line[k][lpos % llen[k]] = v(q[k].a);
        lpos++;
        y[s] = v(out);
    }
    for (int k = 0; k < m; k++) if (q[k].t == DLY) free(line[k]);
    return bad;
}
