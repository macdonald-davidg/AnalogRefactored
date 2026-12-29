/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Three Heads. Our own code.
 *
 * Knobs (DSP index order): Echo 0..100 (Echo Volume), Time 20..4000 ms (Sync on: note value 0..10), Intensity 0..100, Heads 1..7
 * (1, 2, 3, 2+3, 1+2, 1+3, all: the selector's combinations), Input 0..100 (+-12 dB into the tape, output corrected), Bass, Treble 0..100,
 * Wow, Flutter, Age 0..100, C56 Bass 25..400 % and C61 Treb 25..400 % (the two capacitors that thin the repeats), Width, Sync, Trail.
 *
 * Time is the delay of the last head in use; the tape speed follows from it. The real tape runs at 12..40 cm/s; outside that range the
 * delay goes on but the tone stays that of the slowest or fastest speed.
 *
 * Tape: a recording is a line of samples with a second line holding the tape position at every block. Each head looks for the position
 * its distance behind the record head, so a change of speed bends the pitch of what is already on the tape, as in the machine. The motor
 * takes 1.89 s to slow down and 1.07 s to speed up (time constants measured on a unit: Downing and Terjesen, Univ. of Rochester, 2016).
 * C56 / Echo and Intensity pots /
 * R73 + trimmer / C61 / R35, and the Bass and Treble stage around Q8. Recording amp: clipping of Q3 and Q4, treble boost by C35, then the
 * anhysteretic curve of a tape with bias (Langevin) at 88.2 kHz. Playback: Wallace's losses over speed, then the equalised amplifier.
 * Heads in parallel, as the selector wires them: two heads give the average, not the sum.
 *
 * Ours, not taken from a unit: the amounts of Wow and Flutter and the wheel sizes, Age (worn tape and dirty heads: spacing loss, dropouts),
 * Width (first head left, last head right; the machine is mono), tape level. Left out: hiss, bias leakage, the splice, the spring reverb.
 *
 * Off: with Trail the tape plays on under the dry signal; without, the block passes the samples untouched and the tape is wiped. */
#include <stddef.h>
#include "../sdk/drive.h"
#include "tables.h"

#define FS 44100.0f
#define N 64
#define DT (N / FS)
#define TL (1u << 18)                                               /* tape, samples: 5.9 s */
#define PL (TL / N)
#define CM 67108864.0f                                              /* position units per cm */
#define LAT 3.65f                                                   /* samples: delay of the oversampling filters, taken off the heads */
#define X0 0.83f                                                    /* tape drive at 0 VU: 3 % third harmonic 6 dB above it */
#define REF (1.0f / 0.15f)                                          /* a sine of this peak reads 0 VU at Input 50 */
#define ECHO_OUT 0.767f                                             /* R86 22k into R9 || R10, against 155 mV direct */
#define SLOW __attribute__((section(".bss.sdram")))
enum { P_ECHO, P_TIME, P_INT, P_HEADS, P_INPUT, P_BASS, P_TREBLE, P_WOW, P_FLUT, P_AGE, P_C56, P_C61, P_WIDTH, P_SYNC, P_TRAIL, NK };
enum { K_INT, K_BASS, K_TREBLE, K_C56, K_C61, K_ECHO, K_IN, K_WID, NS };       /* smoothed knobs */

static SLOW float tape[TL];
static SLOW uint32_t pos[PL];
typedef struct { float t1[2], t2[2], pl[2], hp, xh, jm[2], c63, jt[3]; } chain_t;
static struct {
    chain_t m, s;                                                   /* playback side: middle, and first minus last head */
    float up[2 * HB_N + 2], dn[2 * HB_N + 2], sx, sy;               /* recording side */
    float per, r1, r2, r3, drop, feed;                              /* s/cm; noises */
    float k[NS];
    float mm[4][4], mt[4][4];                                       /* the two networks */
    float g56;
    uint32_t x, blk, fill, seed, ph1, ph2;
    struct { uint32_t j; float f; } h[3];
    int clean;
} S;
static struct { float x[N], a[N], b[N], v[2 * N]; } W;
#define NSTATE ((offsetof(__typeof__(S), per)) / 4)

__attribute__((used)) const uint32_t layout[3] = { 0, offsetof(__typeof__(S), k), sizeof(S) };
static const float note[11] = { 4.0f, 2.0f, 3.0f, 1.33333333f, 1.0f, 1.5f, 0.666666667f, 0.5f, 0.75f, 0.333333333f, 0.25f };
static const uint8_t mask[7] = { 1, 2, 4, 6, 3, 5, 7 };

/* ---------------------------------------------------------------- knobs */
static float seconds(const float *p, uint32_t beat)
{
    float t = p[P_TIME];
    if (p[P_SYNC] >= 0.5f) {
        t = (float)(beat & 0xffffu) * note[(int)clampf(t, 0.0f, 10.0f)];
        for (int i = 0; i < 6 && t > 4000.0f; i++)
            t *= 0.5f;
    }
    return clampf(t, 20.0f, 4000.0f) * 0.001f;
}

static int heads_of(const float *p) { return mask[(int)(clampf(p[P_HEADS], 1.0f, 7.0f) + 0.5f) - 1]; }
INL int last_of(int m) { return m & 4 ? 2 : m & 2 ? 1 : 0; }

static float knob(const float *p, int i)
{
    float c = clampf(p[P_INT], 0.0f, 100.0f) * 0.01f;
    switch (i) {
    case K_INT: return c;
    case K_BASS: return clampf(p[P_BASS], 0.1f, 99.9f) * 0.01f;
    case K_TREBLE: return clampf(p[P_TREBLE], 0.1f, 99.9f) * 0.01f;
    case K_C56: return clampf(p[P_C56], 25.0f, 400.0f) * 0.1e-8f;
    case K_C61: return clampf(p[P_C61], 25.0f, 400.0f) * 2.2e-11f;
    case K_ECHO: return clampf(p[P_ECHO], 0.0f, 100.0f) * 0.01f;
    case K_IN: return dsp_exp2((clampf(p[P_INPUT], 0.0f, 100.0f) - 50.0f) * 0.0398631371f);
    default: return clampf(p[P_WIDTH], 0.0f, 100.0f) * 0.01f;
    }
}

/* a: n rows of n + 4 columns; leaves the inverse times the last four columns there */
static void gauss(float a[][10], int n)
{
    for (int i = 0; i < n; i++) {
        float d = 1.0f / a[i][i];
        for (int c = i; c < n + 4; c++)
            a[i][c] *= d;
        for (int r = 0; r < n; r++) {
            float q = a[r][i];
            if (r != i)
                for (int c = i; c < n + 4; c++)
                    a[r][c] = MA(-q, a[i][c], a[r][c]);
        }
    }
}

static void blank(float a[][10], int n)
{
    for (int r = 0; r < n; r++)
        for (int c = 0; c < 10; c++)
            a[r][c] = 0.0f;
}

static void res(float a[][10], int p, int q, float g)               /* conductance between nodes p and q; q < 0: ground */
{
    a[p][p] += g;
    if (q >= 0)
        a[q][q] += g, a[p][q] -= g, a[q][p] -= g;
}

static float cap(float a[][10], int p, int q, int col, float g, float r)      /* trapezoidal capacitor (g = 2 C fs) with r in series; its history in column col */
{
    float w = 1.0f / (1.0f + g * r);
    res(a, p, q, g * w);
    a[p][col] -= w;
    if (q >= 0)
        a[q][col] += w;
    return w;
}

static void mixer(void)                                             /* in: behind Q6, node 11; out: pin 18, node 12, the capacitors' currents */
{
    float a[3][10], k = S.k[K_INT], g1 = 2.0f * FS * S.k[K_C56], g2 = 2.0f * FS * S.k[K_C61];
    blank(a, 3);
    if (S.g56 > 0.0f && S.g56 != g1)
        S.m.jm[0] *= g1 / S.g56, S.s.jm[0] *= g1 / S.g56;
    S.g56 = g1;
    res(a, 0, -1, 1.0f / 20e3f + g1);
    a[0][3] = g1;                                                   /* C56 from the source to node 0 */
    a[0][5] = 1.0f;
    res(a, 0, 1, 1.0f / (10e3f + VR12));
    res(a, 1, -1, 1.0f / (k * 20e3f + 10.0f));
    res(a, 1, 2, 1.0f / ((1.0f - k) * 20e3f + 10.0f));
    cap(a, 1, -1, 6, g2, 0.0f);
    res(a, 2, -1, 1.0f / 27e3f + 1.0f / (1e3f + R3L));
    a[2][4] = 1.0f / 27e3f;
    gauss(a, 3);
    for (int c = 0; c < 4; c++) {
        S.mm[0][c] = a[0][3 + c];
        S.mm[1][c] = a[2][3 + c];
        S.mm[2][c] = -g1 * a[0][3 + c] + (c == 0 ? g1 : 0.0f) + (c == 2 ? 1.0f : 0.0f);
        S.mm[3][c] = g2 * a[1][3 + c] + (c == 3 ? 1.0f : 0.0f);
    }
}

static void tone(void)                                              /* 0..5: pins 24, 25, 26, 28, below C68, collector of Q8 */
{
    float a[6][10], b = S.k[K_BASS], t = S.k[K_TREBLE], g = 2.0f * FS * 39e-9f, h = 2.0f * FS * 3.9e-9f, gm = 1.9e-3f / 0.02585f;
    blank(a, 6);
    res(a, 0, -1, 1e-4f), a[0][6] = 1e-4f;
    res(a, 0, 1, 1e-5f / (1.0f - b)), res(a, 1, 2, 1e-5f / b);
    res(a, 2, 5, 1e-4f), res(a, 1, 4, 1e-4f);
    res(a, 3, -1, 1e-5f / (1.0f - t)), a[3][6] = 1e-5f / (1.0f - t);
    res(a, 3, 5, 1e-5f / t);
    res(a, 4, -1, 1.0f / 27e3f + 1.0f / 68e3f + gm / 300.0f);
    res(a, 5, -1, 1.0f / 3.9e3f + 1.0f / 31.6e3f);
    a[5][4] += gm;
    cap(a, 0, 1, 7, g, 0.0f), cap(a, 1, 2, 8, g, 0.0f);
    float w = cap(a, 4, 3, 9, h, 4.7e3f);
    gauss(a, 6);
    for (int c = 0; c < 4; c++) {
        S.mt[0][c] = -a[5][6 + c];                                  /* the inversion is dropped: echoes come out upright */
        S.mt[1][c] = g * (a[0][6 + c] - a[1][6 + c]) + (c == 1 ? 1.0f : 0.0f);
        S.mt[2][c] = g * (a[1][6 + c] - a[2][6 + c]) + (c == 2 ? 1.0f : 0.0f);
        S.mt[3][c] = w * (h * (a[4][6 + c] - a[3][6 + c]) + (c == 3 ? 1.0f : 0.0f));
    }
}

/* ---------------------------------------------------------------- tape transport */
static void wipe(const float *p, uint32_t beat)
{
    float *z = (float *)(void *)&S;
    for (uint32_t i = 0; i < NSTATE; i++) {
        z[i] = 0.0f;
        __asm__ volatile("" : : "r"(z) : "memory");                 /* no memset call */
    }
    S.r1 = S.r2 = S.r3 = 0.0f;
    S.drop = 1.0f;
    S.per = seconds(p, beat) / heads[last_of(heads_of(p))];
    S.x = S.blk = S.fill = 0;
    uint32_t adv = (uint32_t)(DT * CM / S.per);
    for (uint32_t i = 0; i < PL; i++)                               /* as if the tape had been running all along */
        pos[(0u - i) & (PL - 1)] = 0u - i * adv;
    for (int h = 0; h < 3; h++) {
        uint32_t n = (uint32_t)(heads[h] * CM) / adv + 1;
        S.h[h].j = 0u - n;
        S.h[h].f = ((float)(int32_t)(n * adv - (uint32_t)(heads[h] * CM))) / (float)adv;
    }
    S.clean = 1;
}

static float rnd(void)
{
    S.seed = S.seed * 1664525u + 1013904223u;
    return (float)(int32_t)S.seed * 4.6566e-10f;
}

INL float wave(uint32_t ph)                                         /* sine from two parabolas */
{
    float x = (float)(int32_t)ph * 4.6566e-10f;
    return 4.0f * x * (1.0f - (x < 0.0f ? -x : x));
}

/* moves the tape by one block; -> clamped speed that sets the tone and the wheels */
static float run(const float *p, uint32_t beat, int last)
{
    float want = seconds(p, beat) / heads[last];
    if (!(S.per > 1e-4f && S.per < 10.0f))
        S.per = want;
    S.per += (want - S.per) * (want > S.per ? DT / 1.89f : DT / 1.07f);
    float v = 1.0f / S.per, vt = clampf(v, 12.0f, 40.0f), wow = clampf(p[P_WOW], 0.0f, 100.0f) * 0.01f, fl = clampf(p[P_FLUT], 0.0f, 100.0f) * 0.01f;
    S.r1 += 0.0091f * (rnd() - S.r1);                               /* drift, below 1 Hz */
    S.r2 += 0.36f * (rnd() - S.r2);                                 /* scrape */
    S.ph1 += (uint32_t)(vt * (DT / 7.85f * 4294967296.0f));         /* pinch roller, 25 mm */
    S.ph2 += (uint32_t)(vt * (DT / 1.57f * 4294967296.0f));         /* capstan, 5 mm */
    float w = wow * (0.10f * S.r1 + 0.003f * wave(S.ph1)) + fl * (0.0025f * wave(S.ph2) + 0.0037f * S.r2);
    S.x += (uint32_t)(v * (1.0f + clampf(w, -0.03f, 0.03f)) * (DT * CM));
    S.blk++;
    pos[S.blk & (PL - 1)] = S.x;
    return vt;
}

/* output of one head for this block, added to o; pos[] must already hold the block's end */
static void head(int h, float *restrict o, float g, int play)
{
    uint32_t goal = S.x - (uint32_t)(heads[h] * CM), j0 = S.h[h].j, j = j0;
    float f0 = S.h[h].f;
    for (int i = 0; i < (int)PL && (int32_t)(goal - pos[(j + 1) & (PL - 1)]) >= 0 && j + 1 != S.blk; i++)
        j++;
    uint32_t p0 = pos[j & (PL - 1)];
    float f = clampf((float)(int32_t)(goal - p0) / (float)(pos[(j + 1) & (PL - 1)] - p0), 0.0f, 1.0f);
    S.h[h].j = j;
    S.h[h].f = f;
    if (!play)
        return;
    float at = f0 * N + LAT, step = (float)(int32_t)(j - j0) + (f - f0);
    uint32_t base = j0 * N - 1, now = (S.blk - 1) * N;
    int whole = now - base <= S.fill;                               /* nothing older than the tape is asked for */
    for (int i = 0; i < N; i++) {
        float u = MA(step, (float)i, at);
        int n = (int)u;
        float t = u - (float)n, a, b, c, d;
        uint32_t k = base + (uint32_t)n;
        a = tape[k & (TL - 1)], b = tape[(k + 1) & (TL - 1)], c = tape[(k + 2) & (TL - 1)], d = tape[(k + 3) & (TL - 1)];
        if (!whole) {
            uint32_t age = now - k;
            if (age > S.fill)
                a = 0.0f;
            if (age - 1 > S.fill)
                b = 0.0f;
            if (age - 2 > S.fill)
                c = 0.0f;
            if (age - 3 > S.fill)
                d = 0.0f;
        }
        float e = b - c, q = d - a + 3.0f * e;                      /* Lagrange, four points */
        float c3 = q * (1.0f / 6.0f), c2 = 0.5f * (a + c) - b, c1 = c - b - c2 - c3;
        o[i] = MA(g, MA(MA(MA(c3, t, c2), t, c1), t, b), o[i]);
    }
}

/* ---------------------------------------------------------------- electronics */
static void biq(const float *restrict c, float *restrict z, float *restrict x)
{
    const float b0 = c[0], b1 = c[1], b2 = c[2], a1 = c[3], a2 = c[4];
    float z1 = z[0], z2 = z[1];
    for (int i = 0; i < N; i++) {
        float u = x[i], y = MA(b0, u, z1);
        z1 = MA(b1, u, MA(-a1, y, z2));
        z2 = MA(b2, u, -a2 * y);
        x[i] = y;
    }
    z[0] = z1, z[1] = z2;
}

static void row(const float t[][5], float at, float *restrict c)
{
    int i = (int)at;
    i = i > 15 ? 15 : i;
    at -= (float)i;
    for (int k = 0; k < 5; k++)
        c[k] = MA(at, t[i + 1][k] - t[i][k], t[i][k]);
}

/* x: tape at the heads -> signal behind the tone stage; rec (or 0): node 11 in, node 12 out */
static void playback(chain_t *restrict c, float *restrict x, float *restrict rec, const float *restrict l1, const float *restrict l2, float echo, float decho)
{
    biq(l1, c->t1, x);
    biq(l2, c->t2, x);
    biq(play, c->pl, x);
    float xh = c->xh, hp = c->hp, j0 = c->jm[0], j1 = c->jm[1], lp = c->c63, t0 = c->jt[0], t1 = c->jt[1], t2 = c->jt[2];
    float r = 1e3f + 20e3f * echo * (1.0f - echo), pole = 1.0f - dsp_exp2(-1.44269504f / (FS * 4.7e-9f * r)), load = 31e3f / (31e3f + r);
    const float (*m)[4] = S.mm, (*q)[4] = S.mt;
    for (int i = 0; i < N; i++) {
        float u = x[i];
        hp = MA(-PL_A, hp, MA(PL_B, xh, u));
        xh = u;
        float v = PLAY_G * hp, d = rec ? rec[i] : 0.0f;
        float v18 = MA(m[0][0], v, MA(m[0][1], d, MA(m[0][2], j0, m[0][3] * j1)));
        float v12 = MA(m[1][0], v, MA(m[1][1], d, MA(m[1][2], j0, m[1][3] * j1)));
        float i0 = MA(m[2][0], v, MA(m[2][1], d, MA(m[2][2], j0, m[2][3] * j1)));
        float i1 = MA(m[3][0], v, MA(m[3][1], d, MA(m[3][2], j0, m[3][3] * j1)));
        j0 -= 2.0f * i0;
        j1 -= 2.0f * i1;
        if (rec)
            rec[i] = v12;
        lp = MA(pole, v18 * echo * load - lp, lp);
        echo += decho;
        float o = MA(q[0][0], lp, MA(q[0][1], t0, MA(q[0][2], t1, q[0][3] * t2)));
        float e0 = MA(q[1][0], lp, MA(q[1][1], t0, MA(q[1][2], t1, q[1][3] * t2)));
        float e1 = MA(q[2][0], lp, MA(q[2][1], t0, MA(q[2][2], t1, q[2][3] * t2)));
        float e2 = MA(q[3][0], lp, MA(q[3][1], t0, MA(q[3][2], t1, q[3][3] * t2)));
        t0 -= 2.0f * e0;
        t1 -= 2.0f * e1;
        t2 -= 2.0f * e2;
        x[i] = o;
    }
    c->xh = xh, c->hp = hp, c->jm[0] = j0, c->jm[1] = j1, c->c63 = lp, c->jt[0] = t0, c->jt[1] = t1, c->jt[2] = t2;
}

static void record(const float *restrict x, float drop)             /* node 12 -> tape */
{
    float *restrict v = W.v, sx = S.sx, sy = S.sy, g = S.drop, dg = (drop - g) * (1.0f / N);
    for (int i = 0; i < N; i++)
        v[i] = x[i] * REC_G;
    up2(S.up, hb, HB_N, v, N);
    for (int i = 0; i < 2 * N; i++) {
        float u = clampf(v[i], -4.56f, 5.85f);                      /* Q3: 6 V down, 7.7 V up */
        sy = MA(SH_B0, u, MA(SH_B1, sx, -SH_A1 * sy));              /* Q4 with C35 */
        sx = u;
        float y = clampf(sy, -6.5f, 7.7f) * X0, w = y * y;
        v[i] = y * (1.0f / X0) * MA(MA(LG_B2, w, LG_B1), w, 1.0f) / MA(MA(MA(LG_A3, w, LG_A2), w, LG_A1), w, 1.0f);
    }
    down2(S.dn, hb, HB_N, v, N);
    uint32_t at = ((S.blk - 1) * N) & (TL - 1);
    for (int i = 0; i < N; i++) {
        tape[at + i] = v[i] * g;
        g += dg;
    }
    S.drop = drop;
    S.sx = sx, S.sy = sy;
    S.fill = S.fill < TL - N ? S.fill + N : TL;
}

static int sane(const float *x, uint32_t n, float lim)
{
    int ok = 1;
    for (uint32_t i = 0; i < n; i++)
        ok &= x[i] < lim && x[i] > -lim;
    return ok;
}

void ctl(const float *params, const uint32_t *word)
{
    S.seed = 1;
    S.ph1 = S.ph2 = 0;
    S.g56 = 0.0f;
    S.feed = 0.0f;
    wipe(params, word ? *word : 500u);
    for (int i = 0; i < NS; i++)
        S.k[i] = knob(params, i);
    mixer();
    tone();
}

void proc(float *restrict buf, uint16_t n, const float *restrict params, const float *key, const uint8_t *restrict enable, const uint32_t *beat)
{
    (void)key;
    int on = *enable != 0, trail = params[P_TRAIL] >= 0.5f;
    if (n != N)
        return;
    if (!on && !trail) {
        if (!S.clean)
            wipe(params, *beat);
        S.feed = 0.0f;
        return;
    }
    S.clean = 0;
    if (!sane((const float *)(const void *)&S, NSTATE, 1e5f) || !sane(&S.per, 6, 1e5f)) {
        wipe(params, *beat);                                        /* something not finite got in: start over */
        S.feed = 0.0f;
        S.clean = 0;
    }
    float was[NS];
    int moved = 0;
    for (int i = 0; i < NS; i++) {                                  /* knobs glide, about 7 ms */
        float a = S.k[i], b = knob(params, i), d = b - a, e = 1e-3f * b;
        was[i] = a;
        if (d != 0.0f) {
            int near = d < e && d > -e;
            S.k[i] = near || !(a > -1.0f && a < 100.0f) ? b : MA(0.2f, d, a);
            moved |= 1 << i;
        }
    }
    if (moved & (1 << K_INT | 1 << K_C56 | 1 << K_C61))
        mixer();
    if (moved & (1 << K_BASS | 1 << K_TREBLE))
        tone();

    int m = heads_of(params), last = last_of(m), first = m & 1 ? 0 : m & 2 ? 1 : 2, count = (m & 1) + (m >> 1 & 1) + (m >> 2);
    float vt = run(params, *beat, last), share = count == 1 ? 1.0f : count == 2 ? 0.5f : 0.33333333f, age = clampf(params[P_AGE], 0.0f, 100.0f) * 0.01f;
    float l1[5], l2[5], gi = was[K_IN], dgi = (S.k[K_IN] - gi) * (1.0f / N), feed = S.feed, dfeed = ((on ? 1.0f : 0.0f) - feed) * (0.25f / N);
    row(t1, clampf((1.0f / vt - 1.0f / 40.0f) * (16.0f / (1.0f / 12.0f - 1.0f / 40.0f)), 0.0f, 16.0f), l1);
    row(t2, clampf(6e-4f * age / vt * (16.0f / 5e-5f), 0.0f, 16.0f), l2);
    S.r3 += 0.045f * (rnd() - S.r3);
    float drop = 1.0f - clampf(6.0f * age * (S.r3 - 0.14f), 0.0f, 0.8f);

    float *restrict x = W.x, *restrict a = W.a, *restrict b = W.b;
    for (int i = 0; i < N; i++) {
        x[i] = clampf(0.5f * (buf[2 * i] + buf[2 * i + 1]), -8.0f, 8.0f) * feed * gi * REF;
        a[i] = b[i] = 0.0f;
        feed += dfeed;
        gi += dgi;
    }
    S.feed = feed;
    float wid = was[K_WID], dwid = (S.k[K_WID] - wid) * (1.0f / N);
    int side = count > 1 && (wid > 0.0f || S.k[K_WID] > 0.0f);
    for (int h = 0; h < 3; h++) {
        int play_ = m >> h & 1;
        if (side && play_ && h != first && h != last)
            head(h, a, share, 1);
        else if (side && play_) {                                   /* once for the middle, once for the side */
            __typeof__(S.h[0]) keep = S.h[h];
            head(h, b, h == first ? share : -share, 1);
            S.h[h] = keep;
            head(h, a, share, 1);
        } else
            head(h, a, share, play_);
    }
    if (!(sane(a, N, 1e3f) && sane(b, N, 1e3f)))                    /* the same for what is on the tape */
        for (int i = 0; i < N; i++)
            a[i] = b[i] = 0.0f;
    float e0 = was[K_ECHO], de = (S.k[K_ECHO] - e0) * (1.0f / N);
    playback(&S.m, a, x, l1, l2, e0, de);
    if (side)
        playback(&S.s, b, 0, l1, l2, e0, de);
    record(x, drop);

    gi = 1.0f / was[K_IN], dgi = (1.0f / S.k[K_IN] - gi) * (1.0f / N);
    for (int i = 0; i < N; i++) {
        float o = a[i] * gi * (ECHO_OUT / REF), s = b[i] * gi * (ECHO_OUT / REF) * wid;
        if (!side)
            s = 0.0f;
        buf[2 * i] += o + s;
        buf[2 * i + 1] += o - s;
        gi += dgi;
        wid += dwid;
    }
}
