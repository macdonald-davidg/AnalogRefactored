/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The drum machine: recorded sounds in several strengths, in stereo, hits placed to the sample, swing, a fill every eighth bar. Sounds: drum_kit.py; styles: patterns.txt */
#include "engine.h"
typedef struct { uint8_t steps, per, swing, crash; uint16_t at[3]; uint16_t n[3]; } style_t;
#include "gen/patterns.h"
typedef struct { const uint8_t *p; int left, i, h1, h2, wait, fade; uint8_t group; int l, r; int16_t b[32]; } voice_t;                         /* l, r: gain, 2048 = 1 */
enum { VN = 14, KITMAX = 48 };
static voice_t V[VN]; static uint8_t turn[KITMAX]; static float ramp; static int was, bar, next, bar_style; static double pos; static uint32_t rnd = 1;   /* pos: steps since the start of the bar */
static const int8_t PAN[] = { 0, 0, 10, 30, 30, 30, 30, -30, -30, -22, 22, -24, 26, 34, -34, 18, -16, 16, 0, 0, 0, 26, 26 };                          /* by voice letter, percent to the right */
static int rd(void) { rnd = rnd * 1664525u + 1013904223u; return (int)(rnd >> 16); }

static void hit(int v, int loud, int wait, int exact) {
    static const uint8_t lv[] = { 42, 78, 104, 125 }; const uint8_t *k = KIT; int n = R32(k, 8), vel = lv[loud] + (exact ? 0 : rd() % 9 - 4), a = -1, c = 0; char g = VOICES[v]; if (R32(k, 4) != 0x314b444f || n > KITMAX) return;    /* ODK1 */
    for (int i = 0; i < n; i++) if (k[12 + 8 * i + 6] == g) { int t = k[12 + 8 * i + 7]; if (a < 0) { if (vel <= t || i == n - 1 || k[12 + 8 * i + 14] != g) { a = i; c = 1; } } else if (t == k[12 + 8 * a + 7]) c++; }
    if (a < 0) return;
    int s = a + (c > 1 ? turn[a]++ % c : 0), top = k[12 + 8 * a + 7]; if (top == 127) top = 125;
    float f = (float)vel / (float)top, gain = f * __builtin_sqrtf(f) * (1.0864f / 32768.f) * (exact ? 1.f : 1.f + (float)(rd() % 13 - 6) * .01f), pan = (float)PAN[v] * .01f;
    if (g == 'H' || g == 'P' || g == 'h' || g == 'O' || g == 'e' || g == 'z') for (int i = 0; i < VN; i++) if (V[i].left && (V[i].group == 'h' || V[i].group == 'O' || V[i].group == 'z')) V[i].fade = 512 + wait;              /* a hi-hat has two cymbals */
    { voice_t *old = 0; int same = 0; for (int i = 0; i < VN; i++) if (V[i].left && V[i].group == (uint8_t)g && V[i].fade < 0) { same++; if (!old || V[i].left < old->left) old = &V[i]; } if (same > 1) old->fade = 512 + wait; }      /* two of a kind ring together; the oldest gives way */
    voice_t *q = &V[0]; for (int i = 0; i < VN; i++) { if (!V[i].left) { q = &V[i]; break; } if (V[i].left < q->left) q = &V[i]; }
    q->p = k + R32(k, 12 + 8 * s); q->left = R16(k, 12 + 8 * s + 4); q->i = 32; q->h1 = q->h2 = 0; q->wait = wait; q->fade = -1; q->group = (uint8_t)g; q->l = (int)(gain * (1 - pan) * 32768 * 2048 + .5f); q->r = (int)(gain * (1 + pan) * 32768 * 2048 + .5f);
}

#ifdef SIM
static inline int sat16(int y) { return y > 32767 ? 32767 : y < -32768 ? -32768 : y; }
#else
static inline int sat16(int y) { int o; __asm("ssat %0, #16, %1" : "=r"(o) : "r"(y)); return o; }
#endif
static void unpack(voice_t *v) {
    static const int8_t c[4][2] = { { 0, 0 }, { 60, 0 }, { 122, -60 }, { 115, -52 } }; int k = v->p[0], a = c[k >> 4 & 3][0], b = c[k >> 4 & 3][1], h1 = v->h1, h2 = v->h2; k &= 15; const int8_t *d = (const int8_t *)v->p + 1; int16_t *o = v->b, *e = o + 32;
    do { h2 = sat16(((h1 * a + h2 * b) >> 6) + (int)((unsigned)d[0] << k)); h1 = sat16(((h2 * a + h1 * b) >> 6) + (int)((unsigned)d[1] << k)); o[0] = (int16_t)h2; o[1] = (int16_t)h1; d += 2; o += 2; } while (o != e);
    v->h1 = h1; v->h2 = h2; v->p += 33; v->i = 0;
}

double drums_beat(void) { int s = R16(DRUM_CTL, 2); return was && s < 100 ? pos / STYLES[s].per : -1; }     /* quarter notes since the bar line; -1: not playing */
void drums_nudge(double beats) { int s = R16(DRUM_CTL, 2); if (!was || s > 99) return; pos += beats * STYLES[s].per; if (beats > .05) { const uint8_t(*h)[2] = &HITS[STYLES[s].at[bar == 7 ? 2 : bar & 1]]; while (next < STYLES[s].n[bar == 7 ? 2 : bar & 1] && h[next][0] < pos) next++; } }      /* a jump leaves out what it passes */
float clock_fine(int bpm); void clock_phase(void); void midi_drums(int on);

void drums_block(float *mix) {
    int on = R8(DRUM_CTL, 1), s = R16(DRUM_CTL, 2), bpm = R16(DRUM_CTL, 4); if (s > 99) s = 0; const style_t *t = &STYLES[s];
    if (on != was || (on && s != bar_style)) { int go = on && !was; if (on != was) midi_drums(on); was = on; if (on) { if (go) { pos = 0; bar = 0; } else { pos = pos / STYLES[bar_style].per; while (pos >= (double)t->steps / t->per) pos -= (double)t->steps / t->per; pos *= t->per; }     /* another style keeps the beat */
        bar_style = s; next = 0; const uint8_t(*h)[2] = &HITS[t->at[0]]; while (!go && next < t->n[0] && h[next][0] < pos) next++; if (!go) bar = 1; } }
    if (on) {
        clock_phase(); double step = (double)clock_fine(bpm) * t->per / (60. * 44100.), end = pos + step * N; int exact = s >= 90;
        for (;;) {
            int f = exact ? 0 : bar == 7 ? 2 : bar & 1; const uint8_t(*h)[2] = &HITS[t->at[f]];
            if (!pos && !next && t->crash && !bar) hit(9, 2, 0, 0);
            while (next < t->n[f]) { double at = h[next][0]; if (t->swing && (h[next][0] & 1)) at += t->swing * .01; if (at >= end) break; int w = at > pos ? (int)((at - pos) / step) : 0; if (!exact) w += rd() % 60; hit(h[next][1] & 31, h[next][1] >> 5, w, exact); next++; }
            if (end < t->steps) break;
            end -= t->steps; pos -= t->steps; next = 0; bar = (bar + 1) & 7; if (t->crash && !bar) hit(9, 2, pos < 0 ? (int)(-pos / step) : 0, 0);
            if (pos == 0) pos = 1e-9;
        }
        pos = end;
    }
    float want = (float)R8(DRUM_CTL, 0) * .01f; int any = 0; for (int q = 0; q < VN; q++) any |= V[q].left; if (!any) { ramp = want; return; }
    int S[2 * N]; for (int i = 0; i < 2 * N; i++) S[i] = 0;
    for (int q = 0; q < VN; q++) {
        voice_t *v = &V[q]; if (!v->left) continue; int i = v->wait < N ? v->wait : N; v->wait -= i;
        while (i < N && v->left) {
            if (v->i >= 32) unpack(v);
            int m = 32 - v->i, z = N - i; if (m > z) m = z; if (v->fade > 512 && m > v->fade - 512) m = v->fade - 512; const int16_t *b = v->b + v->i, *e = b + m; int l = v->l, r = v->r, *o = S + 2 * i;
            if (v->fade < 0 || v->fade > 512) { if (v->fade > 0) v->fade -= m; while (e - b >= 4) { int x = b[0], y = b[1]; o[0] += x * l; o[1] += x * r; o[2] += y * l; o[3] += y * r; x = b[2]; y = b[3]; o[4] += x * l; o[5] += x * r; o[6] += y * l; o[7] += y * r; b += 4; o += 8; } while (b != e) { int x = *b++; o[0] += x * l; o[1] += x * r; o += 2; } }
            else while (b != e) { int x = *b++, g = v->fade >> 1; if (v->fade) v->fade--; x = x * g >> 8; o[0] += x * l; o[1] += x * r; o += 2; }
            i += m; v->i += m; if (v->i >= 32) v->left--; if (!v->fade) v->left = 0;
        }
    }
    float g = ramp * (1.f / 32768 / 2048), d = (want - ramp) * (1.f / N / 32768 / 2048); ramp = want; for (int i = 0; i < 2 * N; i += 2) { g += d; mix[i] += (float)S[i] * g; mix[i + 1] += (float)S[i + 1] * g; }
}
void e_drums(int32_t *out) { for (int i = 0; i < N; i++) out[i] = 0; }
