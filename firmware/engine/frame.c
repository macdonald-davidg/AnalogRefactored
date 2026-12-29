/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* One block of sound, 64 frames every 1.45 ms, from the converters to the converters: takes the place of the firmware's audio interrupt (0x17000), its global EQ (0xf93c), input and output filters, fades, level meter and load meter.
 *
 *   guitar -> level -> K -> + sound from the computer -> looper -> fade -> eleven effects, FX loop -> patch volume and balance -> looper, drums -> USB -> global EQ -> + AUX, computer -> 1/K -> volume -> outputs
 *
 * K: the pedal's analog side raises the highs of guitar and FX return before the converters and lowers them again after them, against the converters' noise. K takes the rise back (0 dB at 0 Hz, -6 dB at 5 kHz, -13 dB at the top), 1/K gives it again at the outputs. Everything between,
 * and everything to and from the computer, is flat. That the analog side does so is concluded from where USB, AUX and drums join the path, not measured.
 *
 * The code runs from ITCM, in the room of the two functions it replaces (sections .fast1, .fast2; build/program.py), so the effects do not push it out of the cache.
 * Settings are read where the program keeps them: state.h. Differences from the original's, all on purpose: levels move smoothly within a block (theirs step once a block); the global EQ keeps its accuracy at low frequencies (state variable filters), and switching or
 * turning a band does not click; the FX loop's levels are smoothed. */
#include "engine.h"
#include "../effects/sdk/eq.h"
#include "state.h"
#define FAST1 __attribute__((section(".fast1"), noinline))
#define FAST2 __attribute__((section(".fast2"), noinline))
#define Q ((volatile state_t *)0x2025f370)                                                    /* the main loop changes it while we play */
#define MASTER (*(volatile float *)(0x2025fb70 + 0x2ec))
#define KIN 1.0197982e-9f                                                                    /* converter steps to our scale */
#define KOUT 9.8058611e8f
typedef struct { float z1, z2; } bq_t;
static struct { bq_t k[2], w[2], s; float in, ret, send, play, usb, fade, vl, vr, out; uint8_t ready; } f;
typedef struct { float want[3], now[3], g, k, m[3], a1, a2, a3, s[2][2]; float wet; uint8_t on, set; } band_t;       /* frequency (as log2), Q (as log2), gain in dB */
static band_t band[8]; static float eq_out, meter; volatile float e_peak; volatile uint8_t e_over; volatile uint32_t e_in_top, e_in_peak; volatile float e_out_top; volatile uint8_t e_out_over;          /* for the meter: highest sample of left and right together since the display last took it, 1 is the converters' end with Master all the way up; and whether one side went over it */

/* one second order section, normalised, transposed form II */
static inline __attribute__((always_inline)) float bq(bq_t *q, float x, float b0, float b1, float b2, float a1, float a2) { float y = b0 * x + q->z1; q->z1 = b1 * x - a1 * y + q->z2; q->z2 = b2 * x - a2 * y; return y; }
#define K0 .33979049f
#define K1 -.1271006f
#define K2 .0029515f
#define L1 -.98403049f
#define L2 .198889f
static FAST2 float gain_db(int d) { d = d < -20 ? -20 : d > 20 ? 20 : d; return dsp_exp2((float)d * .166096404744368f); }
static FAST1 float toward(float a, float b) { float d = b - a; return absf(d) < 1e-5f ? b : a + d * .25f; }

/* the filters of the global EQ: bilinear, exactly the RBJ formulas' responses */
static FAST2 void design(band_t *b, int kind) {
    float t = eq_tan_half(dsp_exp2(b->now[0]), FS), A = dsp_db_to_A(b->now[2]), q = dsp_exp2(-b->now[1]), g = t, k = q; float m0 = 1, m1 = 0, m2 = 0, r;
    if (kind == 0) { m1 = -k; m2 = -1; } else if (kind == 7) { m0 = 0; m2 = 1; }
    else if (kind == 1) { r = dsp_exp2(b->now[2] * .0415241011860920f); g = t / r; m1 = k * (A - 1); m2 = A * A - 1; }
    else if (kind == 6) { r = dsp_exp2(b->now[2] * .0415241011860920f); g = t * r; m0 = A * A; m1 = k * (1 - A) * A; m2 = 1 - A * A; }
    else { k = q / A; m1 = k * (A * A - 1); }
    b->g = g; b->k = k; b->a1 = 1 / (1 + g * (g + k)); b->a2 = g * b->a1; b->a3 = g * b->a2; b->m[0] = m0; b->m[1] = m1; b->m[2] = m2;
}
static FAST2 void equalise(float *x) {
    static const uint8_t at[8] = { 0, 3, 7, 11, 15, 19, 23, 27 }; const volatile float *p = (const volatile float *)Q->s.geq; int all = Q->s.geq_on != 0;
    for (int i = 0; i < 8; i++) {
        band_t *b = &band[i]; const volatile float *q = p + at[i]; int on = all && q[0] != 0; float v[3] = { q[1], q[2], i == 0 || i == 7 ? 0 : q[3] };
        if (!on && b->wet == 0) { b->set = 0; continue; }
        int turn = !b->set; for (int j = 0; j < 3; j++) if (b->want[j] != v[j] || !b->set) { b->want[j] = v[j]; turn = 1; }
        if (turn || b->on) {                                                                 /* a knob moves: a little of the way each block */
            float to[3] = { dsp_log2(v[0] < 10 ? 10 : v[0] > 21500 ? 21500 : v[0]), dsp_log2(v[1] < .05f ? .05f : v[1]), v[2] }; int left = 0;
            for (int j = 0; j < 3; j++) { float d = to[j] - b->now[j]; if (!b->set || absf(d) < .002f) b->now[j] = to[j]; else { b->now[j] += d * .125f; left = 1; } }
            if (!b->set) for (int c = 0; c < 2; c++) b->s[c][0] = b->s[c][1] = 0;
            b->on = (uint8_t)left; b->set = 1; design(b, i);
        }
        float w = b->wet, w1 = on ? (w + .0625f > 1 ? 1 : w + .0625f) : (w - .0625f < 0 ? 0 : w - .0625f), dw = (w1 - w) * (1.f / N); b->wet = w1;
        float a1 = b->a1, a2 = b->a2, a3 = b->a3, m0 = b->m[0] - 1, m1 = b->m[1], m2 = b->m[2];
        for (int c = 0; c < 2; c++) {
            float s1 = b->s[c][0], s2 = b->s[c][1], u = w; float *y = x + c;
            for (int n = 0; n < N; n++, y += 2) { float in = *y, v3 = in - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3; s1 = 2 * v1 - s1; s2 = 2 * v2 - s2; u += dw; *y = in + (m0 * in + m1 * v1 + m2 * v2) * u; }
            if (!(absf(s1) + absf(s2) < 1e6f)) s1 = s2 = 0;                                  /* not a number, or run away */
            if (absf(s1) + absf(s2) < 1e-15f) s1 = s2 = 0;
            b->s[c][0] = s1; b->s[c][1] = s2;
        }
    }
    float to = all ? p[30] * .02f : 1.f, d = (to - eq_out) * .25f * (1.f / N), g = eq_out;
    if (g != 1.f || to != 1.f) { for (int n = 0; n < N; n++) { g += d; x[2 * n] *= g; x[2 * n + 1] *= g; } eq_out = absf(to - g) < 1e-5f ? to : g; }
}

typedef void proc_t(float *, unsigned, const float *, float *, const uint8_t *, const uint32_t *, const uint16_t *);
/* An effect goes on or off: over four blocks (6 ms) from one sound to the other, so nothing clicks and the rest of the chain plays on; before going on it warms up unheard for eight, an amplifier for 32 (46 ms). Effects with their Trail knob on do that themselves and let their echoes ring. */
static struct { uint8_t was, left; } sw[11]; volatile uint32_t e_rings;                      /* bit n: block n lets its echoes ring when it goes off (its Trail knob; host.c) */
static __attribute__((noinline)) void switching(proc_t *run, unsigned s, uint8_t on, float *x, float *dry, const uint32_t *beat) {
    float y[2 * N]; uint8_t one = 1; uint16_t z = 0; if (on != sw[s].was) { sw[s].was = on; sw[s].left = on && !sw[s].left ? (s == 3 ? 36 : 12) : sw[s].left > 4 ? 0 : (uint8_t)(4 - sw[s].left); if (!sw[s].left) { if (on) run(x, N, (const float *)(uintptr_t)Q->knob[s], dry, &one, beat, &z); return; } }
    for (int i = 0; i < 2 * N; i++) y[i] = x[i];
    run(x, N, (const float *)(uintptr_t)Q->knob[s], dry, &one, beat, &z); int l = sw[s].left--; if (l > 4) { for (int i = 0; i < 2 * N; i++) x[i] = y[i]; return; } float g = (float)(on ? 4 - l : l) * .25f, d = (on ? .25f : -.25f) / N;
    for (int i = 0; i < N; i++) { g += d; x[2 * i] = y[2 * i] + (x[2 * i] - y[2 * i]) * g; x[2 * i + 1] = y[2 * i + 1] + (x[2 * i + 1] - y[2 * i + 1]) * g; }
}
/* A scene moves knobs of an effect that is on, and they are of the kind that clicks (scenes.c, jumps.h): two blocks down to silence, then the new values, two blocks for what that stirs up inside, four blocks up again, 12 ms in all. Only this effect; echoes behind it ring on. Values wait in G.p until then */
volatile uint32_t e_dip; static uint32_t dips; static struct { float cut; uint8_t hold; } dp[11];
static __attribute__((noinline)) void dipping(proc_t *run, unsigned s, uint8_t on, float *x, float *dry, const uint32_t *beat) {
    uint32_t b = 1u << s; int soft = !(e_rings >> s & 1), wait = e_dip >> s & 1; if (wait && (dp[s].cut >= 1 || !sw[s].was) && !(sw[s].left && !on)) { const volatile float *p = (const volatile float *)Q->p.knob[s]; volatile float *q = (volatile float *)Q->knob[s]; for (int i = 0; i < 15; i++) q[i] = p[i]; e_dip &= ~b; wait = 0; if (dp[s].cut >= 1) dp[s].hold = 2; }
    if ((on != sw[s].was || sw[s].left) && soft) switching(run, s, on, x, dry, beat); else { uint16_t z = 0; sw[s].was = on; sw[s].left = 0; run(x, N, (const float *)(uintptr_t)Q->knob[s], dry, &on, beat, &z); }
    float c = dp[s].cut, to = wait ? on || !soft ? c + .5f : c : dp[s].hold ? (dp[s].hold--, 1.f) : c - .25f; to = to > 1 ? 1 : to < 0 ? 0 : to; float g = 1 - c, d = (c - to) * (1.f / N); dp[s].cut = to; if (c != 0 || to != 0) for (int i = 0; i < N; i++) { g += d; x[2 * i] *= g; x[2 * i + 1] *= g; }
    dips = wait || to != 0 || dp[s].hold ? dips | b : dips & ~b;
}
/* When the effects take all the time there is, the main loop gets none: no screen, no key, no warning, and an effect cannot even be taken out again (found by the user, 1.1.0). So the audio interrupt helps itself: over some 0.1 s
 * above 94 % it stops calling one effect, the one chosen last or else the dearest, and goes on with the next if that was not enough. The main loop then switches the same ones off properly (actions.c) and says so */
volatile uint32_t e_spare; volatile uint8_t e_last = 255; static float e_busy;
volatile float e_cost[11]; volatile uint32_t e_cost_top[11]; static volatile uint32_t cost_peak[11];                                  /* what each effect takes, in cycles of the core: a mean over some 30 blocks, and the most since the editor asked */
static FAST2 void effect(unsigned s, float *x, float *dry, const uint32_t *beat) {
    if (s > 10) return;
    uint32_t m = MODULE[s]; if (!m) { e_cost[s] = 0; return; }
    if (e_spare >> s & 1) { sw[s].was = 0; sw[s].left = 0; return; }
    uint8_t on = Q->on >> s & 1; uint16_t z = 0; proc_t *run = *(proc_t **)(m + 0x20); uint32_t t = *(volatile uint32_t *)0xe000e018;
    if ((e_dip | dips) >> s & 1) dipping(run, s, on, x, dry, beat);
    else if ((on != sw[s].was || sw[s].left) && !(e_rings >> s & 1)) switching(run, s, on, x, dry, beat);
    else { sw[s].was = on; sw[s].left = 0; run(x, N, (const float *)(uintptr_t)Q->knob[s], dry, &on, beat, &z); }
    t = (t - *(volatile uint32_t *)0xe000e018) & 0xffffff; float c = e_cost[s]; e_cost[s] = c + ((float)t - c) * (1.f / 32); if (t > e_cost_top[s]) e_cost_top[s] = t; if (t > cost_peak[s]) cost_peak[s] = t;
}
static __attribute__((noinline)) void relief(float ms) {                                     /* ms: what this block took */
    enum { FIXED = 1 << 1 | 1 << 10 }; uint32_t on = Q->on & 0x7ff; e_spare &= on; e_busy += (ms - e_busy) * (1.f / 64); if (e_busy < .94f * 1.45125f || !Q->run) return;
    on &= ~(e_spare | FIXED); int s = -1, l = e_last; if (l < 11 && on >> l & 1 && e_cost[l] > 40000) s = l; else for (int i = 0; i < 11; i++) if (on >> i & 1 && MODULE[i] && (s < 0 || e_cost[i] > e_cost[s])) s = i;
    if (s < 0) return; e_spare |= 1u << s; e_last = 255; e_busy = 0;
}
/* for the screen that says what is too much: an effect's dearest block since that screen last asked, in per cent of the time a block has */
int peak_take(int s) { uint32_t t = cost_peak[s]; cost_peak[s] = 0; return (int)((t * 100 + 435374) / 870748); }
static inline void loop_out(float *x, float *send) { for (int i = 0; i < N; i++) send[i] = x[2 * i]; }
static float lp_dry = 1, lp_wet;
static inline float ease(float a, float b) { float d = b - a; return absf(d) < 1e-3f ? b : a + d * .1f; }
static inline void loop_in(float *x, const float *ret, int mode) {                           /* the FX loop's return: 0 beside the sound, 1 in its place, 2 and 3 off. From one to the other in a glide of some 40 ms */
    float a = lp_dry, b = lp_wet, a1 = ease(a, mode == 1 ? 0 : 1), b1 = ease(b, mode & 2 ? 0 : 1), da = (a1 - a) * (1.f / N), db = (b1 - b) * (1.f / N);
    for (int i = 0; i < N; i++) { a += da; b += db; float r = ret[2 * i + 1] * b; x[2 * i] = x[2 * i] * a + r; x[2 * i + 1] = x[2 * i + 1] * a + r; }
    lp_dry = a1; lp_wet = b1;
}

/* A guitar for measuring: while e_try counts down, plucked chords take the input's place and nothing leaves the pedal. The editor asks for it again and again (0x3008); without that it ends after three seconds */
volatile uint32_t e_try;
static __attribute__((noinline)) void pretend(float *x, float *in) {
    static uint32_t at, ph[3]; static const uint32_t F[4][3] = { { 8026284, 12025774, 16052568 }, { 10715540, 13499770, 16052568 }, { 14290436, 18009000, 21431080 }, { 24051548, 30300000, 36018000 } };          /* E, A, D and high G, three strings each */
    uint32_t bar = at / 345 & 3, k = at++ % 345; float g = .30f / (1 + (float)k * .03f), e = k ? .30f / (1 + (float)(k - 1) * .03f) : 0, d = (g - e) * (1.f / N);          /* half a second each */
    for (int i = 0; i < N; i++) { float y = 0; e += d; for (int j = 0; j < 3; j++) { ph[j] += F[bar][j]; float t = (float)(int32_t)ph[j] * (1.f / 2147483648.f); y += t * (1 - absf(t)) * 4; } y *= e * .4f; x[2 * i] = x[2 * i + 1] = in[2 * i] = y; in[2 * i + 1] = 0; }
}
static FAST1 void inputs(const int32_t *r, const float *down, float *x, float *in, float *aux, float *send, float ret) {
    {   float a = f.in, b = f.ret, da = (toward(a, gain_db(Q->s.in_level)) - a) * (1.f / N), db = (toward(b, ret) - b) * (1.f / N); bq_t k0 = f.k[0], k1 = f.k[1];
        uint32_t high = 0;
        for (int i = 0; i < N; i++, r += 6) {                                                /* inputs: guitar and FX return are balanced pairs, AUX is not */
            int32_t g = r[3] / 2 - r[0] / 2; uint32_t h = (uint32_t)(g < 0 ? -g : g); if (h > high) high = h; a += da; b += db; float u = (float)g * KIN * a, v = (float)(r[4] / 2 - r[1] / 2) * KIN * b;
            in[2 * i] = bq(&k0, u, K0, K1, K2, L1, L2); in[2 * i + 1] = bq(&k1, v, K0, K1, K2, L1, L2); aux[2 * i] = (float)-r[2] * KIN; aux[2 * i + 1] = (float)-r[5] * KIN;
            x[2 * i] = x[2 * i + 1] = in[2 * i] + down[4 * i + 2] * KIN; send[i] = 0;
        }
        if (high > e_in_top) e_in_top = high; if (high > e_in_peak) e_in_peak = high;                                                /* the guitar at its converter, before the Level setting: for the editor's input meter, and once more for the display's */
        f.in = a; f.ret = b; f.k[0] = k0; f.k[1] = k1; }
}
/* for the display's input meter: the highest since it was last asked, behind the Input level setting as the editor shows it, 1 is the end; over: the converter itself was at its end */
float input_take(int *over) { uint32_t v = e_in_peak; e_in_peak = 0; *over = v >= 2115286466u; return (float)v * (1 / 2147483648.f) * f.in; }
static FAST2 void outputs(int32_t *o, const float *down, float *up, float *x, const float *aux, const float *send, float level) {
    {   float m = meter; for (int i = 0; i < N; i++) { float a = absf(x[2 * i]), b = absf(x[2 * i + 1]); if (b > a) a = b; m = a + (m - a) * (a > m ? .99502991f : .99990037f); } meter = m < 1e6f ? m : 0; *(volatile float *)(0x2025fb70 + 0x2f0) = m; }
    {   float g = f.play, d = (toward(g, gain_db(Q->s.mon)) - g) * (1.f / N), v = f.out, w = f.send, top = 0, side = 0, dv = (toward(v, MASTER * MASTER) - v) * (1.f / N), dw = (toward(w, level) - w) * (1.f / N); bq_t k0 = f.w[0], k1 = f.w[1], k2 = f.s;
        for (int i = 0; i < N; i++, o += 4) {                                                /* outputs; 1/K is K with its two halves changed over */
            g += d; v += dv; w += dw; float a = x[2 * i] + aux[2 * i] + down[4 * i] * KIN * g, b = x[2 * i + 1] + aux[2 * i + 1] + down[4 * i + 1] * KIN * g; up[6 * i + 4] = a * KOUT; up[6 * i + 5] = b * KOUT;
            float p = bq(&k0, a, 1 / K0, L1 / K0, L2 / K0, K1 / K0, K2 / K0), q = bq(&k1, b, 1 / K0, L1 / K0, L2 / K0, K1 / K0, K2 / K0); o[0] = (int32_t)(p * KOUT * v); o[2] = (int32_t)(q * KOUT * v); float s = absf(p + q) * .5f; p = absf(p); q = absf(q); if (s > top) top = s; if (q > p) p = q; if (p > side) side = p; o[1] = (int32_t)(bq(&k2, send[i], 1 / K0, L1 / K0, L2 / K0, K1 / K0, K2 / K0) * KOUT * w); o[3] = 0;
        }
        top *= KOUT / 2147483648.f; if (top > e_peak && top < 1e6f) e_peak = top; if (top > e_out_top && top < 1e6f) e_out_top = top; if (side * (KOUT / 2147483648.f) >= 1) e_over = e_out_over = 1;          /* the same twice: for the display, and for an editor on the computer, each takes its own */
        if (!(absf(k0.z1) + absf(k1.z1) + absf(k2.z1) < 1e6f)) k0 = k1 = k2 = (bq_t){ 0, 0 };
        f.play = g; f.out = v; f.send = w; f.w[0] = k0; f.w[1] = k1; f.s = k2; }
}

/* sound to and from the computer: two rings the USB driver empties and fills (0x2025e484: ready, then place and count of each; 0x202668b4 six lanes of 128, 0x202674b4 four lanes of 128). Samples are moved first and counted after, so the driver never meets half a block.
 * Each lane has a level that glides by .002 a block towards what is wanted. In place of 0x1aaa8 and 0x1a534 */
#define RING ((volatile int16_t *)0x2025e484)
static uint32_t shut(void) { return v_lock(); } static void open_(uint32_t w) { v_unlock(w); }
static inline void glide(float *g, const float *to, int n) { for (; n--; g++, to++) { if (*g > *to) *g -= .002f; if (*g < *to) *g += .002f; } }
FAST2 void usb_out(const float *x) {
    float *g = (float *)0x2026688c; glide(g, (const float *)0x2025e490, 6); int32_t *b = (int32_t *)0x202668b4; int at = RING[3];
    for (int i = 0; i < N; i++) { for (int k = 0; k < 6; k++) b[at + k] = (int32_t)(*x++ * g[k]); if ((at += 6) >= 0x300) at = 0; }
    uint32_t w = shut(); int n = RING[4]; *(volatile uint8_t *)RING = n > 0xc0; RING[3] = (int16_t)at; n += 6 * N; RING[4] = (int16_t)(n > 0x300 ? 0x300 : n); open_(w);
}
FAST2 void usb_in(float *x) {
    uint32_t s = shut(); int have = RING[2], place = RING[1]; open_(s); int n = have > 4 * N ? 4 * N : have & ~3; if (!have) { for (int i = 0; i < 4 * N; i++) x[i] = 0; return; }
    float *g = (float *)0x202668a4; glide(g, (const float *)0x2025e4a8, 4); const int32_t *b = (const int32_t *)0x202674b4; int at = place - have; if (at < 0) at += 0x200;
    for (int i = 0; i < n; i += 4, x += 4) { for (int k = 0; k < 4; k++) x[k] = (float)b[at + k] * g[k]; at = (at + 4) & 0x1ff; }
    for (int i = n; i < 4 * N; i += 4, x += 4) for (int k = 0; k < 4; k++) x[k] = n ? x[k - 4] : 0;          /* too little came: the last sample stays */
    s = shut(); RING[2] = (int16_t)(RING[2] - n); open_(s);
}
/* Which half of the output buffer to fill. The converters' output runs behind their input by what waits in its queue: the pointer at 0x2025e04c was read here at the start, was the old one, and we wrote into what was being played). So we look at the DMA itself: its
 * reading place (channel 16) a quarter of a half further on is in the half that plays next, and ours is the other. And we do not begin to write before it has left ours: without effects we are faster than those three frames. */
#define PLAYS (*(volatile uint32_t *)0x400e9200 - OUTB)
#define OUTB 0x20201a5cu
#define HALF (16u * N)
static inline int32_t *mine(void) { uint32_t at = PLAYS; return at >= 2 * HALF ? 0 : (int32_t *)(uintptr_t)(OUTB + (((at + HALF / 4) & (2 * HALF - 1)) < HALF ? HALF : 0)); }
static FAST2 void left(const int32_t *o, uint32_t t0) { uint32_t half = (uint32_t)(uintptr_t)o - OUTB; while (PLAYS - half < HALF && ((t0 - *(volatile uint32_t *)0xe000e018) & 0xffffff) < 200000) { } }          /* at most a quarter of a block, then come what may */
__attribute__((section(".fast1.0"))) void e_frame(void) {
    uint32_t t0 = *(volatile uint32_t *)0xe000e018; float idle_ = 0; float x[2 * N], dry[2 * N], in[2 * N], l[2 * N], aux[2 * N], send[N];
    float *up = (float *)0x2025ed60; const float *down = (const float *)0x2025e960;
    usb_out(up); usb_in((float *)0x2025e960);
    const int32_t *r = *(int32_t *volatile *)(0x2025e024 + 0x24); int32_t *o = mine(); volatile uint8_t *fx = (volatile uint8_t *)0x2025fe4c;
    if (Q->test) { if (o) left(o, t0); else o = *(int32_t *volatile *)(0x2025e024 + 0x28); for (int i = 0; i < N; i++, r += 6, o += 4) { int32_t a = (r[3] / 2 - r[0] / 2) + (r[4] / 2 - r[1] / 2); o[0] = o[1] = a - r[2]; o[2] = o[3] = a - r[5]; } goto end; }        /* the factory's test: straight through */
    if (!f.ready) { f.ready = 1; f.in = gain_db(Q->s.in_level); f.usb = gain_db(Q->s.rec); f.play = gain_db(Q->s.mon); f.ret = (float)fx[4] * .01f; f.send = fx[0] & 2 ? 0 : (float)fx[3] * .01f; lp_dry = fx[0] != 1; lp_wet = !(fx[0] & 2); f.out = MASTER * MASTER; eq_out = 1; }

    inputs(r, down, x, in, aux, send, (float)fx[4] * .01f);
    uint32_t test = e_try; if (test) { e_try = test - 1; pretend(x, in); }
    e_loop(x, l, N, 0);
    int p = Q->fade; p = Q->hush ? (p < 50 ? 0 : p - 50) : (p > 50 ? 100 : p + 50); Q->fade = (uint8_t)p; float fade = (float)p * .01f;       /* down to silence and up again in two blocks each, around a change of patch */
    {   float g = f.fade, d = (fade - g) * (1.f / N); for (int i = 0; i < N; i++) { g += d; float y = (x[2 * i] + l[2 * i]) * g; x[2 * i] = x[2 * i + 1] = y; dry[2 * i] = dry[2 * i + 1] = y + in[2 * i + 1]; } f.fade = fade; }
    if (Q->run) {
        unsigned n = Q->length & 0xff, tap = fx[1], back = fx[2], direct = Q->s.no_cab[0] | Q->s.no_cab[1] << 1; uint32_t beat = 60000u / (Q->p.bpm ? Q->p.bpm : 1u);
        for (unsigned k = 0; k <= n; k++) {
            if (k == tap) loop_out(x, send);
            if (k == back) loop_in(x, in, fx[0]);
            if (k == n) break;
            unsigned s = Q->order[k]; if (s != 5 || !direct) effect(s, x, dry, &beat);
        }
        if (direct == 1 || direct == 2) {                                                    /* one of the outputs without the cabinet */
            float y[N]; int c = direct - 1; for (int i = 0; i < N; i++) y[i] = x[2 * i + c]; effect(5, x, dry, &beat); for (int i = 0; i < N; i++) x[2 * i + c] = y[i];
        }
        float v = test ? 0 : (float)Q->p.vol * .02f; int bal = Q->p.pan; float a = f.vl, b = f.vr, da = (v * (bal > 0 ? (float)(100 - bal) * .01f : 1) * fade - a) * (1.f / N), db = (v * (bal < 0 ? (float)(100 + bal) * .01f : 1) * fade - b) * (1.f / N);
        for (int i = 0; i < N; i++) { a += da; b += db; x[2 * i] *= a; x[2 * i + 1] *= b; } f.vl = a; f.vr = b;
    } else { e_dip = dips = 0; for (unsigned s = 0; s < 11; s++) { dp[s].cut = 0; dp[s].hold = 0; sw[s].was = Q->on >> s & 1; sw[s].left = 0; } }        /* a patch comes up as a whole, behind the fade */
    e_loop(x, l, N, 1);
    {   const float *a = Q->s.rec_wet[0] ? x : in, *b = Q->s.rec_wet[1] ? x + 1 : in; float g = f.usb, d = (toward(g, gain_db(Q->s.rec)) - g) * (1.f / N), k = Q->s.aux_usb ? 1 : 0;                                /* to the computer: two channels to choose, the whole sound, and later what the outputs get */
        for (int i = 0; i < N; i++) { g += d; float *u = up + 6 * i, h = g * KOUT, p0 = aux[2 * i] * k, p1 = aux[2 * i + 1] * k; u[0] = (a[2 * i] + p0) * h; u[1] = (b[2 * i] + p1) * h; u[2] = (x[2 * i] + p0) * KOUT; u[3] = (x[2 * i + 1] + p1) * KOUT; x[2 * i] += l[2 * i]; x[2 * i + 1] += l[2 * i + 1]; } f.usb = g; }
    equalise(x);
    uint32_t t1 = *(volatile uint32_t *)0xe000e018; if (o) left(o, t0); else o = *(int32_t *volatile *)(0x2025e024 + 0x28); idle_ = (float)((t1 - *(volatile uint32_t *)0xe000e018) & 0xffffff) * (1.f / 600000.f);          /* waiting is not work: the CPU figure leaves it out */
    outputs(o, down, up, x, aux, send, fx[0] & 2 ? 0 : (float)fx[3] * .01f);
    if (*(volatile uint8_t *)0x2025e198) e_tuner(in, N, Q->s.ref);
end:;
    {   volatile float *m = (volatile float *)0x2025f360; float v = (float)((t0 - *(volatile uint32_t *)0xe000e018) & 0xffffff) * (1.f / 600000.f); if (v > idle_) v -= idle_; m[0] = v; if (v > m[1]) m[1] = (m[1] + v) * .5f; if (v > m[2]) m[2] = v; if (v < m[3]) m[3] = v; relief(v); }       /* what the CPU figure is made from */
}
