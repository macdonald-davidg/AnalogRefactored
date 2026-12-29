/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Drawing into the pedal's frame buffer: filled boxes with round corners, rings, text. No memory use of its own; everything is drawn on a known background, so nothing is read back. */
#include "gen/font.h"
#define RGB(h) (0xff000000u | (h))
static uint32_t *fb;
static uint32_t mix(uint32_t a, uint32_t b, int t) {                                         /* t 0..256 of b */
    uint32_t o = 0xff000000u; for (int s = 0; s < 24; s += 8) { int x = (a >> s) & 255, y = (b >> s) & 255; o |= (uint32_t)(x + (((y - x) * t + 128) >> 8)) << s; } return o;
}
static void box(int x, int y, int w, int h, uint32_t c) {
    if (x < 0) { w += x; x = 0; } if (y < 0) { h += y; y = 0; } if (x + w > W) w = W - x; if (y + h > HGT) h = HGT - y;
    for (; h > 0; h--, y++) { uint32_t *p = fb + y * W + x; for (int i = 0; i < w; i++) p[i] = c; }
}
static float root(float x) {
#ifdef SIM
    return __builtin_sqrtf(x);
#else
    float r; __asm__("vsqrt.f32 %0, %1" : "=t"(r) : "t"(x)); return r;
#endif
}
static void round_box(int x, int y, int w, int h, int r, uint32_t c, uint32_t bg) {
    box(x, y + r, w, h - 2 * r, c);
    for (int j = 0; j < r; j++) {
        box(x + r, y + j, w - 2 * r, 1, c); box(x + r, y + h - 1 - j, w - 2 * r, 1, c);
        for (int i = 0; i < r; i++) {
            float dx = r - i - .5f, dy = r - j - .5f, d = r + .5f - root(dx * dx + dy * dy); uint32_t v = d >= 1 ? c : d <= 0 ? bg : mix(bg, c, (int)(d * 256));
            fb[(y + j) * W + x + i] = fb[(y + j) * W + x + w - 1 - i] = fb[(y + h - 1 - j) * W + x + i] = fb[(y + h - 1 - j) * W + x + w - 1 - i] = v;
        }
    }
}
/* sine of an angle in turns (Bhaskara), enough for a pointer */
static float sin_turn(float t) { t -= (int)t; if (t < 0) t += 1; float s = 1; if (t >= .5f) { t -= .5f; s = -1; } float q = t * (.5f - t); return s * 16 * q / (1.25f - 4 * q); }
/* a knob: ring from 7:30 over 12 to 4:30; the part from a to b (0..1) in colour c */
static void ring(int x, int y, int d, float th, float a, float b, uint32_t c, uint32_t rail, uint32_t bg) {
    float m = d * .5f, R = m - .5f, r = R - th, sa = sin_turn(-.375f + .75f * a), ca = sin_turn(-.125f + .75f * a), sb = sin_turn(-.375f + .75f * b), cb = sin_turn(-.125f + .75f * b), k = .70710678f; int big = b - a > .6667f;
    for (int j = 0; j < d; j++) {
        uint32_t *p = fb + (y + j) * W + x; float dy = m - j - .5f;                             /* up is positive */
        for (int i = 0; i < d; i++) {
            float dx = i + .5f - m, q = dx * dx + dy * dy; if (q >= (R + 1) * (R + 1) || q <= (r - 1) * (r - 1)) { p[i] = bg; continue; }
            float l = root(q), e = R + .5f - l, f = l - r + .5f; if (f < e) e = f; if (e > 1) e = 1; if (e <= 0) { p[i] = bg; continue; }
            float g = (dy + (dx < 0 ? -dx : dx)) * k + .5f; if (g < e) e = g; if (e <= 0) { p[i] = bg; continue; }                 /* open at the bottom */
            float ea = dx * ca - dy * sa + .5f, eb = dy * sb - dx * cb + .5f, in = big ? (ea > eb ? ea : eb) : (ea < eb ? ea : eb);         /* right of the start, left of the end */
            in = in < 0 ? 0 : in > 1 ? 1 : in; if (b <= a) in = 0;
            uint32_t v = in >= 1 ? c : in <= 0 ? rail : mix(rail, c, (int)(in * 256)); p[i] = e >= 1 ? v : mix(bg, v, (int)(e * 256));
        }
    }
}
static const glyph_t *glyph(const font_t *f, unsigned c) { int a = 0, b = f->n - 1; while (a <= b) { int m = (a + b) >> 1; if (f->g[m].c == c) return f->g + m; if (f->g[m].c < c) a = m + 1; else b = m - 1; } return 0; }
static unsigned utf(const char **s) {
    const unsigned char *p = (const unsigned char *)*s; unsigned c = *p++;
    if (c >= 0xe0 && (p[0] & 0xc0) == 0x80 && (p[1] & 0xc0) == 0x80) { c = (c & 15) << 12 | (p[0] & 63) << 6 | (p[1] & 63); p += 2; } else if (c >= 0xc2 && c < 0xe0 && (*p & 0xc0) == 0x80) { c = (c & 31) << 6 | (*p++ & 63); }
    else if (c == 0xa1 && *p == 0xb1) { c = '"'; p++; }                                     /* the inch mark in the cabinet table */
    *s = (const char *)p; return c;
}
static int width(const font_t *f, const char *s) { int x = 0; while (*s) { const glyph_t *g = glyph(f, utf(&s)); if (!g) g = glyph(f, '-'); if (g) x += g->adv; } return (x + 15) >> 4; }
/* text with its capitals' feet on y; no wider than max (cut with dots). Returns the end */
static int text(const font_t *f, int x, int y, const char *s, uint32_t c, uint32_t bg, int max) {
    uint32_t lut[16]; for (int i = 0; i < 16; i++) lut[i] = mix(bg, c, i * 256 / 15);
    int cut = max > 0 && width(f, s) > max, dots = cut ? width(f, "…") : 0, X = x * 16;
    while (*s) {
        const glyph_t *g = glyph(f, utf(&s)); if (!g) g = glyph(f, '-'); if (!g) continue;
        if (cut && ((X + g->adv) >> 4) - x > max - dots) { g = glyph(f, 0x2026); s = ""; if (!g) break; }
        const unsigned char *q = GBITS + g->off; int gx = ((X + 8) >> 4) + g->x, gy = y + g->y, st = (g->w + 1) >> 1;
        for (int j = 0; j < g->h; j++, q += st) {
            int yy = gy + j; if (yy < 0 || yy >= HGT) continue;
            uint32_t *p = fb + yy * W + gx; for (int i = 0; i < g->w; i++) { int v = i & 1 ? q[i >> 1] >> 4 : q[i >> 1] & 15; if (v && gx + i >= 0 && gx + i < W) p[i] = lut[v]; }
        }
        X += g->adv;
    }
    return (X + 8) >> 4;
}
static void text_mid(const font_t *f, int x, int w, int y, const char *s, uint32_t c, uint32_t bg) { int n = width(f, s); if (n > w) text(f, x, y, s, c, bg, w); else text(f, x + (w - n) / 2, y, s, c, bg, 0); }
static void text_right(const font_t *f, int x, int y, const char *s, uint32_t c, uint32_t bg) { text(f, x - width(f, s), y, s, c, bg, 0); }
