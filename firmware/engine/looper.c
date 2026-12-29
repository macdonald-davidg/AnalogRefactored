/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The looper. Sound is kept in units of 32 samples, 16 bits each and one exponent per unit, so quiet notes keep their detail and nothing can wrap round.
 * The memory holds as many copies ("slots") of the loop as fit: slot 0 is the loop, each overdub pass gets a slot of its own until they run out; then the oldest pass is added to slot 0 piece by piece as the new one is recorded over it.
 * A tag per unit says which pass it belongs to; count[] says how many units a pass still owns, so a tag is only used again when nothing carries it. */
#include "engine.h"
enum { U = 32, UNITS = MEM_SAMPLES / U, SEAM = 8, PRE = 4, SLOTS = 8, BASE = 1, EMPTY = 0, STOP = 1, PLAY = 3, REC = 4, OVER = 5 };
double drums_beat(void); void drums_nudge(double beats); void clock_block(void);
static int pass_left, first_of, join[SLOTS]; static int8_t ex[UNITS]; static uint8_t tag[UNITS] __attribute__((aligned(4))); static uint32_t count[256]; static uint8_t alive[256];
static int state, ch, L, at, got, slots, rev, half, tail, stop_after, close_at, synced, writing, pass, slot_of[SLOTS], hist[SLOTS], live, all, after_fade, clean = UNITS; static volatile int steps; static int seen;
static float play_g, rec_g, env, lay_g[SLOTS], pre[PRE * U * 2]; static int pre_at; static float loud; static double phase0; static float up[2][32], dn[2][32];
/* half-band low pass, 31 taps (Kaiser, 70 dB): the odd ones; the middle one is a half */
static const float HB[8] = { .62747493f, -.18618109f, .08797796f, -.0431838f, .01960816f, -.00754494f, .00212901f, -.00025172f };

/* one turn of undo or redo; the short end of an overdub that ran on past a whole loop goes with the pass before it */
static void step_back(void) { while (live) { live--; if (!join[live]) break; } }
static void step_on(void) { if (live < all) live++; while (live < all && join[live]) live++; }
static void end_over(void) { if (pass && live > 1 && !first_of && pass_left > L - L / 4) join[live - 1] = 1; }
static inline float two(int e) { union { uint32_t u; float f; } v = { (uint32_t)(127 + e) << 23 }; return v.f; }
static void put(int u, const float *x) { float m = 0; for (int i = 0; i < U; i++) { float a = absf(x[i]); if (a > m) m = a; } union { float f; uint32_t u; } v = { m }; int e = m < 1e-12f ? 0 : 14 - ((int)(v.u >> 23 & 255) - 127); if (e > 60) e = 60; if (e < -60) e = -60; float s = two(e); int16_t *d = LOOP_MEM + u * U; ex[u] = (int8_t)e; for (int i = 0; i < U; i++) { float y = x[i] * s; int k = (int)(y + (y < 0 ? -.5f : .5f)); d[i] = (int16_t)(k > 32767 ? 32767 : k < -32767 ? -32767 : k); } }
static void add(int u, float *x, float g) { const int16_t *d = LOOP_MEM + u * U; float s = two(-ex[u]) * g; for (int i = 0; i < U; i++) x[i] += (float)d[i] * s; }
static void add_ramp(int u, float *x, float g, float dg) { const int16_t *d = LOOP_MEM + u * U; float s = two(-ex[u]); for (int i = 0; i < U; i++) { x[i] += (float)d[i] * s * g; g += dg; } }

static void retag(int u, int t) { count[tag[u]]--; tag[u] = (uint8_t)t; count[t]++; }
/* clearing the tags takes 31 calls, always ahead of the recording and done before the shortest loop can close */
static void forget(void) { for (int i = 0; i < 256; i++) count[i] = 0, alive[i] = 0; clean = 0; alive[BASE] = 1; live = all = pass = 0; for (int i = 0; i < SLOTS; i++) { slot_of[i] = 0; lay_g[i] = 1; } }
static void sweep(void) { if (clean < UNITS) { int m = UNITS - clean; if (m > 8192) m = 8192; for (uint32_t *p = (uint32_t *)(void *)(tag + clean), *e = p + m / 4; p < e; p += 4) p[0] = p[1] = p[2] = p[3] = 0; clean += m; } }
static int spu(void) { return L * ch; }                                                        /* units in a slot */
static int full(void) { return (R32(LOOP_CTL, 0xf0) ? UNITS / 2 : UNITS) / ch; }               /* the longest loop, in time units */

/* a new overdub pass: which slot, which tag */
static void new_pass(void) {
    loud = 0; pass_left = L;
    for (int i = live; i < all; i++) alive[hist[i]] = 0;                                       /* what was undone is gone now */
    all = live; pass = 0; if (slots < 2) return;
    int id = 2; for (; id < 256; id++) { int used = count[id] != 0; for (int i = 0; i < live; i++) used |= hist[i] == id; if (!used) break; } if (id > 255) return;
    int s = 1; for (; s < slots; s++) { int used = 0; for (int i = 0; i < live; i++) used |= slot_of[i] == s; if (!used) break; }
    if (s == slots) { s = slot_of[0]; for (int i = 1; i < live; i++) { hist[i - 1] = hist[i]; slot_of[i - 1] = slot_of[i]; lay_g[i - 1] = lay_g[i]; join[i - 1] = join[i]; } live--; join[0] = 0; }
    join[live] = 0; hist[live] = id; slot_of[live] = s; lay_g[live] = 1; alive[id] = 1; live++; all = live; pass = id;
}

/* one unit of the loop, all channels, forwards in time as stored; adds to x[c] */
static void fetch(int t, float x[2][U]) {
    for (int s = 0; s < slots; s++) for (int c = 0; c < ch; c++) {
        int u = s * spu() + t * ch + c, g = tag[u]; if (!g || !alive[g]) continue;
        float a = 1, b = 1; for (int i = 0; i < all; i++) if (hist[i] == g) { a = lay_g[i]; float w = i < live ? 1.f : 0.f; b = a < w ? a + .25f : a > w ? a - .25f : a; }
        if (a == 1 && b == 1) add(u, x[c], 1); else if (a > 0 || b > 0) add_ramp(u, x[c], a, (b - a) * (1.f / U));
    }
    for (int i = 0; i < all; i++) { float w = i < live ? 1.f : 0.f; if (lay_g[i] < w) lay_g[i] += .25f; else if (lay_g[i] > w) lay_g[i] -= .25f; }
}
static void store(int t, float x[2][U]) {
    for (int c = 0; c < ch; c++) for (int i = 0; i < U; i++) if (absf(x[c][i]) > loud) loud = absf(x[c][i]);
    for (int c = 0; c < ch; c++) {
        int b = t * ch + c; if (!pass) { add(b, x[c], 1); put(b, x[c]); continue; }
        int s = 0; for (int i = 0; i < live; i++) if (hist[i] == pass) s = slot_of[i];
        int u = s * spu() + b, g = tag[u]; if (g == pass) add(u, x[c], 1); else if (g && alive[g]) { float y[U] = { 0 }; add(b, y, 1); add(u, y, 1); put(b, y); }
        put(u, x[c]); if (g != pass) retag(u, pass);
    }
}

static void reverse(float *x) { for (int i = 0, j = U - 1; i < j; i++, j--) { float a = x[i]; x[i] = x[j]; x[j] = a; } }
static void latch(void) { rev = R8(LOOP_CTL, 7) != 0; half = R8(LOOP_CTL, 6) != 0; }
static void to(int s) { state = s; }

/* the recording ends after `len` units; what was played past the end is the natural continuation of the last note: it is faded out over the start of the loop */
static void seam(int t, float x[2][U]) { for (int c = 0; c < ch; c++) { int u = t * ch + c; float y[U] = { 0 }; add(u, y, 1); for (int i = 0; i < U; i++) { float w = ((float)(t * U + i) + .5f) * (1.f / (SEAM * U)); w = w * w * (3 - 2 * w); y[i] = y[i] * w + x[c][i] * (1 - w); } put(u, y); } }
static void finish(int len) {
    int over = got - len; L = len; slots = UNITS / (L * ch); if (slots > SLOTS) slots = SLOTS; if (slots < 1) slots = 1; tail = 0; at = over;
    for (; tail < over && tail < SEAM; tail++) { float x[2][U] = { { 0 } }; for (int c = 0; c < ch; c++) add((L + tail) * ch + c, x[c], 1); seam(tail, x); }
    for (int u = L * ch; u < got * ch; u++) if (tag[u]) retag(u, 0);
    close_at = 0; writing = 0; rec_g = 0; latch(); if (rev) at = L - at; play_g = 0; if (stop_after) { to(STOP); at = 0; synced = 0; } else to(PLAY); stop_after = 0;
}

static void begin(const float *in, int with_pre) {
    ch = R8(LOOP_CTL, 4) == 2 ? 2 : 1; forget(); sweep(); got = 0; L = 0; at = 0; slots = 1; close_at = stop_after = 0; tail = SEAM; synced = R8(LOOP_CTL, 0x38) == 3 && R16(LOOP_CTL, 0x3a); R8(LOOP_CTL, 0x39) = (uint8_t)synced; phase0 = drums_beat(); (void)in; to(REC);
    if (with_pre) for (int k = 0; k < PRE; k++) { int p = (pre_at + k) % PRE; for (int c = 0; c < ch; c++) { float x[U]; for (int i = 0; i < U; i++) x[i] = pre[(p * U + i) * 2 + c]; put(got * ch + c, x); retag(got * ch + c, BASE); } got++; }
    if (with_pre && phase0 >= 0) phase0 -= PRE * U * R16(LOOP_CTL, 0x3a) / (60. * 44100.);
}

static void commands(const float *in) {
    int q = R8(LOOP_CTL, 0); if (q) R8(LOOP_CTL, 0) = 0;
    if (R8(LOOP_CTL, 0x48) && state != EMPTY) q |= 1;
    if (state != EMPTY && (R8(LOOP_CTL, 4) == 2 ? 2 : 1) != ch) q |= 1;
    if (state == EMPTY && R8(LOOP_CTL, 0x48)) { R8(LOOP_CTL, 0x48) = 0; R32(LOOP_CTL, 0xf0) = R32(LOOP_CTL, 0xf0) ? 0 : 1; }
    while (seen != steps) { int d = steps - seen; if (d > 0) { if (writing) end_over(); step_back(); seen++; } else { if (!writing) step_on(); seen--; } if (writing) { writing = 0; rec_g = 0; if (state == OVER) to(PLAY); } }
    if ((q & 1) && state != EMPTY) { after_fade = 1; if (state == STOP || state == REC) play_g = 0; }
    switch (state) {
    case EMPTY: if (q & 0x10) begin(in, 0); break;
    case REC: if (q & 2) stop_after = 1; if (q & 0x2a) {
        close_at = got < 80 ? 80 : got;
        if (synced && R8(LOOP_CTL, 0x39)) { double b = 60. * 44100. / R16(LOOP_CTL, 0x3a) / U, k = (double)got / b; int beats = (int)(k + .5); if (beats < 1) beats = 1; close_at = (int)(beats * b + .5); while (close_at < 80) close_at *= 2; }
        else synced = 0;
        if (close_at > full()) close_at = full(); } break;
    case PLAY: if (q & 0x30) { writing = 1; new_pass(); first_of = 1; to(OVER); } else if (q & 2) after_fade |= 2; break;
    case OVER: if (q & 0xa) { end_over(); writing = 0; if (q & 2) after_fade |= 2; else to(PLAY); } break;
    case STOP: if (q & 0x18) { latch(); at = rev ? L : 0; play_g = 0; to(PLAY); if (synced) phase0 = drums_beat(); } break;
    }
}

int e_loop(float *in, float *out, int n, int after) {
    for (int i = 0; i < 2 * N; i++) out[i] = 0;
    (void)n; int mine = R8(LOOP_CTL, 5) == (after == 1); if (after == 1 && !mine) { extern void drums_block(float *); drums_block(in); return 0; }
    if (after != 1) clock_block();
    if (!mine) return 0;
    if (R8(LOOP_CTL, 0xf4) && state == EMPTY) { int go = 0; for (int i = 0; i < N; i++) { float a = absf(in[2 * i]); env = a + (env - a) * (a > env ? .995f : .999f); if (a > .02f || env > .008f) go = 1; } if (go) { R8(LOOP_CTL, 0xf4) = 0; env = 0; begin(in, 1); } }
    sweep(); commands(in);
    float rg = (float)R8(LOOP_CTL, 0x14) * .01f, pg = (float)R8(LOOP_CTL, 0x15) * .01f; float x[2][2][U]; int c2 = ch ? ch : 1;
    if (state != EMPTY) for (int h = 0; h < 2; h++) for (int c = 0; c < c2; c++) for (int i = 0; i < U; i++) x[h][c][i] = in[2 * (h * U + i) + (c2 == 2 ? c : 0)] * rg;
    if (state == REC) for (int h = 0; h < 2; h++) {
        if (got < full()) { for (int c = 0; c < ch; c++) { put(got * ch + c, x[h][c]); retag(got * ch + c, BASE); } got++; }
        if (close_at && got >= close_at) { finish(close_at); if (!h) { if (tail < SEAM) seam(tail++, x[1]); if (state == PLAY) at += rev ? -1 : 1; } goto publish; }
        if (got >= full()) { stop_after = 0; finish(full()); goto publish; }
    }
    else if (tail < SEAM && L) for (int h = 0; h < 2 && tail < SEAM; h++) seam(tail++, x[h]);     /* the ring of the last note, over the first 6 ms */
    if (state == PLAY || state == OVER) {
        int change = (R8(LOOP_CTL, 7) != 0) != rev || (R8(LOOP_CTL, 6) != 0) != half; float want = after_fade || change ? 0 : pg, g = play_g, room = 1.f / 128; float o[2][N]; int k = half ? 1 : 2;
        for (int h = 0; h < k; h++) {
            int t = rev ? at - 1 : at; if (t < 0) t += L; if (t >= L) t -= L; float y[2][U] = { { 0 } }; fetch(t, y); if (rev) for (int c = 0; c < ch; c++) reverse(y[c]);
            if (!half) for (int c = 0; c < ch; c++) for (int i = 0; i < U; i++) { o[c][h * U + i] = y[c][i]; }
            for (int c = 0; c < ch; c++) { if (half) { float w[U + 32]; for (int i = 0; i < 32; i++) w[i] = up[c][i]; for (int i = 0; i < U; i++) w[32 + i] = y[c][i]; for (int i = 0; i < U; i++) { const float *p = w + 24 + i; float s = 0; for (int j = 0; j < 8; j++) s += HB[j] * (p[-j] + p[j + 1]); o[c][2 * i] = p[0]; o[c][2 * i + 1] = s; } } for (int i = 0; i < 32; i++) up[c][i] = y[c][i]; }
            if (writing || rec_g > 0) {                                                       /* overdub: fades of 3 ms at both ends */
                float z[2][U], w = 0; if (!half) for (int c = 0; c < ch; c++) for (int i = 0; i < U; i++) z[c][i] = x[h][c][i];
                else for (int c = 0; c < ch; c++) { float q[N + 32]; for (int i = 0; i < 32; i++) q[i] = dn[c][i]; for (int i = 0; i < N; i++) q[32 + i] = x[i >> 5][c][i & 31]; for (int i = 0; i < U; i++) { const float *p = q + 16 + 2 * i; float s = .5f * p[0]; for (int j = 0; j < 8; j++) s += .5f * HB[j] * (p[-2 * j - 1] + p[2 * j + 1]); z[c][i] = s; } }
                for (int i = 0; i < U; i++) { w = rec_g + (writing ? 1 : -1) * (float)(i + 1) * (1.f / 128); w = w > 1 ? 1 : w < 0 ? 0 : w; for (int c = 0; c < ch; c++) z[c][i] *= w; } rec_g = w;
                if (rev) for (int c = 0; c < ch; c++) reverse(z[c]);
                store(t, z); if (writing && --pass_left <= 0) { if (loud > 3e-4f) { new_pass(); first_of = 0; } else pass_left = L; }
            }
            at = rev ? t : t + 1; if (rev ? at <= 0 : at >= L) { at = rev ? L : 0; R8(LOOP_CTL, 2) = 1; if (synced && R8(LOOP_CTL, 0x39) && phase0 >= 0 && !half) { double p = drums_beat(); if (p >= 0) { p += (h + 1) * U * R16(LOOP_CTL, 0x3a) / (60. * 44100.); double e = p - phase0; e -= (int)(e + (e < 0 ? -.5 : .5)); if (e < .1 && e > -.1) drums_nudge(-e); } } }
        }
        for (int c = 0; c < ch; c++) for (int i = 0; i < 32; i++) dn[c][i] = x[1][c][i];
        for (int i = 0; i < N; i++) { g = g < want ? (g + room > want ? want : g + room) : (g - room < want ? want : g - room); out[2 * i] = o[0][i] * g; out[2 * i + 1] = o[ch - 1][i] * g; }
        play_g = g; if (g == 0 && change && !after_fade) latch();
    }
    if (after_fade && play_g == 0) { int a = after_fade; after_fade = 0; writing = 0; rec_g = 0; stop_after = 0; close_at = 0; if (a & 1) { to(EMPTY); forget(); L = got = at = 0; } else { to(STOP); at = 0; } R8(LOOP_CTL, 2) = 0; if (a & 1) R8(LOOP_CTL, 0x39) = 0; }
publish:
    if (R8(LOOP_CTL, 0xf4)) for (int k = 0; k < 2; k++) { for (int i = 0; i < U; i++) { pre[(pre_at * U + i) * 2] = in[2 * (k * U + i)] * rg; pre[(pre_at * U + i) * 2 + 1] = in[2 * (k * U + i) + 1] * rg; } pre_at = (pre_at + 1) % PRE; }
    { int c = ch ? ch : 1; if (state == EMPTY) c = R8(LOOP_CTL, 4) == 2 ? 2 : 1; R8(LOOP_CTL, 8) = (uint8_t)c; R8(LOOP_CTL, 9) = R8(LOOP_CTL, 5); R8(LOOP_CTL, 0xa) = (uint8_t)half; R8(LOOP_CTL, 0xb) = (uint8_t)rev; R32(LOOP_CTL, 0x30) = (state == EMPTY || state == REC ? (R32(LOOP_CTL, 0xf0) ? UNITS / 2 : UNITS) : L * c) * U; R32(LOOP_CTL, 0x34) = (state == REC ? got : at) * c * U; R8(LOOP_CTL, 1) = (uint8_t)state; }
    if (after == 1) { extern void drums_block(float *); drums_block(in); }
    return 0;
}
void loop_step(int back) { steps += back ? 1 : -1; }
int loop_layers(int *redo) { int u = 0, r = 0; for (int i = 0; i < all; i++) if (!join[i]) { if (i < live) u++; else r++; } *redo = r; return u; }
int loop_pending(void) { return state == REC && close_at != 0; }
void loop_init(void) { forget(); while (clean < UNITS) sweep(); state = EMPTY; tail = SEAM; seen = steps; R8(LOOP_CTL, 1) = 0; R8(LOOP_CTL, 0) = 0; }
