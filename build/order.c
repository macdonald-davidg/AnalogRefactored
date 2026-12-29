/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The Cortex-M7 as the pedal's own speed test describes it (speed_fit.py, passes(), the same steps), and a search for the order of a piece of code that takes the fewest cycles. Loaded by m7_order.py */
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
enum { BR, INT, IMUL, IMEM, LDI, LD, LDD, ST, FMA, ADD, MUL, MOV, KINDS };
typedef struct { int32_t k, lat, isdiv, busy, many, base, disp, store, nr, nw; uint8_t r[40], w[40], acc[40]; } ins_t;       /* acc[i]: r[i] is the running sum of a multiply-add; lat: cycles, busy: extra */
typedef struct { int32_t fwd, divbusy, gapadd, gapmem, gapmov, divall, back, br, wide, ldm; uint8_t pair[KINDS][KINDS]; } rules_t;
#define REG 64
double passes(const ins_t *I, const int *seq, int n, const rules_t *V, int loop)
{
    int ready[REG] = { 0 }, t = 0, slots = 0, slot0 = 0, free_ = 0, lastf = -99, marks[8], np = 0; struct { int b, d, t; } put[64];
    int gap[KINDS]; for (int i = 0; i < KINDS; i++) gap[i] = -1000; gap[ADD] = V->gapadd; gap[LD] = gap[LDD] = gap[LDI] = gap[ST] = V->gapmem; gap[MOV] = V->gapmov;
    int turns = loop ? 8 : 1;
    for (int c = 0; c < turns; c++) {
        for (int j = 0; j < n; j++) {
            const ins_t *q = &I[seq[j]]; int s = t, k = q->k;
            for (int x = 0; x < q->nr; x++) { int v = ready[q->r[x]] - (q->acc[x] ? V->fwd : 0); if (v > s) s = v; }
            if (q->base >= 0 && !q->store) for (int x = 0; x < np; x++) if (put[x].b == q->base && put[x].d == q->disp) { if (put[x].t + V->back > s) s = put[x].t + V->back; break; }
            if (q->isdiv || (V->divall && (k == FMA || k == MUL || k == ADD))) if (free_ > s) s = free_;
            if (lastf + gap[k] > s) s = lastf + gap[k];
            if (s > t) { t = s; slots = 0; }
            while (slots && (slots > 1 || !V->pair[slot0][k])) { t++; slots = 0; }
            if (!slots) slot0 = k;
            slots++;
            if (k == FMA) lastf = t;
            if (q->base >= 0 && q->store) { int x = 0; while (x < np && !(put[x].b == q->base && put[x].d == q->disp)) x++; if (x < 64) { put[x].b = q->base; put[x].d = q->disp; put[x].t = t; if (x == np) np++; } }
            for (int x = 0; x < q->nw; x++) ready[q->w[x]] = t + q->lat;
            if (q->many) { int e = (q->many + V->wide - 1) / V->wide - 1; t += e > 0 ? e : 0; for (int x = 0; x < q->nw; x++) ready[q->w[x]] = t + q->lat + V->ldm; if (q->many > V->wide) { slots = 1; slot0 = k; } }
            if (q->isdiv) free_ = t + 1 + V->divbusy; else if (q->busy) { t += q->busy; slots = 0; }
        }
        t += 1 + (loop ? V->br : 0); slots = 0; marks[c] = t;
    }
    return loop ? (marks[7] - marks[3]) / 4. : marks[0];
}
static uint32_t rs; static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
/* nodes: node j is the instructions start[j] .. start[j + 1]; dep[a * m + b]: a must stay before b. order: in and out. Returns the cycles of the best order */
double search(const ins_t *I, const int *start, int m, const uint8_t *dep, const rules_t *V, const rules_t *W, int loop, int tries, uint32_t seed, int *order)
{
    int total = start[m], *seq = malloc(sizeof(int) * (size_t)total), *cur = malloc(sizeof(int) * (size_t)m), *best = malloc(sizeof(int) * (size_t)m), *left = malloc(sizeof(int) * (size_t)m), *old = malloc(sizeof(int) * (size_t)m); double *far = malloc(sizeof(double) * (size_t)m), *pr = malloc(sizeof(double) * (size_t)m); rs = seed | 1;
#define COST(o) ({ int c_ = 0; for (int i_ = 0; i_ < m; i_++) for (int j_ = start[(o)[i_]]; j_ < start[(o)[i_] + 1]; j_++) seq[c_++] = j_; passes(I, seq, total, V, loop) + .1 * passes(I, seq, total, W, loop); })
    for (int i = 0; i < m; i++) best[i] = order[i];
    double b = COST(best);
    for (int i = m - 1; i >= 0; i--) { double f = 0; int l = 1; for (int j = start[i]; j < start[i + 1]; j++) if (I[j].lat > l) l = I[j].lat; for (int j = i + 1; j < m; j++) if (dep[i * m + j] && far[j] > f) f = far[j]; far[i] = f + l; }
    int rounds = 1 + tries / 400; if (rounds > 24) rounds = 24;
    for (int R = 0; R < rounds; R++) {
        double c;
        if (R == 0) { memcpy(cur, best, sizeof(int) * (size_t)m); c = b; }
        else {                                                                               /* a new start: the longest way to the end first, a little shuffled */
            double wild = R == 1 ? 0 : .5 * (R % 6); for (int i = 0; i < m; i++) { pr[i] = far[i] + wild * (rnd() % 1000) * .004; left[i] = 0; for (int j = 0; j < i; j++) left[i] += dep[j * m + i]; }
            for (int i = 0; i < m; i++) { int q = -1; for (int j = 0; j < m; j++) if (!left[j] && (q < 0 || pr[j] > pr[q])) q = j; cur[i] = q; left[q] = -1; for (int j = q + 1; j < m; j++) if (dep[q * m + j]) left[j]--; }
            c = COST(cur);
        }
        for (int t = 0; t < tries / rounds; t++) {                                           /* move one, or a few that stand together, to another place */
            int a = (int)(rnd() % (uint32_t)m), len = rnd() % 4 ? 1 : 2 + (int)(rnd() % 3), to; if (a + len > m) len = m - a;
            int span = rnd() % 3 ? 8 : m; to = a + (int)(rnd() % (uint32_t)(2 * span + 1)) - span; if (to < 0) to = 0; if (to > m - len) to = m - len; if (to == a) continue;
            int ok = 1; if (to < a) { for (int i = to; i < a && ok; i++) for (int j = a; j < a + len; j++) if (dep[cur[i] * m + cur[j]]) { ok = 0; break; } } else for (int i = a + len; i < to + len && ok; i++) for (int j = a; j < a + len; j++) if (dep[cur[j] * m + cur[i]]) { ok = 0; break; }
            if (!ok) continue;
            memcpy(old, cur, sizeof(int) * (size_t)m); int tmp[8]; memcpy(tmp, cur + a, sizeof(int) * (size_t)len);
            if (to < a) memmove(cur + to + len, cur + to, sizeof(int) * (size_t)(a - to)); else memmove(cur + a, cur + a + len, sizeof(int) * (size_t)(to - a)); memcpy(cur + to, tmp, sizeof(int) * (size_t)len);
            double d = COST(cur), heat = .3 * (1 - (double)t / (tries / rounds)); if (d <= c + heat * (rnd() % 100 < 20)) c = d; else memcpy(cur, old, sizeof(int) * (size_t)m);
            if (c < b - 1e-9) { b = c; memcpy(best, cur, sizeof(int) * (size_t)m); }
        }
    }
    int c_ = 0; for (int i = 0; i < m; i++) { order[i] = best[i]; for (int j = start[best[i]]; j < start[best[i] + 1]; j++) seq[c_++] = j; } double r = passes(I, seq, total, V, loop);
    free(seq); free(cur); free(best); free(left); free(old); free(far); free(pr); return r;
}
