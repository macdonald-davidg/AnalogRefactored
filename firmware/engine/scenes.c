/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* Scenes: up to four states of one patch, changed at once and without a gap, because nothing is loaded. A scene has its own blocks on and off, FX loop on or off and lit Ctrl switches; and its own value for every knob that was turned while more than one scene was in use, up to 24
 * knobs (patch volume counts as one). All other knobs, the effects themselves, their order, tempo, pedals and switches are the patch's. A scene comes into use when it is first chosen, as a copy of the one before.
 * The scene on show lives where the patch always did (G.p); the others wait here. In the flash they lie behind the patch, in the part of its record that was empty: older images read the patch as it was saved, in the scene it was saved in. */
#include "core.h"
#include "jumps.h"
extern volatile uint32_t e_dip;                                                              /* frame.c: blocks whose knobs wait for a moment of silence */
enum { SCENES = 4, OWN_MOST = 24, PLACES = SLOTS * KNOBS + 1, VOLUME = PLACES - 1, SC_MARK = 0x5c, SC_VERSION = 1, LOOP_OFF = 0x8000 };
typedef struct { uint8_t mark, version, now, used; uint16_t on[SCENES]; uint8_t ctrl[SCENES]; char name[SCENES][8]; uint8_t own[21], n, v[SCENES][OWN_MOST][3], rest[22]; } scenes_t;          /* own: a bit for each knob, block * 15 + place, the last is the volume; v: its values in that order, floats without their last 8 bits */
typedef struct { patch_t p; scenes_t s; } record_t; _Static_assert(sizeof(scenes_t) == 380 && sizeof(record_t) == 0x54c, "a record of the flash");
static struct { uint8_t now, used, all, full, n, ctrl[SCENES], own[21]; uint16_t on[SCENES]; char name[SCENES][9]; float v[SCENES][PLACES]; } sc = { .used = 1 };
static float sc_live(int i) { return i == VOLUME ? (float)G.p.vol : G.p.knob[i / KNOBS][i % KNOBS]; }
static int sc_own(int i) { return sc.own[i >> 3] >> (i & 7) & 1; }
static void sc_drop(int i) { if (sc_own(i)) { sc.own[i >> 3] &= (uint8_t)~(1 << (i & 7)); sc.n--; } }
static int sc_many(void) { return (sc.used & (sc.used - 1)) != 0; }
static void sc_keep(void) {                                                                  /* what is on show, into its scene */
    int c = 0, n = sc.now; for (int i = 0; i < 8; i++) c |= (G.p.ctrl_on[i] != 0) << i; sc.ctrl[n] = (uint8_t)c; sc.on[n] = (uint16_t)((G.p.on & 0x7ff) | (G.p.loop_mode & 2 ? LOOP_OFF : 0)); for (int i = 0; i < PLACES; i++) if (sc_own(i)) sc.v[n][i] = sc_live(i);
}
static void sc_tidy(void) { sc_keep(); for (int i = 0; i < PLACES; i++) if (sc_own(i)) { int same = 1; for (int k = 0; k < SCENES; k++) if (sc.used >> k & 1 && sc.v[k][i] != sc.v[sc.now][i]) same = 0; if (same) sc_drop(i); } }          /* knobs that stand alike in all scenes need no place */
static int sc_partner(int i) {                                                               /* a time and its Sync go together: a beat's number would be nonsense as milliseconds */
    int s = i / KNOBS; if (i >= VOLUME) return NONE; for (int k = knob_count(s) - 1; k >= 0; k--) { const knob_t *q = knob_of(s, k); if (q->at == i % KNOBS && q->pair >> 4) return s * KNOBS + place(s, q->pair & 15); } return NONE;
}
void scene_turned(int slot, int at) {                                                        /* before a knob changes by hand, MIDI or editor (not by a pedal); slot 11: the volume */
    if (!sc_many()) return; int i = slot >= SLOTS ? VOLUME : slot * KNOBS + at, j = sc_partner(i); if (j == i) j = NONE;
    if (sc.all) { sc_drop(i); if (j >= 0) sc_drop(j); return; }
    int need = !sc_own(i) + (j >= 0 && !sc_own(j)); if (!need) return; if (sc.n + need > OWN_MOST) sc_tidy(); need = !sc_own(i) + (j >= 0 && !sc_own(j)); if (sc.n + need > OWN_MOST) { sc.full = 1; return; }
    for (int t = 0; t < 2; t++) { int k = t ? j : i; if (k < 0 || sc_own(k)) continue; for (int n = 0; n < SCENES; n++) sc.v[n][k] = sc_live(k); sc.own[k >> 3] |= (uint8_t)(1 << (k & 7)); sc.n++; }
}
void scene_slot_new(int slot) { for (int k = 0; k < KNOBS; k++) sc_drop(slot * KNOBS + k); }          /* another effect: all scenes start with its usual values */
int scene_now(void) { return sc.now; } int scene_used(int n) { return (unsigned)n < SCENES ? sc.used >> n & 1 : 0; } int scene_many(void) { return sc_many(); }
int scene_full(void) { int f = sc.full; sc.full = 0; return f; } int scene_owns(void) { return sc.n; }
int scene_all(void) { return sc.all; } void scene_all_set(int on) { sc.all = on != 0; tell(0x3005, 1, sc.all); }
int scene_knob(int slot, int k) { return sc_many() && (slot == SLOTS ? sc_own(VOLUME) : (unsigned)slot < SLOTS && sc_own(slot * KNOBS + place(slot, k))); }
int scene_name(int n, char *to) { if ((unsigned)n >= SCENES) n = 0; if (sc.name[n][0]) { copy(to, sc.name[n], 9); return 1; } copy(to, "Scene 1", 9); to[6] = (char)('1' + n); return 0; }
void scene_name_set(int n, const char *s) { if ((unsigned)n >= SCENES) return; char t[9]; copy(t, s, 9); int e = 0; while (t[e]) e++; while (e && t[e - 1] == ' ') t[--e] = 0; memcpy(sc.name[n], t, 9); patch_touch(1); }
static uint32_t sc_jumps(int s) { uint32_t id = s == CAB ? 0 : fx_id(s, G.now[s]); for (unsigned i = 0; i < sizeof JUMPS / sizeof *JUMPS; i++) if (JUMPS[i].id == id) return JUMPS[i].knobs; return 0x7fff; }          /* its knobs that click when they jump */
void scene_set(int n) {
    if ((unsigned)n >= SCENES || n == sc.now) return; int from = sc.now; sc_keep(); if (!(sc.used >> n & 1)) { sc.used |= (uint8_t)(1 << n); sc.on[n] = sc.on[from]; sc.ctrl[n] = sc.ctrl[from]; for (int i = 0; i < PLACES; i++) sc.v[n][i] = sc.v[from][i]; } sc.now = (uint8_t)n;
    uint32_t was = G.p.on, on = sc.on[n] & 0x7ffu; if (linked()) on = (on & ~(uint32_t)(WAH_ | VOL_)) | (was & (WAH_ | VOL_));          /* which of wah and volume is on is the treadle's affair */
    static uint8_t moved[PLACES]; int vol = 0, loop = 0; uint32_t dip = 0; if (G.follow && G.run) for (int s = 0; s < SLOTS; s++) if (was >> s & 1) { uint32_t q = 0; for (int k = 0; k < KNOBS; k++) if (sc_own(s * KNOBS + k) && G.p.knob[s][k] != sc.v[n][s * KNOBS + k]) q |= 1u << k; if (q && q & sc_jumps(s)) dip |= 1u << s; }
    uint32_t w = v_lock();                                                          /* all between two blocks of sound */
    for (int i = 0; i < VOLUME; i++) { int s = i / KNOBS, k = i % KNOBS; moved[i] = 0; if (!sc_own(i) || G.p.knob[s][k] == sc.v[n][i]) continue; G.p.knob[s][k] = sc.v[n][i]; if (G.follow && !((dip | e_dip) >> s & 1)) G.knob[s][k] = sc.v[n][i]; moved[i] = 1; }
    if (sc_own(VOLUME) && G.p.vol != (int)sc.v[n][VOLUME]) { G.p.vol = (uint8_t)sc.v[n][VOLUME]; vol = 1; } int mode = (G.p.loop_mode & 1) | (sc.on[n] & LOOP_OFF ? 2 : 0); if (mode != G.p.loop_mode) { G.p.loop_mode = (uint8_t)mode; if (G.follow) G.loop_mode = (uint8_t)mode; loop = 1; }
    e_dip |= dip; G.p.on = on; rings(); if (G.follow) G.on = on; v_unlock(w);
    slots_heard(was ^ on); for (int i = 0; i < VOLUME; i++) if (moved[i]) knob_tell(i / KNOBS, i % KNOBS); if (vol) tell(6, 0, G.p.vol); if (loop) tell(6, 5, G.p.loop_mode);
    for (int c = 0; c < 8; c++) { int lit = sc.ctrl[n] >> c & 1; if ((G.p.ctrl_on[c] != 0) != lit) { G.p.ctrl_on[c] = (uint8_t)lit; ctrl_tell(c); } }
    for (int p = 0; p < 2; p++) { if (p && G.s.jack[1]) break; int page = p ? 2 : G.p.page; for (int i = 0; i < 3; i++) { foot_t *f = foot(page, i); if (f && f->slot >= 0 && f->knob >= 0 && scene_knob(f->slot, f->knob)) knob_put(f->lo + (f->hi - f->lo) * G.pedal[p], f->slot, f->knob, 0); } }          /* a pedal's knob stands where the pedal does */
    tell(0x3005, 0, n);
}
void scene_step(int d) { for (int i = 1; i <= SCENES; i++) { int n = (sc.now + SCENES + d * i) & 3; if (n == sc.now) break; if (!sc_many() || sc.used >> n & 1) { scene_set(n); return; } } }          /* through those in use */
void scene_remove(int n) { if ((unsigned)n >= SCENES || !(sc.used >> n & 1) || !sc_many()) return; if (n == sc.now) scene_step(n ? -1 : 1); sc.used &= (uint8_t)~(1 << n); sc.name[n][0] = 0; if (!sc_many()) { memset(sc.own, 0, sizeof sc.own); sc.n = 0; } patch_touch(1); tell(0x3005, 2, n); }
void scene_copy(int n) { if ((unsigned)n >= SCENES || n == sc.now) return; sc_keep(); sc.used |= (uint8_t)(1 << n); sc.on[n] = sc.on[sc.now]; sc.ctrl[n] = sc.ctrl[sc.now]; for (int i = 0; i < PLACES; i++) sc.v[n][i] = sc.v[sc.now][i]; patch_touch(1); tell(0x3005, 3, n); }          /* the one on show, into another */
void scene_alike(int slot, int at) { if ((unsigned)slot > SLOTS || (unsigned)at >= KNOBS || !sc_many()) return; uint8_t was = sc.all; sc.all = 1; scene_turned(slot, at); sc.all = was; patch_touch(1); }          /* this knob as it is now, in all scenes */

/* ---- to and from a record of the flash ---- */
static int sc_good(const scenes_t *b) { int n = 0; for (int i = 0; i < PLACES; i++) n += b->own[i >> 3] >> (i & 7) & 1; return b->mark == SC_MARK && b->version == SC_VERSION && b->now < SCENES && b->used < 1 << SCENES && b->used >> b->now & 1 && b->n == n && n <= OWN_MOST; }
int scenes_pack(scenes_t *b) {                                                               /* 0: nothing worth keeping */
    memset(b, 0, sizeof *b); int named = 0; for (int k = 0; k < SCENES; k++) named |= sc.name[k][0]; if (!sc_many() && !named && !sc.now) return 0; sc_tidy(); b->mark = SC_MARK; b->version = SC_VERSION; b->now = sc.now; b->used = sc.used; memcpy(b->own, sc.own, 21); b->n = sc.n;
    for (int k = 0; k < SCENES; k++) { int u = sc.used >> k & 1, c = 0; b->on[k] = u ? sc.on[k] : 0; b->ctrl[k] = u ? sc.ctrl[k] : 0; for (int i = 0; i < 8 && sc.name[k][i]; i++) b->name[k][i] = sc.name[k][i]; if (u) for (int i = 0; i < PLACES; i++) if (sc_own(i)) { union { float f; uint32_t u; } x = { sc.v[k][i] }; x.u = (x.u + 128) >> 8; memcpy(b->v[k][c++], &x.u, 3); } } return 1;
}
void scenes_unpack(const scenes_t *b) {                                                      /* the patch itself (G.p) is the scene `now` and is already there */
    memset(&sc, 0, sizeof sc); sc.used = 1; if (!sc_good(b)) return; sc.now = b->now; sc.used = b->used; memcpy(sc.own, b->own, 21); sc.own[20] &= 0x3f; sc.n = b->n;
    for (int k = 0; k < SCENES; k++) { int c = 0; sc.on[k] = b->on[k]; sc.ctrl[k] = b->ctrl[k]; for (int i = 0; i < 8; i++) sc.name[k][i] = b->name[k][i]; for (int i = 0; i < PLACES; i++) if (sc_own(i)) { union { uint32_t u; float f; } x = { 0 }; memcpy(&x.u, b->v[k][c++], 3); x.u <<= 8; float f = x.f; if (!(f > -1e6f && f < 1e6f) || (i == VOLUME && !(f >= 0 && f <= 100))) f = sc_live(i); sc.v[k][i] = f; } }
    if (!sc_many()) { memset(sc.own, 0, sizeof sc.own); sc.n = 0; }
}
static record_t sc_rec;
int scenes_read(int n, scenes_t *to) { if ((unsigned)n < 256 && log_read(G.record[n], &sc_rec, sizeof sc_rec) && sc_rec.p.magic == 0x5aa5 && sc_rec.p.version == 3 && sc_good(&sc_rec.s)) { *to = sc_rec.s; return 1; } memset(to, 0, sizeof *to); return 0; }
void scenes_open(int n) { scenes_t b; scenes_read(n, &b); scenes_unpack(&b); }
int record_put(int n, const record_t *r) { return log_write(G.record[n], r, sc_good(&r->s) ? (int)sizeof *r : (int)sizeof r->p); }
int patch_put(int n) { static record_t r; r.p = G.p; scenes_pack(&r.s); return record_put(n, &r); }          /* the patch on show with its scenes, into place n */
