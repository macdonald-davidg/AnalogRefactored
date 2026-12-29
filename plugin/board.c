/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The board: board.h. The playing thread reads a plan, a list of uses in order that never changes; an edit makes a new one and hands it over. The old one is put away when the playing thread has let go of it. */
#include <math.h>
#include <setjmp.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "board.h"
#include "wasm-rt.h"
#ifdef _WIN32
#include <windows.h>
typedef SRWLOCK lock_t; static void lock_new(lock_t *l) { InitializeSRWLock(l); } static void lock(lock_t *l) { AcquireSRWLockExclusive(l); } static void unlock(lock_t *l) { ReleaseSRWLockExclusive(l); } static int trylock(lock_t *l) { return TryAcquireSRWLockExclusive(l); }
static double now(void) { LARGE_INTEGER a, f; QueryPerformanceCounter(&a); QueryPerformanceFrequency(&f); return (double)a.QuadPart / (double)f.QuadPart; }
static lock_t once = SRWLOCK_INIT;
#else
#include <pthread.h>
#include <time.h>
typedef pthread_mutex_t lock_t; static void lock_new(lock_t *l) { pthread_mutex_init(l, 0); } static void lock(lock_t *l) { pthread_mutex_lock(l); } static void unlock(lock_t *l) { pthread_mutex_unlock(l); } static int trylock(lock_t *l) { return !pthread_mutex_trylock(l); }
static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + 1e-9 * (double)t.tv_nsec; }
static lock_t once = PTHREAD_MUTEX_INITIALIZER;
#endif
enum { NAMLEN = 64, CABSLOT = 5, CABTAB = 0x2000, NEW = 36 };
#define CAB0 0x0A010000u
#define ISCAB(id) (((id) & 0xffff0000u) == CAB0)
typedef struct use {
    int uid; uint32_t id; const fx_t *f; void *inst; volatile float p[BK + 1]; atomic_int on; atomic_int dead; int refs;      /* refs: plans that name it; editing side only */
    int was, left;                                                       /* the playing thread's: switching over */
    char name[NAMLEN]; unsigned char *file; size_t nfile;
} use_t;
typedef struct plan { int n; use_t *u[BMAX]; struct plan *next; } plan_t;
typedef struct { double pos, step; int taps, fill; float *k; float x[2][1 << 13]; } rate_t;          /* a change of rate: taps a side of each place, 512 places between two samples */
struct board {
    lock_t lk; int uid; plan_t *cur; _Atomic(plan_t *) want; _Atomic(plan_t *) has; plan_t *old; atomic_uint changes, turned;
    volatile float main_[M_N]; struct { atomic_int uid; atomic_int place; _Atomic float x; } a[AUTO];          /* x: what the host set a free one to; it means nothing, but hosts expect it back */
    double fs; int latency; rate_t in, out; float bin[2][BN], fi[2], fo; int nb; float *oq[2]; int on_, oqs; float gin, gout, fade; double load; atomic_int reset;
    _Atomic float pin, pout, cpu; atomic_int over;
};

/* ---- an effect that breaks its memory's bounds does not take the host along: it is passed by from then on */
#if defined(__SSE__)
#include <immintrin.h>
#define FLUSH unsigned mx_ = _mm_getcsr(); _mm_setcsr(mx_ | 0x8040);          /* numbers too small to hear become 0: they are slow */
#define BACK_ _mm_setcsr(mx_);
#elif defined(__aarch64__)
#define FLUSH uint64_t mx_; __asm__ volatile("mrs %0, fpcr" : "=r"(mx_)); __asm__ volatile("msr fpcr, %0" : : "r"(mx_ | 1u << 24));
#define BACK_ __asm__ volatile("msr fpcr, %0" : : "r"(mx_));
#else
#define FLUSH
#define BACK_
#endif
static _Thread_local jmp_buf *net;
void board_trap(wasm_rt_trap_t code) { (void)code; if (net) longjmp(*net, 1); abort(); }
int board_wasm(void) { static int up; lock(&once); if (!up) { wasm_rt_init(); up = 1; } unlock(&once); return 1; }
#define GUARD(u, what) do { jmp_buf j_, *was_ = net; net = &j_; if (!setjmp(j_)) { what; } else atomic_store(&(u)->dead, 1); net = was_; } while (0)

/* the marks of lanes, as effects that do nothing by themselves (lanes, below) */
typedef struct { float l, r; int set; } gain_t;
static void *mark_make(void) { return calloc(1, sizeof(gain_t)); } static void mark_drop(void *g) { free(g); } static void mark_ctl(void *g, const float *p, uint32_t w) { (void)p; (void)w; ((gain_t *)g)->set = 0; }
static void mark_proc(void *g, float *x, const float *p, const float *key, int on, uint32_t beat) { (void)g; (void)x; (void)p; (void)key; (void)on; (void)beat; }
static const bknob_t LANE[3] = { { "Level", -60, 12, .5f, -6, 0, 0, 0, "%.1f dB", 0, 0 }, { "Pan", -100, 100, 1, 0, 1, 0, 0, "%.0f", 0, 0 }, { "Flip", 0, 1, 1, 0, 2, 0, 0, "%.0f", 0, 0 } };
#define MARK(id, key, name, n) { id, key, name, 11, n, LANE, mark_make, mark_drop, mark_ctl, mark_proc, 0, 0, 0 }
static const fx_t MARKS[3] = { MARK(SPLIT, "split", "Split", 0), MARK(NEXT, "next", "Next lane", 3), MARK(MIX, "mix", "Mix", 3) };
const fx_t *fx_find(uint32_t id) { if (id >= SPLIT && id <= MIX) return MARKS + (id - SPLIT); if (ISCAB(id)) id = 0x01000184u; for (int i = 0; i < NFX; i++) if (FX[i].id == id) return FX + i; return 0; }
static float held(const fx_t *f, int place, float v)                      /* within its range; a time or rate with Sync on is a note value, 0 to 10, so its range is both */
{
    if (!(v == v)) v = 0;
    if (place == BK) return v >= .5f;
    for (int i = 0; i < f->nk; i++) if (f->k[i].place == place) { const bknob_t *k = f->k + i; float lo = k->pair >> 4 == 1 && k->lo > 0 ? 0 : k->lo; return v < lo ? lo : v > k->hi ? k->hi : v; }
    return 0;
}
static uint32_t base_word(const use_t *u) { (void)u; return 500; }

/* ---- making and ending a use; editing side */
static void feed(use_t *u)                                               /* what lies outside an effect's own memory on the pedal */
{
    const fx_t *f = u->f; uint32_t zero_ = 0;
    if (!strcmp(f->key, "cabs")) {
        uint32_t t = f->sym(u->inst, 0), ir = f->sym(u->inst, 1), at = f->room(u->inst, CABS_N + 8192); if (!at) return; char *m = f->mem(u->inst); memcpy(m + at, CABS_, CABS_N); int i = ISCAB(u->id) ? (int)(u->id & 0xffff) : 0; uint32_t tab = at + CABTAB, q = i < 70 ? tab + 4096 * (uint32_t)i : at + ((CABS_N + 4095) & ~4095u);
        if (u->file) { q = at + ((CABS_N + 4095) & ~4095u); memset(m + q, 0, 4096); memcpy(m + q, u->file, u->nfile < 4096 ? u->nfile : 4096); } memcpy(m + t, &tab, 4); memcpy(m + ir, &q, 4);
    } else if (!strcmp(f->key, "nam")) {
        uint32_t lib = f->sym(u->inst, 0), st = f->sym(u->inst, 1), size = 0x1000 + CAPS_N + 12, at = f->room(u->inst, size + 0x4000); if (!at) return; char *m = f->mem(u->inst); memset(m + at, 0, 0x1000); memcpy(m + at + 12, &size, 4); memcpy(m + at + 0x1000, CAPS_, CAPS_N); uint32_t tail[3] = { 0x4B50434Fu, (uint32_t)NCAP, 0x1000 }; memcpy(m + at + 0x1000 + CAPS_N, tail, 12); memcpy(m + lib, &at, 4);
        uint32_t none = (at + size + 4095) & ~4095u, mine = none; if (u->file && none + 0x4000 <= at + ((size + 0x4000 + 65535) & ~65535u)) { mine = none + 0x2000; memset(m + mine, 0, 0x2000); memcpy(m + mine, u->file, u->nfile < 0x2000 ? u->nfile : 0x2000); }
        for (int i = 0; i < 10; i++) memcpy(m + st + 4 * i, i ? &none : &mine, 4);
    }
    (void)zero_;
}
static int build(use_t *u) { u->inst = u->f->make(); if (!u->inst) return 0; atomic_store(&u->dead, 0); feed(u); float p[BK]; for (int i = 0; i < BK; i++) p[i] = u->p[i]; GUARD(u, u->f->ctl(u->inst, p, base_word(u))); return 1; }
static use_t *use_new(uint32_t id)
{
    const fx_t *f = fx_find(id); if (!f || (ISCAB(id) && (id & 0xffff) >= 90)) return 0; use_t *u = calloc(1, sizeof *u); if (!u) return 0;
    u->id = id; u->f = f; for (int i = 0; i < f->nk; i++) u->p[f->k[i].place] = f->k[i].start; if (!strcmp(f->key, "cabs") && !ISCAB(id)) u->id = CAB0; atomic_init(&u->on, 1); u->left = f->slot == 3 ? 36 : 12;
    return u;
}
static void use_free(use_t *u) { if (!u) return; if (u->inst) u->f->drop(u->inst); free(u->file); free(u); }

/* ---- plans */
static void tidy(board_t *b)                                             /* plans the playing thread has done with, and uses no plan names any more */
{
    plan_t **q = &b->old, *has = atomic_load(&b->has), *want = atomic_load(&b->want);
    while (*q) { plan_t *p = *q; if (p == has || p == want || p == b->cur) { q = &p->next; continue; } *q = p->next; for (int i = 0; i < p->n; i++) if (!--p->u[i]->refs) use_free(p->u[i]); free(p); }
}
static void hand(board_t *b, plan_t *p) { for (int i = 0; i < p->n; i++) p->u[i]->refs++; b->cur->next = b->old; b->old = b->cur; b->cur = p; atomic_store(&b->want, p); atomic_fetch_add(&b->changes, 1); tidy(b); }
static plan_t *again(const board_t *b) { plan_t *p = calloc(1, sizeof *p); if (p) { p->n = b->cur->n; memcpy(p->u, b->cur->u, sizeof p->u); } return p; }
static int where(const board_t *b, int uid) { for (int i = 0; i < b->cur->n; i++) if (b->cur->u[i]->uid == uid) return i; return -1; }
static use_t *the(const board_t *b, int uid) { int i = where(b, uid); return i < 0 ? 0 : b->cur->u[i]; }

board_t *board_new(void)
{
    board_t *b = calloc(1, sizeof *b); if (!b) return 0; lock_new(&b->lk); b->cur = calloc(1, sizeof *b->cur); atomic_init(&b->want, b->cur); atomic_init(&b->has, b->cur); for (int i = 0; i < AUTO; i++) atomic_init(&b->a[i].uid, 0); b->fade = 1; b->gin = b->gout = 1; b->uid = 1; board_start(b, 44100); return b;
}
void board_free(board_t *b) { if (!b) return; plan_t *none = calloc(1, sizeof *none); lock(&b->lk); hand(b, none); atomic_store(&b->has, none); tidy(b); unlock(&b->lk); free(none); free(b->in.k); free(b->out.k); free(b->oq[0]); free(b->oq[1]); free(b); }

/* ---- editing */
int board_count(board_t *b) { lock(&b->lk); int n = b->cur->n; unlock(&b->lk); return n; }
int board_uid(board_t *b, int at) { lock(&b->lk); int u = at >= 0 && at < b->cur->n ? b->cur->u[at]->uid : -1; unlock(&b->lk); return u; }
uint32_t board_id(board_t *b, int uid) { lock(&b->lk); use_t *u = the(b, uid); uint32_t id = u ? u->id : 0; unlock(&b->lk); return id; }
int board_add(board_t *b, uint32_t id, int at)
{
    lock(&b->lk); int r = -1; use_t *u = b->cur->n < BMAX ? use_new(id) : 0; plan_t *p = u && build(u) ? again(b) : 0;
    if (p) { if (at < 0 || at > p->n) at = p->n; memmove(p->u + at + 1, p->u + at, sizeof *p->u * (size_t)(p->n - at)); p->u[at] = u; p->n++; r = u->uid = b->uid++; hand(b, p); } else use_free(u);
    unlock(&b->lk); return r;
}
int board_drop(board_t *b, int uid)
{
    lock(&b->lk); int i = where(b, uid); plan_t *p = i >= 0 ? again(b) : 0;
    if (p) { memmove(p->u + i, p->u + i + 1, sizeof *p->u * (size_t)(p->n - i - 1)); p->n--; hand(b, p); for (int k = 0; k < AUTO; k++) if (atomic_load(&b->a[k].uid) == uid) atomic_store(&b->a[k].uid, 0); }
    unlock(&b->lk); return p ? 0 : -1;
}
int board_move(board_t *b, int uid, int to)
{
    lock(&b->lk); int i = where(b, uid); plan_t *p = i >= 0 ? again(b) : 0;
    if (p) { use_t *u = p->u[i]; memmove(p->u + i, p->u + i + 1, sizeof *p->u * (size_t)(p->n - i - 1)); if (to < 0) to = 0; if (to > p->n - 1) to = p->n - 1; memmove(p->u + to + 1, p->u + to, sizeof *p->u * (size_t)(p->n - 1 - to)); p->u[to] = u; hand(b, p); }
    unlock(&b->lk); return p ? 0 : -1;
}
static int swap_in(board_t *b, int i, use_t *u) { plan_t *p = build(u) ? again(b) : 0; if (!p) { use_free(u); return -1; } u->uid = p->u[i]->uid; p->u[i] = u; hand(b, p); return 0; }
int board_change(board_t *b, int uid, uint32_t id)                       /* another effect in the same place; between cabinets the knobs stay */
{
    lock(&b->lk); int i = where(b, uid), r = -1; use_t *u = i >= 0 ? use_new(id) : 0;
    if (u) { use_t *o = b->cur->u[i]; if (o->f == u->f) for (int k = 0; k < BK; k++) u->p[k] = o->p[k]; else for (int k = 0; k < AUTO; k++) if (atomic_load(&b->a[k].uid) == uid && atomic_load(&b->a[k].place) != BK) atomic_store(&b->a[k].uid, 0); atomic_store(&u->on, atomic_load(&o->on)); r = swap_in(b, i, u); }
    unlock(&b->lk); return r;
}
int board_file(board_t *b, int uid, const char *name, const void *data, size_t n)
{
    lock(&b->lk); int i = where(b, uid), r = -1; use_t *o = i >= 0 ? b->cur->u[i] : 0; int cab = o && !strcmp(o->f->key, "cabs"), cap = o && !strcmp(o->f->key, "nam");
    if (n >= 16 && n <= 0x2000 && ((cab && n <= 4096 && !memcmp(data, "OCB1", 4)) || (cap && (!memcmp(data, "OA21", 4) || !memcmp(data, "OCP1", 4))))) {
        use_t *u = use_new(cab ? CAB0 + 70 : o->id); if (u) { for (int k = 0; k < BK; k++) u->p[k] = o->p[k]; if (cap) u->p[0] = 1; atomic_store(&u->on, atomic_load(&o->on)); u->file = malloc(n); if (u->file) { memcpy(u->file, data, n); u->nfile = n; } snprintf(u->name, sizeof u->name, "%s", name ? name : ""); for (char *c = u->name; *c; c++) if ((unsigned char)*c < 32) *c = ' '; r = swap_in(b, i, u); }
    }
    unlock(&b->lk); return r;
}
static void put(board_t *b, use_t *u, int place, float v)
{
    (void)b; if (place == BK) { atomic_store(&u->on, v >= .5f); return; } v = held(u->f, place, v); float was = u->p[place];
    for (int i = 0; i < u->f->nk; i++) { const bknob_t *k = u->f->k + i; if (k->place == place && k->pair >> 4 == 2 && (was >= 1) != (v >= 1)) { const bknob_t *t = u->f->k + (k->pair & 15); u->p[t->place] = v >= 1 ? 4.f : t->start; } }          /* Sync on: a quarter; off: back to the usual time */
    u->p[place] = v;
}
int board_set(board_t *b, int uid, int place, float v) { if (place < 0 || place > BK) return -1; lock(&b->lk); use_t *u = the(b, uid); if (u) put(b, u, place, v); unlock(&b->lk); return u ? 0 : -1; }
float board_get(board_t *b, int uid, int place) { lock(&b->lk); use_t *u = the(b, uid); float v = !u || place < 0 || place > BK ? 0 : place == BK ? (float)atomic_load(&u->on) : u->p[place]; unlock(&b->lk); return v; }
int board_on(board_t *b, int uid, int on) { int r = board_set(b, uid, BK, (float)(on != 0)); atomic_fetch_add(&b->changes, 1); return r; }
int board_main(board_t *b, int what, float v) { if (what < 0 || what >= M_N || !(v == v)) return -1; float hi = what == M_MODE ? 3 : 24, lo = what == M_MODE ? 0 : -60; b->main_[what] = v < lo ? lo : v > hi ? hi : v; return 0; }
float board_main_get(board_t *b, int what) { return what >= 0 && what < M_N ? b->main_[what] : 0; }

/* ---- automation. The playing thread may put: it looks the use up in the plan it holds */
int board_auto(board_t *b, int n, int uid, int place) { if (n < 0 || n >= AUTO) return -1; lock(&b->lk); int ok = uid == 0 || the(b, uid) != 0; if (ok) { atomic_store(&b->a[n].uid, 0); atomic_store(&b->a[n].place, place); atomic_store(&b->a[n].uid, uid); atomic_fetch_add(&b->changes, 1); } unlock(&b->lk); return ok ? 0 : -1; }
int board_auto_of(board_t *b, int n, int *uid, int *place) { if (n < 0 || n >= AUTO) return 0; *uid = atomic_load(&b->a[n].uid); *place = atomic_load(&b->a[n].place); return *uid != 0; }
int board_auto_find(board_t *b, int uid, int place) { for (int n = 0; n < AUTO; n++) if (atomic_load(&b->a[n].uid) == uid && atomic_load(&b->a[n].place) == place) return n; return -1; }
static const bknob_t *knob(const fx_t *f, int place) { for (int i = 0; i < f->nk; i++) if (f->k[i].place == place) return f->k + i; return 0; }
static void range(const use_t *u, int place, float *lo, float *hi) { const bknob_t *k = knob(u->f, place); *lo = 0; *hi = 1; if (!k) return; *lo = k->lo; *hi = k->hi; if (k->pair >> 4 == 1 && u->p[u->f->k[k->pair & 15].place] >= 1) { *lo = 0; *hi = 10; } }
static float turned(const use_t *u, int place, float x) { if (place == BK) return x >= .5f; const bknob_t *k = knob(u->f, place); float lo, hi; range(u, place, &lo, &hi); x = x < 0 ? 0 : x > 1 ? 1 : x; float v = lo + (hi - lo) * x; if (k && (k->list || k->step >= 1 || hi == 10)) { float s = k->step >= 1 ? k->step : 1; v = lo + roundf((v - lo) / s) * s; } return v; }
void board_auto_put(board_t *b, int n, float x)
{
    if (n < 0 || n >= AUTO || !(x == x)) return; int uid = atomic_load(&b->a[n].uid), place = atomic_load(&b->a[n].place); if (!uid) { atomic_store(&b->a[n].x, x < 0 ? 0 : x > 1 ? 1 : x); return; } plan_t *p = atomic_load(&b->has);
    for (int i = 0; i < p->n; i++) if (p->u[i]->uid == uid) { put(b, p->u[i], place, turned(p->u[i], place, x)); atomic_fetch_add(&b->turned, 1); return; }
    if (trylock(&b->lk)) { use_t *u = the(b, uid); if (u) { put(b, u, place, turned(u, place, x)); atomic_fetch_add(&b->turned, 1); } unlock(&b->lk); }          /* put on the board since, or nothing plays */
}
float board_auto_get(board_t *b, int n)
{
    int uid, place; if (n < 0 || n >= AUTO) return 0; if (!board_auto_of(b, n, &uid, &place)) return atomic_load(&b->a[n].x); lock(&b->lk); use_t *u = the(b, uid); float r = 0; if (u) { if (place == BK) r = (float)atomic_load(&u->on); else { float lo, hi; range(u, place, &lo, &hi); r = hi > lo ? (u->p[place] - lo) / (hi - lo) : 0; } } unlock(&b->lk); return r < 0 ? 0 : r > 1 ? 1 : r;
}
static const char *plain(const use_t *u) { if (ISCAB(u->id)) { unsigned i = u->id & 0xffff; return u->file ? u->name : i < 70 ? CABNAME[i] : "Cabinet"; } if (!strcmp(u->f->key, "nam")) { int v = (int)(u->p[0] + .5f); if (v <= 10) return u->file ? u->name : "Capture"; if (v - 11 < NCAP) return CAPNAME[v - 11]; } const bknob_t *k = u->f->nk ? u->f->k : 0; if (u->f->slot == 3 && k && k->list) { int i = (int)(u->p[k->place] - k->lo + .5f); if (i >= 0 && i < k->nlist) return k->list[i]; } return u->f->name; }
void board_auto_text(board_t *b, int n, float x, char *to, int len, int name)
{
    static const char *const BEAT[] = { "1/1", "1/2", "1/2D", "1/2T", "1/4", "1/4D", "1/4T", "1/8", "1/8D", "1/8T", "1/16" }; int uid, place; to[0] = 0;
    if (!board_auto_of(b, n, &uid, &place)) { snprintf(to, (size_t)len, name ? "Free %d" : "-", n + 1); return; } lock(&b->lk); use_t *u = the(b, uid); const bknob_t *k = u ? knob(u->f, place) : 0;
    if (!u) snprintf(to, (size_t)len, "-"); else if (name) snprintf(to, (size_t)len, "%.40s: %s", plain(u), k ? k->name : "On"); else if (!k) snprintf(to, (size_t)len, "%s", x >= .5f ? "On" : "Off");
    else { float v = turned(u, place, x), lo, hi; range(u, place, &lo, &hi); if (k->pair >> 4 == 1 && hi == 10 && lo == 0 && u->p[u->f->k[k->pair & 15].place] >= 1) snprintf(to, (size_t)len, "%s", BEAT[(int)(v + .5f) % 11]); else if (k->list) { int i = (int)(v - k->lo + .5f); snprintf(to, (size_t)len, "%s", i >= 0 && i < k->nlist ? k->list[i] : "?"); } else if (k->part && v == 0) snprintf(to, (size_t)len, "As built"); else snprintf(to, (size_t)len, k->fmt, (double)v); }
    unlock(&b->lk);
}

/* ---- as text: one line a use, "use UID ID ON p0 ... p14 [NAME-in-64 FILE-in-64]"; "auto N UID PLACE"; "main IN OUT MODE" */
static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
typedef struct { char *s; size_t n, cap; } str_t;
static void more(str_t *t, const char *s, size_t n) { if (t->n + n + 1 > t->cap) { size_t c = (t->n + n + 1) * 2 + 256; char *q = realloc(t->s, c); if (!q) return; t->s = q; t->cap = c; } memcpy(t->s + t->n, s, n); t->n += n; t->s[t->n] = 0; }
static void words(str_t *t, const char *s) { more(t, s, strlen(s)); }
static void b64(str_t *t, const unsigned char *d, size_t n) { if (!n) words(t, "-"); for (size_t i = 0; i < n; i += 3) { unsigned v = (unsigned)d[i] << 16 | (i + 1 < n ? (unsigned)d[i + 1] << 8 : 0) | (i + 2 < n ? d[i + 2] : 0); char c[4] = { B64[v >> 18], B64[v >> 12 & 63], i + 1 < n ? B64[v >> 6 & 63] : '=', i + 2 < n ? B64[v & 63] : '=' }; more(t, c, 4); } }
static size_t un64(const char *s, size_t n, unsigned char *o, size_t cap) { size_t m = 0; unsigned v = 0; int k = 0; for (size_t i = 0; i < n; i++) { const char *p = s[i] ? strchr(B64, s[i]) : 0; if (!p) break; v = v << 6 | (unsigned)(p - B64); if ((k += 6) >= 8) { k -= 8; if (m == cap) return cap + 1; o[m++] = (unsigned char)(v >> k); } } return m; }
/* numbers with a point whatever the system's language */
static void number(str_t *t, float v) { char c[40]; if (!(v == v) || v > 1e9f || v < -1e9f) v = 0; snprintf(c, sizeof c, " %.6g", (double)v); for (char *q = c; *q; q++) if (*q == ',') *q = '.'; words(t, c); }
static void number9(str_t *t, float v) { char c[40]; snprintf(c, sizeof c, " %.9g", (double)v); for (char *q = c; *q; q++) if (*q == ',') *q = '.'; words(t, c); }
static float un_number(const char **s) { while (**s == ' ') ++*s; const char *q = *s; int neg = *q == '-'; q += neg; double v = 0, f = 1; int any = 0; for (; *q >= '0' && *q <= '9'; q++) v = v * 10 + (*q - '0'), any = 1; if (*q == '.') for (q++; *q >= '0' && *q <= '9'; q++) f *= .1, v += f * (*q - '0'), any = 1; if (any && (*q == 'e' || *q == 'E')) { int e = 0, m = q[1] == '-'; const char *r = q + 1 + (q[1] == '-' || q[1] == '+'); if (*r >= '0' && *r <= '9') { for (; *r >= '0' && *r <= '9'; r++) if (e < 99) e = e * 10 + (*r - '0'); q = r; v *= pow(10, m ? -e : e); } } *s = q; if (v > 1e9) v = 1e9; return (float)(neg ? -v : v); }

char *board_text(board_t *b)
{
    str_t t = { 0 }; char c[96]; lock(&b->lk); words(&t, "board 1\nmain"); for (int i = 0; i < M_N; i++) number(&t, b->main_[i]); words(&t, "\n");
    for (int i = 0; i < b->cur->n; i++) { use_t *u = b->cur->u[i]; snprintf(c, sizeof c, "use %d %08x %d", u->uid, (unsigned)u->id, atomic_load(&u->on)); words(&t, c); for (int k = 0; k < BK; k++) number(&t, u->p[k]); if (u->file) { words(&t, " "); b64(&t, (const unsigned char *)u->name, strlen(u->name)); words(&t, " "); b64(&t, u->file, u->nfile); } words(&t, "\n"); }
    for (int n = 0; n < AUTO; n++) if (atomic_load(&b->a[n].uid)) { snprintf(c, sizeof c, "auto %d %d %d\n", n, atomic_load(&b->a[n].uid), atomic_load(&b->a[n].place)); words(&t, c); } else if (atomic_load(&b->a[n].x) != 0) { snprintf(c, sizeof c, "free %d", n); words(&t, c); number9(&t, atomic_load(&b->a[n].x)); words(&t, "\n"); }
    unlock(&b->lk); return t.s;
}
int board_load(board_t *b, const char *text, size_t n)
{
    char *own = malloc(n + 1); if (!own) return -1; memcpy(own, text, n); own[n] = 0; if (strncmp(own, "board 1", 7)) { free(own); return -1; } plan_t *p = calloc(1, sizeof *p); if (!p) { free(own); return -1; } float mn[M_N] = { 0 }, fr[AUTO] = { 0 }; struct { int uid, place; } a[AUTO] = { 0 }; int top = 0;
    for (char *l = own, *e; l && *l; l = e) {
        e = strchr(l, '\n'); if (e) *e++ = 0; const char *s;
        if (!strncmp(l, "main ", 5)) { s = l + 5; for (int i = 0; i < M_N; i++) mn[i] = un_number(&s); }
        else if (!strncmp(l, "auto ", 5)) { int k, u, q; if (sscanf(l + 5, "%d %d %d", &k, &u, &q) == 3 && k >= 0 && k < AUTO && q >= 0 && q <= BK) a[k].uid = u, a[k].place = q; }
        else if (!strncmp(l, "free ", 5)) { int k = atoi(l + 5); s = strchr(l + 5, ' '); if (s && k >= 0 && k < AUTO) { float v = un_number(&s); fr[k] = v < 0 ? 0 : v > 1 ? 1 : v; } }
        else if (!strncmp(l, "use ", 4) && p->n < BMAX) {
            int uid, on, at = 0; unsigned id; if (sscanf(l + 4, "%d %x %d%n", &uid, &id, &on, &at) != 3 || uid < 1 || uid > 1000000000) continue; int twice = 0; for (int i = 0; i < p->n; i++) twice |= p->u[i]->uid == uid; use_t *u = twice ? 0 : use_new(id); if (!u) continue; u->uid = uid; atomic_store(&u->on, on != 0); s = l + 4 + at; for (int k = 0; k < BK; k++) { float v = un_number(&s); u->p[k] = held(u->f, k, v); }
            while (*s == ' ') s++;
            if (*s) { const char *f = strchr(s, ' '); if (f) { size_t m = strlen(f + 1); unsigned char nm[NAMLEN]; size_t k = un64(s, (size_t)(f - s), nm, NAMLEN - 1); if (k > NAMLEN - 1) k = NAMLEN - 1; memcpy(u->name, nm, k); u->name[k] = 0; u->file = malloc(0x2001); if (u->file) { u->nfile = un64(f + 1, m, u->file, 0x2000); if (u->nfile < 16 || u->nfile > 0x2000) { free(u->file); u->file = 0; u->nfile = 0; } } } }
            if (!build(u)) { use_free(u); continue; } if (uid > top) top = uid; p->u[p->n++] = u;
        }
    }
    free(own); lock(&b->lk); if (top >= b->uid) b->uid = top + 1; for (int i = 0; i < M_N; i++) board_main(b, i, mn[i]); hand(b, p); for (int k = 0; k < AUTO; k++) { int ok = a[k].uid && where(b, a[k].uid) >= 0; atomic_store(&b->a[k].uid, 0); atomic_store(&b->a[k].place, a[k].place); atomic_store(&b->a[k].uid, ok ? a[k].uid : 0); atomic_store(&b->a[k].x, fr[k]); } unlock(&b->lk); return 0;
}
unsigned board_changes(board_t *b) { return atomic_load(&b->changes); } unsigned board_turned(board_t *b) { return atomic_load(&b->turned); }
void board_meter(board_t *b, bmeter_t *m) { m->in = atomic_exchange(&b->pin, 0); m->out = atomic_exchange(&b->pout, 0); m->cpu = atomic_load(&b->cpu); m->over = atomic_exchange(&b->over, 0); m->dead = 0; lock(&b->lk); for (int i = 0; i < b->cur->n; i++) m->dead += atomic_load(&b->cur->u[i]->dead); tidy(b); unlock(&b->lk); }

/* ---- playing: one block of 64 at 44.1 kHz */
static void run(use_t *u, float *x, const float *key, int on, uint32_t beat) { float p[BK]; for (int i = 0; i < BK; i++) p[i] = u->p[i]; float keep[2 * BN]; memcpy(keep, x, sizeof keep); GUARD(u, u->f->proc(u->inst, x, p, key, on, beat)); if (atomic_load(&u->dead)) memcpy(x, keep, sizeof keep); }
static int rings(const use_t *u) { for (int i = u->f->nk - 1; i >= 0; i--) if (!strcmp(u->f->k[i].name, "Trail")) return u->p[u->f->k[i].place] >= .5f; return 0; }
static void effect(use_t *u, float *x, const float *key, uint32_t beat)  /* on and off as ../engine/frame.c does it: over four blocks from one sound to the other, warmed up unheard before it comes on; echoes with Trail ring on by themselves */
{
    int on = atomic_load(&u->on); if (atomic_load(&u->dead)) return;
    if ((on == u->was && !u->left) || rings(u)) { u->was = on; u->left = 0; run(u, x, key, on, beat); return; }
    if (on != u->was) { u->was = on; u->left = on && !u->left ? (u->f->slot == 3 ? 36 : 12) : u->left > 4 ? 0 : 4 - u->left; if (!u->left) { if (on) run(u, x, key, 1, beat); return; } }
    float y[2 * BN]; memcpy(y, x, sizeof y); run(u, x, key, 1, beat); int l = u->left--; if (l > 4) { memcpy(x, y, sizeof y); return; } float g = (float)(on ? 4 - l : l) * .25f, d = (on ? .25f : -.25f) / BN;
    for (int i = 0; i < BN; i++) { g += d; x[2 * i] = y[2 * i] + (x[2 * i] - y[2 * i]) * g; x[2 * i + 1] = y[2 * i + 1] + (x[2 * i + 1] - y[2 * i + 1]) * g; }
}
static float lin(float db) { return db <= -60 ? 0 : powf(10, db * .05f); }
static void add_lane(use_t *u, float *sum, const float *x)                /* a lane's sound into the sum, its level gliding over the block */
{
    float g = 1, p = 0; gain_t *n = u ? u->inst : 0, was = { 1, 1, 1 }; if (n) { g = atomic_load(&u->on) ? lin(u->p[0]) * (u->p[2] >= .5f ? -1.f : 1.f) : 0; p = u->p[1] * .01f; was = *n; }
    float l = g * (p > 0 ? 1 - p : 1), r = g * (p < 0 ? 1 + p : 1); if (!was.set) { was.l = l; was.r = r; } if (n) *n = (gain_t){ l, r, 1 };
    float dl = (l - was.l) / BN, dr = (r - was.r) / BN; for (int i = 0; i < BN; i++) { was.l += dl; was.r += dr; sum[2 * i] += x[2 * i] * was.l; sum[2 * i + 1] += x[2 * i + 1] * was.r; }
}
enum { DEEP = 8 };
static void lanes(const plan_t *p, float *x, const float *key, uint32_t beat)
{
    float in[DEEP][2 * BN], sum[DEEP][2 * BN]; int d = 0, over = 0;
    for (int i = 0; i < p->n; i++) {
        use_t *u = p->u[i]; if (u->id < SPLIT || u->id > MIX) { effect(u, x, key, beat); continue; }
        if (u->id == SPLIT) { if (d == DEEP) { over++; continue; } memcpy(in[d], x, sizeof in[d]); memset(sum[d++], 0, sizeof sum[0]); continue; }
        if (over) { over -= u->id == MIX; continue; } if (!d) continue;
        add_lane(u, sum[d - 1], x); if (u->id == NEXT) memcpy(x, in[d - 1], sizeof in[0]); else memcpy(x, sum[--d], sizeof sum[0]);
    }
    while (d) { add_lane(0, sum[d - 1], x); memcpy(x, sum[--d], sizeof sum[0]); }
}
static void block(board_t *b, float *x, uint32_t beat)
{
    float g = b->gin, to = lin(b->main_[M_IN]), top = 0, key[2 * BN]; int mode = (int)(b->main_[M_MODE] + .5f); float d = (to - g) / BN; b->gin = to;
    for (int i = 0; i < BN; i++) { g += d; float l = x[2 * i], r = x[2 * i + 1]; if (!(fabsf(l) < 1e6f)) l = 0; if (!(fabsf(r) < 1e6f)) r = 0; if (mode == 0) l = r = .5f * (l + r); else if (mode == 1) r = l; else if (mode == 2) l = r; x[2 * i] = l *= g; x[2 * i + 1] = r *= g; l = fabsf(l); r = fabsf(r); if (r > l) l = r; if (l > top) top = l; }
    if (top > atomic_load(&b->pin)) atomic_store(&b->pin, top);
    memcpy(key, x, sizeof key); plan_t *p = atomic_load(&b->has); lanes(p, x, key, beat);
    float f = b->fade; plan_t *w = atomic_load(&b->want); float f1 = w != p ? 0.f : 1.f; b->fade = f1; if (f != f1 || f != 1) { float s = (f1 - f) / BN; for (int i = 0; i < BN; i++) { f += s; x[2 * i] *= f; x[2 * i + 1] *= f; } } if (w != p) atomic_store(&b->has, w);          /* down over one block, up over the next */
    g = b->gout; to = lin(b->main_[M_OUT]); d = (to - g) / BN; b->gout = to; top = 0; int bad = 0;
    for (int i = 0; i < 2 * BN; i++) { if (!(i & 1)) g += d; float v = x[i] * g; if (!(fabsf(v) < 1e6f)) { v = 0; bad = 1; } x[i] = v; v = fabsf(v); if (v > top) top = v; }
    if (bad) for (int i = 0; i < p->n; i++) { use_t *u = p->u[i]; float q[BK]; for (int k = 0; k < BK; k++) q[k] = u->p[k]; GUARD(u, u->f->ctl(u->inst, q, beat)); }          /* the effects catch such things themselves; this is for what nobody thought of */
    if (top > atomic_load(&b->pout)) atomic_store(&b->pout, top); if (top >= 1) atomic_store(&b->over, 1);
}

/* ---- from the host's rate to 44.1 kHz and back */
enum { PH = 512 };
static double bessel(double x) { double s = 1, t = 1; for (int k = 1; k < 40; k++) { t *= x / (2 * k); s += t * t; } return s; }
static void rate_new(rate_t *r, double from, double to)                  /* cut a little below half of the slower rate; Kaiser 10 */
{
    double cut = (to < from ? to / from : 1) * .47; r->taps = (int)ceil(18 / cut / 2); r->step = from / to; free(r->k); r->k = malloc(sizeof(float) * (size_t)(PH + 1) * 2 * (size_t)r->taps); int T = r->taps; if (!r->k) return;
    for (int i = 0; i <= PH; i++) { double s = 0; float *k = r->k + 2 * T * i; for (int j = 0; j < 2 * T; j++) { double x = j - T + 1 - (double)i / PH, v = x / T, h = fabs(x) < 1e-9 ? 2 * cut : sin(2 * M_PI * cut * x) / (M_PI * x); h *= fabs(v) < 1 ? bessel(10 * sqrt(1 - v * v)) : 0; k[j] = (float)h; s += h; } for (int j = 0; j < 2 * T; j++) k[j] = (float)(k[j] / s); }
    memset(r->x, 0, sizeof r->x); r->fill = 2 * T; r->pos = 0;
}
static int rate_out(rate_t *r, float *l, float *q)                       /* the next sample, 0 when there is not enough yet */
{
    int i = (int)r->pos, T = r->taps; if (i + 2 * T > r->fill) return 0; double f = (r->pos - i) * PH; int p = (int)f; float w = (float)(f - p); const float *a = r->k + 2 * T * p, *c = a + 2 * T; float s = 0, t = 0; const float *x = r->x[0] + i, *y = r->x[1] + i;
    for (int j = 0; j < 2 * T; j++) { float k = a[j] + (c[j] - a[j]) * w; s += k * x[j]; t += k * y[j]; } *l = s; *q = t; r->pos += r->step; return 1;
}
static void rate_in(rate_t *r, float l, float q)
{
    if (r->fill == (int)(sizeof r->x[0] / sizeof(float))) { int i = (int)r->pos; if (i > r->fill - 1) i = r->fill - 1; memmove(r->x[0], r->x[0] + i, sizeof(float) * (size_t)(r->fill - i)); memmove(r->x[1], r->x[1] + i, sizeof(float) * (size_t)(r->fill - i)); r->fill -= i; r->pos -= i; } r->x[0][r->fill] = l; r->x[1][r->fill++] = q;
}
enum { OQ = 1 << 14 };
void board_start(board_t *b, double fs)
{
    if (!(fs >= 8000 && fs <= 768000)) fs = 44100; b->fs = fs; b->nb = 0; int same = fabs(fs - 44100) < 1e-6; for (int c = 0; c < 2; c++) { if (!b->oq[c]) b->oq[c] = malloc(sizeof(float) * OQ); if (b->oq[c]) memset(b->oq[c], 0, sizeof(float) * OQ); }
    if (!same) { rate_new(&b->in, fs, 44100); rate_new(&b->out, 44100, fs); } b->oqs = 0; b->on_ = same ? BN : (int)ceil(BN * fs / 44100) + 4; b->latency = BN;
    if (!same) { double back = (b->out.taps + 1) * fs / 44100; b->out.pos = (back - floor(back)) * 44100 / fs; b->latency = b->on_ + b->in.taps + 1 + (int)floor(back); }          /* the way back begins a little further on, so that the whole delay is a whole number */
    lock(&b->lk); atomic_store(&b->has, b->cur); atomic_store(&b->want, b->cur); for (int i = 0; i < b->cur->n; i++) { use_t *u = b->cur->u[i]; float p[BK]; for (int k = 0; k < BK; k++) p[k] = u->p[k]; GUARD(u, u->f->ctl(u->inst, p, 500)); u->was = 0; u->left = 0; if (atomic_load(&u->on)) u->was = 1; } b->fade = 1; tidy(b); unlock(&b->lk);
}
void board_reset(board_t *b)
{
    int same = fabs(b->fs - 44100) < 1e-6; b->nb = 0; b->oqs = 0; b->on_ = same ? BN : (int)ceil(BN * b->fs / 44100) + 4; for (int c = 0; c < 2; c++) if (b->oq[c]) memset(b->oq[c], 0, sizeof(float) * OQ);
    if (!same) { rate_t *r[2] = { &b->in, &b->out }; for (int i = 0; i < 2; i++) { memset(r[i]->x, 0, sizeof r[i]->x); r[i]->fill = 2 * r[i]->taps; r[i]->pos = 0; } double back = (b->out.taps + 1) * b->fs / 44100; b->out.pos = (back - floor(back)) * 44100 / b->fs; }
    plan_t *p = atomic_load(&b->want); atomic_store(&b->has, p); FLUSH for (int i = 0; i < p->n; i++) { use_t *u = p->u[i]; if (atomic_load(&u->dead)) continue; float q[BK]; for (int k = 0; k < BK; k++) q[k] = u->p[k]; GUARD(u, u->f->ctl(u->inst, q, 500)); u->left = 0; u->was = atomic_load(&u->on) != 0; } BACK_ b->fade = 1;
}
int board_latency(const board_t *b) { return b->latency; }
double board_rate(const board_t *b) { return b->fs; }
static void push(board_t *b, float l, float r) { int i = (b->oqs + b->on_) % OQ; b->oq[0][i] = l; b->oq[1][i] = r; if (b->on_ < OQ) b->on_++; }
static void some(board_t *b, const float *const *in, int nin, float *const *out, int nout, int from, int n, uint32_t beat)
{
    int same = fabs(b->fs - 44100) < 1e-6;
    for (int i = from; i < from + n; i++) {
        float l = nin > 0 && in[0] ? in[0][i] : 0, r = nin > 1 && in[1] ? in[1][i] : l;
        if (same) { b->bin[0][b->nb] = l; b->bin[1][b->nb++] = r; } else { rate_in(&b->in, l, r); if (rate_out(&b->in, &l, &r)) b->bin[0][b->nb] = l, b->bin[1][b->nb++] = r; }
        for (int again_ = 1; again_;) {
            again_ = 0; if (b->nb == BN) { float x[2 * BN]; for (int k = 0; k < BN; k++) x[2 * k] = b->bin[0][k], x[2 * k + 1] = b->bin[1][k]; b->nb = 0; block(b, x, beat); for (int k = 0; k < BN; k++) if (same) push(b, x[2 * k], x[2 * k + 1]); else { rate_in(&b->out, x[2 * k], x[2 * k + 1]); while (rate_out(&b->out, &l, &r)) push(b, l, r); } }
            if (!same && b->nb < BN && rate_out(&b->in, &l, &r)) { b->bin[0][b->nb] = l, b->bin[1][b->nb++] = r; again_ = 1; }
        }
        float y[2] = { 0, 0 }; if (b->on_) { y[0] = b->oq[0][b->oqs]; y[1] = b->oq[1][b->oqs]; b->oqs = (b->oqs + 1) % OQ; b->on_--; }
        if (nout == 1) out[0][i] = .5f * (y[0] + y[1]); else for (int c = 0; c < nout; c++) if (out[c]) out[c][i] = c < 2 ? y[c] : 0;
    }
}
static void play(board_t *b, const float *const *in, int nin, float *const *out, int nout, int n, double bpm)
{
    if (n <= 0) return; FLUSH double t = now(); if (!(bpm >= 20 && bpm <= 999)) bpm = 120; some(b, in, nin, out, nout, 0, n, (uint32_t)(60000 / bpm));
    double q = (now() - t) * b->fs / n * 100; b->load += (q - b->load) * (n / b->fs > .2 ? 1 : n / b->fs * 5); atomic_store(&b->cpu, (float)b->load); BACK_
}

/* Numbers too small to hear cost a PC many times the usual work (the tail of a reverb): counted as zero while we play, and the host's setting put back */
#include <xmmintrin.h>
void board_process(board_t *b, const float *const *in, int nin, float *const *out, int nout, int n, double bpm)
{
    unsigned was = _mm_getcsr();
    _mm_setcsr(was | 0x8040);
    play(b, in, nin, out, nout, n, bpm);
    _mm_setcsr(was);
}
