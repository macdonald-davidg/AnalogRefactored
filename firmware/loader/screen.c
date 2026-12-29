/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The recovery screen: letters, a few lines of text, a bar. Words and letters come from screen.txt by way of picture.py. */
#include "loader.h"
#include "gen/screen.h"
enum { PAPER = 0x0d1012, GROOVE = 0x3a4448, BAR = 0xffa62b, LEFT = 20, BAR_Y = 150, BAR_H = 12, BAR_W = 440 };
static struct { int said, bar; } sc;

/* Fills a box.
 * needs:   0 <= x, y, w, h; x + w <= W, y + h <= HGT.
 * gives:   every point in it has the color.
 * touches: the frame.
 * fails:   never. */
static void box(int x, int y, int w, int h, uint32_t color) { for (int j = y; j < y + h; j++) for (int i = x; i < x + w; i++) ((volatile uint32_t *)(uintptr_t)FRAME)[j * W + i] = color; }

/* Writes one of the lines at its place.
 * needs:   0 <= t < TEXTS; every letter of the line in its table and within the screen (picture.py sees to both).
 * gives:   the line drawn on PAPER.
 * touches: the frame.
 * fails:   a letter that is not in the table is left out. */
static void write(int t) {
    int x = LEFT * 4; for (const char *s = TEXT[t].s; *s; s++) {
        const letter_t *l = TEXT[t].of; int i = 0; while (i < TEXT[t].n && l->c != *s) i++, l++; if (i == TEXT[t].n) continue;
        for (int j = 0; j < l->w * l->h; j++) { uint32_t k = LETTERS[l->at + (j >> 2)] >> 2 * (j & 3) & 3, c = 0; if (!k) continue; for (int b = 0; b < 24; b += 8) c |= ((PAPER >> b & 255) * (3 - k) + (TEXT[t].ink >> b & 255) * k + 1) / 3 << b; ((volatile uint32_t *)(uintptr_t)FRAME)[(TEXT[t].y + l->y + j / l->w) * W + x / 4 + l->x + j % l->w] = c; }
        x += l->step; }
}

/* The whole screen anew, saying "ready".
 * needs:   the SDRAM (the chip's ROM has set it up).
 * gives:   all fixed lines and T_ready drawn; no bar.
 * touches: the frame.
 * fails:   never. */
void screen_start(void) { box(0, 0, W, HGT, PAPER); write(T_title); write(T_sub); write(T_ready); write(T_warn1); write(T_warn2); write(T_leave); sc.said = T_ready; sc.bar = -1; }

/* What goes on now.
 * needs:   screen_start(); text one of T_ready, T_busy, T_done, T_again; percent 0..100, or -1 for no bar.
 * gives:   the line and the bar show it. Nothing is drawn when nothing changed, so it may be called for every block.
 * touches: the frame, rows 114 to 161.
 * fails:   a percent above 100 counts as 100. */
void screen_say(int text, int percent) {
    if (text != sc.said) { box(0, 114, W, 32, PAPER); write(text); sc.said = text; } int n = percent < 0 ? -1 : percent > 100 ? BAR_W : percent * BAR_W / 100; if (n == sc.bar) return;
    if (n < 0) box(LEFT, BAR_Y, BAR_W, BAR_H, PAPER); else { if (sc.bar < 0 || n < sc.bar) box(LEFT, BAR_Y, BAR_W, BAR_H, GROOVE); box(LEFT, BAR_Y, n, BAR_H, BAR); } sc.bar = n;
}

/* Why the updater runs, one line under the title.
 * needs:   screen_start().
 * gives:   the line for W_empty, W_damaged and W_tries; for all else nothing: who held the keys or asked for it knows.
 * touches: the frame, rows 86 to 113.
 * fails:   an unknown reason writes nothing. */
void screen_why(uint32_t why) { static const uint8_t LINE[WHYS] = { 0, 0, 0, T_empty, T_damaged, T_tries }; if (why < WHYS && LINE[why]) { box(0, 86, W, 28, PAPER); write(LINE[why]); } }
