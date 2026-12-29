/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The flash's first 128 KB, where the boot loader lives, seen from the firmware: what stands there, a copy of it for the computer, the chip's guard over it, and the way to put another one in.
 * The updater itself can never write there (firmware/loader), so the firmware has to: ours in place of the original's, a newer one of ours, or the original's again. Plan and reasons: docs/BOOTLOADER.md.
 *
 * boot_write() is not in an image built with --no-boot; that one answers "locked".
 *
 * The order of writing is what makes it safe. The updater goes first: while it is half written, the start still finds the firmware. Then the start, whose code is one sector (ours) or two (original firmware). While that is written nothing in the flash can start,
 * so before it the sector at 0x1000 is cleared, by which the chip's ROM finds the start; it comes back last, the same as it was. If the power goes in between, the ROM finds nothing to start and waits on USB for a program: that is how its manual describes it (9.3.5),
 * and that way has been walked on the pedal from its program to a new firmware (loader/rescue/, 2026-12-27). The very first sector is the same in all of them and never touched. */
enum { B_END = 0x20000, B_RECORD = 0x4000, B_UPDATER = 0x6000, B_SEAL = 0x31584452, B_MARK = 0x5a5a5a5a, B_TRIES = 0x400f8028, B_COUNT = 0x54520000, B_UP = 5000 };
#ifndef STAGE
#define STAGE ((uint8_t *)0x812ec000u)                                                       /* 128 KB at the end of the looper's memory: used by a loop longer than 178 seconds, or by a boot loader on its way */
#endif
enum { K_NONE, K_FIRST, K_OURS };                                                          /* what a boot loader is */
enum { B_OK, B_LOCKED, B_UNKNOWN, B_WRONG, B_FIRMWARE, B_FAILED, B_LOST };                   /* answers: accepted / done; locked; no boot loader we know; not what was announced; the firmware is not whole; not written, the old one still starts; not written, do not switch off */
static uint8_t boot_free; static uint32_t why_, guard_ = 1u << 31; static int boot_waits; static __attribute__((unused)) uint32_t boot_crc;          /* 1: the guard is down, flash_erase() and flash_write() may go there; the chip's bits as last seen; a checked boot loader waits for the user's key, and its sum */

static uint32_t crc32(uint32_t crc, const uint8_t *p, uint32_t n) { static uint32_t t[256]; if (!t[1]) for (uint32_t i = 0; i < 256; i++) { uint32_t c = i; for (int k = 0; k < 8; k++) c = c & 1 ? c >> 1 ^ 0xedb88320 : c >> 1; t[i] = c; } crc = ~crc; while (n--) crc = crc >> 8 ^ t[(crc ^ *p++) & 255]; return ~crc; }
static uint32_t word(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

#ifndef BOOT_TEST
/* three free places of the controller's table for the orders 50, 01, 31, and 05/35 to look; what stood there comes back */
int boot_guard(int on) {
    uint32_t w = v_lock(), was[8]; uint8_t s[4] = { 0 }, q[4] = { 0 }, b[4] = { on ? 0x24 : 0 }; int bad = 0;                    /* each order to the chip ends with the bus at rest (chip.c) */
#define ORDER(place, a) do { IO(LUTKEY) = 0x5af05af0; IO(LUTCR) = 2; IO(LUTAT + 16 * (place)) = (a); for (int i_ = 1; i_ < 4; i_++) IO(LUTAT + 16 * (place) + 4 * i_) = 0; IO(LUTKEY) = 0x5af05af0; IO(LUTCR) = 1; } while (0)
    for (int i = 0; i < 8; i++) was[i] = IO(LUTAT + 14 * 16 + 4 * (uint32_t)i);
    ORDER(14, TWO(STEP(CMD, ONE, 0x35), STEP(READ8, ONE, 1))); ORDER(15, TWO(STEP(CMD, ONE, 0x05), STEP(READ8, ONE, 1))); bad |= job(READ_, 14, 0, q, 1) | job(READ_, 15, 0, s, 1); uint8_t quad = q[0];
    if (!bad && !(quad & 0x40) && (s[0] & 0x7c) != b[0]) {
        ORDER(14, STEP(CMD, ONE, 0x50)); ORDER(15, TWO(STEP(CMD, ONE, 0x01), STEP(WRITE8, ONE, 1))); bad |= job(COMMAND, 14, 0, 0, 0) | job(WRITE_, 15, 0, b, 1);
        ORDER(14, TWO(STEP(CMD, ONE, 0x35), STEP(READ8, ONE, 1))); ORDER(15, TWO(STEP(CMD, ONE, 0x05), STEP(READ8, ONE, 1))); bad |= job(READ_, 14, 0, q, 1) | job(READ_, 15, 0, s, 1);
        if (q[0] != quad) { b[0] = quad; ORDER(14, STEP(CMD, ONE, 0x50)); ORDER(15, TWO(STEP(CMD, ONE, 0x31), STEP(WRITE8, ONE, 1))); bad |= job(COMMAND, 14, 0, 0, 0) | job(WRITE_, 15, 0, b, 1); }          /* an older kind of this chip clears its second register with that order: put back at once, or the four lines are gone */
    }
    IO(LUTKEY) = 0x5af05af0; IO(LUTCR) = 2; for (int i = 0; i < 8; i++) IO(LUTAT + 14 * 16 + 4 * (uint32_t)i) = was[i]; IO(LUTKEY) = 0x5af05af0; IO(LUTCR) = 1; v_unlock(w);
    bad |= (s[0] & 0x7c) != (on ? 0x24 : 0); guard_ = s[0] | (uint32_t)quad << 8 | (bad ? 1u << 31 : 0); return bad ? -1 : 0;
}
/* why the pedal started. The chip adds to its list until somebody clears it, so without this a restart would still say "power" (seen on the pedal with 0.9.1) */
static void boot_why(void) { why_ = IO(0x400f8008); IO(0x400f8008) = why_; }
/* the main loop runs: the start need not count this try (loader/start.c). Only written when the start has left its mark there */
static void boot_up(void) { static uint8_t told; if (told || millis() < B_UP) return; told = 1; if ((IO(B_TRIES) & 0xffff0000u) == B_COUNT) IO(B_TRIES) = B_COUNT; }
#endif

/* a program with its head, as the start checks it: 0 none, 1 without a sum, 2 whole, -1 damaged. b: what stands from flash `at` on */
static int program_ok(const uint8_t *b, uint32_t at, uint32_t room) {
    if (word(b) != B_MARK || word(b + 4) != 0xffffffff) return 0; uint32_t a = word(b + 16) - at, n = word(b + 20), a2 = word(b + 28) - at, n2 = word(b + 32); if (a < 40 || a >= room || n < 64 || n > room - a || n > 0x78000 || word(b + 24)) return 0; if (n2 && (a2 < 40 || a2 >= room || n2 > room - a2)) return 0;
    const uint8_t *v = b + a; if (word(v + 32) != B_SEAL) return word(v + 32) | word(v + 36) | word(v + 40) ? -1 : 1; static const uint8_t none[4]; uint32_t c = crc32(crc32(crc32(crc32(0, b + 16, 24), v, 36), none, 4), v + 40, n - 40); if (n2) c = crc32(c, b + a2, n2); return c == word(v + 36) ? 2 : -1;
}
/* whose boot loader these 128 KB are, and which; what is neither whole nor known is none */
static int boot_kind(const uint8_t *b, uint32_t *version) {
    *version = 0; if (word(b + 0x3ff0) == B_SEAL) { int free_ = 1; for (uint32_t i = 0x3000; i < 0x3ff0; i++) free_ &= b[i] == 255; if (!free_ || word(b + 0x3ff4) != crc32(0, b, 0x3ff0) || program_ok(b + 0x6000, 0x6000, 0xd000) != 2 || program_ok(b + 0x13000, 0x13000, 0xd000) != 2) return K_NONE; *version = word(b + 0x3ff8); return K_OURS; }
    if (crc32(0, b, B_RECORD) == 0x1b1640a5 && crc32(0, b + B_UPDATER, B_END - B_UPDATER) == 0x2bd5703e) { *version = 0x106; return K_FIRST; } return K_NONE;          /* the only one we have ever seen, V1.0.6, byte for byte */
}

#ifndef BOOT_TEST
#define BOOT_NOW ((const uint8_t *)0x60000000u)                                              /* the flash through the processor's window */
static void window_fresh(uint32_t at, uint32_t n) { for (uint32_t a = 0x60000000u + at; a < 0x60000000u + at + n; a += 32) IO(0xe000ef5c) = a; __asm volatile("dsb\n isb"); }          /* what the cache remembers of it is forgotten */
#endif
/* may the staged one go in? 0 or why not. The parts for the ROM have to be those that are there: the first is never written, the second (0x1000) only cleared and put back as it was. When that one's first word is missing or half there, the power went while a boot loader was written, and the pedal has been brought up from outside:
 * then the staged one, whole and known, is what mends it */
static int boot_may(uint32_t crc, int *kind) {
    uint32_t v; if (crc32(0, STAGE, B_END) != crc) return B_WRONG; if (!(*kind = boot_kind(STAGE, &v))) return B_UNKNOWN; window_fresh(0, B_END); uint32_t same = word(BOOT_NOW + 0x1000) != word(STAGE + 0x1000) ? 0x1000 : 0x2000; for (uint32_t i = 0; i < same; i++) if (STAGE[i] != BOOT_NOW[i]) return B_UNKNOWN;
    window_fresh(B_END, 0x4a5000); int f = program_ok(BOOT_NOW + B_END, B_END, 0x4a5000); return f == 1 || f == 2 ? B_OK : B_FIRMWARE;          /* while the updater is written, a good firmware is what the pedal starts with */
}
#ifdef BOOT_OPEN
/* one sector, cleared, written and compared, up to five times; one that is right already is left alone. 1: it holds what the stage holds */
static int boot_sector(uint32_t at) { for (int turn = 0; turn < 5; turn++) { if (flash_is(at, STAGE + at, SECTOR)) return 1; if (flash_erase(0, at)) continue; flash_write(0, at, STAGE + at, SECTOR); } return flash_is(at, STAGE + at, SECTOR); }
/* the sector by which the ROM finds the start, written so that its first word comes last: before that word stands, the ROM takes nothing there for true. 1: it holds what the stage holds */
static int boot_entry(void) { for (int turn = 0; turn < 5; turn++) { if (flash_is(0x1000, STAGE + 0x1000, SECTOR)) return 1; if (flash_erase(0, 0x1000)) continue; flash_write(0, 0x1100, STAGE + 0x1100, SECTOR - 0x100); flash_write(0, 0x1004, STAGE + 0x1004, 0xfc); if (flash_is(0x1004, STAGE + 0x1004, SECTOR - 4)) flash_write(0, 0x1000, STAGE + 0x1000, 4); } return flash_is(0x1000, STAGE + 0x1000, SECTOR); }
/* the staged boot loader goes in. The caller has asked boot_may() and the user. Interrupts are off meanwhile */
static int boot_write(int kind) {
    uint32_t w; int r = B_OK; (void)kind; if (boot_guard(0)) { boot_guard(1); return B_FAILED; } w = v_lock(); boot_free = 1;
    for (uint32_t at = B_UPDATER; at < B_END && r == B_OK; at += SECTOR) if (!boot_sector(at)) r = B_FAILED;
    if (r == B_OK && !(flash_is(0x2000, STAGE + 0x2000, SECTOR) && flash_is(0x3000, STAGE + 0x3000, SECTOR) && flash_is(0x1000, STAGE + 0x1000, SECTOR))) {
        static const uint32_t none = 0xffffffff; for (int turn = 0; turn < 5 && !flash_is(0x1000, &none, 4); turn++) flash_erase(0, 0x1000);
        if (!flash_is(0x1000, &none, 4)) r = boot_entry() ? B_FAILED : B_LOST;                /* it cannot be cleared: then the start is not touched either */
        else r = boot_sector(0x3000) && boot_sector(0x2000) && boot_entry() ? B_OK : B_LOST;          /* from the clearing to the last word the ROM waits on USB if the power goes */
    }
    boot_free = 0; v_unlock(w); boot_guard(1); return r;
}
#endif

#ifndef BOOT_TEST
/* ---- for the two screens (ui/check.c) and the editor ---- */
typedef struct { uint32_t boot_version, guard, why, new_version; int boot, program, sent, back, in_db, new_boot; } health_t;          /* as in ui/check.c */
extern volatile uint32_t e_in_top; static uint8_t cable_on; static int cable_sent, cable_back; static uint32_t cable_at;
static int looped(const uint8_t *b, int n) { if (!cable_on) return 0; for (int i = 0; i + 2 < n; i++) if (b[i] == 0xbf && b[i + 1] == 119 && b[i + 2] == ((cable_sent - 1) & 127)) cable_back++; return 1; }          /* DIN input while the check runs: only our own message is looked for */
void health_midi(int on) { cable_on = (uint8_t)on; cable_sent = cable_back = 0; cable_at = millis(); }
void health_look(health_t *h) {
    window_fresh(0, B_END); h->boot = boot_kind(BOOT_NOW, &h->boot_version); window_fresh(B_END, 0x4a5000); h->program = program_ok(BOOT_NOW + B_END, B_END, 0x4a5000); h->guard = guard_; h->why = why_; h->sent = h->back = 0; h->in_db = -99; h->new_boot = 0;
    h->new_version = 0; if (boot_waits) h->new_boot = boot_kind(STAGE, &h->new_version);
}
void health_step(health_t *h) {
    if (cable_on && millis() - cable_at > 300) { cable_at = millis(); uint8_t m[3] = { 0xbf, 119, (uint8_t)(cable_sent++ & 127) }; midi_out(0, m, 3); } h->sent = cable_sent; h->back = cable_back;
    uint32_t v = e_in_top; e_in_top = 0; int d = 0; if (v) { float f = (float)v * (1 / 2147483648.f); while (f < .0625f && d > -96) { f *= 16; d -= 24; } while (f < .891f && d > -99) { f *= 1.12202f; d--; } } else d = -99; h->in_db = d > h->in_db ? d : h->in_db > -99 ? h->in_db - 1 : -99;
}
/* the user has held SAVE */
int boot_go(void) {
#ifdef BOOT_OPEN
    static uint8_t lost; int kind = boot_waits, r; if (!kind) return B_WRONG; if (crc32(0, STAGE, B_END) != boot_crc) return lost ? B_LOST : B_WRONG; if (!lost && (r = boot_may(boot_crc, &kind))) return r;          /* looked at again: since the offer minutes may have gone by. After a try that has lost the old start there is only on: then it need not fit what stands there any more */
    r = boot_write(kind); lost = r == B_LOST; return r;
#else
    return B_LOCKED;
#endif
}
__attribute__((noreturn)) void restart_now(void) { __asm volatile("cpsid i\n dsb"); IO(0x400a4000) = 0; __asm volatile("dsb"); for (;;) { IO(0xe000ed0c) = 0x5fa0004u | (IO(0xe000ed0c) & 0x700); __asm volatile("dsb"); } }
/* 0x3013: the staged boot loader, whose sum the computer gives, is to go in. The answer is why not, or that the pedal now asks its user */
static int boot_offer(uint32_t crc) { int kind, r = boot_may(crc, &kind); boot_waits = 0; if (r) return r;
#ifdef BOOT_OPEN
    boot_waits = kind; boot_crc = crc; screen_go(0x14, 0); return B_OK;
#else
    return B_LOCKED;
#endif
}
#endif
