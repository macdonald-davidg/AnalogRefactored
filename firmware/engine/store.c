/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* What the pedal keeps in its flash: settings and patches (a log of records), captures and own cabinets (two shelves of the same build), the cabinets of the image.
 * The formats on the flash are the original's, unchanged: their firmware reads what ours wrote, and the other way round. Two things are done better: after each write the flash is read back and compared, and of two copies left by a power cut the newer counts. */
#include "core.h"
typedef struct { uint32_t at; uint8_t port, kind, seq, n; void *data; uint32_t bytes; } job_t;
enum { COMMAND = 0, READ_ = 2, WRITE_ = 3, S_READ = 2, S_ENABLE = 3, S_STATUS = 4, S_ERASE = 6, S_WRITE = 9, S_UID = 13, SECTOR = 0x1000 };
static uint8_t boot_free;                                                                    /* bootarea.c */
static int job(int kind, int seq, uint32_t at, void *data, uint32_t n) { job_t j = { at, 0, (uint8_t)kind, (uint8_t)seq, 1, data, n }; return v_flexspi(0x402a8000, &j); }
static void idle(void) { uint32_t s = 1; while (!job(READ_, S_STATUS, 0, &s, 1) && s & 1) { } }
int flash_erase(void *dev, uint32_t at) { (void)dev; if (at < 0x20000 && !boot_free) return -1; if (job(COMMAND, S_ENABLE, 0, 0, 0)) return -1; int r = job(COMMAND, S_ERASE, at, 0, 0); idle(); return r; }          /* 4 KB */
int flash_write(void *dev, uint32_t at, const void *from, uint32_t n) {
    (void)dev; const uint8_t *p = from; if (at < 0x20000 && !boot_free) return -1;          /* the boot loader's place is nobody's by mistake */
    while (n) { uint32_t m = 256 - (at & 255); if (m > n) m = n; if (job(COMMAND, S_ENABLE, 0, 0, 0)) return -1; int r = job(WRITE_, S_WRITE, at, (void *)(uintptr_t)p, m); idle(); if (r) return r; p += m; at += m; n -= m; } return 0;
}
int flash_read(void *dev, uint32_t at, void *to, uint32_t n) { (void)dev; uint8_t *p = to; while (n) { uint32_t m = 256 - (at & 255); if (m > n) m = n; if (job(READ_, S_READ, at, p, m)) return -1; p += m; at += m; n -= m; } return 0; }
int flash_uid(void *dev, void *to) { (void)dev; return job(READ_, S_UID, 0, to, 8); }
static int flash_is(uint32_t at, const void *want, uint32_t n) {                             /* 1: the flash holds this */
    static uint32_t b[64]; const uint8_t *p = want; while (n) { uint32_t m = n > sizeof b ? sizeof b : n; if (flash_read(0, at, b, m)) return 0; for (uint32_t i = 0; i < m; i++) if (((uint8_t *)b)[i] != p[i]) return 0; at += m; p += m; n -= m; } return 1;
}
static void put16(uint32_t at, uint16_t v) { flash_write(0, at, &v, 2); }

/* ---- the log: 127 blocks of three records. A record is changed by writing its three anew into a free block; the old block is given up last, so there is always a whole one */
enum { LOG = 0x780000, BLOCKS = 128, HEAD = 0x1c, RECORD = 0x54c, GROUPS = 100, LIVE = 0x8e8a, GONE = 0x8e80, BAD = 0x0010, ALL = 0x8f9a };
typedef struct { uint16_t state, x; uint8_t group, turn, empty, written; uint8_t rest[20]; } head_t;
static uint8_t where[GROUPS], turn[GROUPS], spare[BLOCKS]; static int next_block; static uint8_t page_[SECTOR] __attribute__((aligned(4)));          /* where[group]: its block, 0 none */
static uint32_t block(int b) { return LOG + (uint32_t)b * SECTOR; }
static void give_up(int b) { flash_erase(0, block(b)); spare[b] = 1; }
void log_open(void) {
    struct { uint16_t mark, x, version, pad; uint32_t size; uint16_t block, page, blocks, records, head, record; } s; flash_read(0, LOG, &s, 0x18);
    if (s.mark != ALL) { memset(&s, 255, sizeof s); s.mark = ALL; s.version = 1; s.size = 0x80000; s.block = SECTOR; s.page = 0x100; s.blocks = BLOCKS; s.records = 3; s.head = HEAD; s.record = RECORD; flash_erase(0, LOG); flash_write(0, LOG, &s, 0x18); for (int b = 1; b < BLOCKS; b++) put16(block(b), GONE); }
    memset(where, 0, sizeof where); memset(spare, 0, sizeof spare); next_block = 1;
    for (int b = 1; b < BLOCKS; b++) {
        head_t h; flash_read(0, block(b), &h, HEAD); if (h.state == BAD) continue; if (h.state != LIVE) { spare[b] = 1; next_block = b; continue; }
        if (!(h.written & ~h.empty) || h.group >= GROUPS) { give_up(b); continue; }
        int o = where[h.group]; if (o && (uint8_t)(h.turn - turn[h.group]) > 0x7f) { give_up(b); continue; } if (o) give_up(o); where[h.group] = (uint8_t)b; turn[h.group] = h.turn;
    }
}
int log_read(int r, void *to, int n) {
    if ((unsigned)r >= 3 * GROUPS) return 0; int b = where[r / 3], i = r % 3; if (!b) return 0; head_t h; flash_read(0, block(b), &h, HEAD); if (!((h.written & ~h.empty) >> i & 1)) return 0; n = n > RECORD ? RECORD : n; return flash_read(0, block(b) + HEAD + (uint32_t)i * RECORD, to, (uint32_t)n) ? 0 : n;
}
int log_write(int r, const void *from, int n) {
    if ((unsigned)r >= 3 * GROUPS || n <= 0) return 0; if (n > RECORD) n = RECORD; int g = r / 3, i = r % 3, o = where[g]; memset(page_, 255, sizeof page_); head_t *h = (head_t *)(void *)page_; if (!o) h->turn = 0;
    else { flash_read(0, block(o), page_, SECTOR); int has = h->written & ~h->empty; h->empty = (uint8_t)~has; for (int k = 0; k < 3; k++) if (k == i || !(has >> k & 1)) memset(page_ + HEAD + k * RECORD, 255, RECORD); memset(h->rest, 255, 20); }
    h->state = h->x = 0xffff; h->group = (uint8_t)g; h->turn++; h->empty &= (uint8_t)~(1 << i); h->written = 255; memcpy(page_ + HEAD + i * RECORD, from, (__SIZE_TYPE__)n);
    for (int k = 0; k < BLOCKS; k++) {
        int b = next_block; if (!spare[b]) { next_block = b + 1 < BLOCKS ? b + 1 : 1; continue; }
        uint8_t t = h->turn; flash_erase(0, block(b)); for (int q = 0; q < 3; q++) if (!(h->empty >> q & 1)) flash_write(0, block(b) + HEAD + (uint32_t)q * RECORD, page_ + HEAD + q * RECORD, q == i ? (uint32_t)n : RECORD);
        flash_write(0, block(b), page_, HEAD); spare[b] = 0; if (!flash_is(block(b), page_, SECTOR)) { put16(block(b), BAD); continue; }          /* a worn block: marked, and the next one taken */
        put16(block(b), LIVE); if (o) { put16(block(o), GONE); spare[o] = 1; } where[g] = (uint8_t)b; turn[g] = t; return n;
    }
    return 0;
}
int log_erase(int r) {
    if ((unsigned)r >= 3 * GROUPS) return 0; int g = r / 3, b = where[g], bit = 1 << r % 3; if (!b) return 0; head_t h; flash_read(0, block(b), &h, HEAD); if (!(h.written & ~h.empty & bit)) return 0;
    h.empty &= (uint8_t)~bit; h.written &= (uint8_t)~bit; if (h.empty == h.written || !(h.written & ~h.empty)) { h.state = GONE; where[g] = 0; spare[b] = 1; } flash_write(0, block(b), &h, HEAD); return 0;
}

/* ---- a shelf: three index sectors, one in use, then places for data. An entry: state, number, place, 4 bytes, name, class */
enum { VALID = 0x5a, HALF = 0x5f, USED = 0x5afa, LEFT = 0x5af8 };
typedef struct { uint32_t at, data; uint16_t size, entry; uint8_t most, first, places, per; } shelf_t;
static const shelf_t SHELF[2] = { { 0x4c5000, 0x4c8000, 0x2000, 0x28, 10, 0, 12, 102 }, { 0x753000, 0x753000, 0x1000, 0x48, 20, 3, 45, 56 } };          /* captures; own cabinets, whose places are counted with the index sectors */
static struct { int index; uint8_t taken[48]; } sh[2];
typedef struct { uint8_t state, n; uint16_t place; uint32_t x; char name[16], class[16]; uint8_t rest[32]; } entry_t;
static uint32_t entry_at(int s, int index, int n) { return SHELF[s].at + (uint32_t)index * SECTOR + 16 + (uint32_t)n * SHELF[s].entry; }
static int entry(int s, int n, entry_t *e) { return (unsigned)n < SHELF[s].most && sh[s].index >= 0 && !flash_read(0, entry_at(s, sh[s].index, n), e, SHELF[s].entry) && e->state == VALID && e->place < SHELF[s].places; }
static void shelf_open(int s) {
    const shelf_t *d = &SHELF[s]; uint16_t h[8]; flash_read(0, d->at, h, 16);
    if (h[0] >> 7 != 0xb5) {
        static const uint16_t NEW[2][8] = { { USED, 0xffff, SECTOR, 3, 10 << 8 | 0x28, 0x2000, 12, 0 }, { USED, 0xffff, SECTOR, 45, 0x1000, 3, 0x48 << 8 | 40, 0 } }; flash_erase(0, d->at); flash_write(0, d->at, NEW[s], 16); }
    sh[s].index = -1; for (int i = 0; i < 3; i++) { flash_read(0, d->at + (uint32_t)i * SECTOR, h, 16); if (h[0] == USED) { if (sh[s].index >= 0) put16(d->at + (uint32_t)sh[s].index * SECTOR, LEFT); sh[s].index = i; } }          /* two in use: the power went between the new and the giving up of the old; both are whole */
    memset(sh[s].taken, 0, sizeof sh[s].taken); for (int i = 0; i < d->first; i++) sh[s].taken[i] = 1; for (int n = 0; n < d->most; n++) { entry_t e; if (entry(s, n, &e)) sh[s].taken[e.place] = 1; }
}
static uint32_t shelf_data(int s, int n) { entry_t e; return entry(s, n, &e) ? SHELF[s].data + (uint32_t)SHELF[s].size * e.place : 0; }
static int shelf_text(int s, int n, char *to, int len, int class) { entry_t e; if (!entry(s, n, &e)) return -1; e.name[15] = e.class[15] = 0; copy(to, class ? e.class : e.name, len > 16 ? 16 : len); return 0; }
static int shelf_drop(int s, int n) { entry_t e; if (!entry(s, n, &e)) return -1; uint8_t z = 0; flash_write(0, entry_at(s, sh[s].index, n), &z, 1); sh[s].taken[e.place] = 0; return 0; }
static int enter_(int s, int n, const entry_t *e) {                                          /* an entry: into its empty place, or with all others into another index sector */
    const shelf_t *d = &SHELF[s]; int o = sh[s].index; uint32_t at = entry_at(s, o, n); entry_t was, half = *e; flash_read(0, at, &was, d->entry);
    if (was.state == 255) { half.state = HALF; flash_write(0, at, &half, d->entry); uint8_t v = VALID; flash_write(0, at, &v, 1); return flash_is(at, e, d->entry) ? 0 : -1; }
    int i = o ? 0 : 1; uint32_t to = d->at + (uint32_t)i * SECTOR, from = d->at + (uint32_t)o * SECTOR; flash_read(0, from, page_, SECTOR); memcpy(page_ + 16 + n * d->entry, e, d->entry); uint32_t end = 16u + (uint32_t)d->per * d->entry;
    flash_erase(0, to); flash_write(0, to + 16, page_ + 16, end - 16); if (!flash_is(to + 16, page_ + 16, end - 16)) return -1; flash_write(0, to, page_, 16); put16(from, LEFT); sh[s].index = i; return 0;
}
static entry_t made(int n, int place, const char *name, const char *class) { entry_t e; memset(&e, 0, sizeof e); e.state = VALID; e.n = (uint8_t)n; e.place = (uint16_t)place; copy(e.name, name, 16); copy(e.class, class, 16); return e; }
static int shelf_put(int s, int n, const char *name, const char *class, const void *data, uint32_t bytes) {
    const shelf_t *d = &SHELF[s]; if ((unsigned)n >= d->most || sh[s].index < 0) return -1; int p = 0; while (p < d->places && sh[s].taken[p]) p++; if (p == d->places) return -1;
    uint32_t at = d->data + (uint32_t)p * d->size; if (bytes > d->size) bytes = d->size; for (uint32_t i = 0; i < d->size; i += SECTOR) flash_erase(0, at + i); flash_write(0, at, data, bytes); if (!flash_is(at, data, bytes)) return -1;
    for (uint32_t i = 0; i < d->size; i += 32) *(volatile uint32_t *)0xe000ef5c = 0x60000000 + at + i;          /* what the cache still has of this place is old */
    __asm volatile("dsb"); entry_t old, e = made(n, p, name, class); int had = entry(s, n, &old); if (enter_(s, n, &e)) return -1; sh[s].taken[p] = 1; if (had) sh[s].taken[old.place] = 0; return 0;
}
static int shelf_rename(int s, int n, const char *name, const char *class) { entry_t e; if (!entry(s, n, &e)) return -1; e = made(n, e.place, name, class); return enter_(s, n, &e); }

static uint32_t NOTHING[0x800];        /* what an empty place sounds like */
int cap_name(int n, char *to, int len) { if ((unsigned)n > 9) return -1; if (shelf_text(0, n, to, len, 0)) copy(to, "", len); return 0; }
const uint32_t *cap_data(int n) { uint32_t a = shelf_data(0, n); return a ? (const uint32_t *)(uintptr_t)(0x60000000 + a) : NOTHING; }
int cap_empty(int n) { return !shelf_data(0, n); } int cap_drop(int n) { return shelf_drop(0, n); }
int cap_put(int n, const char *name, const void *data, uint32_t bytes) { return shelf_put(0, n, name, "", data, bytes); } int cap_rename(int n, const char *name) { return shelf_rename(0, n, name, ""); }

/* ---- cabinets: 70 of the image and 20 of the user's, one list. The image's lie in the flash as they are and are never written, so they are read where they lie */
typedef struct { uint16_t x, block; uint32_t id; char name[16], class[16]; float knob[8]; } cab_t; enum { CABS = 0x60700000, OWNERS = 70 };
int cabs(void) { const uint8_t *h = (const uint8_t *)CABS; return *(const uint16_t *)(const void *)h == 0x5aa5 ? h[10] : 0; } static const cab_t *cab(int n) { return (unsigned)n < (unsigned)cabs() ? (const cab_t *)(CABS + 16) + n : 0; }
uint32_t cab_id(int n) { const cab_t *c = cab(n); return c ? c->id : 0; } int cab_of(uint32_t id) { for (int n = 0, m = cabs(); n < m; n++) if (cab(n)->id == id) return n; return -1; } float cab_knob(int n, int k) { const cab_t *c = cab(n); return c && (unsigned)k < 8 ? c->knob[k] : 0; }
int cab_name(int n, char *to, int len) { const cab_t *c = cab(n); if (!c) return copy(to, "Invalid", len), -1; if (n < OWNERS || shelf_text(1, n - OWNERS, to, len, 0)) copy(to, c->name, len > 16 ? 16 : len); return 0; }
int cab_class(int n, char *to, int len) { const cab_t *c = cab(n); if (!c) return copy(to, "Invalid", len), -1; if (n < OWNERS || shelf_text(1, n - OWNERS, to, len, 1)) copy(to, c->class, len > 16 ? 16 : len); return 0; }
uint32_t cab_data(int n) {                                                                    /* address of its 1024 samples */
    const cab_t *c = cab(n); uint32_t a = c && n >= OWNERS ? shelf_data(1, n - OWNERS) : 0; if (a) return 0x60000000 + a; return c && c->block ? CABS + (uint32_t)*(const uint16_t *)(CABS + 4) * c->block : (uint32_t)(uintptr_t)NOTHING;
}
int cab_empty(int n) { return n < OWNERS ? !cab(n) : !shelf_data(1, n - OWNERS); } int cab_drop(int n) { return n < OWNERS ? -1 : shelf_drop(1, n - OWNERS); } int cab_put(int n, const char *name, const void *data, uint32_t bytes) { return n < OWNERS ? -1 : shelf_put(1, n - OWNERS, name, "User IR", data, bytes); }
int cab_rename(int n, const char *name) { return n < OWNERS ? -1 : shelf_rename(1, n - OWNERS, name, "User IR"); }
void stores_open(void) { log_open(); shelf_open(0); shelf_open(1); }
