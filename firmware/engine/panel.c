/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The front of the pedal: screens and the events that reach them, keys and footswitches, knobs, lamps, the display's sleep, the MIDI clock out. */
#include "core.h"
#include "engine.h"
#define PORTS ((const volatile uint8_t *)0x2025e430)                                         /* what the shift registers read, four bytes */

/* ---- events: from the scan (an interrupt), from MIDI, to the screen on show and, if it does not want them, to the layer below ---- */
enum { EVENTS = 64, SCREENS = 32 };
static ev_t ev_[EVENTS]; static volatile uint32_t ev_in, ev_out; static bind_t local[128], common[256]; static int nlocal, ncommon; static uint32_t shown_at, every = 100;
typedef int (*make_t)(uint8_t *, void *); typedef void (*run_t)(uint8_t *); static struct { make_t make; run_t leave, run; } scr[SCREENS]; static run_t layer; static uint8_t before;
#define NOW (*(volatile uint8_t *)0x803dcdfc)
#define CTX ((uint8_t *)0x803dee00)
void ui_post(int type, int idx, int act, int val) { uint32_t w = v_lock(); if (ev_in - ev_out < EVENTS) { ev_t *e = &ev_[ev_in % EVENTS]; e->type = (uint8_t)type; e->idx = (uint8_t)idx; e->act = (uint16_t)act; e->val = val; ev_in++; } v_unlock(w); }
void screen_register(int id, void *make, void *leave, void *run) { if ((unsigned)id < SCREENS) { scr[id].make = (make_t)make; scr[id].leave = (run_t)leave; scr[id].run = (run_t)run; } }
void screen_binds(const bind_t *t, int n) { n = lim(n, 0, 128); memcpy(local, t, sizeof *t * (unsigned)n); nlocal = n; } void screen_rate(int hz) { every = (uint32_t)(1000 / (hz > 0 ? hz : 10)); } int screen_before(void) { return before; }
void common_binds(const bind_t *t, int n) { n = lim(n, 0, 256); memcpy(common, t, sizeof *t * (unsigned)n); ncommon = n; } void common_run(void *f) { layer = (run_t)f; }
void screen_go(int id, void *arg) { int o = NOW; if (id == o || (unsigned)id >= SCREENS || !scr[id].make) return; if (scr[o].leave) scr[o].leave(CTX); before = (uint8_t)o; NOW = (uint8_t)id; nlocal = 0; scr[id].make(CTX, arg); }
void screen_back(void *arg) { screen_go(before, arg); } void screen_first(int id) { before = NOW = (uint8_t)id; nlocal = 0; if (scr[id].make) scr[id].make(CTX, 0); }
static int find(const bind_t *t, int n, const ev_t *e) { uint32_t k = e->type | (uint32_t)e->idx << 8 | (uint32_t)e->act << 16; for (; n--; t++) if (t->key == k) return t->fn ? t->fn(CTX, e) != 0 : 1; return 2; }        /* 0: done */
void ui_poll(void) {
    while (ev_out != ev_in) { ev_t e = ev_[ev_out % EVENTS]; __asm volatile("dmb"); ev_out++; if (find(local, nlocal, &e)) find(common, ncommon, &e); }
    uint32_t t = millis(); if (t - shown_at <= every) return; shown_at = t; if (layer) layer(CTX); int s = NOW; if (scr[s].run) scr[s].run(CTX);
}

/* ---- keys: 32 of them, looked at a hundred times a second. Told: 1 pressed (after 30 ms), 2 still down after 0.18 s, 4 held for 1.5 s, 5 again and again after 2.5 s, 3 let go before 1.5 s, 6 let go after. Two footswitches beside each other
 * pressed together tell as one key, | 0x80 */
enum { UP, DOWN, LONGER, SECOND, BOTH, BOTH_HELD, SPENT, WAIT };
static const uint8_t KEYMAP[32] = { 3, 2, 1, 0, 8, 7, 6, 5, 4, 9, 10, 11, 12, 13, 14, 15, 17, 16, 19, 18, 21, 20, 23, 22, 24, 25, 26, 27, 28, 29, 30, 31 };
static const struct { uint8_t key, with; } PAIR[] = { { 0x11, 0x15 }, { 0x15, 0x14 }, { 0x14, 0x17 }, { 0x17, 0x16 }, { 10, 13 } };
static struct { uint8_t n, is, with, other; } key_[32]; static uint16_t quiet_, tick_; static uint8_t awake = 255;        /* with, other: number + 1 */
#define RAW (*(volatile uint32_t *)0x2025e3a0)                                               /* the keys that are down */
static void said(int k, int act) { ui_post(2, KEYMAP[k & 31] | (k & 0x80), act, 0); quiet_ = 0; }
static void key_step(int k, int down) {
    if (down) {
        int n = ++key_[k].n, w = key_[k].with - 1;
        switch (key_[k].is) {
        case UP: if (n == 3) { key_[k].is = DOWN; said(k, 1); } return;
        case DOWN: if (w >= 0 && (key_[w].is == DOWN || (k < 14 && key_[w].is == LONGER && key_[w].n < 100))) { key_[w].other = (uint8_t)(k + 1); key_[w].is = BOTH; key_[k].is = SECOND; said(k | 0x80, 2); } else if (n == 18) { key_[k].is = LONGER; said(k, 2); } return;
        case LONGER: if (w >= 0 && k < 14 && n < 100 && (key_[w].is == DOWN || (key_[w].is == LONGER && key_[w].n < 100))) { key_[w].other = (uint8_t)(k + 1); key_[w].is = BOTH; key_[k].is = SECOND; said(k | 0x80, 2); return; }          /* BACK and SAVE need not come down together: a second apart will do, and SAVE does not save then */
            if (n == 150) said(k, 4); else if (n == 250) { said(k, 5); key_[k].n = 230; } return;
        case SECOND: if (n != 150 || w < 0 || key_[w].is != BOTH) return; if (key_[w].n >= 150) { key_[w].is = BOTH_HELD; said(k | 0x80, 4); } else key_[k].n = 149; return;
        } return;
    }
    int w = key_[k].with - 1, o = key_[k].other - 1;
    switch (key_[k].is) {
    case DOWN: case LONGER: said(k, key_[k].n < 150 ? 3 : 6); key_[k].is = UP; break;
    case SECOND: if (w < 0) break; if (key_[w].is == BOTH || key_[w].is == BOTH_HELD) { said(k | 0x80, key_[w].is == BOTH ? 3 : 6); key_[w].is = WAIT; key_[k].is = SPENT; } else if (key_[w].is == SPENT) key_[w].is = key_[k].is = UP; break;
    case BOTH: case BOTH_HELD: if (o >= 0) said(o | 0x80, key_[k].is == BOTH ? 3 : 6); key_[k].is = SPENT; break;
    case WAIT: if (o >= 0) key_[o].is = UP; key_[k].is = UP; break;
    }
    key_[k].n = key_[k].other = 0;
}

/* ---- the four knobs: a chip's counters, four steps to a click ---- */
static const uint32_t ENC_AT[4] = { 0x403c8000, 0x403cc000, 0x403d0000, 0x403d4000 }; static struct { int16_t rest; uint8_t still; } enc_[4];
static int turned_by(int i) {
    v_enc_at(ENC_AT[i]); int v = (int16_t)(enc_[i].rest + *(volatile int16_t *)(ENC_AT[i] + 8)), n = v / 4; v -= 4 * n; enc_[i].rest = (int16_t)v; if (!v || n) { enc_[i].still = 0; return n; }
    if (++enc_[i].still < 10) return 0; enc_[i].still = 0; enc_[i].rest = 0; return v >= 2 ? 1 : v <= -2 ? -1 : 0;        /* stopped between two clicks */
}

/* ---- lamps: up to three pins each, a colour is a sum of 1 red, 2 green, 4 blue; a pin at 0 lights ---- */
enum { LAMPS = 19 }; static const uint8_t PIN[LAMPS][3] = { { 36, 255, 255 }, { 37, 255, 255 }, { 38, 255, 255 }, { 39, 255, 255 }, { 46, 255, 255 }, { 47, 255, 255 }, { 35, 255, 255 }, { 32, 255, 255 }, { 33, 255, 255 }, { 34, 255, 255 }, { 25, 26, 27 }, { 30, 29, 28 }, { 19, 18, 17 }, { 20, 21, 22 }, { 9, 10, 11 }, { 14, 13, 12 }, { 3, 2, 1 }, { 4, 5, 6 }, { 45, 44, 255 } };
static struct { uint8_t colour, dark; uint16_t left, rate, at; } lamp[LAMPS];
static void lit_(int n, int colour) { for (int i = 0; i < 3; i++) if (PIN[n][i] != 255) v_out(PIN[n][i], ~colour >> i & 1); }
void led(int n, int colour, int blinks, int rate) { if ((unsigned)n >= LAMPS) return; uint32_t w = v_lock(); lamp[n].colour = (uint8_t)colour; lamp[n].dark = 0; lamp[n].left = (uint16_t)blinks; lamp[n].rate = (uint16_t)rate; lamp[n].at = 0; lit_(n, colour); v_unlock(w); }        /* rate in changes a minute... of half a beat: 30000 ms / rate */
static void lamps_step(int ms) { for (int n = 0; n < LAMPS; n++) if (lamp[n].left) { uint16_t a = (uint16_t)(ms * lamp[n].rate + lamp[n].at); if (a >= 30000) { a %= 30000; lamp[n].dark = !lamp[n].dark; lit_(n, lamp[n].dark ? 0 : lamp[n].colour); if (lamp[n].left != 0xffff) lamp[n].left--; } lamp[n].at = a; } }

/* ---- every 10 ms, from a timer interrupt ---- */
void display_on(int on) { v_out(0x2b, on); v_shift(); }
void panel_scan(void) {
    tick_++; for (int i = 0; i < 9; i++) if (v_adc_moved(i)) { ui_post(4, i, 0, v_adc(i)); quiet_ = 0; }
    if (tick_ % 10 == 0) {
        for (int i = 0; i < 4; i++) { int n = turned_by(i); if (n) { ui_post(3, i, 0, n); quiet_ = 0; } }
        if (tick_ >= 100) { tick_ = 0; int s = G.s.sleep, on = 1; if (s && s <= quiet_++) { quiet_ = (uint16_t)s; on = 0; } if (on != awake) { awake = (uint8_t)on; display_on(on); } }
    }
    lamps_step(10); v_shift(); uint32_t now = ~((uint32_t)PORTS[0] | (uint32_t)PORTS[1] << 8 | (uint32_t)PORTS[2] << 16 | (uint32_t)PORTS[3] << 24 | 0xcc008000u), was = RAW; RAW = now; for (int k = 0; k < 32; k++) if ((now | was) >> k & 1) key_step(k, (int)(now >> k & 1));
}
void clock_tick(void) {                                                                      /* 24 to the beat, from another timer, which is set anew for each */
    static float left; static const uint8_t f8[3] = { 0xf8 }; float t = 1.44e9f / (float)(tempo_get() * 24) + left; uint32_t n = (uint32_t)t; left = t - (float)n; v_gpt_at(0, n); int to = clock_out(); if (to & 1) midi_out(0, f8, 1); if (to & 2) midi_out(1, f8, 1);
}

void ui_register(void); int start_create(uint8_t *, void *); void start_run(uint8_t *); int start_exit(uint8_t *);
static int start_leave(uint8_t *c) { return start_exit(c); }
void panel_start(void) {
    for (int i = 0; i < 2 * W * HGT; i++) FBUF(0)[i] = 0xff000000u; __asm volatile("dsb"); v_lcd_init(FBUF(0), 0); shown_at = millis(); act_register(); ui_register(); screen_register(0, (void *)start_create, (void *)start_leave, (void *)start_run); screen_first(0);
    for (int i = 0; i < 4; i++) { struct { uint8_t a[16]; uint32_t mod, b, c, start; } e; memset(&e, 0, sizeof e); e.mod = 0xffffffffu; v_enc_init(ENC_AT[i], &e); v_enc_load(ENC_AT[i]); v_enc_at(ENC_AT[i]); }
    v_adc_init(0); for (unsigned i = 0; i < sizeof PAIR / sizeof *PAIR; i++) key_[PAIR[i].key].with = (uint8_t)(PAIR[i].with + 1); v_pit_init(0); v_pit_go(0, 10000, (void *)panel_scan); v_gpt_init(0); v_gpt_go(0, 24, (void *)clock_tick);
}
