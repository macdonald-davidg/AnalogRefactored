/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* What keys, footswitches, pedals and control changes do wherever a screen does not want them, and the lamps. */
#include "core.h"
#include "engine.h"
enum { ADC = 4, KEY = 2, CC = 16, PRESS = 1, CLICK = 3, HOLD = 4, REPEAT = 5, SC_LOOP = 10, SC_DRUM = 7, SC_SET = 4, SC_LOAD = 0x11, SC_CONTROL = 0x12, SC_CHECK = 0x13 };
#define SCREEN (*(volatile uint8_t *)0x803dcdfc)                                             /* the screen on show */
static void show(int id) { if (SCREEN != id) screen_go(id, 0); }
static void switched(int id, int v) { if (v >= 64) show(id); else if (SCREEN == id) screen_go(SC_HOME, 0); }
static void bank(uint8_t *ctx, int how) { ctx[0xd] = (uint8_t)how; if (how < 2 && bank_direct()) patch_select((patch_now() + (how ? -4 : 4)) & 255); else show(SC_BANK); }          /* 0 up, 1 down, 2 look */
static void act(uint8_t *ctx, int f) {                                                       /* the functions a footswitch can have */
    switch (f) {
    case 1: case 2: case 3: case 4: ctrl_press(f - 1); break; case 0x17: case 0x18: case 0x19: case 0x1a: ctrl_press(f - 0x13); break;
    case 5: show(SC_LOOP); break; case 6: drum_on_set(!drum_on()); break; case 7: show(SC_TUNER); break; case 8: tap(); break; case 0x15: show(SC_CONTROL); break; case 0x1b: loop_switch(); break;
    case 9: bank(ctx, 0); break; case 10: bank(ctx, 1); break; case 0x11: bank(ctx, 2); break; case 0xb: patch_select((patch_now() + 1) & 255); break; case 0xc: patch_select((patch_now() - 1) & 255); break;
    case 0xd: case 0xe: case 0xf: case 0x10: { int n = (patch_now() & ~3) + f - 0xd; if (n != patch_now()) patch_select(n); break; }
    case 0x12: drum_index_set((drum_index() + 1) % 100); break; case 0x13: drum_index_set((drum_index() + 99) % 100); break; case 0x14: exp1_page_set(!exp1_page()); break;
    case 0x1c: case 0x1d: case 0x1e: case 0x1f: scene_set(f - 0x1c); break; case 0x20: scene_step(1); break; case 0x21: scene_step(-1); break;
    }
}
static int pair(int a, int b) { return (a >= 0 && foot_function(a)) || (b >= 0 && foot_function(b)); }
static void feet(uint8_t *ctx, int k, int how) {                                             /* FS1 to FS8, two at the EXP 2 jack, pairs of two pressed together */
    static const int8_t with[8][2] = { { 16, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 }, { 16, 17 }, { 17, 18 }, { 18, 19 }, { 19, -1 } }; int one, two = 0, late = 0, n = k - 0x10;
    if ((unsigned)n < 8) { one = foot_function(2 * n); two = foot_function(2 * n + 1); late = two || pair(with[n][0], with[n][1]); }
    else if (k == 0x18 || k == 0x19) { if (jack_mode(1) < k - 0x17) return; one = exp2_foot_function(2 * (k - 0x18)); }
    else if (k == 0x90 || (k >= 0x94 && k <= 0x96)) { one = foot_function(k == 0x90 ? 16 : k - 0x83); late = 1; } else return;
    if (how < HOLD) { if (how == (late ? CLICK : PRESS)) act(ctx, one); return; }            /* a second function, or a pair, waits for the foot to leave */
    if (how == HOLD) act(ctx, two); else if (how == REPEAT && two >= 9 && two <= 0xc) act(ctx, two);
}
static void control(uint8_t *ctx, int c, int v) {                                            /* control changes, the numbers of the manual */
    int pc = lim(v, 0, 100), q = c >= 16 && c <= 21 ? quick_slot((c - 16) / 2) : NONE, k = q == NONE ? 0 : quick_knob((c - 16) / 2), on = v >= 64;
    switch (c) {
    case 7: vol_set(pc); break; case 11: exp_page_apply((float)pc * .01f, exp1_page()); break; case 13: exp1_page_set(on); break;
    case 16: case 18: case 20: if (q == SLOTS) vol_set(pc); else if (q == SLOTS + 1) tempo_set(40 + pc * 210 / 100, 0); else if (q >= 0) knob_part((float)pc * .01f, q, k); break;
    case 17: case 19: case 21: if (q == SLOTS) vol_set(lim(vol_get() + (on ? 1 : -1), 0, 100)); else if (q == SLOTS + 1) tempo_set(lim(tempo_get() + (on ? 1 : -1), 40, 250), 0); else if (q >= 0) knob_turn(q, k, on ? 1 : -1); break;
    case 22: patch_select((patch_now() - 4) & 255); break; case 23: patch_select((patch_now() + 4) & 255); break; case 24: act(ctx, 0xc); break; case 25: act(ctx, 0xb); break; case 26: case 27: case 28: ctx[0xd] = (uint8_t)(c == 26 ? 1 : c == 27 ? 0 : 2); show(SC_BANK); break;
    case 48: slot_set(PRE, on); break; case 57: slot_set(WAH, on); break; case 58: switched(SC_TUNER, v); break; case 59: switched(SC_LOOP, v); break; case 92: switched(SC_DRUM, v); break;
    case 60: if (!loop_armed()) { int s = loop_state(); if (s == 0) loop_do(4); else if (s == 3) loop_do(5); } break; case 61: { int s = loop_state(); if (s == 0 || s == 3) loop_arm(1); loop_auto_set(1); break; }
    case 62: { int s = loop_state(); if (!on) loop_do(1); else if (s == 4 || s == 5 || s == 1) loop_do(3); break; } case 63: loop_half_set(!on); break; case 64: loop_back_set(!on); break; case 65: loop_do(0); break; case 66: loop_rec_vol(pc); break; case 67: loop_play_vol(pc); break; case 68: loop_place_set(!on); break;
    case 69: case 70: case 71: case 72: ctrl_press(c - 69); break; case 76: case 77: case 78: case 79: ctrl_press(c - 72); break; case 80: if (v < 4) scene_set(v); else if (v < 6) scene_step(v == 4 ? 1 : -1); break; case 74: tempo_set(lim(v, 40, 250), 0); break; case 75: tap(); break;
    case 93: drum_on_set(on); break; case 94: drum_index_set(v); break; case 95: drum_vol_set(pc); break;
    default: if (c >= 49 && c <= 56) slot_set(c - 47, on);
    }
}
int act_event(uint8_t *ctx, const ev_t *e) {
    int k = e->idx, a = e->act; if (e->type == CC) { control(ctx, a, e->val); return 0; }
    if (e->type == ADC) { if (k == 0) master_set((float)e->val / 255.f); else if (SCREEN != SC_SAVE && (k == 7 || (k == 8 && !jack_mode(1)))) exp_apply(k - 7, (int16_t)e->val); return 0; }
    if (e->type != KEY) return 0; if (k == 0x8a) { if (a == HOLD) show(SC_CHECK); return 0; }          /* BACK and SAVE held: the hardware check */
    if (k >= 0x10) { feet(ctx, k, a); return 0; }
    if (k < 10) { if (a == HOLD) slot_set(k, !slot_on(k)); else if (a == CLICK) { static struct { uint8_t from, x, at, y; int v[2]; } to; int i = 0; while (i < 10 && chain_at(i) != k) i++; to.from = to.x = 1; to.at = (uint8_t)(i + 1); to.v[0] = to.v[1] = fx_now(k); screen_go(SC_EDIT, &to); } return 0; }
    if (k == 10 && (a == CLICK || a == HOLD)) show(SC_HOME); else if (k == 11 && a == CLICK) { if (SCREEN != SC_SAVE && SCREEN != 0xf) show(SC_SET); }
    else if (k == 12) { if (a == CLICK) drum_on_set(!drum_on()); else if (a == HOLD) show(SC_DRUM); } else if (k == 13) { if (a == CLICK) show(SC_SAVE); else if (a == HOLD) { char n[20]; copy(n, patch_name(), 20); patch_save(patch_now(), n); } }
    return 0;
}
static uint32_t cut_; uint32_t over_cut(void) { return cut_; } void over_seen(void) { cut_ = 0; }          /* what was switched off for want of time, until the screen that says so is left */
static int act_run(uint8_t *ctx) {                                                           /* several times a second, on every screen: the lamps; and the warning when effects take too long */
    static uint8_t lit[SLOTS], again = 1; static int was[8], state[8], page = NONE; static uint32_t at, over; int sc = SCREEN; uint32_t t = millis(), d = t - at; at = t;
    volatile float *m = (volatile float *)0x2025f360; if (sc != SC_LOAD) { if (m[1] < 1.31f) over = over > d ? over - d : 0; else { m[1] = 0; over += d; if (over > 1000) { over = 0; screen_go(SC_LOAD, 0); } } }
    { extern volatile uint32_t e_spare; uint32_t c = e_spare; if (c) { for (int s = 0; s < SLOTS; s++) if (c >> s & 1 && slot_on(s)) { slot_set(s, 0); cut_ |= 1u << s; } if (cut_ && sc != SC_LOAD) { over = 0; screen_go(SC_LOAD, 0); } } }          /* the audio block has taken them out already (frame.c, relief) */
    if (sc == 8) { again = 1; return 0; }
    for (int s = 0; s < 10; s++) { int on = slot_on(s) && !slot_none(s); if (on != lit[s] || again) { lit[s] = (uint8_t)on; led(s, on, 0, 0); } }
    if (sc != SC_BANK && sc != SC_LOOP && sc != SC_LOAD && sc != SC_TUNER && sc != SC_CONTROL) {
        int all = again || ctx[0x17] == 1;
        for (int n = 0; n < 8; n++) {                                                        /* 1 red, 2 green, 3 their sum, 4 blue and so on; a Ctrl: the colour of its first block that is on, 3 with all of them off, dark with nothing behind it */
            int f = foot_function(2 * n), c = f >= 1 && f <= 4 ? f - 1 : f >= 0x17 && f <= 0x1a ? f - 0x13 : NONE, v = f == 8 ? tempo_get() : f == 0x1b ? loop_is_on() : f == 0x14 ? exp1_page() : c >= 0 ? ctrl_lit(c) : f >= 0xd && f <= 0x10 ? (patch_now() & 3) == f - 0xd : f >= 0x1c && f <= 0x1f ? scene_now() == f - 0x1c : NONE;
            if (!all && was[n] == f && state[n] == v) continue; was[n] = f; state[n] = v; if ((unsigned)f > 0x21 || f == 0x16) continue;
            if (f == 8) { for (int i = 0; i < 8; i++) if (was[i] == 8) { led(10 + i, 4, 0xffff, v); state[i] = v; } continue; }          /* all in step */
            led(10 + n, c >= 0 ? v < 0 ? 0 : v ? LAMP_BLOCK[v - 1] : 3 : f == 0x14 ? v ? 1 : 2 : f == 0x1b && !v ? 3 : ((f >= 0xd && f <= 0x10) || (f >= 0x1c && f <= 0x1f)) && !v ? 0 : LAMP_FOOT[f], 0, 0);
        }
        ctx[0x17] = 0;
    }
    again = 0; int p = exp1_page(); if (p != page) { page = p; led(18, p ? 1 : 2, 0, 0); } return 0;
}
/* ---- MIDI: what the reader in midi.c passes on ---- */
void common_binds(const bind_t *t, int n); void common_run(void *f);
void midi_out(int port, const uint8_t *m, int n) {
    uint32_t w = v_lock(); if (!port) v_din(0, m, n); else { uint8_t p[4] = { (uint8_t)(*m == 0xf3 ? 2 : *m == 0xf2 ? 3 : *m >> 4), m[0], (uint8_t)(n > 1 ? m[1] : 0), (uint8_t)(n > 2 ? m[2] : 0) }; v_usb_out(p, 4); } v_unlock(w);
}
void midi_rest(int kind, int port, int ch, const uint8_t *m, int n) {
    static uint8_t bank_no, high; midi_out(0, m, n); midi_out(1, m, n); if ((kind != 3 && kind != 4) || !((midi_source() + 1) >> port & 1) || (midi_ch(port) && midi_ch(port) != ch + 1)) return;
    int a = m[1] & 127, b = m[2] & 127; if (kind == 4) { a |= bank_no << 7; if (a < 256) patch_select(a); return; }
    if (a == 0) bank_no = (uint8_t)b; else if (a == 73) high = (uint8_t)b; else ui_post(CC, 0xb0, a, a == 74 ? high << 7 | b : b);
}
void midi_send(int ch, int c, int v) {                                                        /* to the sockets whose channel fits; from 128 on a program change */
    if (ch <= 0) return; int pc = c >= 128; uint8_t m[3] = { (uint8_t)((pc ? 0xc0 : 0xb0) | ((ch - 1) & 15)), (uint8_t)((pc ? v : c) & 127), (uint8_t)(v & 127) }; for (int p = 0; p < 2; p++) if (!midi_ch(2 + p) || midi_ch(2 + p) == ch) midi_out(p, m, pc ? 2 : 3);
}
/* ---- taking over ---- */
void act_register(void) {
    static bind_t t[190]; int n = 0; static const uint8_t how[4] = { PRESS, CLICK, HOLD, REPEAT };
#define BIND(type, idx, a) (t[n].key = (uint32_t)(type) | (uint32_t)(idx) << 8 | (uint32_t)(a) << 16, t[n++].fn = act_event)
    for (int i = 0; i < 9; i++) BIND(ADC, i, 0); for (int i = 0; i < 4; i++) { for (int k = 0; k < 8; k++) BIND(KEY, 0x10 + k, how[i]); if (i == 1 || i == 2) for (int k = 0; k < 14; k++) BIND(KEY, k, how[i]); }
    BIND(KEY, 0x8a, HOLD); BIND(KEY, 0x18, PRESS); BIND(KEY, 0x19, PRESS); BIND(KEY, 0x90, CLICK); for (int k = 0x94; k < 0x97; k++) BIND(KEY, k, CLICK); for (int c = 1; c < 96; c++) BIND(CC, 0xb0, c); common_binds(t, n); common_run((void *)act_run);
}
