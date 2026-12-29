/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Effects as the rest of the pedal sees them: which there are, names, knobs, ranges and texts, choosing one, loading it. */
#include "core.h"
typedef struct { uint32_t name; float lo, hi, step, start; uint8_t at, role, pair, unit; } knob_t;          /* pair: 1x the time knob, x its Sync knob; 2x a Sync knob, x the time knob it governs */
typedef struct { uint32_t id, name, class, cab, knobs, table; } about_t;
typedef struct { uint32_t mark, size, code, code_size, info, x[2]; void (*start)(const float *, const uint32_t *); void *proc; uint32_t magic; } mod_t;
#define MOD(slot, v, m, a) const uint8_t *m = module(slot, v); const about_t *a = m ? (const about_t *)(m + ((const mod_t *)m)->info) : 0
static uint8_t *module(int slot, int v) {
    uint8_t *l = LIB; if (!l || (unsigned)slot >= *(uint32_t *)(l + 0x14)) return 0;
    uint32_t *t = *(uint32_t **)(l + 0x18 + 4 * slot); return (uint8_t *)(uintptr_t)t[1 + ((unsigned)v < t[0] ? v : 0)];
}
static int variant(int slot) { return slot == CAB ? 0 : G.now[slot]; }                      /* one cabinet module for all cabinets */
static const knob_t *knob_of(int slot, int k) { if ((unsigned)slot >= SLOTS) return 0; MOD(slot, variant(slot), m, a); return a && (unsigned)k < a->knobs ? (const knob_t *)(m + a->table) + k : 0; }
static int place(int slot, int k) { const knob_t *q = knob_of(slot, k); return q && q->at < KNOBS ? q->at : 0; }          /* where the knob's value lies in the patch */

int knob_count(int slot) { if ((unsigned)slot >= SLOTS) return 0; MOD(slot, variant(slot), m, a); return a ? (int)a->knobs : 0; }
int knob_name(int slot, int k, char *to, int len) { const knob_t *q = knob_of(slot, k); return q ? copy(to, (const char *)module(slot, variant(slot)) + q->name, len) : (copy(to, "", len), -1); }
float knob_staged(int slot, int k) { return (unsigned)slot < SLOTS ? G.p.knob[slot][place(slot, k)] : 0; }
static float knob_raw(int slot, int k) { return G.p.knob[slot][place(slot, k)]; }
static int synced(int slot, int k) { const knob_t *q = knob_of(slot, k); return q && q->pair >> 4 == 1 && knob_raw(slot, q->pair & 15) >= 1; }
float knob_get(int slot, int k) { return (unsigned)slot < SLOTS && (unsigned)k < KNOBS ? knob_raw(slot, k) : 0; }
float knob_min(int slot, int k) { const knob_t *q = knob_of(slot, k); return !q || synced(slot, k) ? 0 : q->lo; }
float knob_max(int slot, int k) { const knob_t *q = knob_of(slot, k); return !q ? 0 : synced(slot, k) ? 10 : q->hi; }
static float knob_step(int slot, int k) { const knob_t *q = knob_of(slot, k); return !q ? 0 : synced(slot, k) ? 1 : q->step; }
int amp_knob(int slot, int role) { for (int k = 0, n = knob_count(slot); k < n; k++) if (knob_of(slot, k)->role == role) return k; return NONE; }
int knob_at(int slot, int v, int at) { MOD(slot, slot == CAB ? 0 : v, m, a); if (a) for (unsigned k = 0; k < a->knobs; k++) if (((const knob_t *)(m + a->table))[k].at == at) return (int)k; return 0; }        /* which knob a place in the patch belongs to */
int knob_place(int slot, int v, int k) { MOD(slot, v, m, a); return a && (unsigned)k < a->knobs ? ((const knob_t *)(m + a->table))[k].at : 0; }
float knob_start(int slot, int v, int k) { MOD(slot, v, m, a); return a && (unsigned)k < a->knobs ? ((const knob_t *)(m + a->table))[k].start : -1; }
typedef struct { float lo, hi, step, start; uint8_t at, role, pair, unit; } range_t;
int knob_range(int slot, int v, int k, void *to) { MOD(slot, v, m, a); if (!a) return -1; const knob_t *q = (const knob_t *)(m + a->table) + ((unsigned)k < a->knobs ? k : 0); *(range_t *)to = (range_t){ q->lo, q->hi, q->step, q->start, q->at, q->role, q->pair, q->unit }; return 0; }

/* ---- a value in words ---- */
enum { NUM, KILO, LIST, OFF = 0x10 };                                                        /* OFF: 0 is shown as Off */
static const struct { uint8_t unit, kind, digits, n; const char *text; } UNIT[] = {
    { 0, LIST, 0, 2, "Off\0On" }, { 25, NUM, 0, 0, "ms" }, { 34, NUM, 2, 0, "Hz" }, { 35, NUM, 0, 0, "Hz" }, { 39, NUM, 0, 0, "dB" }, { 43, NUM | OFF, 0, 0, "" }, { 50, LIST, 0, 2, "Vintage\0Modern" }, { 57, NUM, 1, 0, "dB" }, { 63, NUM, 1, 0, "ms" },
    { 71, NUM, 2, 0, "" }, { 88, NUM, 0, 0, "cents" }, { 90, LIST, 0, 12, "C\0C#\0D\0D#\0E\0F\0F#\0G\0G#\0A\0A#\0B" }, { 137, KILO, 0, 0, "Hz" }, { 138, NUM, 1, 0, "" },
    { 155, LIST, 0, 8, "Major\0Minor\0H. Minor\0Dorian\0Phrygian\0Lydian\0Mixolydian\0Locrian" }, { 158, NUM | OFF, 0, 0, "Hz" }, { 163, NUM, 0, 0, "%" } };        /* others: a whole number */
static const char BEATS[] = "1/1\0" "1/2\0" "1/2D\0" "1/2T\0" "1/4\0" "1/4D\0" "1/4T\0" "1/8\0" "1/8D\0" "1/8T\0" "1/16";
static const char *nth(const char *s, int n) { while (n-- > 0) { while (*s) s++; s++; } return s; }
static int number(char *to, float v, int digits, const char *unit, int len) {
    char b[40], *d = b, t[12]; double x = (double)v * (digits == 2 ? 100 : digits ? 10 : 1); int neg = x < 0, n = 0; if (neg) x = -x; if (!(x < 2e9)) x = 2e9;
    uint32_t u = (uint32_t)x; double r = x - u; if (r > .5 || (r == .5 && (u & 1))) u++;
    do { t[n++] = (char)('0' + u % 10); u /= 10; } while (u || n <= digits); if (neg && !(n == 1 && t[0] == '0')) *d++ = '-'; while (n) { *d++ = t[--n]; if (n == digits && n) *d++ = '.'; } while (*unit) *d++ = *unit++; *d = 0; return copy(to, b, len);
}
static int in_words(float v, int unit, char *to, int len) {
    for (unsigned i = 0; i < sizeof UNIT / sizeof *UNIT; i++) if (UNIT[i].unit == unit) {
        int kind = UNIT[i].kind; if (kind == LIST) return copy(to, nth(UNIT[i].text, lim((int)v, 0, UNIT[i].n - 1)), len);
        if (kind & OFF && (unit == 158 ? v < 19 : v == 0)) return copy(to, "Off", len);
        if (kind == KILO && v >= 1000) return number(to, v / 1000, 1, "kHz", len); return number(to, v, UNIT[i].digits, UNIT[i].text, len);
    }
    return number(to, v, 0, "", len);
}
int in_units(float v, int digits, const char *unit, char *to, int len) { return number(to, v, digits, unit, len); }
int knob_words(float v, int slot, int k, char *to, int len) { const knob_t *q = knob_of(slot, k); if (!q) return copy(to, "", len), -1; return synced(slot, k) ? copy(to, nth(BEATS, lim((int)v, 0, 10)), len) : in_words(v, q->unit, to, len); }
int knob_text(int slot, int k, char *to, int len) { return knob_words(knob_get(slot, k), slot, k, to, len); }

/* ---- turning ---- */
void quick_tell(int n) { int s = G.p.quick_slot[n]; uint8_t m[8] = { 0x10, 0, 4, 0, (uint8_t)n, (uint8_t)s, (uint8_t)((unsigned)s < SLOTS ? place(s, G.p.quick_knob[n]) : 0), 0 }; editor_tell(m, 8, 0x12); }
void exp_tell(int page, int n) {
    if ((unsigned)page > 2 || (unsigned)n > 2) return; const foot_t *f = &G.p.foot[page][n]; struct { uint16_t kind, size; uint8_t who, slot; uint16_t at; float hi, lo; } m = { 12, 12, (uint8_t)(page << 4 | n), (uint8_t)f->slot, 0, f->hi, f->lo };
    if ((unsigned)f->slot < SLOTS) m.at = (uint16_t)place(f->slot, f->knob); editor_tell(&m, 16, 0x12);
}
void patch_touch(int on) { if (G.changed == on) return; G.changed = (uint8_t)on; tell(0x1011, 1, on); }
extern volatile uint32_t e_rings;
void rings(void) {                                                                            /* which effects let their echoes ring on when switched off: those with a Trail knob that is on */
    uint32_t r = 0; for (int s = DLY; s <= RVB; s++) for (int k = knob_count(s) - 1; k >= 0; k--) { const knob_t *q = knob_of(s, k); const char *n = (const char *)module(s, variant(s)) + q->name; if (n[0] == 'T' && n[1] == 'r' && n[2] == 'a' && n[3] == 'i' && knob_raw(s, k) >= .5f) r |= 1u << s; } e_rings = r;
}
void knob_set(float v, int slot, int k) { if ((unsigned)slot >= SLOTS) return; int i = place(slot, k); G.p.knob[slot][i] = v; if (G.follow) G.knob[slot][i] = v; }          /* heard at once, unless a patch is being loaded */
static void knob_tell(int slot, int i) { struct { uint16_t kind, size; uint8_t slot, at; uint16_t pad; uint32_t zero; float v; } m = { 5, 12, (uint8_t)slot, (uint8_t)i, 0, 0, G.p.knob[slot][i] }; editor_tell(&m, 16, 0x12); }
void scene_turned(int slot, int at); void scene_slot_new(int slot);                                              /* scenes.c */
void wah_gone(void); static int hush_; void knobs_quiet(int on) { hush_ = on; }                                   /* a knob the editor turns is not told back to it */
void knob_put(float v, int slot, int k, int mark) {
    const knob_t *q = knob_of(slot, k); if (!q) return; if (!(v == v)) v = q->start;
    float was = knob_raw(slot, k); v = limf(v, knob_min(slot, k), knob_max(slot, k)); if (mark && (v != was || scene_all())) scene_turned(slot, q->at); knob_set(v, slot, k);
    if (q->pair >> 4 == 2 && (int)was != (int)v) {                                           /* Sync on: a quarter note; off: back to the usual time; pedals on that knob get its new range */
        int t = q->pair & 15; knob_set(v >= 1 ? 4.f : slot == CAB ? cab_knob(G.now[CAB], t) : knob_start(slot, variant(slot), t), slot, t);
        for (int p = 0; p < 3; p++) for (int n = 0; n < 3; n++) { foot_t *f = &G.p.foot[p][n]; if (f->slot == slot && f->knob == t) { f->hi = knob_max(slot, t); f->lo = knob_min(slot, t); exp_tell(p, n); } }
    }
    if (mark) patch_touch(1);
    if (!hush_) knob_tell(slot, q->at);
}
void knob_part(float part, int slot, int k) { if ((unsigned)slot < SLOTS && (unsigned)k < KNOBS) { float a = knob_min(slot, k); knob_put(a + (knob_max(slot, k) - a) * part, slot, k, 1); } }
static float turned(float v, int slot, int k, int n) {                                       /* fast turns go further on knobs with a long way */
    float a = knob_min(slot, k), w = knob_max(slot, k) - a, st = knob_step(slot, k); int m = n < 0 ? -n : n; if (!(st > 0)) return v; if (m > 1 && w > 20) n = (int)(w / st / 150.f * (float)m * (float)n); return v + st * (float)n;
}
float knob_far(float v, int slot, int k, int n) { return turned(v, slot, k, n); }
void knob_turn(int slot, int k, int n) { if ((unsigned)slot < SLOTS && (unsigned)k < KNOBS) knob_put(turned(knob_raw(slot, k), slot, k, n), slot, k, 1); }

/* ---- which effect ---- */
int fx_count(int slot) { if (slot == CAB) return cabs(); uint8_t *l = LIB; return l && (unsigned)slot < *(uint32_t *)(l + 0x14) ? (int)**(uint32_t **)(l + 0x18 + 4 * slot) : 0; }
uint32_t fx_id(int slot, int v) { if (slot == CAB) return cab_id(v); MOD(slot, v, m, a); return a ? a->id : 0; }
int fx_find(int slot, uint32_t id) { for (int v = 0, n = fx_count(slot); v < n; v++) if (fx_id(slot, v) == id) return v; return NONE; }
int fx_now(int slot) { return (unsigned)slot < SLOTS ? G.now[slot] : 0; }
int slot_none(int s) { return fx_id(s, fx_now(s)) - 0x01000185u < 9u; }          /* the first of every list, which the display calls None: neither lamp nor tab for it. By its number: */
int fx_name(int slot, int v, char *to, int len) {
    if (slot == CAB) { if ((unsigned)v >= (unsigned)cabs()) return copy(to, "Invalid", len), -1; return cab_name(v, to, len); }
    MOD(slot, v, m, a); return a ? copy(to, (const char *)m + a->name, len) : (copy(to, "?", len), -1);
}
int fx_category(int slot, int v, char *to, int len) {
    if (slot == CAB) { if ((unsigned)v >= (unsigned)cabs()) return copy(to, "Invalid", len), -1; return cab_class(v, to, len); }
    MOD(slot, v, m, a); return a ? copy(to, (const char *)m + a->class, len) : (copy(to, "?", len), -1);
}
/* todo: 1 order, levels and switches, 2 effects too; fresh: 2 only the effects that changed start anew, else all do (what the editor's part asks for) */
void go(int todo, int fresh) { uint32_t w = v_lock(); if (todo == 2) { if (G.todo != 2 || G.fresh == 2) G.fresh = (uint8_t)fresh; G.todo = 2; } else if (G.todo != 2) G.todo = 1; G.hush = 1; v_unlock(w); }
static void chosen(int slot, int v) {
    scene_slot_new(slot); G.now[slot] = (uint8_t)v; uint32_t id = G.p.id[slot] = fx_id(slot, v); int m = slot == CAB ? 0 : v, n = knob_count(slot); if (n > KNOBS) n = KNOBS;
    for (int k = 0; k < n; k++) G.p.knob[slot][knob_place(slot, m, k)] = slot == CAB ? cab_knob(v, k) : knob_start(slot, m, k);
    struct { uint16_t kind, size; uint8_t slot, pad[3]; uint32_t id; } r = { 0x16, 8, (uint8_t)slot, { 0 }, id }; editor_tell(&r, 12, 0x12);
}
void fx_select(int slot, int v) {
    if ((unsigned)slot >= SLOTS || (unsigned)v >= (unsigned)fx_count(slot) || (G.now[slot] == v && G.p.id[slot] == fx_id(slot, v))) return;
    G.follow = 0; { extern volatile uint8_t e_last; e_last = (uint8_t)slot; }
    if (slot == AMP && G.s.auto_cab) { MOD(AMP, v, m, a); int c = a ? cab_of(a->cab) : -1; if (c >= 0) chosen(CAB, c); }
    chosen(slot, v);
    for (int i = 0; i < 3; i++) { if (G.p.quick_slot[i] == slot && (unsigned)G.p.quick_knob[i] >= (unsigned)knob_count(slot)) G.p.quick_knob[i] = 0; quick_tell(i); }
    for (int p = 0; p < 3; p++) for (int n = 0; n < 3; n++) {
        foot_t *f = &G.p.foot[p][n]; if (f->slot != slot) continue; int k = f->knob;
        if ((unsigned)k >= (unsigned)knob_count(slot) || knob_max(slot, k) < f->hi || f->lo < knob_min(slot, k)) { f->knob = 0; f->hi = knob_max(slot, 0); f->lo = knob_min(slot, 0); }
        exp_tell(p, n);
    }
    if (slot == WAH) wah_gone();
    go(2, 2); patch_touch(1);
}

/* ---- loading: from the main loop, once the sound has faded out ---- */
typedef struct { uint32_t code, code_max, fast, fast_size, slow, slow_size; } room_t;
/* where the module of each place goes: its code (fast memory), its data (chip's memory; SDRAM). The modules are linked for these places; a place without memory of its own has size 0. The original table, but the reverbs have what drives and the cabinet do not need of the chip's memory (build/effects.py, rooms) */
static const room_t ROOM[11] = { { 0x33200, 0x4000, 0x20204000, 0xe400, 0x815ba000, 0x56400 }, { 0x37200, 0x2000, 0x20212400, 0x4400, 0x81610400, 0 }, { 0x39200, 0x5400, 0x20216800, 0x6800, 0x81610400, 0x23000 }, { 0x3e600, 0x27c00, 0x20242800, 0, 0x81633400, 0x23000 },
    { 0x66200, 0x2000, 0x20242800, 0x4000, 0x81656400, 0 }, { 0x68200, 0x3400, 0x20246800, 0x8000, 0x81656400, 0x1d800 }, { 0x6b600, 0x2800, 0x2024e800, 0x400, 0x81673c00, 0 }, { 0x6de00, 0x4000, 0x2024ec00, 0xe400, 0x81673c00, 0x56400 },
    { 0x71e00, 0x3000, 0x2025d000, 0xc00, 0x816ca000, 0x409c00 }, { 0x74e00, 0x3000, 0x2021d000, 0x25800, 0x81ad3c00, 0x96000 }, { 0x77e00, 0x200, 0x2025e000, 0, 0x81b69c00, 0 } };
static int load(int slot, int v) {
    uint8_t *m = module(slot, v); if (!m) return -1; mod_t *h = (mod_t *)(void *)m; const room_t *r = &ROOM[slot]; if (h->magic != 0xffaa55aa || h->code_size > r->code_max) return -1;
    MODULE[slot] = 0; __asm volatile("dsb"); memcpy((void *)(uintptr_t)r->code, m + h->code, h->code_size); if (r->slow_size) memcpy((void *)(uintptr_t)r->slow, m + h->code + h->code_size, h->size - h->code - h->code_size);          /* the wah's place starts where the drive's does, but has none: not even the bytes a module is filled up with */
    for (uint32_t at = r->slow & ~31u; r->slow_size && at < r->slow + h->size - h->code - h->code_size; at += 32) *(volatile uint32_t *)0xe000ef68 = at;          /* a pedal's code for its knobs lies there (build/effects.py, COLD): out of the data cache */
    __asm volatile("dsb"); *(volatile uint32_t *)0xe000ef50 = 0; __asm volatile("dsb\n isb");                     /* and what was there before out of the one for code */
    h->mark = 0xffaa0000u | (unsigned)(v & 0xffff); MODULE[slot] = (uint32_t)(uintptr_t)m; return 0;
}
void engine_apply(void) {
    if (!G.todo || G.fade) return; uint32_t w = v_lock(); G.run = 0; G.hush = 1; G.follow = 1; __asm volatile("dsb"); v_unlock(w);
    int todo = G.todo, fresh = G.fresh; G.fresh = 0; v_input(G.s.in_type);
    G.loop_mode = G.p.loop_mode; for (int i = 0; i < 2; i++) { G.loop_pos[i] = G.p.loop_pos[i]; G.loop_level[i] = G.p.loop_level[i]; } G.on = G.p.on; for (int i = 0; i < SLOTS; i++) G.order[i] = G.p.order[i];
    if (todo == 2) for (int s = 0; s < SLOTS; s++) {
        for (int k = 0; k < KNOBS; k++) G.knob[s][k] = G.p.knob[s][k];
        int other = G.loaded[s] != G.now[s]; if (other) { if (G.now[s] >= fx_count(s)) G.now[s] = 0; G.loaded[s] = G.now[s]; load(s, variant(s)); }
        if (!other && fresh == 2) continue;                                                  /* this one plays on, with its echoes */
        uint32_t m = MODULE[s], word = s == CAB ? cab_data(G.now[CAB]) : 60000u / (G.p.bpm ? G.p.bpm : 120u); if (m) ((const mod_t *)(uintptr_t)m)->start((const float *)G.knob[s], &word);
    }
    w = v_lock(); G.todo = 0; if (G.engine <= 2) { G.run = G.engine == 2; G.hush = G.engine == 0; } __asm volatile("dsb"); v_unlock(w);
}
