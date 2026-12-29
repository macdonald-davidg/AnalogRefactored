/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Patches, settings and everything that turns them. What the flash holds stays as it was, so going back to the original firmware stays possible; the editor on the computer hears of each change as before. */
#include "core.h"
#include "engine.h"
#include "../effects/sdk/eq.h"
#include "gen/drum_names.h"
void go(int, int); void quick_tell(int);
void exp1_page_set(int page); void exp_page_apply(float x, int page);
static void keep(void) { G.dirty = 1; }                                                      /* settings go to the flash a moment later */

/* ---- settings ---- */
#define GET(name, x) int name(void) { return x; }
#define SET(name, x, how, sub) void name(int v) { x = how; keep(); if (sub) tell(0x1008, sub, x); }
GET(view_get, G.s.view) SET(view_set, G.s.view, (uint8_t)v, 0x28) GET(sleep_get, G.s.sleep) SET(sleep_set, G.s.sleep, (uint16_t)v, 0) GET(mute_moving, G.s.mute_moving) SET(mute_moving_set, G.s.mute_moving, (uint8_t)v, 0)
int scheme_get(void) { return G.s.ours[2] < 7 ? G.s.ours[2] : 0; } void scheme_set(int n) { G.s.ours[2] = (uint8_t)lim(n, 0, 6); keep(); }          /* colours of the display; a byte nothing else uses (0x24b) */
int tuner_tuning(void) { return G.s.ours[1] & 31; } int tuner_strobe(void) { return G.s.ours[1] >> 7; } void tuner_tuning_set(int n) { G.s.ours[1] = (uint8_t)((G.s.ours[1] & 0x80) | (n & 31)); keep(); } void tuner_strobe_set(int on) { G.s.ours[1] = (uint8_t)((G.s.ours[1] & 31) | (on ? 0x80 : 0)); keep(); }          /* 0x24a: strings the tuner shows, and which picture */
GET(bright, G.s.bright) void bright_set(int v) { v = lim(v, 0, 100); G.s.bright = (uint8_t)v; v_light(2, v); keep(); }
GET(auto_cab, G.s.auto_cab) SET(auto_cab_set, G.s.auto_cab, (uint8_t)v, 0x24)
GET(input_level, G.s.in_level) SET(input_level_set, G.s.in_level, (int8_t)lim(v, -20, 20), 1) GET(rec_level, G.s.rec) SET(rec_level_set, G.s.rec, (int8_t)lim(v, -20, 20), 5) GET(mon_level, G.s.mon) SET(mon_level_set, G.s.mon, (int8_t)lim(v, -20, 20), 9)
GET(aux_usb, G.s.aux_usb) SET(aux_usb_set, G.s.aux_usb, v != 0, 8) GET(input_type, G.s.in_type) void input_type_set(int v) { G.s.in_type = (uint8_t)lim(v, 0, 3); go(1, 0); keep(); tell(0x1008, 2, G.s.in_type); }
int no_cab(int side) { return (unsigned)side < 2 ? G.s.no_cab[side] : 0; } void no_cab_set(int side, int on) { if ((unsigned)side < 2) { G.s.no_cab[side] = (uint8_t)on; keep(); tell(0x1008, 3 + side, on & 255); } }
int rec_wet(int side) { return (unsigned)side < 2 ? G.s.rec_wet[side] : 0; } void rec_wet_set(int side, int on) { if ((unsigned)side < 2) { G.s.rec_wet[side] = on != 0; keep(); tell(0x1008, 6 + side, on != 0); } }
GET(usb_legacy, G.s.usb_mode) void usb_legacy_set(int v) { v = v != 0; if (G.s.usb_mode == v) return; G.s.usb_mode = (uint8_t)v; keep(); v_usb_mode(v); }
GET(bank_direct, G.s.bank_direct) SET(bank_direct_set, G.s.bank_direct, (uint8_t)v, 0x23) GET(foot_mode, G.s.foot_mode) void foot_mode_set(int v) { if ((unsigned)v < 3) { G.s.foot_mode = (uint8_t)v; keep(); tell(0x1008, 0x18, v); } }
int foot_get(int mode, int n) { return (unsigned)mode < 3 && (unsigned)n < 20 ? G.s.foot[mode][n] : 0; } int foot_function(int n) { return foot_get(G.s.foot_mode, n); }
void foot_set(int mode, int n, int f) { if ((unsigned)mode < 3 && (unsigned)n < 20) { G.s.foot[mode][n] = (int8_t)f; keep(); tell(0x100f, mode, n | (f & 255) << 8); } }
int exp2_foot_function(int n) { return (unsigned)n < 8 ? G.s.foot2[n] : 0; } void exp2_foot_set(int n, int f) { if ((unsigned)n < 8) { G.s.foot2[n] = (int8_t)f; keep(); tell(0x1008, 0x1f + n, f); } }
GET(exp_curve, G.s.curve) void exp_curve_set(int v) { if ((unsigned)v < 3) { G.s.curve = (int8_t)v; keep(); } } int jack_mode(int port) { return (unsigned)port < 2 ? G.s.jack[port] : 0; }
void jack_mode_set(int port, int m) { if ((unsigned)port < 2) { G.s.jack[port] = (int8_t)m; keep(); tell(0x1008, 0xc, m); } }
GET(midi_source, G.s.midi_src) void midi_source_set(int v) { if ((unsigned)v < 3) { G.s.midi_src = (uint8_t)v; keep(); tell(0x1008, 0xe, v); } } GET(clock_source, G.s.clk_src) void clock_source_set(int v) { if ((unsigned)v < 5) { G.s.clk_src = (uint8_t)v; keep(); tell(0x1008, 0x13, v); } }
GET(clock_out, G.s.clk_out) void clock_out_set(int v) { if ((unsigned)v < 5) { G.s.clk_out = (uint8_t)v; keep(); tell(0x1008, 0x14, v & 1); tell(0x1008, 0x15, v >> 1 & 1); } }
int midi_ch(int which) { return (unsigned)which < 4 ? G.s.midi_ch[which] : 0; } void midi_ch_set(int which, int c) { if ((unsigned)which < 4) { G.s.midi_ch[which] = (int16_t)(c = lim(c, 0, 16)); keep(); tell(0x1008, 0xf + which, c); } }
void midi_msg(int n, void *to) { if (to && (unsigned)n < 30) memcpy(to, G.s.msg[n], 3); } void midi_msg_set(int n, const void *from) { if (from && (unsigned)n < 30) { memcpy(G.s.msg[n], from, 3); keep(); } }
void tuner_settings(void *to) { if (to) { ((uint8_t *)to)[0] = G.s.tuner_mode; ((uint16_t *)to)[1] = G.s.ref; } } SET(tuner_mode_set, G.s.tuner_mode, (uint8_t)v, 0) SET(tuner_ref_set, G.s.ref, (uint16_t)v, 0)
float master_get(void) { return *(float *)(0x2025fb70 + 0x2ec); } void master_set(float v) { *(volatile float *)(0x2025fb70 + 0x2ec) = v > 1 ? 1 : v < .005f ? 0 : v; }        /* the volume knob */
int tuner_fft_read(void *to) { uint8_t *t = to; const volatile uint8_t *o = TUNE_OUT; t[0] = o[4]; t[1] = o[5]; t[2] = o[7]; ((float *)to)[1] = RF(o, 8) * 2; return o[12] ? 0 : -1; } void tuner_on(int on) { *(volatile uint8_t *)0x2025e198 = (uint8_t)on; }
GET(engine_get, G.engine) void engine_set(int m) { if ((unsigned)m < 3) { G.engine = (uint8_t)m; go(2, 1); } }          /* 0 silent, 1 without effects, 2 with */

/* ---- global EQ: 31 values, switch, frequency, Q and gain by band ---- */
static const struct { float lo, hi, step; } EQK[4] = { { 0, 1, 1 }, { 20, 20000, 1 }, { .1f, 10, .1f }, { -20, 20, 1 } };
void geq_put(int k, float v);
static int eq_kind(int k) { return k < 3 ? k : k == 30 ? 4 : (k - 3) & 3; }                  /* 0 switch, 1 Hz, 2 Q, 3 dB, 4 the level at the end */
GET(geq_on, G.s.geq_on) void geq_on_set(int on) { if (G.s.geq_on != on) { G.s.geq_on = (uint8_t)on; keep(); tell(0x1008, 0x1e, on); } }
float geq_get(int k) { return (unsigned)k < 32 ? G.s.geq[k] : 0; } float geq_min(int k) { return (unsigned)k > 29 ? 0 : k == 1 ? 19 : EQK[eq_kind(k)].lo; } float geq_max(int k) { return (unsigned)k > 30 ? 0 : k == 30 ? 100 : k == 28 ? 20001 : EQK[eq_kind(k)].hi; }        /* 19 and 20001 Hz: the cuts off */
void geq_step(int k, int n) {
    if ((unsigned)k > 30) return; float st = k == 30 ? 1 : EQK[eq_kind(k)].step; if (k == 24 || k == 28) st = -st;           /* the highs' frequencies turn the other way, as they always did */
    geq_put(k, G.s.geq[k] + st * (float)n);
}
void geq_put(int k, float v) {
    if ((unsigned)k > 30 || !(v == v)) return; G.s.geq[k] = limf(v, geq_min(k), geq_max(k)); keep(); struct { uint16_t kind, size, k, pad; float v; } m = { 0x1005, 8, (uint16_t)k, 0, G.s.geq[k] }; editor_tell(&m, 12, 0x12);
}
int geq_text(int k, char *to, int len) {
    if ((unsigned)k > 30) return -1; int d = eq_kind(k); float v = G.s.geq[k]; if (d == 0) return copy(to, v >= .5f ? "ON" : "OFF", len);
    if ((k == 1 && v < 20) || (k == 28 && v > 20000)) return copy(to, "OFF", len); return in_units(v, d == 2, d == 1 ? "Hz" : d == 3 ? "dB" : "", to, len);
}

/* ---- drums and looper: their control bytes (engine.h) and what is kept of them ---- */
static void loop_tempo(int bpm) { R16(LOOP_CTL, 0x3a) = (uint16_t)bpm; RF(LOOP_CTL, 0x3c) = 60.f / (float)bpm; R8(LOOP_CTL, 0x39) = 0; }
static void loop_flag(int bit, int on) { uint8_t b = R8(LOOP_CTL, 0x38); R8(LOOP_CTL, 0x38) = (uint8_t)(on ? b | bit : b & ~bit); R8(LOOP_CTL, 0x39) = 0; }
static void drum_tempo(void) { if (G.s.drum_bpm < 20) G.s.drum_bpm = 120; R16(DRUM_CTL, 4) = G.s.drum_bpm; loop_tempo(G.s.drum_bpm); tell(0x1001, 2, G.s.drum_bpm); }
static void drum_pick(int g, int s) { g = lim(g, 0, 7); s = lim(s, 0, FIRST[g + 1] - FIRST[g] - 1); G.s.genre = (int16_t)g; G.s.style = (int16_t)s; R16(DRUM_CTL, 2) = (uint16_t)(FIRST[g] + s); }
GET(drum_on, G.drum_on) void drum_get(void *to) { if (to) memcpy(to, &G.s.genre, 8); } const char *drum_genre(int g) { return GENRE[lim(g, 0, 7)]; } const char *drum_style(int g, int s) { g = lim(g, 0, 7); return STYLE[FIRST[g] + lim(s, 0, FIRST[g + 1] - FIRST[g] - 1)]; } int drum_styles(int g) { return (unsigned)g < 8 ? FIRST[g + 1] - FIRST[g] : 0; }
void drum_genre_set(int g) { drum_pick(g, 0); keep(); tell(0x1001, 0, R16(DRUM_CTL, 2)); } void drum_style_set(int s) { drum_pick(G.s.genre, s); keep(); tell(0x1001, 0, R16(DRUM_CTL, 2)); }
void drum_index_set(int n) { if ((unsigned)n > 99) return; int g = 0; while (n >= FIRST[g + 1]) g++; drum_pick(g, n - FIRST[g]); keep(); tell(0x1001, 0, n); } int drum_index(void) { return R16(DRUM_CTL, 2); }
void drum_on_set(int on) { on = on != 0; if (G.drum_on == on) return; G.drum_on = (uint8_t)on; R8(DRUM_CTL, 1) = (uint8_t)on; loop_flag(2, on); tell(0x1011, 0, on); }
void drum_vol_set(int v) { if ((unsigned)v < 101) { G.s.drum_vol = (uint8_t)v; keep(); R8(DRUM_CTL, 0) = (uint8_t)v; tell(0x1001, 1, v); } }
static void patch_tempo_tell(void) { tell(6, 1, G.p.bpm); }
void drum_bpm_set(int bpm) { if (G.s.follow && G.s.clk_src && G.s.clk_src != 4) return; bpm = lim(bpm, 20, 400); G.s.drum_bpm = (uint16_t)bpm; if (G.s.follow) { G.p.bpm = (uint16_t)bpm; patch_touch(1); patch_tempo_tell(); } keep(); drum_tempo(); }
void drum_follow_set(int on) { G.s.follow = on != 0; if (on) { G.s.drum_bpm = G.p.bpm; drum_tempo(); } keep(); }
void loop_get(void *to) { uint8_t *b = to; if (b) { memcpy(b, &G.s.rec_vol, 6); b[3] = !b[3]; } } SET(loop_auto_set, G.s.autorec, (uint8_t)v, 0)
void loop_rec_vol(int v) { if ((unsigned)v < 101) { G.s.rec_vol = (uint8_t)v; keep(); R8(LOOP_CTL, 0x14) = (uint8_t)v; } } void loop_play_vol(int v) { if ((unsigned)v < 101) { G.s.play_vol = (uint8_t)v; keep(); R8(LOOP_CTL, 0x15) = (uint8_t)v; } }
static void loop_place(int post) { R8(LOOP_CTL, 5) = (uint8_t)post; R8(LOOP_CTL, 4) = post ? 2 : 1; } void loop_place_set(int post) { G.s.post = (int8_t)post; keep(); loop_place(post); }
static void loop_long(int stereo) { if ((R32(LOOP_CTL, 0xf0) != 0) != stereo) R8(LOOP_CTL, 0x48) = 1; } void loop_long_set(int on) { G.s.stereo = !on; keep(); loop_long(!on); } void loop_sync_set(int on) { G.s.sync = on != 0; keep(); loop_flag(1, on); }
GET(loop_armed, R8(LOOP_CTL, 0xf4) != 0) GET(loop_state, R8(LOOP_CTL, 1)) GET(loop_half, (int8_t)R8(LOOP_CTL, 6)) GET(loop_back, R8(LOOP_CTL, 7) != 0) void loop_do(int c) { R8(LOOP_CTL, 0) = (uint8_t)(1 << c); }
void loop_arm(int on) { uint32_t w = v_lock(); if (on) R32(LOOP_CTL, 0xf8) = 0; R8(LOOP_CTL, 0xf4) = on != 0; v_unlock(w); } void loop_half_set(int on) { if (on < 2) R8(LOOP_CTL, 6) = (uint8_t)on; } void loop_back_set(int on) { R8(LOOP_CTL, 7) = (uint8_t)on; }
static int loop_time(int n) { int c = (int8_t)R8(LOOP_CTL, 8); return (int)((float)(n / (c ? c : 1)) / 44.1f); }
int loop_length(void) { return loop_time(R32(LOOP_CTL, 0x30)); } int loop_ms(void) { int n = R32(LOOP_CTL, 0x34), s = R8(LOOP_CTL, 1); return loop_time(R8(LOOP_CTL, 0xb) && (s == 3 || s == 5) ? R32(LOOP_CTL, 0x30) - n : n); }

/* ---- the patch: volume, balance, tempo, order, switches ---- */
GET(vol_get, G.p.vol) void vol_set(int v) { if ((unsigned)v < 101) { if (G.p.vol != v || scene_all()) scene_turned(SLOTS, 0); G.p.vol = (uint8_t)v; tell(6, 0, v); patch_touch(1); } } GET(pan_get, G.p.pan) void pan_set(int v) { if (v >= -100 && v <= 100) { G.p.pan = (int8_t)v; tell(6, 6, v); patch_touch(1); } }
GET(tempo_get, G.p.bpm) void tempo_set(int bpm, int from_midi) {
    if (G.s.clk_src < 5 && (G.s.clk_src == 4 || (G.s.clk_src != 0) == (from_midi != 0))) { G.p.bpm = (uint16_t)lim(bpm, 20, 400); patch_touch(1); if (G.s.follow) { G.s.drum_bpm = G.p.bpm; keep(); drum_tempo(); } }
    patch_tempo_tell();                                                                      /* also when refused: the editor puts its own figure right */
}
void tap(void) {                                                                             /* the middle of the last taps that agree */
    static uint32_t last; static uint16_t gap[4]; static int n; uint32_t t = millis(), d = t - last; last = t; if (d < 200 || d > 2000) { n = 0; return; }
    if (n && (d * 5 < gap[(n - 1) & 3] * 4u || d * 4 > gap[(n - 1) & 3] * 5u)) n = 0;
    gap[n & 3] = (uint16_t)d; n++; if (n > 1000) n -= 500; int m = n < 4 ? n : 4; uint32_t s = 0; for (int i = 0; i < m; i++) s += gap[i]; tempo_set(lim((int)((60000u * (uint32_t)m + s / 2) / s), 40, 250), 0);
}
int slot_on(int s) { return (unsigned)s < SLOTS ? G.p.on >> s & 1 : 0; }
void rings(void); void scenes_open(int n); int patch_put(int n);                              /* scenes.c */
static void slots_heard(uint32_t which) { rings(); if (G.follow) G.on = G.p.on; for (int s = 0; s < SLOTS; s++) if (which >> s & 1) tell(0x15, s | slot_on(s) << 8, 0); }          /* the audio block fades each one over by itself: no gap */
/*where page A moves the volume and page B the wah, exactly one of the two blocks is on, the one of the page in use, whatever switched it: toe, key, footswitch, MIDI, editor, a stored patch */
enum { WAH_ = 1 << WAH, VOL_ = 1 << VOL };
static int linked(void) { int a = 0, b = 0; for (int i = 0; i < 3; i++) { a |= G.p.foot[0][i].slot == VOL; b |= G.p.foot[1][i].slot == WAH; } return a && b; }
static int allowed(int page) { return page && !(linked() && slot_none(WAH)); }           /* without a wah in its block the treadle stays on the volume: the toe switch would only make it loud */
void wah_gone(void) { if (G.p.page == 1 && !allowed(1)) exp1_page_set(0); }
static uint32_t paired(uint32_t on, int page) { return (on & ~(uint32_t)(WAH_ | VOL_)) | (page ? WAH_ : VOL_); }
void slot_set(int s, int on) { if ((unsigned)s >= SLOTS) return; uint32_t b = 1u << s; if ((s == WAH || s == VOL) && linked()) { int page = allowed((s == WAH) == (on != 0)); if (G.p.page != page) exp1_page_set(page); G.p.on = paired(G.p.on, page); slots_heard(WAH_ | VOL_); patch_touch(1); return; }
     G.p.on = on ? G.p.on | b : G.p.on & ~b; slots_heard(b); patch_touch(1); }
int ctrl_on(int c) { return (unsigned)c < 8 ? G.p.ctrl_on[c] : 0; } int ctrl_has(int c, int s) { return (unsigned)c < 8 && (unsigned)s < SLOTS ? G.p.ctrl[c] >> s & 1 : 0; }
/* what CTRL c shows, from its blocks as they are now, whatever switched them: 0 all off, 1 + the first one that is on, -1 no effect behind it. Wah and volume linked: one of them is always on, so the wah alone counts */
int ctrl_lit(int c) { int any = 0; for (int s = 0; s < SLOTS; s++) { if (!ctrl_has(c, s) || slot_none(s) || (s == VOL && linked() && ctrl_has(c, WAH) && !slot_none(WAH))) continue; any = 1; if (slot_on(s)) return 1 + s; } return any ? 0 : -1; }
void ctrl_tell(int c) { struct { uint16_t kind, size; uint8_t c, on; uint16_t pad; uint32_t has; } m = { 0xf, 8, (uint8_t)c, G.p.ctrl_on[c], 0, G.p.ctrl[c] }; editor_tell(&m, 12, 0x12); }
void ctrl_press(int c) { if ((unsigned)c > 7) return; uint32_t m = G.p.ctrl[c] & 0x7ff; G.p.on ^= m; G.p.ctrl_on[c] = !G.p.ctrl_on[c]; int page = G.p.page, two = m & (WAH_ | VOL_) && linked(); if (two) { page = allowed(m & WAH_ ? (G.p.on & WAH_) != 0 : !(G.p.on & VOL_)); G.p.on = paired(G.p.on, page); m |= WAH_ | VOL_; }
    slots_heard(m); if (two && page != G.p.page) exp1_page_set(page); ctrl_tell(c); patch_touch(1); }
void ctrl_has_set(int c, int s, int on) { if ((unsigned)c > 7 || (unsigned)s >= SLOTS) return; uint32_t b = 1u << s; G.p.ctrl[c] = on ? G.p.ctrl[c] | b : G.p.ctrl[c] & ~b; ctrl_tell(c); patch_touch(1); }
void order_tell(void) { struct { uint16_t kind, size, patch; uint8_t pos[2], order[12]; } m = { 8, 16, G.s.patch, { G.p.loop_pos[0], G.p.loop_pos[1] }, { 0 } }; memcpy(m.order, G.p.order, SLOTS); editor_tell(&m, 20, 0x12); }
int chain_at(int i) { return (unsigned)i < SLOTS ? G.p.order[i] : 0; }
void chain_move(int from, int to) { if ((unsigned)from >= SLOTS || (unsigned)to >= SLOTS) return; uint8_t v = G.p.order[from]; for (; from < to; from++) G.p.order[from] = G.p.order[from + 1]; for (; from > to; from--) G.p.order[from] = G.p.order[from - 1]; G.p.order[to] = v; patch_touch(1); go(1, 0); order_tell(); }
int loop_pos(int w) { return (unsigned)w < 2 ? G.p.loop_pos[w] : 0; }                        /* the effects loop: 0 send, 1 return */
void loop_pos_set(int w, int p) { if ((unsigned)w > 1) return; p = lim(p, w ? G.p.loop_pos[0] : 0, w ? SLOTS : G.p.loop_pos[1]); if (G.p.loop_pos[w] == p) return; G.p.loop_pos[w] = (uint8_t)p; patch_touch(1); order_tell(); go(1, 0); }
int loop_level(int w) { return (unsigned)w < 2 ? G.p.loop_level[w] : 0; } void loop_level_set(int w, int v) { if ((unsigned)w > 1) return; v = lim(v, 0, 100); if (G.p.loop_level[w] == v) return; G.p.loop_level[w] = G.loop_level[w] = (uint8_t)v; patch_touch(1); tell(6, 3 + w, v); }
GET(loop_mode, G.p.loop_mode) void loop_mode_set(int m) { if ((unsigned)m > 3 || G.p.loop_mode == m) return; G.p.loop_mode = G.loop_mode = (uint8_t)m; patch_touch(1); tell(6, 5, m); }          /* 0 parallel, 1 series; 2 more: switched off, and it comes back as it was */
int loop_is_on(void) { return !(G.p.loop_mode & 2); } void loop_switch(void) { loop_mode_set((G.p.loop_mode & 3) ^ 2); }
int quick_slot(int n) { return (unsigned)n < 3 ? G.p.quick_slot[n] : 0; } int quick_knob(int n) { return (unsigned)n < 3 ? G.p.quick_knob[n] : 0; } void quick_set(int n, int s, int k) { if ((unsigned)n > 2) return; G.p.quick_slot[n] = (int8_t)s; G.p.quick_knob[n] = (int8_t)k; quick_tell(n); patch_touch(1); }

/* ---- expression pedals: pages A and B of the built-in one, page 2 the jack ---- */
static foot_t *foot(int page, int n) { return (unsigned)page < 3 && (unsigned)n < 3 ? &G.p.foot[page][n] : 0; }
int exp_slot(int p, int n) { foot_t *f = foot(p, n); return f ? f->slot : 0; } int exp_knob(int p, int n) { foot_t *f = foot(p, n); return f ? f->knob : 0; } float exp_min(int p, int n) { foot_t *f = foot(p, n); return f ? f->lo : 0; } float exp_max(int p, int n) { foot_t *f = foot(p, n); return f ? f->hi : 0; }
static void bound(int p, int n, float v, int hi) {                                           /* the same knob twice on a page has one range */
    foot_t *f = foot(p, n); if (!f || (unsigned)f->slot >= SLOTS || f->knob < 0) return; int s = f->slot, k = f->knob; v = limf(v, knob_min(s, k), knob_max(s, k));
    for (int i = 0; i < 3; i++) { f = foot(p, i); if (f->slot == s && f->knob == k) { if (hi) f->hi = v; else f->lo = v; exp_tell(p, i); } } patch_touch(1);
}
void exp_min_set(float v, int p, int n) { bound(p, n, v, 0); } void exp_max_set(float v, int p, int n) { bound(p, n, v, 1); }
void exp_min_turn(int p, int n, int d) { foot_t *f = foot(p, n); if (f) bound(p, n, knob_far(f->lo, f->slot, f->knob, d), 0); } void exp_max_turn(int p, int n, int d) { foot_t *f = foot(p, n); if (f) bound(p, n, knob_far(f->hi, f->slot, f->knob, d), 1); }
void exp_set(int p, int n, int s, int k) {
    foot_t *f = foot(p, n); if (!f || s >= SLOTS || k >= KNOBS || (f->slot == s && f->knob == k)) return;
    if (s < 0 || k < 0) s = k = -1; else { float a = knob_min(s, k), b = knob_max(s, k); for (int i = 0; i < 3; i++) { foot_t *o = foot(p, i); if (o != f && o->slot == s && o->knob == k) { a = o->lo; b = o->hi; break; } } f->lo = a; f->hi = b; }
    f->slot = (int8_t)s; f->knob = (int8_t)k; exp_tell(p, n); patch_touch(1);
}
GET(exp1_page, G.p.page)
void exp1_page_set(int page) {                                                               /* wah and volume come on with the page that moves them, and go off with it */
    if ((unsigned)page > 1 || G.p.page == page || (page && !allowed(page))) return;
    if (linked()) { G.p.page = (uint8_t)page; G.p.on = paired(G.p.on, page); slots_heard(WAH_ | VOL_); patch_touch(1); }
    else { for (int i = 0; i < 3; i++) { int s = foot(G.p.page & 1, i)->slot; if (s == VOL || s == WAH) slot_set(s, 0); } G.p.page = (uint8_t)page; for (int i = 0; i < 3; i++) { int s = foot(page, i)->slot; if (s == VOL || s == WAH) slot_set(s, 1); } }
    tell(0x1011, 2, page); exp_page_apply(G.pedal[0], page);                                 /* the page that now counts takes the treadle's place at once */
}
void exp_page_apply(float x, int page) { for (int i = 0; i < 3; i++) { foot_t *f = foot(page, i); if (f && f->slot >= 0 && f->knob >= 0) knob_put(f->lo + (f->hi - f->lo) * x, f->slot, f->knob, 0); } }
float exp_place(int pedal, int v) {
    if ((unsigned)pedal > 1) return 0; int a = G.s.heel[pedal], b = G.s.toe[pedal]; if (b <= a) return 0; float x = (float)(lim(v, a, b) - a) / (float)(b - a); if (pedal) return x;
    float t = .30933625f * x, q = t * t; return t * (1 + q * (-.33333333f + q * (.2f + q * (-.14285714f + q * .11111111f)))) * 3.3333333f;          /* the treadle's own angle: atan(tan(.3) x) / .3 */
}
static void exp_to(int pedal, int v, int page);
void exp_start(void) {                                                                       /* where the pedals stand when the pedal comes on: nothing else tells before one is moved. A foot on the toe switch does not change the page */
    int v = v_adc(7); G.strong = v > G.s.strong[0]; exp_to(0, v, G.p.page); if (!G.s.jack[1]) exp_to(1, v_adc(8), 2);
}
void exp_apply(int pedal, int v) {
    if ((unsigned)pedal > 1) return; int page = 2; if (!pedal) {
        int top = G.s.strong[0]; if (!G.strong) { if (v > top) { exp1_page_set(!G.p.page); G.strong = 1; } } else if (v < (G.s.toe[0] + 2 * top) / 3) G.strong = 0; page = G.p.page; }
    exp_to(pedal, v, page);
}
static void exp_to(int pedal, int v, int page) {
    float x = exp_place(pedal, v); if (!pedal && G.s.curve == 1) x = x >= 1 ? 1 : 1 - dsp_exp2(.35f * dsp_log2(1 - x)); if (!pedal && G.s.curve == 2) x = __builtin_sqrtf(x);
    G.pedal[pedal] = x; exp_page_apply(x, page);
}
int exp_store(int pedal, int heel, int toe, int strong) {
    if ((unsigned)pedal > 1 || heel < 0 || toe < 0 || strong < 0 || toe - 6 - (heel + 1) <= 50 || strong - 1 - (toe - 6) <= 10) return -1; G.s.heel[pedal] = (int16_t)(heel + 1); G.s.toe[pedal] = (int16_t)(toe - 6); G.s.strong[pedal] = (int16_t)(strong - 1); keep(); return 0;
}

/* ---- patches in the flash: record[n] of the store, else the factory's, else an empty one ---- */
enum { FACTORY = 0x4e0000, N_FACTORY = 128 };
static void old_layout(patch_t *p) {                                                         /* records of firmware before 1.8.2 */
    static const uint16_t A[][3] = { { 8, 4, 23 }, { 32, 28, 2 }, { 36, 32, 15 }, { 52, 48, 704 }, { 758, 752, 10 }, { 768, 764, 112 }, { 884, 876, 16 }, { 916, 892, 57 } }, B[][3] = { { 8, 8, 23 }, { 32, 32, 2 }, { 36, 36, 15 }, { 52, 52, 828 }, { 884, 880, 16 }, { 916, 896, 57 } };
    int v = p->version; if (v == 3) return; static uint8_t t[sizeof(patch_t)]; const uint16_t(*m)[3] = v == 2 ? B : A; int n = v == 2 ? 6 : 8; memcpy(t, p, sizeof t); memset(p, 0, sizeof *p);
    for (int i = 0; i < n; i++) memcpy((uint8_t *)p + m[i][0], t + m[i][1], m[i][2]); if (v != 2) p->loop_pos[0] = p->loop_pos[1] = 4;
}
void patch_empty(patch_t *p) {                                                              /* a bare chain: the first effect of each type, amplifier and cabinet on */
    memset(p, 0, sizeof *p); p->magic = 0x5aa5; p->version = 3; copy(p->name, "Empty", 20); p->vol = 50; p->bpm = 120; p->on = 1u << AMP | 1u << CAB; for (int s = 0; s < SLOTS; s++) { p->order[s] = (uint8_t)s; p->id[s] = fx_id(s, 0); }
    for (int s = 0; s < SLOTS; s++) { int n = s == CAB ? 8 : KNOBS; for (int k = 0; k < n; k++) { int i = knob_place(s, 0, k); if (s == CAB || i || !k) p->knob[s][i] = s == CAB ? cab_knob(0, k) : (k == 0 || i) ? knob_start(s, 0, k) : 0; } }
    p->loop_pos[0] = p->loop_pos[1] = 4; p->loop_level[0] = p->loop_level[1] = 100; p->quick_slot[0] = p->quick_slot[1] = AMP; p->quick_knob[1] = 1; p->quick_slot[2] = VOL + 1;
    for (int i = 0; i < 9; i++) { p->foot[i / 3][i % 3].slot = -1; p->foot[i / 3][i % 3].hi = 100; } p->foot[0][0].slot = VOL; p->foot[1][0].slot = WAH;
}
int patch_load(int n, void *to) {
    patch_t *p = to;
    if ((unsigned)n > 255) return -1; int r = G.record[n], stored = log_read(r, p, sizeof *p) && p->magic == 0x5aa5;
    if (!stored) { p->magic = 0; if (r >= 2 && r - 2 < N_FACTORY) flash_read(G.flash, FACTORY + (uint32_t)(r - 2) * 0x400, p, sizeof *p); if (p->magic != 0x5aa5) patch_empty(p); }
    old_layout(p); p->magic = 0x5aa5; p->version = 3; p->x = 0xffff; p->size = sizeof *p; if (!stored) p->number = (uint16_t)n; if (p->bpm < 20 || p->bpm > 400) p->bpm = 120; return 0;
}
int patch_name_of(int n, char *to, int len) {
    static patch_t t; int r = (unsigned)n < 256 ? G.record[n] : 0; int in = log_read(r, &t, 32) && t.magic == 0x5aa5; if (!in && r >= 2 && r - 2 < N_FACTORY) { flash_read(G.flash, FACTORY + (uint32_t)(r - 2) * 0x400, &t, 32); in = t.magic == 0x5aa5; }
    char *s = t.version == 3 || t.version == 2 ? t.name : t.name - 4; s[19] = 0; return copy(to, in ? s : "Empty", len);
}
GET(patch_now, G.s.patch) GET(patch_changed, G.changed) const char *patch_name(void) { return G.p.name; }
void patch_select(int n) {
    if ((unsigned)n > 255) return; { extern volatile uint8_t e_last; e_last = 255; } G.follow = 0; G.s.patch = (uint16_t)n; tell(0x1008, 0, n); patch_load(n, &G.p); scenes_open(n); for (int s = 0; s < SLOTS; s++) { int v = s == CAB ? cab_of(G.p.id[s]) : fx_find(s, G.p.id[s]); G.now[s] = (uint8_t)(v < 0 ? 0 : v); }          /* an effect we do not have: the first of the list, None (the first cabinet); the patch keeps its number */
    if (linked() && G.p.page < 2) { G.p.page = (uint8_t)allowed(G.p.page); G.p.on = paired(G.p.on, G.p.page); }
    if (G.s.follow) { G.s.drum_bpm = G.p.bpm; drum_tempo(); } exp_page_apply(G.pedal[0], G.p.page); if (!G.s.jack[1]) exp_page_apply(G.pedal[1], 2); go(2, 1); patch_touch(0); keep();
}
int patch_save(int n, const char *name) {
    if ((unsigned)n > 255) return 0; uint32_t b[4] = { 0 }; char t[20] = { 0 }; copy(t, name, 20); G.p.number = (uint16_t)n; memcpy(G.p.name, t, 20); patch_put(n); patch_touch(0); G.s.patch = (uint16_t)n; keep();
    memcpy(b, t, 16); struct { uint16_t kind, size, n, pad; uint32_t name[4]; } m = { 0x2003, 20, (uint16_t)n, 0, { b[0], b[1], b[2], b[3] } }; editor_tell(&m, 24, 0x12); return 0;
}
void settings_poll(void) {                                                                   /* from the main loop: a tenth of a second after the last change */
    static uint32_t at; static int wait; uint32_t t = millis(); if (t - at < 11) return; at = t; if (G.dirty) { G.dirty = 0; wait = 1; } else if (!wait) return; if (++wait > 10) { wait = 0; log_write(0, &G.s, sizeof G.s); }
}
void settings_apply(void) {
    v_input(G.s.in_type); v_light(2, G.s.bright); G.drum_on = 0; R8(DRUM_CTL, 1) = 0; drum_pick(G.s.genre, G.s.style); R16(DRUM_CTL, 4) = G.s.drum_bpm; R8(DRUM_CTL, 0) = G.s.drum_vol; R8(LOOP_CTL, 0) = 1; R8(LOOP_CTL, 6) = R8(LOOP_CTL, 7) = 0;
    R8(LOOP_CTL, 0x14) = G.s.rec_vol; R8(LOOP_CTL, 0x15) = G.s.play_vol; loop_place(G.s.post); loop_long(G.s.stereo); loop_flag(1, G.s.sync); loop_flag(2, 0); loop_tempo(G.s.drum_bpm);
}

/* ---- back to the start: 0 settings, 1 the factory's patches, 2 everything, 3 to 5 one mode of the footswitches ---- */
static const int8_t FEET[3][20] = { { 10, 10, 9, 9, 1, 5, 8, 7, 13, 0, 14, 0, 15, 0, 16, 0, 0, 0, 0, 21 }, { 12, 0, 11, 0, 6, 5, 8, 7, 1, 0, 2, 0, 3, 0, 4, 0, 0, 0, 0, 21 }, { 0 } };
static void defaults(void) {
    static const float HZ[8] = { 19, 20, 100, 500, 1000, 5000, 20000, 20001 }; settings_t *s = &G.s; int lang = s->lang; memset(s, 0, sizeof *s); s->magic = 0x5aa5; s->version = 4; s->x = 0xffff; s->size = sizeof *s; s->psize = sizeof(patch_t); s->y = 3; s->lang = (uint8_t)lang;
    s->bright = 50; s->in_type = 1; s->rec_wet[0] = s->rec_wet[1] = 1; memcpy(s->foot, FEET, 60); s->toe[0] = s->toe[1] = 200; s->strong[0] = 250; s->strong[1] = 255; s->midi_src = 2; s->clk_src = 4; s->geq[0] = 1; for (int b = 0; b < 8; b++) { int at = b ? 4 * b - 1 : 0; s->geq[at] = 1; s->geq[at + 1] = HZ[b]; s->geq[at + 2] = .71f; } s->geq[3] = s->geq[23] = 0; s->geq[24] = 20000; s->geq[30] = 50;
    s->pad0[1] = 50; s->auto_cab = s->aux_usb = 1; { static const char *const TYPE[20] = { "-", "Metal", "World", "Indie", "Country", "Rock", "Funk", "Pop", "Blues", "Jazz", "Bass", "Acoustic", "User1", "User2", "User3", "User4", "User5", "User6", "User7", "User8" }; for (int i = 0; i < 20; i++) copy((char *)s->names + 10 * i, TYPE[i], 10); }
    s->rec_vol = s->play_vol = 100; s->stereo = 1; s->ref = 440; s->drum_bpm = 120; s->drum_vol = 80;
}
int reset_start(int what) { G.reset = (uint16_t)what; G.reset_at = 0; if ((unsigned)what < 3) { G.reset_at = 1; tell(0x2005, 0, 0); return 0; } if (what < 6) { memcpy(G.s.foot[what - 3], FEET[what - 3], 20); log_write(0, &G.s, sizeof G.s); tell(0x2005, 100, 0); } return 100; }
int reset_step(void) {
    int pc = 100, n; if (G.reset_at) {
        n = ++G.reset_at; int all = G.reset == 2, last = G.reset ? all ? 258 : 130 : 10; pc = lim(n * 100 / last, 0, 100); if (all && n == 2) { defaults(); log_write(0, &G.s, sizeof G.s); settings_apply(); }
        if (n < last) { if (G.reset == 1) { static patch_t t; flash_read(G.flash, FACTORY + (uint32_t)(n - 2) * 0x400, &t, sizeof t); old_layout(&t); log_write(G.record[n - 2], &t, sizeof t); } else if (all) log_erase(G.record[n - 2]); }
        else { if (!G.reset) { defaults(); log_write(0, &G.s, sizeof G.s); settings_apply(); } if (all) { for (int i = 0; i < 256; i++) G.record[i] = (int16_t)(i + 2); log_write(1, G.record, sizeof G.record); for (int i = 0; i < 20; i++) cab_drop(70 + i); for (int i = 0; i < 10; i++) cap_drop(i); } patch_select(G.s.patch); pc = 100; G.reset_at = 0; }
    }
    tell(0x2005, pc, 0); return pc;
}
