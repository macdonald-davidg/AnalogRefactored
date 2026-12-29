/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The pedal's screens, our own: home, stage view, effect edit, effect list, patch page, moving blocks, saving, banks, tuner, overload.
 * Runs in place of the firmware's screens 1, 2, 3, 6, 9, 0x10 and 0x11 inside its screen manager; the other screens (settings, drums, looper, MIDI) stay the firmware's.
 * Every frame each part of the picture says what it shows as a number (cell()); only parts whose number changed are drawn, into the frame buffer that is not on show. */
#include "fw.h"
#include "gfx.h"
#include "gen/tables.h"
/* colour schemes: the pedal's own (gold on black), and two after the bodies of its sisters: GP-200R red, silver and black, GP-200X blue with red knobs; then four of our own: Forest, Neon, Copper, Ice. Every writing on every ground at least 4.5 to 1. The names stand in more.c, the same colours in ../editor/style.css. Colours that mean something (lamps, warnings, in tune) are the same in all */
static const uint32_t PAL[7][10] = {
    { RGB(0x0d1012), RGB(0x1b2124), RGB(0x3a4448), RGB(0xf4f1e8), RGB(0xaeb6b8), RGB(0x14100a), RGB(0xffa62b), RGB(0x79c7ff), RGB(0x06141f), RGB(0xa04c00) },
    { RGB(0x0c0a0a), RGB(0x2b1517), RGB(0x6a6e74), RGB(0xf0f1f3), RGB(0xb9bcc1), RGB(0x140a0a), RGB(0xff4d49), RGB(0xcdd2d8), RGB(0x120c0c), RGB(0xb0101c) },
    { RGB(0x080d18), RGB(0x17264a), RGB(0x3c5385), RGB(0xf1f4fb), RGB(0xa9b9d9), RGB(0x080d18), RGB(0xff5359), RGB(0x78a9ff), RGB(0x060d1c), RGB(0xb01226) },
    { RGB(0x0a110e), RGB(0x17261f), RGB(0x3f5a4c), RGB(0xf2f5ea), RGB(0xabbdb0), RGB(0x0a120c), RGB(0xc8e06a), RGB(0x74d3bd), RGB(0x05140f), RGB(0x4b6500) },
    { RGB(0x0f0b18), RGB(0x251b3d), RGB(0x56478a), RGB(0xf6f1fc), RGB(0xb9aed4), RGB(0x130a1c), RGB(0xff78cf), RGB(0x86d6ff), RGB(0x0a0f22), RGB(0xa3146f) },
    { RGB(0x130e0b), RGB(0x2d2019), RGB(0x6b5444), RGB(0xf8ecdb), RGB(0xc6b39c), RGB(0x1a0e07), RGB(0xf0915c), RGB(0x9fd3bd), RGB(0x06140f), RGB(0x9a3b0f) },
    { RGB(0x0a1013), RGB(0x17242b), RGB(0x43596a), RGB(0xf1f7fa), RGB(0xa8bac6), RGB(0x06141a), RGB(0x5cdfe8), RGB(0xbcaeff), RGB(0x0d0a1e), RGB(0x00626e) } };
static int pal_;
#define BG PAL[pal_][0]                                                                      /* behind all */
#define CARD PAL[pal_][1]
#define RAIL PAL[pal_][2]
#define INK PAL[pal_][3]
#define DIM PAL[pal_][4]
#define DARK PAL[pal_][5]                                                                    /* writing on INK and ORANGE */
#define ORANGE PAL[pal_][6]                                                                  /* the main colour */
#define BLUE PAL[pal_][7]                                                                    /* the second one */
#define NAVY PAL[pal_][8]                                                                    /* writing on BLUE and on the lamps' colours */
#define DEEP PAL[pal_][9]                                                                    /* the main colour on INK */
/* the lamps' eight colours as the display shows them: lit, and dimmed for what is off */
static const uint32_t TINT[9] = { RGB(0x79c7ff), RGB(0xff5a4d), RGB(0x4fd65c), RGB(0xffd23c), RGB(0x5b8cff), RGB(0xe66cf0), RGB(0x5fe3f5), RGB(0xf2f2ee), RGB(0xffb81c) }, SHADE[9] = { RGB(0x4c7c9e), RGB(0xa8443c), RGB(0x3a8a43), RGB(0xa38a30), RGB(0x4663a8), RGB(0x92499a), RGB(0x42909b), RGB(0x9a9a96), RGB(0xa67a1c) };
#define HUE(s) ((s) == AMP || (s) == CAB ? 8 : (s) >= 0 && (s) < 11 ? LAMP_BLOCK[s] : 0)          /* amplifier and cabinet have no footswitch of their own, so a colour no lamp has */
#define GREEN RGB(0x7ee08a)
#define RED RGB(0xff6b5e)
enum { KEY = 2, ENC = 3, ADC = 4, MIDI = 0x10, PRESS = 1, CLICK = 3, HOLD = 4, REPEAT = 5, RELEASE = 6, BACK = 10, SAVE = 13, PARA = 14, FOOT = 0x10, CAB = 5, AMP = 3 };
static const char *const SLOTS[] = { "PRE", "WAH", "DST", "AMP", "NR", "CAB", "EQ", "MOD", "DLY", "RVB", "VOL" };

/* ---- small text tools ---- */
static char *cpy(char *d, const char *s) { while ((*d = *s++)) d++; return d; }
static char *num(char *d, int v) { char t[12]; int n = 0; if (v < 0) { *d++ = '-'; v = -v; } do t[n++] = (char)('0' + v % 10); while (v /= 10); while (n) *d++ = t[--n]; *d = 0; return d; }
static int len(const char *s) { int n = 0; while (s[n]) n++; return n; }
static uint32_t hash(uint32_t h, const char *s) { while (*s) h = (h ^ (uint8_t)*s++) * 16777619u; return (h ^ 255) * 16777619u; }
static uint32_t hnum(uint32_t h, int v) { return (h ^ (uint32_t)v) * 16777619u ^ (h >> 15); }
static const char *plain(const char *n) { static const char o[] = "Open "; for (int i = 0; i < 5; i++) if (n[i] != o[i]) return n; return n + 5; }             /* every effect of ours is called Open something */
static char *label(char *d, int p) { int b = p / 4 + 1; *d++ = (char)('0' + b / 10); *d++ = (char)('0' + b % 10); *d++ = '-'; *d++ = (char)('A' + p % 4); *d = 0; return d; }
static int clamp(int v, int a, int b) { return v < a ? a : v > b ? b : v; }
static int iabs(int v) { return v < 0 ? -v : v; }
static int wrap(int v, int n) { v %= n; return v < 0 ? v + n : v; }

/* ---- what is on show ---- */
static uint32_t H[2][64]; static int drawing, dirty, back, shown;                            /* shown: the frame buffer on the display */
static int cell(int id, uint32_t h) { if (!h) h = 1;                                       /* 0: not drawn yet */ if (!drawing) { dirty |= H[!back][id] != h; return 0; } if (H[back][id] == h) return 0; H[back][id] = h; return 1; }
static void page(int what) { if (cell(0, 0x9e3779b1u * (uint32_t)(what + 1 + 1000 * pal_))) { box(0, 0, W, HGT, BG); for (int i = 1; i < 64; i++) H[back][i] = 0; } }
static void frame(void (*draw)(void)) {
    pal_ = scheme_get(); back = !shown; dirty = drawing = 0; draw(); if (!dirty) return;
    fb = FBUF(back); drawing = 1; draw(); drawing = 0; lcd_show(fb); shown = back;
}

/* ---- the message at the top: a knob outside this screen was turned ---- */
static char tt[24], tv[24]; static uint32_t tend; static int ton;
static void toast(const char *a, const char *b) { cpy(tt, a); cpy(tv, b); tend = millis() + 1800; ton = 1; }

/* ---- the effects ---- */
static const about_t *about(int slot, int v) {
    uint32_t id = slot == CAB ? 0x01000184u : fx_id(slot, v); int a = 0, b = N_ABOUT - 1;
    while (a <= b) { int m = (a + b) >> 1; if (ABOUT[m].id == id) return ABOUT + m; if (ABOUT[m].id < id) a = m + 1; else b = m - 1; } return 0;
}
static void fx_title(int slot, int v, char *to) { const about_t *a = slot == CAB ? 0 : about(slot, v); if (a && a->full) { cpy(to, plain(a->full)); return; } char n[24]; n[0] = 0; fx_name(slot, v, n, 20); n[20] = 0; cpy(to, plain(n)); }
#define NAM 0x0100018eu                                                                      /* Captures: its first knob is the capture, shown by name */
static int is_nam(int slot);
static int cost_now(int s) {                                                                 /* per cent of the processor of what is in a block; a NAM A2 capture takes more than one of ours */
    const about_t *a = about(s, fx_now(s)); if (!a) return 0; if (is_nam(s)) { int i = (int)(knob_get(s, 0) + .5f); if (i >= 1 && i <= 10 && *cap_data(i - 1) == 0x3132414fu) return 35; } return a->cpu;
}
static void capture_name(int i, char *to) {                                                  /* 1 to 10: the user's places in the flash; then those in the image, behind the effect library (effects/fx/capture.h) */
    static char nm[24]; static int of = -1; static uint32_t until; uint32_t t = millis();
    if (of != i || (int32_t)(t - until) >= 0) {
        of = i; until = t + 1000; char *p = cpy(num(nm, i), " "); uint32_t n = *(const uint32_t *)(const void *)(LIBRARY + 12); const uint32_t *q = (const uint32_t *)(const void *)(LIBRARY + n - 12);
        if (i <= 10) { const uint32_t *d = cap_data(i - 1); char b[17] = { 0 }; if (cap_name(i - 1, b, 16) || !b[0]) cpy(p, "Empty place"); else if (*d != 0x3150434fu && *d != 0x3132414fu) cpy(p, "Not converted"); else cpy(p, b); }
        else if (n > 0x1000 && n <= 0x200000 && !(n & 3) && q[0] == 0x4b50434fu && (uint32_t)(i - 11) < q[1] && (q[2] < n || (q[2] >= 0x80000000u && q[2] < 0x803c0000u))) cpy(nm, (q[2] < n ? (const char *)LIBRARY + q[2] : (const char *)(uintptr_t)q[2]) + 2508 * (i - 11) + 16);
        else cpy(p, "Missing");
    }
    cpy(to, nm);
}
static int is_nam(int slot) { return slot == AMP && fx_id(slot, fx_now(slot)) == NAM; }
static void value(int slot, int k, char *to) {                                               /* a knob's position in words where it has any */
    const about_t *a = about(slot, fx_now(slot)); float v = knob_get(slot, k); int i = (int)(v + (v < 0 ? -.5f : .5f));
    if (a) {
        for (int e = a->first; e < a->first + a->nenum; e++) if (ENUMS[e].knob == k) { int j = clamp(i - ENUMS[e].lo, 0, ENUMS[e].n - 1); cpy(to, LISTS[ENUMS[e].list][j]); return; }
        if (a->part >> k & 1 && v < 1e-6f) { cpy(to, "As built"); return; }
        if (slot == CAB && k == 2) { if (i < 1) cpy(to, "None"); else fx_title(CAB, i - 1, to); return; }
    }
    if (k == 0 && is_nam(slot)) { capture_name(i, to); return; }
    knob_text(slot, k, to, 15); to[15] = 0;
}
static int in_words(int slot, int k) { const about_t *a = about(slot, fx_now(slot)); if (!a) return 0; for (int e = a->first; e < a->first + a->nenum; e++) if (ENUMS[e].knob == k) return 1; return (a->part >> k & 1) || (slot == CAB && k == 2) || (k == 0 && is_nam(slot)); }
static const char *now_title(int slot, char *to) {                                           /* what a block holds, by the name that tells most; the answer is the smaller word beside it. An amplifier: its voice or capture, beside it the effect it belongs to */
    int v = fx_now(slot); const about_t *a = about(slot, v); if (slot == AMP && a && (is_nam(AMP) || in_words(AMP, 0))) { value(AMP, 0, to); return a->full ? plain(a->full) : ""; } fx_title(slot, v, to); return slot == CAB ? "Speaker cabinet" : a ? a->model : "";
}
static float cpu_avg;                                                                       /* slow average of the audio load in percent */
static void cpu_step(void) { float n = cpu_now(); if (!(n >= 0 && n < 1000)) return; cpu_avg += (n - cpu_avg) * (n > cpu_avg + 20 || cpu_avg < 1 ? 1.f : .08f); }
static int cpu(void) { static int s; float d = cpu_avg - s; if (d > .7f || d < -.7f) s = (int)(cpu_avg + .5f); return s; }            /* does not flicker between two numbers */

/* one of three values on a screen */
typedef struct { char name[24], val[24]; float a, b; uint8_t kind, own; } item_t;                  /* kind 0 none, 1 ring from a to b, 2 words; own: 1 more than the scene whose value this is, 0 the same in all */
static void item_knob(item_t *t, int slot, int k) {
    t->kind = t->own = 0; t->name[0] = t->val[0] = 0; if (k < 0 || k >= knob_count(slot)) return; if (scene_knob(slot, k)) t->own = (uint8_t)(scene_now() + 1);
    knob_name(slot, k, t->name, 20); t->name[20] = 0; if (t->name[0] == 'U' && t->name[1] == 'n' && t->name[2] == 'u' && t->name[3] == 's') { t->name[0] = 0; return; }        /* Thru's "Unused" */
    value(slot, k, t->val); t->kind = in_words(slot, k) ? 2 : 1; float lo = knob_min(slot, k), hi = knob_max(slot, k), v = hi > lo ? (knob_get(slot, k) - lo) / (hi - lo) : 0, z = lo < 0 && hi > 0 ? -lo / (hi - lo) : 0; t->a = v < z ? v : z; t->b = v < z ? z : v;
}
static uint32_t item_hash(const item_t *t, uint32_t h) { return hnum(hnum(hash(hash(h, t->name), t->val), t->kind + 256 * t->own), (int)(t->a * 500) * 1000 + (int)(t->b * 500)); }

/* ---- shared by all: the event table ---- */
static bind_t binds[128]; static int nbinds; static uint32_t pressed;                        /* keys pressed since the screen came up */
static int amp_event(const ev_t *e, int *slot, int *k);
static handler_t screen_event; static int all_adc;                                           /* all_adc: this screen also wants the volume knob and the pedals */
static int tuner_event(uint8_t *ctx, const ev_t *e), loop_event(uint8_t *ctx, const ev_t *e), midi_event(uint8_t *ctx, const ev_t *e);
static int closes(const ev_t *e) {                                                           /* a switch at the EXP 2 jack that opens a screen closes it again */
    int n = e->idx - 0x18; if (e->type != KEY || e->act != PRESS || (unsigned)n > 1 || jack_mode(1) <= n) return 0;
    int f = exp2_foot_function(2 * n); return (f == 7 && screen_event == tuner_event) || (f == 5 && screen_event == loop_event) || (f == 0x15 && screen_event == midi_event);
}
static int on_event(uint8_t *ctx, const ev_t *e) {
    if (closes(e)) { screen_go(SC_HOME, 0); return 0; }
    if (e->type == ADC && !all_adc && (e->idx == 0 || e->idx > 6)) return 1; int fresh = 1; if (e->type == KEY && e->idx < 32) { if (e->act == PRESS) pressed |= 1u << e->idx; else fresh = pressed >> e->idx & 1; }
    if (!fresh && e->act == CLICK && e->idx >= FOOT) return screen_event == 0 ? 1 : screen_event(ctx, &(ev_t){ KEY, e->idx, 0, 0 });       /* the release of the press that opened this screen */
    int r = screen_event ? screen_event(ctx, e) : 1; if (r && e->type == ADC && e->idx >= 1 && e->idx <= 6) { int s, k; amp_event(e, &s, &k); return 0; }       /* not the firmware's: it would open its own message window */
    return r;
}
static void bind(int type, int idx, int act) { binds[nbinds].key = (uint32_t)type | (uint32_t)idx << 8 | (uint32_t)act << 16; binds[nbinds++].fn = on_event; }
static void bind_all(void) {
    static const uint8_t acts[] = { PRESS, CLICK, HOLD, REPEAT }, combo[] = { 0x90, 0x94, 0x95, 0x96 }, cc[] = { 22, 23, 26, 27 }; nbinds = 0;
    for (int i = 0; i < 4; i++) { bind(ENC, i, 0); bind(MIDI, 0xb0, cc[i]); for (int k = 0; k < 15; k++) bind(KEY, k, acts[i]); for (int k = 0; k < 8; k++) bind(KEY, FOOT + k, acts[i]); bind(KEY, combo[i], PRESS); bind(KEY, combo[i], CLICK); }
    for (int i = 0; i < 9; i++) bind(ADC, i, 0);
    bind(KEY, 0x8a, HOLD); bind(KEY, 0x17, RELEASE);
    bind(KEY, 0x18, PRESS); bind(KEY, 0x19, PRESS);
}
static void enter(handler_t h, int hz) {
    screen_event = h; all_adc = 0; pressed = 0; for (int i = 0; i < 64; i++) H[0][i] = H[1][i] = 0;
    screen_binds(binds, nbinds); screen_rate(hz);
}
static int leave(void) {
    return 0;
}
static int amp_event(const ev_t *e, int *slot, int *k) {                                     /* the six amplifier knobs */
    int p = amp_knob(AMP, e->idx - 1); if (p < 0) return 0;
    knob_part((float)e->val / 255.0f, AMP, p); char n[24], v[24]; knob_name(AMP, p, n, 20); n[20] = 0; value(AMP, p, v); toast(n, v); *slot = AMP; *k = p; return 1;
}
static void turn_quick(int n, int v) {
    int s = quick_slot(n), a = iabs(v);
    if (s == 11) vol_set(clamp(vol_get() + (a < 4 ? v : 5 * v), 0, 100)); else if (s == 12) tempo_set(clamp(tempo_get() + (a < 4 ? v : 8 * v), 40, 250), 0); else if (s >= 0 && s < 11) knob_turn(s, quick_knob(n), v);
}
static void item_quick(item_t *t, int n) {
    int s = quick_slot(n); t->kind = t->own = 0; t->a = 0; t->val[0] = 0;
    if (s == 11) { cpy(t->name, "Patch volume"); num(t->val, vol_get()); t->b = (float)vol_get() * .01f; t->kind = 1; } else if (s == 12) { cpy(t->name, "Tempo"); num(t->val, tempo_get()); t->b = (float)(tempo_get() - 40) / 210.f; t->kind = 1; }
    else if (s >= 0 && s < 11) { char n0[24]; item_knob(t, s, quick_knob(n)); cpy(n0, t->name); cpy(cpy(cpy(t->name, SLOTS[s]), " "), n0); if (!slot_on(s)) t->kind |= 8; } else cpy(t->name, "Not used");
}

/* ---- pieces of picture ---- */
static const font_t *fit(const char *s, int w, const font_t *const *f, int n) { for (int i = 0; i < n; i++) if (width(f[i], s) <= w) return f[i]; return f[n - 1]; }
static void chip(int x, int y, int w, int h, const font_t *f, const char *s, uint32_t c, uint32_t ink) { round_box(x, y, w, h, 4, c, BG); text_mid(f, x + 3, w - 6, y + (h + f->cap) / 2, s, ink, c); }
static void toast_draw(int x, int y, int w, int h) { static const font_t *const f[] = { &F34, &F28, &F23 }; box(x, y, w, h, BG); const font_t *q = fit(tv, w / 2, f, 3); int e = x + w - width(q, tv); static const font_t *const l[] = { &F28, &F23, &F19, &F16 }; const font_t *o = fit(tt, e - x - 10, l, 4); text(o, x, y + (h + o->cap) / 2, tt, DIM, BG, e - x - 10); text(q, e, y + (h + q->cap) / 2, tv, ORANGE, BG, 0); }
static void arrow(int x, int y, int up, uint32_t c) { box(x - 2, up ? y + 7 : y, 5, 5, c); for (int i = 0; i < 7; i++) box(x - 6 + i, up ? y + 6 - i : y + 5 + i, 13 - 2 * i, 1, c); }          /* 13 by 12, its tip at x. Up: the sound leaves the pedal's path; down: it comes back */
static void aside(int x, int y, int right, uint32_t c) { for (int i = 0; i < 5; i++) box(right ? x + i : x + 4 - i, y - 4 + i, 1, 9 - 2 * i, c); }          /* there is more on this side */
/* the three knobs stand under the display at its left end, its middle and its right end: a mark at the lower edge points from each card to its knob */
static const int16_t KNOB_X[3] = { 48, 240, 432 };
static void to_knob(int i, uint32_t c) { box(KNOB_X[i] - 12, 264, 25, 8, BG); for (int k = 0; k < 6; k++) box(KNOB_X[i] - 9 + k * 3 / 2, 265 + k, 19 - 3 * k, 1, c); }
static char *per_cent(char *d, int v) { return cpy(num(d, v), " %"); }
static uint32_t cpu_ink(int v) { return v >= 95 ? RED : v >= 85 ? RGB(0xffa62b) : BLUE; }

/* footswitch n: its name and whether it is lit (2: neither) */
static char bank_names[4][20]; static int bank_of = -1;
static void bank_read(int b) { if (b == bank_of) return; bank_of = b; for (int i = 0; i < 4; i++) { patch_name_of(b * 4 + i, bank_names[i], 17); bank_names[i][17] = 0; for (int k = len(bank_names[i]) - 1; k >= 0 && bank_names[i][k] == ' '; k--) bank_names[i][k] = 0; } }
static int hue;                                                                             /* colour of the footswitch foot() was asked about, as its lamp */
static int foot(int n, char *to) {
    int f = foot_function(2 * n), c = f >= 1 && f <= 4 ? f - 1 : f >= 0x17 && f <= 0x1a ? f - 0x13 : -1; hue = f == 0x14 ? 1 : (unsigned)f < 34 ? LAMP_FOOT[f] : 0;
    if (f >= 0x1c && f <= 0x1f) { scene_name(f - 0x1c, to); return scene_now() == f - 0x1c; }
    if (c >= 0) {
        int m = 0, first = -1, lit = ctrl_lit(c), empty = 0; for (int s = 0; s < 11; s++) if (ctrl_has(c, s)) { if (slot_none(s)) { empty = 1; continue; } if (first < 0) first = s; m++; }
        hue = first < 0 ? 0 : LAMP_BLOCK[lit > 0 ? lit - 1 : first]; if (!m && empty) { to[0] = 0; return 2; } if (!m) { num(cpy(to, "Ctrl "), c + 1); return 2; }
        if (m == 1) { now_title(first, to); return lit > 0; }
        if (m <= 3) { char *d = to; for (int s = 0; s < 11; s++) if (ctrl_has(c, s) && !slot_none(s)) { if (d != to) *d++ = '+'; d = cpy(d, SLOTS[s]); } } else cpy(num(to, m), " blocks");
        return lit > 0;
    }
    if (f >= 0xd && f <= 0x10) { int p = patch_now(); bank_read(p / 4); cpy(to, bank_names[f - 0xd]); if (!to[0]) { to[0] = (char)('A' + f - 0xd); to[1] = 0; } return p % 4 == f - 0xd; }
    switch (f) {
    case 5: cpy(to, "Looper"); break; case 6: cpy(to, "Drums"); return drum_on() != 0; case 7: cpy(to, "Tuner"); break; case 8: cpy(to, "Tap"); break; case 9: cpy(to, "Bank +"); break; case 10: cpy(to, "Bank −"); break;
    case 0x11: cpy(to, "Banks"); break; case 11: cpy(to, "Patch +"); break; case 12: cpy(to, "Patch −"); break; case 0x12: cpy(to, "Drums +"); break; case 0x13: cpy(to, "Drums −"); break;
    case 0x14: cpy(to, exp1_page() ? "Pedal B" : "Pedal A"); return exp1_page() != 0; case 0x15: cpy(to, "MIDI"); break; case 0x1b: cpy(to, "FX loop"); return loop_is_on(); case 0x20: cpy(to, "Scene +"); break; case 0x21: cpy(to, "Scene −"); break; default: to[0] = 0;
    }
    return 2;
}
enum { FOOT_W = 89, FOOT_GAP = 4 };
static void feet(int id, int y, int h, const font_t *f) {
    for (int n = 0; n < 8; n++) {
        char s[40]; int on = foot(n, s); if (!cell(id + n, hnum(hash(h, s), on + 4 * hue))) continue;
        int x = 56 + (n & 3) * (FOOT_W + FOOT_GAP), yy = y + (n >> 2) * (h + 5); chip(x, yy, FOOT_W, h, width(f, s) <= FOOT_W - 6 ? f : width(&F19, s) <= FOOT_W - 6 ? &F19 : &F16, s, on == 1 ? TINT[hue] : CARD, on == 1 ? NAVY : s[0] ? INK : DIM);
    }
}

/* ---- two meters, the guitar's input at the left edge and the output at the right one, each other's mirror image. The input is shown behind the Input level setting, as in the editor; the output has left and right together in one bar.
 * A bar jumps up and falls 24 dB a second; a line and the number under it mark the peak, stay for three seconds, then fall. The field above the bar holds the highest peak since the patch came up; when a converter comes to its end it says OVER for three seconds, and the search for the highest begins anew */
#define HOLD_MS 3000
enum { M_LOW = -28, M_YELLOW = -12, M_RED = -4, M_PX = 4 };                                  /* dB, points for a dB; 0 is where the converters end, for the output with Master all the way up */
enum { MID = 56, MID_W = 368 };                                                              /* what is left between the meters: where it begins, how wide it is */
typedef struct { float bar, peak, top; uint32_t at, over; int red; } vu_t; static vu_t vu[2] = { { -100, -100, -100, 0, 0, 0 }, { -100, -100, -100, 0, 0, 0 } }; static uint32_t m_was;          /* 0 input, 1 output */
static float to_db(float v) {                                                                /* within .05 dB */
    if (!(v > 1e-5f)) return -100; union { float f; uint32_t u; } a = { v }; int e = (int)(a.u >> 23) - 127; a.u = (a.u & 0x7fffff) | 0x3f800000; float m = a.f - 1; return 6.0206f * ((float)e + m * (1.4249f + m * (-.5987f + m * .1752f)));
}
static void meter_step(void) {
    uint32_t t = millis(); float s = (float)(t - m_was) * .001f; m_was = t; if (s > .5f) s = .5f; static int of = -1; int n = patch_now(), fresh = n != of; of = n;
    for (int i = 0; i < 2; i++) {
        vu_t *m = &vu[i]; int over = 0; float d = to_db(i ? level_take() : input_take(&over)); if (i) over = over_take(); m->bar -= 24 * s; if (d > m->bar) m->bar = d;
        if (d >= m->peak) { m->peak = d; m->at = t; } else if (t - m->at > HOLD_MS) m->peak -= 24 * s; if (m->peak < m->bar) m->peak = m->bar;
        if (fresh) { m->top = -100; m->red = 0; } if (d > m->top) m->top = d; if (over) { m->red = 1; m->over = t; } else if (m->red && t - m->over > HOLD_MS) { m->red = 0; m->top = -100; }
    }
}
static uint32_t zone(float db, int lit) { return db >= M_RED ? lit ? RGB(0xff3020) : RGB(0x3a0806) : db >= M_YELLOW ? lit ? RGB(0xffe030) : RGB(0x363006) : lit ? RGB(0x20f030) : RGB(0x082408); }
static int tenths(float v) { int n = v > -60 ? (int)(v * 10 + (v < 0 ? -.5f : .5f)) : -999; return n > 99 ? 99 : n; }
static void db_text(char *a, int n) { if (n == -999) { cpy(a, "−"); return; } int v = iabs(n); char *d = cpy(a, n < 0 ? "−" : n ? "+" : ""); d = num(d, v / 10); *d++ = '.'; *d++ = (char)('0' + v % 10); *d = 0; }
static void meter_draw(int id, int out) {
    enum { Y = 131, H = -M_LOW * M_PX, BW = 18, EDGE = 4, FW = 46 }; const vu_t *m = &vu[out]; int x = out ? W - EDGE - BW : EDGE, fx = out ? W - EDGE - FW : EDGE;
    if (cell(id, 1)) {
        box(fx, Y - 6, FW, H + 12, BG); for (int db = 0; db >= M_LOW; db -= 2) {
            int y = Y - db * M_PX, l = db % 4 ? 4 : 6; box(out ? x - 2 - l : x + BW + 2, y, l, 1, DIM); if (db % 4) continue; char a[8]; const char *t = db == M_LOW ? out ? "Out" : "In" : (num(a, db), a); uint32_t k = db == M_LOW ? INK : DIM;
            if (out) text_right(&F16, x - 10, y + 5, t, k, BG); else text(&F16, x + BW + 10, y + 5, t, k, BG, 0); } }
    { int q = tenths(m->top); if (cell(id + 1, hnum(4 + (uint32_t)m->red, m->red ? 0 : q))) { char b[12]; if (m->red) cpy(b, "OVER"); else db_text(b, q); uint32_t k = m->red ? RGB(0xff3020) : zone(m->top, 0); round_box(fx, 107, FW, 18, 3, k, BG); text_mid(&F16, fx, FW, 121, b, m->red ? RGB(0xffffff) : q == -999 ? DIM : zone(m->top, 1), k); } }
    int bar = clamp((int)((m->bar - M_LOW) * M_PX + .5f), 0, H), pk = m->peak > M_LOW ? clamp((int)((m->peak - M_LOW) * M_PX + .5f), 2, H) : 0;
    if (cell(id + 2, (uint32_t)(bar * 1000 + pk + 1))) {
        static const int8_t z[4] = { 0, M_RED, M_YELLOW, M_LOW }; int top = Y + H - bar;
        for (int i = 0; i < 3; i++) { int a = Y - z[i] * M_PX, b = Y - z[i + 1] * M_PX, c = clamp(top, a, b); float d = (float)z[i + 1]; if (c > a) box(x, a, BW, c - a, zone(d, 0)); if (b > c) box(x, c, BW, b - c, zone(d, 1)); }
        if (pk) box(x, Y + H - pk, BW, 2, zone(m->peak, 1));
    }
    int n = tenths(m->peak); if (cell(id + 3, hnum(3, n))) { box(fx, 248, FW, 15, BG); char a[12]; db_text(a, n); uint32_t k = n == -999 ? DIM : zone(m->peak, 1); if (out) text_right(&F16, fx + FW, 260, a, k, BG); else text(&F16, fx, 260, a, k, BG, 0); }
}

/* ================ home and stage view ================ */
static int drum_tempo_now(void) { struct { int16_t genre, style; uint16_t bpm; uint8_t follow, vol; } d; drum_get(&d); return d.bpm; }
static int cpu_max, cpu_all;                                                                          /* the longest block since this patch came up; loading it (half a second) does not count; and the longest since the pedal came on */
static void cpu_max_step(void) { static int was = -1; static uint32_t from; int n = patch_now(); if (n != was) { was = n; from = millis(); } int fresh = millis() - from < 500; float t = cpu_top(fresh); int c = cpu(), m = t > 0 && t < 1000 ? (int)(t + .5f) : 0; cpu_max = m > c ? m : c; if (!fresh && cpu_max > cpu_all) cpu_all = cpu_max; }
static int before(int x, int y, const char *s, uint32_t ink) { text_right(&F16, x, y, s, ink, BG); return x - width(&F16, s); }          /* writes so that it ends at x; -> where it began */
static int foot_name(int f, char *to);
static void outside(char *to, int brief) {                                                              /* what the EXP 2 / footswitch jack does: as it is set, the pedal cannot tell whether something is plugged in */
    int m = jack_mode(1); char n[24];
    if (m <= 0) { int s = exp_slot(2, 0), k = exp_knob(2, 0), more = 0; for (int i = 1; i < 3; i++) more += exp_slot(2, i) >= 0 && exp_slot(2, i) < 11; if (s < 0 || s > 10) { cpy(to, more ? "EXP 2: several" : brief ? "EXP 2: off" : "EXP 2: not used"); return; } knob_name(s, k, n, 20); n[20] = 0; char *d = brief ? cpy(cpy(to, "EXP 2: "), n) : cpy(cpy(cpy(cpy(to, "EXP 2: "), SLOTS[s]), " "), n); if (more) num(cpy(d, " +"), more); return; }
    foot_name(exp2_foot_function(0), n); char *d = cpy(cpy(to, m == 1 ? "FS 9: " : "FS 9/10: "), n); if (m > 1) { foot_name(exp2_foot_function(2), n); cpy(cpy(d, " / "), n); }
}
#define ROUND_TRIP 151                                                                       /* samples from the guitar input to the outputs through both converters and our two blocks: measured on the pedal */
int path_late(void) {                                                                      /* the way from the guitar to the outputs as the patch stands, tenths of a ms: the pedal itself and what the effects that are on hold back; an FX loop in series goes out and in once more */
    int n = ROUND_TRIP; for (int s = 0; s < 11; s++) { const about_t *a = slot_on(s) && !slot_none(s) ? about(s, fx_now(s)) : 0; int b = a ? a->blend : 0; if (a && (!b || (b > 0 ? knob_get(s, b - 1) < 50 : knob_get(s, -b - 1) > 50))) n += a->late; } if (loop_mode() == 1) n += ROUND_TRIP; return (n * 100 + 220) / 441;
}
static void head_right(int id, int x, int y) {                                              /* three small lines: both tempos; processor now, at most since the patch came up, at most since the pedal came on; the jack for a second pedal or switches, and the total path latency */
    char a[80], n[8], m[8], z[8]; int c = cpu(); num(cpy(num(cpy(a, "Tempo: "), tempo_get()), " / Drums: "), drum_tempo_now()); num(n, c); num(m, cpu_max); num(z, cpu_all);
    if (cell(id, hash(7, a))) { box(x, y, 470 - x, 15, BG); text_right(&F16, 470, y + 13, a, INK, BG); }
    if (cell(id + 1, hnum(hnum(hnum(9, c), cpu_max), cpu_all))) { box(x, y + 15, 470 - x, 14, BG); int e = before(470, y + 27, z, cpu_ink(cpu_all)); e = before(e, y + 27, " / ", DIM); e = before(e, y + 27, m, cpu_ink(cpu_max)); e = before(e, y + 27, " / ", DIM); e = before(e, y + 27, n, cpu_ink(c)); before(e, y + 27, "CPU%: ", INK); }
    outside(a, x > 280); int t = path_late(); if (cell(id + 32, hnum(hash(8, a), t))) { box(x, y + 29, 470 - x, 14, BG); char q[20], *d = num(cpy(q, "TPL: "), t / 10); *d++ = '.'; cpy(num(d, t % 10), " ms"); int e = before(470, y + 41, q, INK) - 12; if (width(&F16, a) > e - x) text(&F16, x, y + 41, a, DIM, BG, e - x); else text_right(&F16, e, y + 41, a, DIM, BG); }
}
static const char *loop_word(void) { int k = loop_mode(); return k & 2 ? "Off" : k ? "Series" : "Parallel"; }
static void loop_show(int id, int y) {                                                       /* where in the chain the FX loop is: a green arrow up where the sound leaves, a red one down where it comes back; both side by side when that is the same place */
    int s = loop_pos(0), r = loop_pos(1), k = loop_mode(); if (!cell(id, (uint32_t)(s * 64 + r * 4 + k + 1) * 2)) return;
    box(0, y, W, 14, BG); int a = 8 + s * 42, b = 8 + r * 42; if (a == b) { a -= 7; b += 7; } if (a < 7) { b += b - a < 15 ? 7 - a : 0; a = 7; } if (b > 472) { a -= b - a < 15 ? b - 472 : 0; b = 472; }
    char t[24]; cpy(cpy(t, "FX loop: "), loop_word()); int w = width(&F16, t), off = k & 2; uint32_t c = off ? DIM : INK; arrow(a, y + 1, 1, off ? DIM : GREEN); arrow(b, y + 1, 0, off ? DIM : RED);
    text(&F16, b - a > w + 24 ? (a + b - w) / 2 : b + w + 16 < 470 ? b + 11 : a - w - 11, y + 12, t, c, BG, 0);
}
static void loop_turn(int which, int d) {                                                    /* one place on; the other end is pushed along when they meet */
    int p = clamp(loop_pos(which) + d, 0, 11); if (which ? p < loop_pos(0) : p > loop_pos(1)) loop_pos_set(!which, p); loop_pos_set(which, p);
}
static void loop_mode_turn(int d) { int m = loop_mode(), at = clamp((m & 2 ? 0 : 1 + (m & 1)) + d, 0, 2); loop_mode_set(at ? at - 1 : m | 2); }
static void patch_title(char *n) { char *e = cpy(n, patch_name()); while (e > n && e[-1] == ' ') *--e = 0; if (e - n > 20) n[20] = 0; }
static uint32_t scene_hash(uint32_t h) { char s[10]; if (!scene_many()) return h; scene_name(scene_now(), s); return hnum(hash(h, s), scene_now()); }
static int scene_chip(int e, int y, int h) {                                                 /* the scene on show, in a patch that has more than one: a chip that ends at e; -> where it begins */
    char s[10]; if (!scene_many()) return e; scene_name(scene_now(), s); const font_t *f = h > 21 ? &F19 : &F16; int w = width(f, s) + 14; if (w > 90) { w = 90; f = &F16; } chip(e - w, y, w, h, f, s, BLUE, NAVY); return e - w - 6;
}
static void draw_home(void) {
    static const font_t *const big[] = { &F34, &F28, &F23, &F19 }, *const stage[] = { &F44, &F34, &F28, &F23 }; char n[48], l[8]; int p = patch_now(), mod = patch_changed(), st = view_get() == 1; patch_title(n); label(l, p); page(st);
    if (st) {
        if (cell(1, hash(1, l))) { box(8, 8, 228, 97, BG); text(&F124, 8, 103, l, ORANGE, BG, 0); }
        if (cell(2, ton ? hash(hash(3, tt), tv) : scene_hash(hnum(hash(2, n), mod)))) {
            box(240, 52, 230, 56, BG); if (ton) { text(&F28, 240, 72, tt, DIM, BG, 230); text(&F28, 240, 102, tv, ORANGE, BG, 230); }
            else { const font_t *f = fit(n, 230, stage, 4); text(f, 240, 84, n, INK, BG, 230); if (mod) text(&F16, 240, 106, "Changed, not saved", ORANGE, BG, 0); scene_chip(470, 88, 20); }
        }
        head_right(3, 250, 6);
        char x[40], y[24]; int q = (p + 1) & 255; static int was = -1; static char next[20]; if (q != was) { patch_name_of(q, next, 17); next[17] = 0; was = q; } label(y, q); cpy(cpy(cpy(cpy(x, "Next: "), y), "  "), next);
        if (cell(5, hash(4, x))) { box(240, 116, 178, 26, BG); text(&F19, 240, 134, x, DIM, BG, 178); }
        feet(10, 156, 51, &F28); meter_draw(40, 0); meter_draw(30, 1); return;
    }
    if (cell(1, hash(1, l))) { box(10, 8, 84, 42, BG); text(&F44, 10, 45, l, ORANGE, BG, 0); }
    if (cell(2, ton ? hash(hash(3, tt), tv) : scene_hash(hnum(hash(2, n), mod)))) { if (ton) toast_draw(98, 8, 206, 42); else { box(98, 8, 206, 42, BG); int room = scene_chip(304, 18, 24) - 98 - (mod ? 20 : 0); const font_t *f = fit(n, room, big, 4); int e = text(f, 98, 29 + f->cap / 2, n, INK, BG, room); if (mod) text(f, e + 6, 29 + f->cap / 2, "*", ORANGE, BG, 0); } }
    head_right(3, 308, 8);
    for (int i = 0; i < 11; i++) { int s = chain_at(i), on = slot_on(s) && !slot_none(s); if (s < 11 && cell(5 + i, (uint32_t)(s * 2 + on + 1) * 77)) chip(10 + i * 42, 66, 38, 35, &F16, SLOTS[s], on ? TINT[HUE(s)] : CARD, on ? NAVY : SHADE[HUE(s)]); }
    for (int k = 0; k < 3; k++) {
        item_t t; item_quick(&t, k); if (!cell(16 + k, item_hash(&t, 5))) continue;
        int x = MID + k * 124, off = t.kind >> 3; t.kind &= 7; round_box(x, 108, 120, 66, 6, CARD, BG);
        if (t.kind == 1) { ring(x + 6, 113, 42, 5, t.a, t.b, off ? DIM : ORANGE, RAIL, CARD); static const font_t *const f[] = { &F28, &F23, &F19 }; text(fit(t.val, 64, f, 3), x + 53, 143, t.val, INK, CARD, 64); text(&F16, x + 8, 168, t.name, DIM, CARD, 106); }
        else { text(&F23, x + 8, 138, t.kind ? t.val : t.name, t.kind ? INK : DIM, CARD, 106); if (t.kind) text(&F16, x + 8, 168, t.name, DIM, CARD, 106); }
    }
    loop_show(36, 51); feet(20, 184, 36, &F19); meter_draw(40, 0); meter_draw(30, 1);
}
static void empty_switch(void) {                                                             /* a switch whose blocks all hold None was pressed: say why nothing happens */
    static uint8_t was[8]; static int of = -1; int same = of == patch_now(); of = patch_now();
    for (int c = 0; c < 8; c++) { uint8_t on = ctrl_on(c) != 0; int turned = same && on != was[c]; was[c] = on; if (!turned) continue; int first = -1, any = 0; for (int i = 0; i < 11; i++) if (ctrl_has(c, i)) { if (first < 0) first = i; any |= !slot_none(i); }
        if (!any) { char n[12]; num(cpy(n, "Ctrl "), c + 1); if (first < 0) toast(n, "Not assigned"); else toast(SLOTS[first], "No effect chosen"); } }
}
static void tick(void) { empty_switch(); if (scene_full()) toast("24 knobs differ", "No more");  static int drums, told; int d = drum_on() != 0; if (d && !drums && told++ < 3) toast("Hold DRUM", "Settings"); drums = d; cpu_step(); cpu_max_step(); if (ton && (int32_t)(millis() - tend) > 0) ton = 0; }
static int home_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; int a, b; if (e->type == ENC) { if (e->idx) turn_quick(e->idx - 1, e->val); else { patch_select(wrap(patch_now() + (iabs(e->val) < 4 ? e->val : 2 * e->val), 256)); ton = 0; } return 0; }
    if (e->type == ADC) { amp_event(e, &a, &b); return 0; }
    if (e->type == KEY && e->idx < 10 && e->act == HOLD) { int on = !slot_on(e->idx); char n[32]; slot_set(e->idx, on); now_title(e->idx, n); toast(n, on ? "On" : "Off"); return 0; }
    if (e->type == KEY && e->idx == PARA) { if (e->act == CLICK) screen_go(SC_EDIT, 0); if (e->act == HOLD) screen_go(SC_MOVE, 0); return 0; }
    if (e->type == KEY && e->idx == BACK && e->act == CLICK) { view_set(view_get() != 1); return 0; }
    return 1;
}
int home_create(uint8_t *ctx, void *arg) { (void)ctx; (void)arg; bank_of = -1; ton = 0; enter(home_event, 25); return 0; }
void home_run(uint8_t *ctx) { static int was; (void)ctx; int c = patch_changed(); if (was && !c) bank_of = -1; was = c; tick(); meter_step(); frame(draw_home); }

/* ================ editing: the patch's own page (place 0), then the eleven blocks in the order of the chain ================ */
static int pos = 1, pg, listing; static int sel_ctrl, sel_block, sel_exp;
static int lsel, ln, lgroup, ltop; static uint8_t lidx[255];
enum { P_LEVEL, P_SCENE, P_K1, P_K2, P_K3, P_LOOP, P_LOOPLEV, P_CTRL, P_EXP, P_RANGE, P_N };
static const char *const PTABS[] = { "Level", "Scene", "Knob 1", "Knob 2", "Knob 3", "Loop", "Send", "Switch", "Pedal", "Range" };
static int here;                                                                            /* the block being edited; a new patch may have it in another place */
static int slot_here(void) { return pos ? here : -1; }
static int pages(void) { if (!pos) return P_N; int n = knob_count(slot_here()); return n > 3 ? (n + 2) / 3 : 1; }
static void words(item_t *t, const char *n, const char *v) { t->kind = 2; t->own = 0; cpy(t->name, n); cpy(t->val, v); t->a = t->b = 0; }
static void dial(item_t *t, const char *n, int v, int lo, int hi) { t->kind = 1; t->own = 0; cpy(t->name, n); num(t->val, v); float z = lo < 0 ? .5f : 0, q = (float)(v - lo) / (float)(hi - lo); t->a = q < z ? q : z; t->b = q < z ? z : q; }
static void block_name(int s, char *to) { cpy(to, s < 0 ? "None" : s == 11 ? "Patch volume" : s == 12 ? "Tempo" : s < 11 ? SLOTS[s] : "?"); }
static void param_name(int s, int k, char *to) { to[0] = 0; if (s >= 0 && s < 11 && k >= 0 && k < knob_count(s)) { knob_name(s, k, to, 20); to[20] = 0; } else cpy(to, "−"); }
static void short_num(char *to, float v) { int n = v < 0; if (n) v = -v; int t = (int)(v * 10 + .5f); char *d = to; if (n && t) *d++ = '-'; d = num(d, t / 10); if (t % 10 && t < 1000) { *d++ = '.'; num(d, t % 10); } }
static void loop_place(int p, char *to) { if (p >= 11) cpy(to, "At the end"); else cpy(cpy(to, "Before "), SLOTS[chain_at(p)]); }
static int ctrl_of(int f) { return f >= 1 && f <= 4 ? f - 1 : f >= 0x17 && f <= 0x1a ? f - 0x13 : -1; }          /* a footswitch function: which Ctrl */
static int foot_of(int c) { for (int k = 0; k < 2; k++) for (int n = 0; n < 8; n++) if (ctrl_of(foot_function(2 * n + k)) == c) return 2 * n + k; return -1; }          /* where a Ctrl lies: footswitch * 2, + 1 when held */
static void item(int i, item_t *t) {
    char a[40]; t->kind = t->own = 0; t->name[0] = t->val[0] = 0; t->a = t->b = 0; if (pos) { item_knob(t, slot_here(), pg * 3 + i); return; }
    int q = pg - P_K1, x = sel_exp / 3, y = sel_exp % 3;
    switch (pg) {
    case P_LEVEL: if (i == 0) { dial(t, "Volume", vol_get(), 0, 100); if (scene_knob(11, 0)) t->own = (uint8_t)(scene_now() + 1); } else if (i == 1) dial(t, "Pan", pan_get(), -100, 100); else dial(t, "Tempo", tempo_get(), 40, 250); break;
    case P_SCENE: if (i == 0) { int n = scene_now(); char *d = num(a, n + 1); char s[10]; if (scene_name(n, s)) cpy(cpy(d, " "), s); words(t, "Scene", a); } else if (i == 1) words(t, "Knobs change", scene_all() ? "All scenes" : "This scene"); else { num(a, scene_many() ? scene_owns() : 0); cpy(a + len(a), " of 24"); words(t, "Knobs that differ", a); } break;
    case P_K1: case P_K2: case P_K3: { int s = quick_slot(q); if (i == 0) { block_name(s, a); words(t, "Knob turns", a); } else if (i == 1) { param_name(s, quick_knob(q), a); words(t, "Control", a); } else { item_quick(t, q); t->kind &= 7; if (t->kind) cpy(t->name, "Now"); } break; }
    case P_LOOP: if (i < 2) { loop_place(loop_pos(i), a); words(t, i ? "Loop ends" : "Loop starts", a); } else words(t, "FX loop", loop_word()); break;
    case P_LOOPLEV: if (i < 2) dial(t, i ? "Loop return" : "Loop send", loop_level(i), 0, 100); break;
    case P_CTRL: if (i == 0) { num(cpy(a, "Ctrl "), sel_ctrl + 1); words(t, "", a); int f = foot_of(sel_ctrl); if (f < 0) cpy(t->name, "No footswitch"); else { num(cpy(t->name, f & 1 ? "Hold switch " : "Footswitch "), f / 2 + 1); } } else if (i == 1) words(t, "Turns on and off", SLOTS[sel_block]); else words(t, "Assigned", ctrl_has(sel_ctrl, sel_block) ? "Yes" : "No"); break;
    case P_EXP: case P_RANGE: { static const char *const pn[] = { "Pedal A", "Pedal B", "Pedal 2" }; int s = exp_slot(x, y), k = exp_knob(x, y); if (i == 0) { num(cpy(cpy(a, pn[x]), " · "), y + 1); words(t, "Pedal", a); if (pg == P_RANGE && s >= 0 && s < 11) { char *d = cpy(cpy(t->name, SLOTS[s]), " "); param_name(s, k, a + 12); a[12 + 23 - (d - t->name)] = 0; cpy(d, a + 12); } }
        else if (pg == P_EXP) { if (i == 1) { block_name(s, a); words(t, "Block", a); } else { param_name(s, k, a); words(t, "Control", a); } }
        else if (s >= 0 && s < 11 && k >= 0) { float lo = knob_min(s, k), hi = knob_max(s, k), v = i == 1 ? exp_min(x, y) : exp_max(x, y); t->kind = 1; cpy(t->name, i == 1 ? "Heel down" : "Toe down"); short_num(t->val, v); t->b = hi > lo ? (v - lo) / (hi - lo) : 0; } break; }
    }
}
static int step_block(int s, int d, int extra) {                                             /* None, the ten or eleven blocks, then patch volume and tempo */
    int top = extra ? 12 : 10, v = s + (d > 0 ? 1 : -1); if (v < -1) v = top; if (v > top) v = -1; if (v == 10 && extra) v += d > 0 ? 1 : -1; return v;
}
static void turn(int i, int v) {
    int one = v > 0 ? 1 : -1, a = iabs(v), q = pg - P_K1, x = sel_exp / 3, y = sel_exp % 3; if (pos) { int s = slot_here(), k = pg * 3 + i; if (k < knob_count(s)) { if (in_words(s, k)) { const about_t *b = about(s, fx_now(s)); if (!(b->part >> k & 1)) v = one; } knob_turn(s, k, v); } return; }
    switch (pg) {
    case P_SCENE: if (i == 0) scene_set(clamp(scene_now() + one, 0, 3)); else if (i == 1) scene_all_set(v < 0); break;
    case P_LEVEL: if (i == 0) vol_set(clamp(vol_get() + (a < 4 ? v : 5 * v), 0, 100)); else if (i == 1) pan_set(clamp(pan_get() + (a < 4 ? v : 8 * v), -100, 100)); else tempo_set(clamp(tempo_get() + (a < 4 ? v : 8 * v), 40, 250), 0); break;
    case P_K1: case P_K2: case P_K3: { int s = quick_slot(q); if (i == 0) quick_set(q, step_block(s, v, 1), 0); else if (i == 1) { if (s >= 0 && s < 11) quick_set(q, s, clamp(quick_knob(q) + one, 0, knob_count(s) - 1)); } else turn_quick(q, v); break; }
    case P_LOOP: if (i < 2) loop_turn(i, one); else loop_mode_turn(one); break;
    case P_LOOPLEV: if (i < 2) loop_level_set(i, clamp(loop_level(i) + (a < 4 ? v : 5 * v), 0, 100)); break;
    case P_CTRL: if (i == 0) sel_ctrl = clamp(sel_ctrl + one, 0, 7); else if (i == 1) sel_block = clamp(sel_block + one, 0, 10); else ctrl_has_set(sel_ctrl, sel_block, v > 0); break;
    case P_EXP: case P_RANGE: { int s = exp_slot(x, y), k = exp_knob(x, y); if (i == 0) sel_exp = clamp(sel_exp + one, 0, 8);
        else if (pg == P_EXP) { if (i == 1) { s = step_block(s, v, 0); exp_set(x, y, s, s < 0 ? -1 : 0); } else if (s >= 0) exp_set(x, y, s, clamp(k + one, 0, knob_count(s) - 1)); }
        else if (s >= 0) { if (i == 1) exp_min_turn(x, y, v); else exp_max_turn(x, y, v); } break; }
    }
}
/* the list of effects */
static const char *const GROUPS[] = { "All", "Overdrive", "Distortion", "Fuzz", "Bass" }, *const CABS[] = { "All", "Cabinets", "Your IRs" };
static int groups(int s) { return s == 2 ? 5 : s == CAB ? 3 : 0; }
static int small(int c) { return c >= 'A' && c <= 'Z' ? c + 32 : c; }
static int sooner(const char *a, const char *b) { while (*a && small(*a) == small(*b)) a++, b++; return small(*a) < small(*b); }
static void list_sort(int s) {                                                               /* by name; None stays the first, your own cabinets stay behind the built-in ones in their places */
    static char key[255][20]; for (int i = 0; i < ln; i++) { char n[48]; fx_title(s, lidx[i], n); n[19] = 0; cpy(key[i], n); }
    for (int i = 1; i < ln; i++) { int v = lidx[i], j = i; if ((!i || !v) || (s == CAB && v >= 70)) continue; char k[20]; cpy(k, key[i]); while (j > 0 && (s == CAB || lidx[j - 1]) && sooner(k, key[j - 1])) { lidx[j] = lidx[j - 1]; cpy(key[j], key[j - 1]); j--; } lidx[j] = (uint8_t)v; cpy(key[j], k); }
}
static void list_fill(void) {
    int s = slot_here(), n = fx_count(s), now = fx_now(s); ln = lsel = 0;
    for (int v = 0; v < n && ln < 255; v++) { const about_t *a = about(s, v); if (lgroup && (s == CAB ? (v >= 70) != (lgroup == 2) : !a || a->group != lgroup)) continue; if (v == now) lsel = ln; lidx[ln++] = (uint8_t)v; }
    list_sort(s); for (int i = 0; i < ln; i++) if (lidx[i] == now) lsel = i;
    ltop = 0;
}
static void list_open(void) { lgroup = 0; list_fill(); listing = 1; }
static void draw_list(void) {
    static const font_t *const nf[] = { &F23, &F19, &F16 }; int s = slot_here(), g = groups(s), now = fx_now(s), y0 = 52; char b[40]; page(100 + (g > 0));
    if (g) { const char *const *t = s == CAB ? CABS : GROUPS; int w = (460 - 5 * (g - 1)) / g; for (int i = 0; i < g; i++) if (cell(1 + i, (uint32_t)(i == lgroup) + 1 + (uint32_t)s * 8)) chip(10 + i * (w + 5), 10, w, 32, &F19, t[i], i == lgroup ? INK : CARD, i == lgroup ? DARK : INK); }
    else { if (cell(1, (uint32_t)s + 5)) { box(10, 10, 460, 32, BG); chip(10, 10, 52, 32, &F19, SLOTS[s], TINT[HUE(s)], NAVY); text(&F23, 74, 34, "Choose an effect", INK, BG, 0); } }
    int rows = 5; if (lsel < ltop) ltop = lsel; if (lsel >= ltop + rows) ltop = lsel - rows + 1;
    for (int r = 0; r < rows; r++) {
        int i = ltop + r, y = y0 + r * 42, has = i < ln; int v = has ? lidx[i] : 0, sel = i == lsel, on = has && v == now; const about_t *a = has ? about(s, v) : 0; char c[24]; c[0] = 0; b[0] = 0; if (has) { fx_title(s, v, b); if (s == CAB) { fx_category(s, v, c, 20); c[20] = 0; } }
        if (!cell(10 + r, hnum(hash(hash(3, b), c), (sel * 2 + on) * 2 + has))) continue; if (!has) { box(10, y, 346, 38, BG); continue; }
        uint32_t k = sel ? INK : CARD, ink = sel ? DARK : INK, dim = sel ? RGB(0x3a3428) : DIM; round_box(10, y, 346, 38, 4, k, BG); if (on) round_box(16, y + 15, 8, 8, 4, sel ? DEEP : ORANGE, k);
        text(fit(b, 112, nf, 3), 30, y + 27, b, ink, k, 112); int e = 348; if (a && s != CAB) { char p[8]; per_cent(p, a->cpu); text_right(&F19, 348, y + 26, p, ink, k); e = 312; } text(&F19, 150, y + 26, s == CAB ? c : a ? a->model : "", dim, k, e - 152);
    }
    int v = lsel < ln ? lidx[lsel] : now; const about_t *a = about(s, v), *o = about(s, now); int all = cpu(), mine = slot_on(s) && o && all > cost_now(s) ? cost_now(s) : 0, base = all - mine, add = a ? a->cpu : 0, sum = base + add;
    if (cell(20, hnum(hnum(1, base), add))) {
        round_box(366, y0, 104, 206, 6, CARD, BG); text(&F16, 376, y0 + 22, "CPU with it", DIM, CARD, 0); per_cent(b, sum); text(&F44, 376, y0 + 66, b, cpu_ink(sum) == BLUE ? INK : cpu_ink(sum), CARD, 90);
        int f = clamp(base * 84 / 100, 0, 84), h = clamp(sum * 84 / 100, 0, 84); box(376, y0 + 80, 84, 14, RAIL); box(376, y0 + 80, f, 14, DIM); box(376 + f, y0 + 80, h - f, 14, ORANGE);
        text(&F19, 376, y0 + 120, sum >= 95 ? "Too much" : sum >= 85 ? "Tight" : "Fits", cpu_ink(sum), CARD, 0); text(&F16, 376, y0 + 172, "Press: load", DIM, CARD, 0); text(&F16, 376, y0 + 192, "Back: leave", DIM, CARD, 0);
    }
    if (cell(21, (uint32_t)(ltop * 128 + ln + 1))) { box(358, y0, 4, 206, BG); if (ln > rows) box(358, y0 + 206 * ltop / ln, 4, 206 * rows / ln + 1, RAIL); }
}
static void item_draw(int id, int i, const item_t *t, int on) {                              /* one of the three values, just above its knob */
    static const font_t *const vf[] = { &F44, &F34, &F28, &F23, &F19 }, *const wf[] = { &F34, &F28, &F23, &F19 }; if (!cell(id, hnum(item_hash(t, 8), on))) return; int x = 10 + i * 155; box(x, 96, 150, 168, BG); to_knob(i, t->kind ? on ? ORANGE : DIM : BG);
    if (t->kind == 1) { ring(x + 17, 101, 116, 9, t->a, t->b, on ? ORANGE : DIM, RAIL, BG); const font_t *f = fit(t->val, 82, vf, 5); text_mid(f, x + 34, 82, 159 + f->cap / 2, t->val, INK, BG); text_mid(&F23, x, 150, 245, t->name, INK, BG); if (t->own) { char n[2] = { (char)('0' + t->own), 0 }; chip(x + 2, 100, 20, 22, &F16, n, BLUE, NAVY); } }
    else if (t->kind) {
        round_box(x, 98, 150, 162, 6, CARD, BG); text(&F19, x + 12, 127, t->name, DIM, CARD, 128); const font_t *f = fit(t->val, 128, wf, 4); int sp = -1, L = len(t->val); if (f == &F19 || (f == &F23 && L > 11)) for (int k = 0; k < L; k++) if (t->val[k] == ' ' && (sp < 0 || iabs(2 * k - L) < iabs(2 * sp - L))) sp = k;
        uint32_t c = (t->val[0] == 'A' && t->val[1] == 's' && t->val[2] == ' ') || t->val[0] == '-' ? INK : ORANGE; if (sp > 0) { char p[24]; cpy(p, t->val); p[sp] = 0; text(&F28, x + 12, 180, p, c, CARD, 128); text(&F28, x + 12, 212, p + sp + 1, c, CARD, 128); } else text(f, x + 12, 196, t->val, c, CARD, 128);
    }
}
static void tabs_draw(int id, int y, char (*t)[24], int n, int cur) {                        /* the pages PARA turns through, above what they hold */
    uint32_t h = hnum(hnum(11, n), cur); for (int i = 0; i < n; i++) h = hash(h, t[i]); if (!cell(id, h)) return;
    box(10, y, 460, 32, BG); if (n > 9) { int sum = 0, x = 10; for (int i = 0; i < n; i++) sum += width(&F16, t[i]); int room = 460 - 4 * (n - 1) - sum; for (int i = 0; i < n; i++) { int w = width(&F16, t[i]) + room * (i + 1) / n - room * i / n; chip(x, y + 1, w, 30, &F16, t[i], i == cur ? INK : CARD, i == cur ? DARK : INK); x += w + 4; } return; }          /* many: each as wide as its word needs */
    int w = clamp((460 - 5 * (n - 1)) / n, 0, 111); for (int i = 0; i < n; i++) chip(10 + i * (w + 5), y + 1, w, 30, n > 5 || width(&F19, t[i]) > w - 6 ? &F16 : &F19, t[i], i == cur ? INK : CARD, i == cur ? DARK : INK);
}
static const char *t_val(int i) { static item_t t; item(i, &t); return t.val; }           /* a card drawn anew takes the line in it along */
static void draw_edit(void) {
    static const font_t *const tf[] = { &F34, &F28, &F23 }; if (listing) { draw_list(); return; }
    int s = slot_here(), on = s < 0 || slot_on(s), np = pages(); char n[48], v[48]; const char *m = ""; char u[24]; u[0] = 0; if (s >= 0) knob_name(s, 0, u, 20); int thru = u[0] == 'U' && u[1] == 'n' && u[2] == 'u'; page(50 + thru);
    for (int i = 0; i < 12; i++) { int k = i ? slot_on(chain_at(i - 1)) && !slot_none(chain_at(i - 1)) : 0; if (cell(40 + i, (uint32_t)(k * 2 + (i == pos) + 3) * 31)) box(10 + i * 39, 3, 31, 4, i == pos ? INK : k ? TINT[HUE(chain_at(i - 1))] : RAIL); }                  /* where in the chain this is */
    if (s < 0) { char l[8]; label(l, patch_now()); char t[48]; patch_title(t); cpy(cpy(cpy(n, l), "  "), t); } else { m = now_title(s, n); if (s == CAB) { fx_category(s, fx_now(s), v, 20); v[20] = 0; m = v; } }
    if (cell(1, hnum(hnum(6, s), on))) chip(10, 14, 56, 34, &F19, s < 0 ? "PATCH" : SLOTS[s], !on ? CARD : s < 0 ? ORANGE : TINT[HUE(s)], on ? NAVY : s < 0 ? DIM : SHADE[HUE(s)]);
    if (cell(2, ton ? hash(hash(3, tt), tv) : hnum(hash(hash(4, n), m), on))) {
        if (ton) toast_draw(76, 12, 288, 38);
        else { box(76, 12, 288, 38, BG); int w = m[0] ? 180 : 280; const font_t *f = fit(n, w, tf, 3); int e = text(f, 76, 31 + f->cap / 2, n, on ? INK : DIM, BG, w); text(&F19, e + 10, 31 + f->cap / 2, m, DIM, BG, 364 - e - 10); }
    }
    { int c = cpu(); char t[32]; if (s < 0) per_cent(cpy(t, "CPU "), c); else if (!on) cpy(t, "Off"); else per_cent(cpy(per_cent(t, cost_now(s)), " of "), c); if (cell(3, hash(5, t))) { box(366, 12, 104, 38, BG); text_right(&F19, 470, 38, t, on ? cpu_ink(c) : DIM, BG); } }
    for (int i = 0; i < 3 && !thru; i++) { item_t t; item(i, &t); item_draw(4 + i, i, &t, on); }
    if (!pos && pg == P_CTRL) {                                                               /* under the cards' values: all that this switch does, what is in the block, how to assign it */
        char w[3][32]; char *e = w[0]; int m = 0; *e = 0; for (int i = 0; i < 11; i++) if (ctrl_has(sel_ctrl, i)) { m++; if (e - w[0] < 14) { if (e != w[0]) *e++ = '+'; e = cpy(e, SLOTS[i]); } else if (e[-1] != '.') e = cpy(e, "..."); } if (!m) cpy(w[0], "Switches nothing"); if (foot_of(sel_ctrl) < 0) cpy(w[0], "See GLOBAL, Switches");
        if (slot_none(sel_block)) cpy(w[1], "No effect chosen"); else now_title(sel_block, w[1]); cpy(w[2], ctrl_has(sel_ctrl, sel_block) ? "Turn left to remove" : "Turn right to assign");
        for (int i = 0; i < 3; i++) if (cell(60 + i, hnum(hash(hash(9, w[i]), t_val(i)), pg))) { int x = 10 + i * 155; box(x + 6, 228, 138, 24, CARD); text(&F16, x + 12, 246, w[i], (i == 1 && slot_none(sel_block)) || (!i && foot_of(sel_ctrl) < 0) ? RED : i ? DIM : INK, CARD, 130); }
    }
    if (thru && cell(8, 1)) text_mid(&F23, 10, 460, 160, "The sound passes through unchanged", DIM, BG);
    char t[P_N][24]; for (int i = 0; i < np; i++) { if (pos) { knob_name(s, i * 3, t[i], 20); t[i][20] = 0; } else cpy(t[i], PTABS[i]); }
    if (np > 1 && !thru) tabs_draw(7, 54, t, np, pg); else if (cell(7, 1)) box(10, 54, 460, 32, BG);
}
static void go(int d) {                                                                      /* the select knob: through the pages, then on to the next block */
    pg += d; if (pg < 0) { pos = wrap(pos - 1, 12); if (pos) here = chain_at(pos - 1); pg = pages() - 1; } else if (pg >= pages()) { pos = wrap(pos + 1, 12); if (pos) here = chain_at(pos - 1); pg = 0; }
}
static int find(int slot) { for (int i = 0; i < 11; i++) if (chain_at(i) == slot) return i + 1; return 1; }
static void follow(void) { if (pos && chain_at(pos - 1) != here) pos = find(here); if (pg >= pages()) pg = 0; }
static int edit_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; follow(); int s = slot_here(), a, k;
    if (e->type == ENC) {
        int d = e->val > 0 ? 1 : -1, n = iabs(e->val);
        if (listing) { if (!e->idx) lsel = clamp(lsel + (n < 4 ? e->val : 2 * e->val), 0, ln ? ln - 1 : 0); else if (e->idx == 1 && groups(s)) { lgroup = wrap(lgroup + d, groups(s)); list_fill(); } else if (e->idx > 1) lsel = clamp(lsel + 5 * d, 0, ln ? ln - 1 : 0); return 0; }
        if (!e->idx) for (int i = 0; i < clamp(n, 1, 4); i++) go(d); else { turn(e->idx - 1, e->val); ton = 0; } return 0;
    }
    if (e->type == ADC) { if (amp_event(e, &a, &k) && !listing && s == AMP) pg = k / 3; return 0; }
    if (e->type == KEY && !pos && pg == P_CTRL && !listing && e->idx >= FOOT && e->idx < FOOT + 8) {                  /* a step on a footswitch picks what it carries */
        int c = ctrl_of(foot_function(2 * (e->idx - FOOT))); if (c >= 0) { if (e->act == PRESS) sel_ctrl = c; return 0; } }
    if (e->type != KEY || e->idx >= FOOT) return 1;
    if (e->idx < 10) { if (e->act == HOLD || (e->act == CLICK && s == e->idx && !listing)) slot_set(e->idx, !slot_on(e->idx)); else if (e->act == CLICK) { pos = find(here = e->idx); pg = 0; listing = 0; ton = 0; } return 0; }
    if (e->idx == BACK && e->act == CLICK) { if (listing) listing = 0; else screen_go(SC_HOME, 0); return 0; }
    if (e->idx == PARA) {
        if (e->act == HOLD) { uint8_t m[12] = { 1, 0, (uint8_t)(pos ? pos - 1 : 0) }; screen_go(SC_MOVE, m); return 0; }
        if (e->act != CLICK) return 0;
        if (listing) { if (lsel < ln && lidx[lsel] != fx_now(s)) { fx_select(s, lidx[lsel]); if (!slot_on(s)) slot_set(s, 1); pg = 0; } listing = 0; } else if (pos) list_open(); else pg = (pg + 1) % P_N;
        return 0;
    }
    return 1;
}
int edit_create(uint8_t *ctx, void *arg) {                                                   /* arg as the firmware gives it: {1, level, place, ...} opens a place, {2} comes back */
    (void)ctx; const uint8_t *a = arg; if (a && a[0] == 1 && a[2] < 12) { pos = a[2]; pg = 0; } if (pos > 11) pos = 1; if (pos) here = chain_at(pos - 1); if (pg >= pages()) pg = 0; listing = 0; ton = 0; enter(edit_event, 30); return 0;
}
void edit_run(uint8_t *ctx) { (void)ctx; follow(); tick(); frame(draw_edit); }

/* ================ moving blocks ================ */
static int cur, carry, origin, engine_was;
static void card(int id, int i, const char *n, const char *v, uint32_t mark, uint32_t c) {     /* a low card above knob i; mark: an arrow in this colour before the name */
    if (!cell(id, hnum(hnum(hash(hash(6, n), v), (int)mark), (int)c))) return; int x = 10 + i * 155; round_box(x, 178, 150, 82, 6, CARD, BG); if (mark) arrow(x + 18, 189, i == 1, mark);
    text(&F19, x + (mark ? 32 : 12), 201, n, DIM, CARD, 0); static const font_t *const f[] = { &F28, &F23, &F19 }; text(fit(v, 128, f, 3), x + 12, 242, v, c, CARD, 130); to_knob(i, ORANGE);
}
static void draw_move(void) {
    char n[40]; page(60); int s = chain_at(cur), on = slot_on(s), off = loop_mode() & 2; const char *m = now_title(s, n);
    if (cell(1, 1)) text(&F28, 10, 36, "Blocks and FX loop", INK, BG, 0);
    if (cell(2, (uint32_t)carry + 1)) { box(230, 10, 240, 34, BG); text_right(&F19, 470, 34, carry ? "PARA: turn moves, press puts down" : "PARA: turn chooses, press picks up", carry ? ORANGE : DIM, BG); }
    loop_show(14, 52);
    for (int i = 0; i < 11; i++) {
        int t = chain_at(i), o = slot_on(t) && !slot_none(t), me = i == cur; if (!cell(3 + i, (uint32_t)(t * 8 + o * 4 + me * 2 + (me && carry)) + 9)) continue;
        int x = 10 + i * 42; box(x, 67, 40, 68, BG); chip(x, me && carry ? 84 : 72, 38, 44, &F16, SLOTS[t], o ? TINT[HUE(t)] : CARD, o ? NAVY : SHADE[HUE(t)]); if (me) box(x, me && carry ? 130 : 120, 38, 5, carry ? ORANGE : INK);
    }
    if (cell(15, hnum(hash(2, n), on))) { box(10, 138, 460, 32, BG); int e = text(&F23, 10, 162, n, INK, BG, 180); text(&F19, e + 12, 162, m, DIM, BG, 390 - e); text_right(&F19, 470, 162, on ? "On" : "Off", on ? ORANGE : DIM, BG); }
    card(16, 0, "FX loop", loop_word(), 0, off ? INK : ORANGE); loop_place(loop_pos(0), n); card(17, 1, "Loop starts", n, off ? DIM : GREEN, off ? DIM : INK); loop_place(loop_pos(1), n); card(18, 2, "Loop ends", n, off ? DIM : RED, off ? DIM : INK);
}
static void to_edit(int place) { uint8_t m[12] = { 1, 0, (uint8_t)place }; screen_go(SC_EDIT, m); }
static int move_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; if (e->type == ENC) {
        int d = e->val > 0 ? 1 : -1; if (e->idx == 0) { int t = clamp(cur + e->val, 0, 10); if (t != cur) { if (carry) chain_move(cur, t); cur = t; } } else if (e->idx == 1) loop_mode_turn(d); else loop_turn(e->idx - 2, d); return 0;
    }
    if (e->type == ADC) return 0;
    if (e->type != KEY || e->idx >= FOOT) return 1;
    if (e->idx < 10) { if (e->act == CLICK) slot_set(e->idx, !slot_on(e->idx)); return 0; }
    if (e->idx == PARA) { if (e->act == CLICK) { if (!carry) origin = cur; carry = !carry; } return 0; }
    if (e->idx == BACK && e->act == CLICK) { if (carry) { if (cur != origin) chain_move(cur, origin); cur = origin; carry = 0; } else to_edit(cur + 1); return 0; }
    return 1;
}
int move_create(uint8_t *ctx, void *arg) { (void)ctx; const uint8_t *a = arg; if (a && a[0] == 1 && a[2] < 11) cur = a[2]; carry = 0; engine_was = engine_get(); if (mute_moving() && engine_was) engine_set(0); enter(move_event, 25); return 0; }
int move_exit(uint8_t *ctx) { (void)ctx; engine_set(engine_was); return leave(); }
void move_run(uint8_t *ctx) { (void)ctx; frame(draw_move); }

/* ================ saving ================ */
static int target, naming, at, picking; static char name[24]; static char pick[5][20]; static int pick_at = -1;
static const char SET[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-_+&/.,'!?#()*=@:;<>[]{}|~^`$%\"\\";
static int where(char c) { for (int i = 0; SET[i]; i++) if (SET[i] == c) return i; return 0; }
static void draw_save(void) {
    char l[8], b[40]; page(70 + naming);
    if (!naming) {
        if (cell(1, 1)) { text(&F28, 10, 38, "Save this patch to", INK, BG, 0); }
        if (pick_at != target) { pick_at = target; for (int i = 0; i < 5; i++) { patch_name_of(wrap(target - 2 + i, 256), pick[i], 17); pick[i][17] = 0; } }
        for (int i = 0; i < 5; i++) { int p = wrap(target - 2 + i, 256), me = i == 2, now = p == patch_now(); label(l, p); if (!cell(2 + i, hnum(hash(hash(2, l), pick[i]), now))) continue;
            int y = 48 + i * 36; uint32_t k = me ? INK : CARD, c = me ? DARK : INK; round_box(10, y, 460, 33, 4, k, BG); text(&F23, 20, y + 25, l, me ? DEEP : ORANGE, k, 0); text(&F23, 90, y + 25, pick[i], c, k, 260); if (now) text_right(&F16, 460, y + 23, "Where it came from", me ? RGB(0x3a3428) : DIM, k); }
        if (cell(8, 1)) { chip(10, 232, 150, 30, &F16, "Turn: choose", CARD, INK); chip(165, 232, 150, 30, &F16, "Press or Save: name it", CARD, INK); chip(320, 232, 150, 30, &F16, "Hold Save: save now", CARD, INK); }
        return;
    }
    label(l, target); cpy(cpy(cpy(b, "Name for "), l), ""); if (cell(1, hash(1, b))) { box(10, 10, 460, 36, BG); text(&F28, 10, 38, b, INK, BG, 0); }
    for (int i = 0; i < 16; i++) { char c[2] = { name[i], 0 }; int me = i == at; if (!cell(2 + i, (uint32_t)(name[i] * 4 + me * 2 + (me && picking)) + 1)) continue; int x = 9 + i * 29; uint32_t k = me ? picking ? ORANGE : INK : CARD; round_box(x, 62, 26, 46, 4, k, BG); text_mid(&F28, x, 26, 95, c, me ? DARK : INK, k); }
    { int w = where(name[at]), n = (int)sizeof SET - 1; if (cell(20, (uint32_t)w * 2 + 1 + (uint32_t)picking)) { round_box(10, 124, 460, 60, 6, CARD, BG); for (int i = -7; i <= 7; i++) { char c[2] = { SET[wrap(w + i, n)], 0 }; if (!i) { round_box(222, 130, 36, 48, 4, ORANGE, CARD); if (c[0] == ' ') { box(231, 164, 18, 3, DARK); continue; } } text_mid(i ? &F23 : &F34, 240 + i * 30 - 15, 30, i ? 162 : 166, c, i ? DIM : DARK, i ? CARD : ORANGE); } } }
    if (cell(21, (uint32_t)picking + 1)) { static const char *const h[] = { "Letter", "Place", "Insert / delete" }; for (int i = 0; i < 3; i++) chip(10 + i * 155, 194, 150, 30, &F16, h[i], CARD, INK); chip(10, 232, 150, 30, &F16, picking ? "Turn: letter" : "Turn: place", CARD, INK); chip(165, 232, 150, 30, &F16, picking ? "Press: place" : "Press: letter", CARD, INK); chip(320, 232, 150, 30, &F16, "Save: done", ORANGE, DARK); }
}
static void name_start(void) { int i = 0; const char *p = patch_name(); while (i < 16 && p[i]) { name[i] = where(p[i]) || p[i] == ' ' ? p[i] : '-'; i++; } while (i < 16) name[i++] = ' '; name[16] = 0; at = 0; picking = 0; naming = 1; }
static void store(void) { static uint32_t buf[5]; char *b = (char *)buf; int n = 16; for (int i = 0; i < 20; i++) b[i] = 0; while (n > 0 && name[n - 1] == ' ') n--; if (!n) { cpy(name, "Untitled"); n = 8; } for (int i = 0; i < n; i++) b[i] = name[i]; patch_save(target, b); screen_go(SC_HOME, 0); }
static int save_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; if (e->type == ENC) {
        int v = e->val, d = v > 0 ? 1 : -1, n = (int)sizeof SET - 1; if (!naming) { if (!e->idx) target = wrap(target + (iabs(v) < 4 ? v : 2 * v), 256); else if (e->idx == 1) target = wrap(target + 4 * v, 256); return 0; }
        if (e->idx == 1 || (!e->idx && picking)) { name[at] = SET[wrap(where(name[at]) + v, n)]; picking = 1; } else if (e->idx == 2 || !e->idx) { at = clamp(at + d, 0, 15); picking = 0; }
        else if (d > 0) { for (int i = 15; i > at; i--) name[i] = name[i - 1]; name[at] = ' '; } else { for (int i = at; i < 15; i++) name[i] = name[i + 1]; name[15] = ' '; } return 0;
    }
    if (e->type == ADC) return e->idx == 0;
    if (e->type == MIDI) return 1;
    if (e->idx >= FOOT || e->idx < 10) return 0;                                             /* nothing may change the patch now */
    if (e->idx == PARA && e->act == CLICK) { if (!naming) name_start(); else picking = !picking; return 0; }
    if (e->idx == SAVE) { if (e->act == HOLD) { if (!naming) name_start(); store(); } else if (e->act == CLICK) { if (!naming) name_start(); else store(); } return 0; }
    if (e->idx == BACK) { if (e->act == CLICK) { if (naming) { naming = 0; pick_at = -1; } else screen_go(SC_HOME, 0); return 0; } return 1; }
    return e->idx == PARA ? 0 : 1;
}
int save_create(uint8_t *ctx, void *arg) { (void)ctx; (void)arg; target = patch_now(); naming = 0; pick_at = -1; enter(save_event, 25); all_adc = 1; return 0; }
void save_run(uint8_t *ctx) { (void)ctx; frame(draw_save); }

/* ================ banks ================ */
static int bank;
static void draw_bank(void) {
    char b[8]; page(80); bank_read(bank); b[0] = (char)('0' + (bank + 1) / 10); b[1] = (char)('0' + (bank + 1) % 10); b[2] = 0; int p = patch_now();
    if (cell(1, hash(1, b))) { box(10, 10, 130, 126, BG); text(&F124, 12, 118, b, ORANGE, BG, 0); }
    if (cell(2, 1)) { text(&F44, 160, 72, "Bank", INK, BG, 0); text(&F19, 160, 106, "A, B, C and D load a patch", DIM, BG, 310); }
    for (int i = 0; i < 4; i++) { int me = p == bank * 4 + i; if (!cell(3 + i, hnum(hash(2, bank_names[i]), me))) continue; int x = 10 + (i & 1) * 232, y = 146 + (i >> 1) * 60; uint32_t k = me ? BLUE : CARD, c = me ? NAVY : INK; char l[2] = { (char)('A' + i), 0 }; round_box(x, y, 228, 54, 6, k, BG); text(&F44, x + 12, y + 42, l, me ? NAVY : ORANGE, k, 0); static const font_t *const f[] = { &F28, &F23, &F19 }; const font_t *q = fit(bank_names[i], 168, f, 3); text(q, x + 48, y + 27 + q->cap / 2, bank_names[i], c, k, 172); }
}
static void bank_step(int d) { bank = wrap(bank + d, 64); }
static int bank_leave(void) { if (screen_before() == SC_SAVE) screen_go(SC_HOME, 0); else { static uint8_t a[4] = { 2 }; screen_back(a); } return 0; }
static int bank_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; int f = e->idx - FOOT; if (e->type == ENC) { if (!e->idx) bank_step(e->val); return 0; } if (e->type == MIDI) { bank_step(e->act == 23 || e->act == 27 ? 1 : -1); return 0; }
    if (e->type != KEY) return 1;
    if (e->idx == BACK && e->act == CLICK) return bank_leave();
    if (e->idx == 0x18 || e->idx == 0x19) { int q = exp2_foot_function((e->idx - 0x18) * 2); if (q == 9) bank_step(1); if (q == 10) bank_step(-1); return 0; }
    if (e->idx >= 0x90) return 0;
    if (f < 0) return 1;
    if (f < 2) { if (e->act == PRESS || e->act == HOLD || e->act == REPEAT) bank_step(f ? 1 : -1); return 0; }
    if (f < 4) return e->act == CLICK ? bank_leave() : 0;
    if (f < 8) { if (e->act == PRESS && patch_now() != bank * 4 + f - 4) patch_select(bank * 4 + f - 4); if (e->act == CLICK) return bank_leave(); }
    return 0;
}
int bank_create(uint8_t *ctx, void *arg) {
    static const uint8_t lamps[] = { 1, 1, 0, 0, 6, 6, 6, 6 }; (void)arg; ctx[0x17] = 1; bank = patch_now() / 4; bank_of = -1; if (ctx[0xd] == 0) bank_step(1); else if (ctx[0xd] == 1) bank_step(-1);
    for (int i = 0; i < 8; i++) led(10 + i, lamps[i], 0xffff, 0x3c); enter(bank_event, 25); return 0;
}
void bank_run(uint8_t *ctx) { (void)ctx; frame(draw_bank); }

/* ================ tuner ================ */
typedef struct { uint8_t mode, pad; uint16_t hz; } tset_t; typedef struct { char note; uint8_t octave, sharp, pad; float off; } tone_t;
static tset_t ts; static tone_t tn; static int t_ok, t_engine, t_led; static float cents; static int hush;
/* strings from the lowest, as MIDI numbers */
static const struct { const char *name; uint8_t n, s[7]; } TUNING[] = { { "Standard", 6, { 40, 45, 50, 55, 59, 64 } }, { "Drop D", 6, { 38, 45, 50, 55, 59, 64 } }, { "Half step down", 6, { 39, 44, 49, 54, 58, 63 } }, { "Whole step down", 6, { 38, 43, 48, 53, 57, 62 } }, { "Drop C", 6, { 36, 43, 48, 53, 57, 62 } },
    { "Open G", 6, { 38, 43, 50, 55, 59, 62 } }, { "Open D", 6, { 38, 45, 50, 54, 57, 62 } }, { "Open E", 6, { 40, 47, 52, 56, 59, 64 } }, { "DADGAD", 6, { 38, 45, 50, 55, 57, 62 } }, { "7 strings", 7, { 35, 40, 45, 50, 55, 59, 64 } }, { "Bass", 4, { 28, 33, 38, 43 } }, { "Bass, 5 strings", 5, { 23, 28, 33, 38, 43 } } };
enum { TUNINGS = sizeof TUNING / sizeof *TUNING };
static void note_name(int m, char *to) { static const char *const n[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" }; cpy(to, n[m % 12]); }
static float slide; static uint32_t slide_at;                                                /* the strobe: how far its bands have moved, in points */
static void strobe_step(void) {                                                              /* to the right when sharp, to the left when flat; still when in tune. 5 points a second for each cent, so a tenth of a cent still creeps; far off it goes no faster than the eye follows */
    uint32_t t = millis(); float dt = (float)(t - slide_at) * .001f; slide_at = t; if (!t_ok || dt > .25f) return; float v = 5 * cents, a = v < 0 ? -v : v; slide += v * 240 / (240 + a) * dt; while (slide < 0) slide += 96; while (slide >= 96) slide -= 96;
}
static void strobe_draw(int y, uint32_t c) {                                                 /* three rows of bands, each half as wide as the one above: the finer the row, the smaller the drift it shows */
    for (int r = 0; r < 3; r++) { int P = 96 >> r, half = P / 2; for (int x = 0; x < 460;) {
        float at = (float)x - slide; while (at < 0) at += 96; while (at >= (float)P) at -= (float)P; int on = at < (float)half; float left = (on ? (float)half : (float)P) - at; int w = (int)left; if (w < 1) {          /* a point shared by two bands */
            uint32_t a = on ? c : CARD, b = on ? CARD : c, m = 0; for (int k = 0; k < 24; k += 8) m |= (uint32_t)((float)(a >> k & 255) * left + (float)(b >> k & 255) * (1 - left)) << k; box(10 + x, y + 19 * r, 1, 17, m | (c & 0xff000000u)); x++; continue; }
        if (x + w > 460) w = 460 - x; box(10 + x, y + 19 * r, w, 17, on ? c : CARD); x += w; } }
}
static void draw_tuner(void) {
    static const char *const modes[] = { "Muted", "Effects off", "Playing" }, *const names[] = { "Sound", "Tuning", "Pitch of A" }; static const uint8_t semi[] = { 9, 11, 0, 2, 4, 5, 7 }; int t = clamp(tuner_tuning(), 0, TUNINGS - 1), strobe = tuner_strobe(), ns = TUNING[t].n;
    int m = t_ok ? 12 * (tn.octave + 1) + semi[tn.note - 'A'] + (tn.sharp == 1) : -99, near = 0; for (int i = 1; i < ns; i++) if (iabs(m - TUNING[t].s[i]) < iabs(m - TUNING[t].s[near])) near = i; int off = m - TUNING[t].s[near], other = t_ok && off && iabs(off) <= 3;          /* other: a string that belongs a few half tones away */
    char b[24], q[8]; int c10 = (int)(cents * 10 + (cents < 0 ? -.5f : .5f)), c1 = (c10 + (c10 < 0 ? -5 : 5)) / 10, good = t_ok && !other && iabs(c10) <= (strobe ? 5 : 15); page(90 + strobe); uint32_t ink = good ? GREEN : iabs(c1) > 15 ? ORANGE : BLUE;
    if (cell(9, (uint32_t)t + 1)) box(10, 6, 360, 32, BG);
    for (int i = 0; i < ns; i++) { int w = (354 - 4 * (ns - 1)) / ns, x = 10 + i * (w + 4), me = t_ok && i == near && iabs(off) <= 3; if (!cell(10 + i, hnum(hnum(TUNING[t].s[i], me ? good ? 3 : other ? 2 : 1 : 0), t))) continue; note_name(TUNING[t].s[i], q); chip(x, 6, w, 32, &F23, q, me ? good ? GREEN : other ? CARD : BLUE : CARD, me ? other ? ORANGE : NAVY : INK); }
    if (cell(1, (uint32_t)strobe + 1)) chip(376, 6, 94, 32, &F16, strobe ? "PARA: needle" : "PARA: strobe", CARD, INK);
    b[0] = t_ok ? tn.note : '-'; b[1] = t_ok && tn.sharp == 1 ? '#' : 0; b[2] = 0; if (cell(4, hnum(hash(2, b), good))) { box(170, 40, 140, 100, BG); text_mid(&F124, 170, 140, 134, b, good ? GREEN : t_ok ? INK : RAIL, BG); }
    b[0] = 0; if (t_ok) { if (good && !strobe) cpy(b, "In tune"); else if (strobe) { char *d = num(cpy(b, c10 < 0 ? "−" : c10 ? "+" : ""), iabs(c10) / 10); *d++ = '.'; cpy(num(d, iabs(c10) % 10), " cents"); } else cpy(num(cpy(b, c1 > 0 ? "+" : ""), c1), iabs(c1) == 1 ? " cent" : " cents"); } if (cell(5, hnum(hash(3, b), other))) { box(318, 72, 152, 40, BG); text(&F28, 322, 100, b, other ? DIM : ink, BG, 146); }
    b[0] = 0; if (other) { note_name(TUNING[t].s[near], q); cpy(cpy(b, off > 0 ? "Down to " : "Up to "), q); } else if (t_ok) cpy(b, good ? "" : c1 < 0 ? "Too low" : "Too high"); if (cell(6, hnum(hash(4, b), other))) { box(10, 72, 152, 40, BG); text_right(&F28, 158, 100, b, other ? ORANGE : ink, BG); }
    if (strobe) { if (cell(7, t_ok ? hnum(hnum(6, (int)(slide * 8)), (int)ink) : 1)) strobe_draw(143, !t_ok ? RAIL : ink); }
    else { int x = 240 + clamp(c10, -500, 500) * 220 / 500; if (cell(7, t_ok ? hnum(hnum(5, x), good + 2 * (ink == ORANGE)) : 1)) { box(10, 142, 460, 58, BG); for (int i = -10; i <= 10; i++) { int big = i % 5 == 0; box(239 + i * 22, big ? 150 : 158, 3, big ? 42 : 26, i ? big ? DIM : RAIL : good ? GREEN : INK); } if (t_ok) { round_box(x - 8, 144, 17, 52, 4, ink, BG); if (good) box(x - 1, 149, 3, 42, NAVY); } } }
    for (int i = 0; i < 3; i++) { if (!i) cpy(b, modes[ts.mode > 2 ? 2 : ts.mode]); else if (i == 1) cpy(b, TUNING[t].name); else cpy(num(b, ts.hz), " Hz"); if (!cell(20 + i, hash(7, b))) continue; int x = 10 + i * 155; round_box(x, 204, 150, 57, 6, CARD, BG); to_knob(i, ORANGE); text(&F16, x + 12, 223, names[i], DIM, CARD, 0); text(&F23, x + 12, 249, b, INK, CARD, 132); }
}
static void t_leds(void) { static const uint8_t c[] = { 1, 4, 2 }; if (t_led != ts.mode) { t_led = ts.mode; led(14, c[ts.mode > 2 ? 2 : ts.mode], 0, 0); } }
static void t_mode(int m) { m = clamp(m, 0, 2); tuner_mode_set(m); engine_set(m); }
static void t_ref(int d) { int h = clamp(ts.hz + d, 425, 455); tuner_ref_set(h); }
static int tuner_event(uint8_t *ctx, const ev_t *e) {
    (void)ctx; int f = e->idx - FOOT; if (e->type == ENC) { tuner_settings(&ts); if (!e->idx) tuner_strobe_set(!tuner_strobe()); if (e->idx == 2) tuner_tuning_set(wrap(tuner_tuning() + (e->val > 0 ? 1 : -1), TUNINGS)); if (e->idx == 1) t_mode(ts.mode + (e->val > 0 ? 1 : -1)); if (e->idx == 3) t_ref(clamp(e->val, -5, 5)); return 0; }
    if (e->type != KEY) return 1;
    if (e->idx == PARA || e->idx >= 0x90) { if (e->act == CLICK || e->act == HOLD) screen_go(SC_HOME, 0); return 0; }
    if (f < 0 || f > 7) return 1;
    tuner_settings(&ts); if (f == 4) { if (e->act == CLICK) t_mode(ts.mode < 2 ? ts.mode + 1 : 0); return 0; }
    if (f >= 6) { if (e->act == PRESS || e->act == HOLD || e->act == REPEAT) t_ref(f == 7 ? 1 : -1); return 0; }
    if (e->act == CLICK) screen_go(SC_HOME, 0);
    return 0;
}
int tuner_create(uint8_t *ctx, void *arg) {
    (void)arg; ctx[0x17] = 1; tuner_settings(&ts); t_engine = engine_get(); t_ok = 0; t_led = -1; hush = 99; cents = 0; for (int i = 0; i < 8; i++) led(10 + i, i < 6 ? 0 : 6, 0, 0);
    tuner_mode_set(ts.mode); engine_set(ts.mode); tuner_on(1); slide = 0; slide_at = millis(); enter(tuner_event, 30); return 0;
}
int tuner_exit(uint8_t *ctx) { (void)ctx; engine_set(t_engine); tuner_on(0); return leave(); }
void tuner_run(uint8_t *ctx) {
    (void)ctx; tuner_settings(&ts); t_leds(); tone_t n = { 0, 0, 0, 0, 0 }; int r = tuner_fft_read(&n); float c = n.off * .5f;
    if (!r && n.note >= 'A' && n.note <= 'G' && c >= -60 && c <= 60) { if (hush > 6 || n.note != tn.note || n.sharp != tn.sharp) cents = c; else cents += (c - cents) * .4f; tn = n; t_ok = 1; hush = 0; } else if (++hush > 6) t_ok = 0;      /* a dropped reading does not blank the picture */
    strobe_step(); frame(draw_tuner);
}

/* ================ too much for the processor ================ */
static uint8_t high[11];                                                                     /* the dearest block of each effect since the screen came up, per cent: that is what breaks the sound, the usual cost says little */
extern uint32_t over_cut(void); extern void over_seen(void);                                /* ../engine/actions.c: what was switched off to give the pedal its time back */
static int over_cost(int s) { int c = cost_now(s); return high[s] > c ? high[s] : c; }
static void draw_over(void) {
    char n[40], p[20]; uint32_t all = 1; for (int s = 0; s < 11; s++) all = all * 31 + high[s]; uint32_t off = over_cut(); all = all * 31 + off; page(95); if (!cell(1, all)) return; box(0, 0, W, HGT, BG); text(&F34, 10, 50, "Too much for the processor", RED, BG, 0); uint32_t used = 0;
    if (off) { int s = 0; while (!(off >> s & 1)) s++; now_title(s, n); int x = text(&F19, 10, 78, "Switched off: ", INK, BG, 0); x = text(&F19, x, 78, n, ORANGE, BG, 200); text(&F19, x, 78, off & (off - 1) ? " and more. Still on:" : ". Still on:", INK, BG, 470 - x); }
    else text(&F19, 10, 78, "The sound breaks up. Switch one of these off or take a lighter one:", INK, BG, 460);
    for (int r = 0; r < 3; r++) { int b = -1, bc = 0; for (int s = 0; s < 11; s++) { const about_t *a = about(s, fx_now(s)); if (slot_on(s) && a && over_cost(s) > bc && !(used >> s & 1)) { b = s; bc = over_cost(s); } } if (b < 0) break; used |= 1u << b; int y = 92 + r * 46; round_box(10, y, 460, 42, 4, CARD, BG); text(&F19, 22, y + 28, SLOTS[b], ORANGE, CARD, 0); now_title(b, n); text(&F28, 80, y + 31, n, INK, CARD, 240); per_cent(cpy(p, "up to "), bc); text_right(&F28, 458, y + 31, p, INK, CARD); }
    chip(10, 232, 460, 30, &F19, "Press anything to edit the patch", CARD, INK);
}
static int over_event(uint8_t *ctx, const ev_t *e) { (void)ctx; if (e->type == ENC) return 0; if (e->type != KEY) return 1; if (e->act == CLICK) screen_go(SC_EDIT, 0); return 0; }
int over_create(uint8_t *ctx, void *arg) { (void)arg; for (int s = 0; s < 11; s++) { peak_take(s); high[s] = 0; } ctx[0x17] = 1; for (int i = 0; i < 8; i++) led(10 + i, 0, 0, 0); enter(over_event, 10); return 0; }
void over_run(uint8_t *ctx) { (void)ctx; for (int s = 0; s < 11; s++) { int c = peak_take(s); if (c > high[s]) high[s] = (uint8_t)(c > 250 ? 250 : c); } frame(draw_over); }
int over_exit(uint8_t *ctx) { (void)ctx; over_seen(); return leave(); }
int any_exit(uint8_t *ctx) { (void)ctx; return leave(); }
#include "more.c"
#include "check.c"

void ui_register(void) {
    cpu_avg = 0; bank_of = -1; pick_at = -1; pos = 1;
    screen_register(SC_HOME, (void *)home_create, (void *)any_exit, (void *)home_run); screen_register(SC_EDIT, (void *)edit_create, (void *)any_exit, (void *)edit_run); screen_register(SC_MOVE, (void *)move_create, (void *)move_exit, (void *)move_run);
    screen_register(SC_SAVE, (void *)save_create, (void *)any_exit, (void *)save_run); screen_register(SC_TUNER, (void *)tuner_create, (void *)tuner_exit, (void *)tuner_run); screen_register(SC_BANK, (void *)bank_create, (void *)any_exit, (void *)bank_run); screen_register(SC_OVER, (void *)over_create, (void *)over_exit, (void *)over_run); more_register(); check_register();
}
#ifdef SIM
int sim_cost(int slot) { const about_t *a = about(slot, fx_now(slot)); return a ? a->cpu : 0; }
#endif
