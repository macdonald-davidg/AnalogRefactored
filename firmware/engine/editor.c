/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The conversation with an editor on the computer over USB MIDI: SysEx frames, the records in them, what each asks or sets; and plain MIDI that comes the same way.
 * The wire format is theirs, so their editor works too. Different on purpose: lengths and places are checked before anything is written; an answer about a stored patch counts its knobs by that patch's effects, not by those of the patch on show;
 * "written" is only said when the flash was read back. */
#include "core.h"
#include "engine.h"
void e_usb(uint8_t *m, int n); void knobs_quiet(int on); void geq_put(int k, float v); void order_tell(void); void ctrl_tell(int c);
#include "wire.c"

/* ---- what a record holds: little-endian, from the byte after kind and length ---- */
static int u16(const uint8_t *p) { return p[0] | p[1] << 8; } static uint32_t u32(const uint8_t *p) { return (uint32_t)u16(p) | (uint32_t)u16(p + 2) << 16; } static float f32(const uint8_t *p) { union { uint32_t u; float f; } v = { u32(p) }; return v.f; }
static uint8_t *out_; static uint8_t reply_[0x640]; static void begin(int kind, int size) { if (!out_) out_ = reply_; out_[0] = (uint8_t)kind; out_[1] = (uint8_t)(kind >> 8); out_[2] = (uint8_t)size; out_[3] = (uint8_t)(size >> 8); out_ += 4; }
static void b1(int v) { *out_++ = (uint8_t)v; } static void b2(int v) { b1(v); b1(v >> 8); } static void b4(uint32_t v) { b2((int)v); b2((int)(v >> 16)); } static void bf(float v) { union { float f; uint32_t u; } x = { v }; b4(x.u); }
static void letters(const char *s, int n) { int i = 0; for (; i < n && s[i]; i++) b1(s[i]); for (; i < n; i++) b1(0); } static void name_(const char *s, int n) { int i = 0; for (; i < n - 1 && s[i]; i++) b1(s[i]); for (; i < n; i++) b1(0); }
static void send(void) { if (out_) editor_tell(reply_, (int)(out_ - reply_), SET_); out_ = 0; }

/* ---- the settings in one piece ---- */
static void settings_block(void) {
    settings_t *s = &G.s; begin(0x1007, 72); b4(0x10600); b2(s->patch); b2(s->in_level); b2(s->in_type); b2(s->no_cab[0]); b2(s->no_cab[1]); b2(s->rec); b2(s->rec_wet[0]); b2(s->rec_wet[1]); b2(s->aux_usb); b2(s->mon); b2(0); b2((int)master_get()); b2(s->midi_src);
    for (int i = 0; i < 4; i++) b2(s->midi_ch[i]); b2(s->clk_src); b2(s->clk_out & 1); b2(s->clk_out >> 1 & 1); b1(255); b1(s->jack[0]); b2(s->lang); b2(s->foot_mode); b4(0); b2(0); b1(0); b1(s->view); b2(s->geq_on); for (int i = 0; i < 4; i++) b2(s->foot2[i]); b2(s->bank_direct); b2(s->auto_cab);
}
static void drums_block(void) { begin(0x1002, 8); b2(drum_index()); b2(G.s.drum_bpm); b2(G.s.drum_vol); b2(0); }
static void state_block(void) { begin(0x1000, 6); b2(G.drum_on); b2(G.changed); b2(G.p.page); } static void geq_block(void) { begin(0x1004, 124); for (int i = 0; i < 31; i++) bf(G.s.geq[i]); }
static void feet_block(int row) { begin(0x100e, 40); b4((uint32_t)row); for (int i = 0; i < 4; i++) b4(0); for (int i = 0; i < 20; i++) b1(foot_get(row, i)); }
static void type_block(int n) { begin(10, 20); b2(n); b2(0); name_((const char *)G.s.names + 10 * n, 16); }

/* ---- a patch in one piece ---- */
static int variant_of(int slot, uint32_t id) { int v = slot == CAB ? 0 : fx_find(slot, id); return v < 0 ? 0 : v; }
static void patch_block(const patch_t *p, int stored, const scenes_t *sc_) {
    begin(0, 4); b2(stored); b2(p->number); begin(2, 88); b2(p->number); b2(p->bpm); b2(p->vol); b1(p->page); b1(p->pan); b2((int8_t)p->rest[0]); b2(p->loop_level[0]); b2(p->loop_level[1]); b2(p->loop_mode); letters(p->name, 16); letters((const char *)p->rest + 1, 16); letters((const char *)p->rest + 17, 40);
    begin(8, 16); b2(p->number); b1(p->loop_pos[0]); b1(p->loop_pos[1]); for (int i = 0; i < 12; i++) b1(i < SLOTS ? p->order[i] : 0);
    for (int s = 0; s < SLOTS; s++) { begin(20, 68); b1(s); b1(p->on >> s & 1); b2(15); b4(p->id[s]); for (int k = 0; k < KNOBS; k++) bf(p->knob[s][k]); }
#define PLACE(s, k) ((unsigned)(s) < SLOTS ? knob_place(s, variant_of(s, p->id[s]), k) : 0)
    for (int i = 0; i < 9; i++) { const foot_t *f = &p->foot[i / 3][i % 3]; begin(12, 12); b1(i / 3 << 4 | i % 3); b1(f->slot); b2(PLACE(f->slot, f->knob)); bf(f->hi); bf(f->lo); }
    for (int i = 0; i < 3; i++) { begin(16, 4); b1(i); b1(p->quick_slot[i]); b2(PLACE(p->quick_slot[i], p->quick_knob[i])); } for (int i = 0; i < 8; i++) { begin(15, 8); b1(i); b1(p->ctrl_on[i]); b2(0); b4(p->ctrl[i]); }
    if (sc_good(sc_)) { begin(0x3004, sizeof *sc_); memcpy(out_, sc_, sizeof *sc_); out_ += sizeof *sc_; }          /* ours: its scenes, as they lie in the flash */
}
static record_t rec_;
#define t_ (rec_.p)                                                                                                                                                    /* a patch that is not the one on show */
static void patch_from(const uint8_t *r, int left, int n) {
    patch_t *p = &t_; patch_empty(p); memset(&rec_.s, 0, sizeof rec_.s); p->number = (uint16_t)n;
    for (; left >= 4; ) {
        int kind = u16(r), size = u16(r + 2); const uint8_t *d = r + 4; if (size + 4 > left) break;
        if (kind == 2 && size >= 88) { p->bpm = (uint16_t)u16(d + 2); p->vol = d[4]; p->page = d[6]; p->pan = (int8_t)d[7]; p->rest[0] = d[8]; p->loop_level[0] = d[10]; p->loop_level[1] = d[12]; p->loop_mode = d[14]; copy(p->name, (const char *)d + 16, 17); copy((char *)p->rest + 1, (const char *)d + 32, 16); copy((char *)p->rest + 17, (const char *)d + 48, 40); }
        else if (kind == 8 && size >= 15) { uint32_t all = 0; for (int i = 0; i < SLOTS; i++) all |= d[4 + i] < 32 ? 1u << d[4 + i] : 0; if (all == 0x7ff) memcpy(p->order, d + 4, SLOTS); for (int i = 0; i < 2; i++) if (d[2 + i] <= SLOTS) p->loop_pos[i] = d[2 + i]; }
        else if (kind == 12 && size >= 12 && (d[0] & 15) < 3 && d[0] >> 4 < 3) { foot_t *f = &p->foot[d[0] >> 4][d[0] & 15]; f->slot = (int8_t)d[1]; f->knob = (int8_t)d[2]; f->hi = f32(d + 4); f->lo = f32(d + 8); }
        else if (kind == 15 && size >= 8 && d[0] < 8) { p->ctrl_on[d[0]] = d[1]; p->ctrl[d[0]] = u32(d + 4); } else if (kind == 16 && size >= 3 && d[0] < 3) { p->quick_slot[d[0]] = (int8_t)d[1]; p->quick_knob[d[0]] = (int8_t)d[2]; }
        else if (kind == 20 && size >= 68 && d[0] < SLOTS) { int s = d[0]; p->on = d[1] ? p->on | 1u << s : p->on & ~(1u << s); p->id[s] = u32(d + 4); memcpy(p->knob[s], d + 8, 60); }
        else if (kind == 0x3004 && size >= (int)sizeof rec_.s) memcpy(&rec_.s, d, sizeof rec_.s);
        r += 4 + size; left -= 4 + size;
    }
#define KNOB(s, at) (int8_t)((unsigned)(s) < SLOTS ? knob_at(s, variant_of(s, p->id[s]), at) : 0)
    for (int i = 0; i < 9; i++) { foot_t *f = &p->foot[i / 3][i % 3]; f->knob = KNOB(f->slot, f->knob); } for (int i = 0; i < 3; i++) p->quick_knob[i] = KNOB(p->quick_slot[i], p->quick_knob[i]);
}
static void stored(int n) { int ok = record_put(n, &rec_); if (n == G.s.patch) patch_select(n); begin(0x2010, 4); b2(ok ? 0 : 1); b2(0); send(); }

/* ---- into the updater: a word in memory that a restart keeps, then a restart (0x15830) ---- */
#define REG(a) (*(volatile uint32_t *)(a))
void to_updater(void) {
    master_set(0); v_wait(500); __asm volatile("cpsid f\n cpsid i\n dsb"); REG(0xe000ed84) = 0; __asm volatile("dsb"); REG(0xe000ed14) &= ~0x10000u; __asm volatile("dsb");          /* data cache out and off, then code cache */
    uint32_t c = REG(0xe000ed80); for (int set = (int)(c >> 13 & 0x7fff); set >= 0; set--) for (int way = (int)(c >> 3 & 0x3ff); way >= 0; way--) REG(0xe000ef74) = (uint32_t)(set & 0x1ff) << 5 | (uint32_t)way << 30;
    __asm volatile("dsb\n isb"); REG(0xe000ed14) &= ~0x20000u; REG(0xe000ef50) = 0; __asm volatile("dsb\n isb"); REG(0x400a4000) = 0x5a5a5a5a; __asm volatile("dsb"); REG(0xe000ed0c) = 0x5fa0004u | (REG(0xe000ed0c) & 0x700); __asm volatile("dsb"); for (;;) { }
}

/* ---- records ---- */
static void one_setting(int sub, int v, int set) {
    if (set) switch (sub) {
    case 0: if ((unsigned)v < 256) patch_select(v); return; case 1: input_level_set((int8_t)v); return; case 2: input_type_set((uint8_t)v); return; case 3: case 4: no_cab_set(sub - 3, (uint8_t)v); return; case 5: rec_level_set((int8_t)v); return; case 6: case 7: rec_wet_set(sub - 6, v); return; case 8: aux_usb_set(v); return; case 9: mon_level_set((int8_t)v); return;
    case 12: jack_mode_set(1, (int8_t)v); return; case 14: midi_source_set((uint8_t)v); return; case 15: case 16: case 17: case 18: midi_ch_set(sub - 15, (int16_t)v); return; case 19: clock_source_set((uint8_t)v); return; case 20: clock_out_set(v ? clock_out() | 1 : clock_out() & ~1); return; case 21: clock_out_set(v ? clock_out() | 2 : clock_out() & ~2); return;
    case 22: G.s.lang = (uint8_t)v; G.dirty = 1; return; case 23: if ((unsigned)v < 20) { cab_drop(70 + v); go(2, 1); tell(0x1008, sub, v); } return; case 24: foot_mode_set((uint8_t)v); return; case 30: geq_on_set(v != 0); return; case 31: case 32: case 33: case 34: exp2_foot_set(sub - 31, (int8_t)v); return; case 35: bank_direct_set((uint8_t)v); return;
    case 36: auto_cab_set((uint8_t)v); return; case 39: if ((unsigned)v < 3) reset_start(v + 3); return; case 40: view_set((uint8_t)v); return; case 41: if ((unsigned)v < 10) { cap_drop(v); go(2, 1); tell(0x1008, sub, v); } return; default: return;
    }
    switch (sub) {
    case 0: v = G.s.patch; break; case 1: v = G.s.in_level; break; case 2: v = G.s.in_type; break; case 3: case 4: v = G.s.no_cab[sub - 3]; break; case 5: v = G.s.rec; break; case 6: case 7: v = G.s.rec_wet[sub - 6]; break; case 8: v = G.s.aux_usb; break; case 9: v = G.s.mon; break; case 11: v = (int)master_get(); break; case 12: v = G.s.jack[0]; break; case 14: v = G.s.midi_src; break;
    case 15: case 16: case 17: case 18: v = G.s.midi_ch[sub - 15]; break; case 19: v = G.s.clk_src; break; case 20: v = G.s.clk_out & 1; break; case 21: v = G.s.clk_out >> 1 & 1; break; case 22: v = G.s.lang; break; case 24: v = G.s.foot_mode; break; case 25: v = G.p.page; break; case 30: v = G.s.geq_on; break; case 31: case 32: case 33: case 34: v = G.s.foot2[sub - 31]; break;
    case 35: v = G.s.bank_direct; break; case 36: v = G.s.auto_cab; break; case 40: v = G.s.view; break; default: return;
    }
    tell(0x1008, sub, v);
}
static void patch_setting(int sub, int v, int set) {
    if (set) switch (sub) { case 0: vol_set((uint8_t)v); return; case 1: tempo_set(v, 0); return; case 2: G.p.rest[0] = (uint8_t)v; break; case 3: case 4: loop_level_set(sub - 3, (uint8_t)v); return; case 5: loop_mode_set((uint8_t)v); return; case 6: pan_set((int8_t)v); return; default: return; }
    if (sub > 6) return; tell(6, sub, sub == 0 ? G.p.vol : sub == 1 ? G.p.bpm : sub == 2 ? (int8_t)G.p.rest[0] : sub == 3 ? G.p.loop_level[0] : sub == 4 ? G.p.loop_level[1] : sub == 5 ? G.p.loop_mode : G.p.pan);
}
enum { OUR_SETTINGS = 12 }; extern volatile uint32_t e_in_top, e_try, e_cost_top[11]; extern volatile float e_cost[11]; extern volatile float e_out_top; extern volatile uint8_t e_out_over; int midi_knob_channel(void), midi_transport(void); void midi_knob_channel_set(int), midi_transport_set(int);
#ifndef IMAGE
#define IMAGE "no name"
#endif
#define IMAGE_NAME IMAGE
static int our_setting(int k) { switch (k) { case 0: return usb_legacy(); case 1: return bright(); case 2: return sleep_get(); case 3: return scheme_get(); case 4: return mute_moving(); case 5: return midi_knob_channel(); case 6: return midi_transport(); case 7: return exp_curve(); case 8: return G.s.follow; case 9: return G.s.tuner_mode; case 10: return G.s.ref; default: return jack_mode(1); } }
static void our_setting_put(int k, int v) {                                                  /* out of range: held at the end, or left alone */
    switch (k) { case 0: usb_legacy_set(v); break; case 1: bright_set(v); break; case 2: if (v == 0 || v == 300 || v == 1800) sleep_set(v); break; case 3: scheme_set(v); break; case 4: mute_moving_set(v != 0); break; case 5: midi_knob_channel_set(lim(v, 0, 16)); break; case 6: midi_transport_set(lim(v, 0, 3)); break;
    case 7: exp_curve_set(v); break; case 8: drum_follow_set(v != 0); break; case 9: break; case 10: tuner_ref_set(lim(v, 415, 475)); break; default: if ((unsigned)v < 3) jack_mode_set(1, v); break; }          /* 11: their message 12 reads the other jack */
}
static int record(uint8_t *r, int left, int kind) {                                          /* the length it took */
    int what = u16(r) & 0x7fff, size = u16(r + 2), set = kind == SET_, get = kind == GET, n = u16(r + 4), v = u16(r + 6), slot = r[4]; uint8_t *d = r + 4; if (size + 4 > left) return left; if (!set && !get) return size + 4;
    switch (what) {
    case 1: if (set) { if (n < 256) { patch_from(r, left, n); stored(n); } return left; } if (n & 0x8000) { scenes_t b; scenes_pack(&b); patch_block(&G.p, 0, &b); } else if (n < 256) { patch_load(n, &t_); scenes_read(n, &rec_.s); t_.number = (uint16_t)n; patch_block(&t_, 1, &rec_.s); } send(); break;
    case 5: { int k = slot < SLOTS ? knob_at(slot, slot == CAB ? 0 : G.now[slot], d[1]) : 0; if (get) { begin(5, 12); b1(slot); b1(d[1]); b2(0); b4(0); bf(slot < SLOTS && d[1] < KNOBS ? G.p.knob[slot][d[1]] : 0); send(); } else if (slot < SLOTS && size >= 12) { knobs_quiet(1); knob_put(f32(d + 8), slot, k, 1); knobs_quiet(0); } break; }
    case 6: patch_setting(n, v, set); break;
    case 7: if (n > 255) break; patch_load(n, &t_); scenes_read(n, &rec_.s); if (get) { begin(7, 20); b2(n); b2(0); name_(t_.name, 16); send(); } else { copy(t_.name, (const char *)d + 4, 20); record_put(n, &rec_); if (n == G.s.patch) copy(G.p.name, (const char *)d + 4, 20); } break;
    case 8: if (set && size >= 15) { uint32_t all = 0; for (int i = 0; i < SLOTS; i++) all |= d[4 + i] < 32 ? 1u << d[4 + i] : 0; if (all == 0x7ff && d[2] <= SLOTS && d[3] <= SLOTS) { memcpy(G.p.order, d + 4, SLOTS); G.p.loop_pos[0] = d[2]; G.p.loop_pos[1] = d[3]; patch_touch(1); go(1, 0); } } order_tell(); break;
    case 9: case 11: { char *s = (char *)G.p.rest + (what == 9 ? 1 : 17); int m = what == 9 ? 16 : 40; if (set) copy(s, (const char *)d + 4, m); else { begin(what, m + 4); b2(n); b2(0); name_(s, m); send(); } break; }
    case 10: if (n > 19) break; if (get) { type_block(n); send(); } else { copy((char *)G.s.names + 10 * n, (const char *)d + 4, 10); G.dirty = 1; } break;
    case 12: case 13: { int page = slot >> 4, k = slot & 15; if (set) { int s = d[1]; exp_set(page, k, (int8_t)s, s < SLOTS ? knob_at(s, s == CAB ? 0 : G.now[s], d[2]) : 0); if (what == 12) { if (size >= 12) { exp_min_set(f32(d + 8), page, k); exp_max_set(f32(d + 4), page, k); } patch_touch(1); break; } } exp_tell(page, k); break; }
    case 14: if (get) exp_tell(d[1] >> 4, d[1] & 15); else if (slot < 2 && size >= 8) { (slot ? exp_max_set : exp_min_set)(f32(d + 4), d[1] >> 4, d[1] & 15); patch_touch(1); } break;
    case 15: if (slot > 7) break; if (get) ctrl_tell(slot); else { G.p.ctrl[slot] = u32(d + 4); patch_touch(1); } break;
    case 16: if (slot > 2) break; if (get) quick_tell(slot); else { int s = d[1]; quick_set(slot, s, s < SLOTS ? knob_at(s, s == CAB ? 0 : G.now[s], d[2]) : 0); } break;
    case 0x15: if (slot > 10) break; if (get) tell(0x15, slot | slot_on(slot) << 8, 0); else slot_set(slot, d[1]); break;
    case 0x16: if (slot > 10) break; if (get) { begin(0x16, 8); b1(slot); b1(0); b2(0); b4(G.p.id[slot]); send(); } else fx_select(slot, fx_find(slot, u32(d + 4))); break;
    case 0x1000: state_block(); send(); break; case 0x1002: drums_block(); send(); break; case 0x1004: geq_block(); send(); break; case 0x1007: settings_block(); send(); break;
    case 0x1001: if (get) { if (n < 3) tell(0x1001, n, n == 0 ? drum_index() : n == 1 ? G.s.drum_vol : G.s.drum_bpm); } else if (n == 0) drum_index_set(v); else if (n == 1) drum_vol_set((uint8_t)v); else if (n == 2) drum_bpm_set(v); break;
    case 0x1005: if (n > 30) break; if (set) geq_put(n, f32(d + 4)); else { begin(0x1005, 8); b2(n); b2(0); bf(G.s.geq[n]); send(); } break;
    case 0x1006: if (!get) break; settings_block(); drums_block(); begin(0x1010, 4); b2(G.s.ref); b2(G.s.tuner_mode); state_block(); geq_block(); for (int i = 0; i < 20; i++) type_block(i); for (int i = 0; i < 3; i++) feet_block(i); send(); break;
    case 0x1008: one_setting(n, v, set); break;
    case 0x1009: if (get && n < 20) { char t[16]; cab_name(70 + n, t, 16); begin(what, 24); b2(n); b2(cab_empty(70 + n)); b4(0); name_(t, 16); send(); } break; case 0x1012: if (get && n < 10) { char t[16]; cap_name(n, t, 16); begin(what, 24); b2(n); b2(cap_empty(n)); b4(cap_empty(n) ? 0 : cap_data(n)[0]); name_(t, 16); send(); } break;
    case 0x100a: case 0x1013: { int cap = what == 0x1013, room = cap ? 0x2000 : 0x1000, ok = 0; if (!v && size >= room + 24 && n < (cap ? 10 : 20)) { d[23] = 0; ok = !(cap ? cap_put(n, (const char *)d + 8, d + 24, (uint32_t)room) : cab_put(70 + n, (const char *)d + 8, d + 24, (uint32_t)room)); go(2, 1); } begin(what + 1, 8); b2(n); b2(ok); b4(0); send(); break; }
    case 0x100c: if (n < 20) cab_rename(70 + n, (const char *)d + 4); break; case 0x1015: if (n < 10) cap_rename(n, (const char *)d + 4); break;
    case 0x100e: if (get && n < 3) { feet_block(n); send(); } break; case 0x100f: if (set) foot_set(slot, d[2], (int8_t)d[3]); else tell(0x100f, slot, d[2] | (foot_get(slot, d[2]) & 255) << 8); break;
    case 0x1011: if (set && !n) drum_on_set(v); break;
    case 0x2000: to_updater(); break; case 0x2001: begin(0x2001, 4); b2(1); b2(2); send(); break;
    case 0x2003: if (n < 256) { G.p.number = (uint16_t)n; char t[20]; copy(t, (const char *)d + 4, 20); memset(G.p.name, 0, 20); copy(G.p.name, t, 20); if (patch_put(n)) patch_touch(0); } break;
    case 0x2007: if (n < 256 && v <= 256) { int to = n < v ? v - 1 : v; int16_t x = G.record[n]; for (; n < to; n++) G.record[n] = G.record[n + 1]; for (; n > to; n--) G.record[n] = G.record[n - 1]; G.record[to] = x; } break;
    case 0x2008: if (slot == 1) log_write(1, G.record, sizeof G.record); break; case 0x2009: if (n < 256) { patch_empty(&t_); t_.number = (uint16_t)n; log_write(G.record[n], &t_, sizeof t_); if (n == G.s.patch) patch_select(n); } break;
    /* ours, unknown to the original editor (0x3000 ..): what this image is; meters and load, each figure since it was last asked for; names of 32 patches at once; settings their message set has no place for */
    case 0x3000: if (!get) break; begin(what, 20); b2(5);          /* 5: has seven colour schemes; 4: tells what each effect costs and how fast the chip is; 3: has scenes; 2: plays NAM A2 captures, and 0x1012 tells the kind of a capture (its first word) */ b2(0); letters(IMAGE_NAME, 16); send(); break;
    case 0x3001: { if (!get) break; uint32_t w = v_lock(); uint32_t in = e_in_top; float o = e_out_top; int over = e_out_over; e_in_top = 0; e_out_top = 0; e_out_over = 0; v_unlock(w); volatile float *ms = (volatile float *)0x2025f360; begin(what, 32); bf((float)in * (1 / 2147483648.f)); bf(o); bf(ms[0] * (100.f / 1.45125f)); bf(ms[2] * (100.f / 1.45125f)); b1(over); b1(G.drum_on); b1(G.p.page); b1(G.changed); b2(G.s.patch); b2(G.p.bpm); bf(master_get()); b1(sc.now); b1(sc.used); b1(sc.all); b1(sc.n); send(); break; }
    case 0x3002: { if (!get || n > 7) break; begin(what, 4 + 32 * 16); b2(n); b2(0); for (int i = 0; i < 32; i++) { char t[20]; patch_name_of(32 * n + i, t, 17); letters(t, 16); } send(); break; }
    case 0x3003: if (n >= OUR_SETTINGS) break; if (set) our_setting_put(n, (int16_t)v); tell(0x3003, n, our_setting(n)); break;
    case 0x3004: if (set && size >= (int)sizeof(scenes_t)) { static scenes_t b; memcpy(&b, d, sizeof b); scenes_unpack(&b); if (sc_many()) for (int i = 0; i < 8; i++) G.p.ctrl_on[i] = sc.ctrl[sc.now] >> i & 1; patch_touch(1); } break;          /* scenes of the patch on show, whose own values the editor has set before */
    case 0x3005: if (set) switch (n) { case 0: scene_set(v); break; case 1: scene_all_set(v); break; case 2: scene_remove(v); break; case 3: scene_copy(v); break; case 4: scene_alike(v & 255, v >> 8); break; } else tell(0x3005, 0, sc.now); break;
    case 0x3007: if (!get) break; begin(what, 4 + 8 * 8); b2(n); b2(SPEEDS); for (int i = 0; i < 8; i++) { uint32_t a = 0, b = 0; int t = n < 0x1000 ? speed_run(n + i, &a, &b) : 0; if (n >= 0x1000) { static const uint32_t R[8] = { 0xe000e008, 0x400b0000, 0xe000ed14, 0xe000ef34, 0x400ac038, 0x400ac040, 0x400ac044, 0xe000e010 }; a = REG(R[i]); } b4(a); b2(t); b2(b - a > 0xffff ? 0xffff : (int)(b - a)); } send(); break;          /* how fast the chip is (speed.c): eight pieces from n on; from 0x1000: registers of core and memory */
    case 0x3008: if (!get) break; if (n == 1) e_try = 2068; else if (n == 2) e_try = 0; begin(what, 88); for (int i = 0; i < SLOTS; i++) { uint32_t w = v_lock(), m = e_cost_top[i]; float c = e_cost[i]; e_cost_top[i] = 0; v_unlock(w); b4((uint32_t)c); b4(m); } send(); break;          /* cycles of each effect in a block of sound, of 870748: mean, and the most since last asked. 1: with the guitar for measuring (frame.c) for three more seconds; 2: without it from now */
    case 0x3010: { if (!get) break; health_t h; health_look(&h); begin(what, 40); b2(h.boot); b2(h.program);
#ifdef BOOT_OPEN
        b2(1);
#else
        b2(0);
#endif
        b2(boot_waits); b4(h.boot_version); b4(h.guard); b4(h.why); b4(crc32(0, BOOT_NOW, B_RECORD)); b4(crc32(0, BOOT_NOW + B_UPDATER, B_END - B_UPDATER)); b4(crc32(0, STAGE, B_END)); b4(IO(B_TRIES)); b4(0); send(); break; }          /* the boot loader (bootarea.c): whose; is the firmware whole; may it be written; one waits for the user; its version; the chip's guard; why the pedal started; the sums of its two pieces and of the staged one; the start's counter */
    case 0x3011: if (!get || n > 255) break; window_fresh((uint32_t)n * 512, 512); begin(what, 516); b2(n); b2(0); memcpy(out_, BOOT_NOW + 512 * n, 512); out_ += 512; send(); break;          /* a copy for the computer, 512 bytes at a time */
    case 0x3012: if (set && size >= 516 && n < 256) { boot_waits = 0; memcpy(STAGE + 512 * n, d + 4, 512); tell(what, n, 0); } break; case 0x3013: if (set && size >= 8) tell(what, boot_offer(u32(d + 4)), 0); break;
    case 0x3006: if (set && size >= 12) scene_name_set(n, (const char *)d + 4); break;
    case 0x200d: case 0x200e: case 0x200f: begin(0x2010, 4); b2(what); b2(0); send(); break;
    }
    return size + 4;
}
static void message(uint8_t *m, int n, int kind) { if (kind == SET_) G.host = 1; while (n >= 4) { int k = record(m, n, kind); m += k; n -= k; } }
