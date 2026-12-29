/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* What the computer may ask. First the messages of the original updater (docs/BOOTLOADER.md), so that its program and all its images still work; then ours, 20 to 26, which are faster and checked. */
#include "loader.h"
#include "gen/screen.h"
enum { BLOCK = 180, RAW = SECTOR, YES = 0x7f, NO = 0x7e };
static struct { uint8_t may, part, last, some, whole; uint32_t size, blocks, got, count, crc; } up;          /* a 02 is allowed; the part chosen; the last block's number; one has come; bits of parts that are whole */
static uint8_t raw_[RAW + 8]; static uint8_t busy_; static note_t note_;                         /* busy_: something has been written since the start */

/* A number out of half bytes, highest first.
 * needs:   n <= 8 bytes at m.
 * gives:   the number; high halves of the bytes do not count.
 * touches: nothing.
 * fails:   never. */
static uint32_t number(const uint8_t *m, int n) { uint32_t v = 0; while (n--) v = v << 4 | (*m++ & 15); return v; }

/* A number into half bytes, highest first.
 * needs:   room for n <= 8 bytes at `to`.
 * gives:   the place behind them.
 * touches: `to`.
 * fails:   never. */
static uint8_t *digits(uint8_t *to, uint32_t v, int n) { while (n--) *to++ = (uint8_t)(v >> 4 * n & 15); return to; }

/* Answers yes or no, as the original updater does: f0 7e 48 03 7f|7e f7.
 * needs:   nothing.
 * gives:   the answer is on its way.
 * touches: USB.
 * fails:   dropped when nobody listens. */
static void say(int yes) { uint8_t m[6] = { 0xf0, 0x7e, 0x48, 3, yes ? YES : NO, 0xf7 }; usb_send(m, 6); }

/* A text field, filled up with zeros.
 * needs:   room for n bytes at `to`.
 * gives:   at most n - 1 letters of s, all below 80, then zeros.
 * touches: `to`.
 * fails:   letters from 80 on become '?'. */
static void text(uint8_t *to, const char *s, int n) { for (int i = 0; i < n; i++) { to[i] = i < n - 1 && *s ? ((uint8_t)*s > 127 ? '?' : (uint8_t)*s) : 0; if (*s && i < n - 1) s++; } }

/* Nothing begun, nothing whole.
 * needs:   nothing.
 * gives:   the state after switching on.
 * touches: up.
 * fails:   never. */
void update_start(void) { memset(&up, 0, sizeof up); up.part = YES; }

/* Is an installation under way?
 * needs:   nothing.
 * gives:   1 from the first 02 or 22 that was accepted.
 * touches: nothing.
 * fails:   never. */
int update_busy(void) { return busy_; }

/* What the start has left for us: why the updater runs. It goes onto the screen.
 * needs:   screen_start().
 * gives:   note_ holds it; all zeros when there is none (behind the original start), or when its sum does not fit.
 * touches: note_, the screen; NOTE is marked as read.
 * fails:   never. */
void update_note(void) { volatile note_t *n = &NOTE; uint32_t s = n->magic ^ n->why ^ n->tries ^ n->want ^ n->got ^ n->slot ^ n->guard ^ n->version ^ n->sum; if (n->magic == NOTED && !s && n->why < WHYS) { note_ = *n; screen_why(note_.why); } n->magic = 0; }

/* 02: a part begins.
 * needs:   m: a whole message of n bytes.
 * gives:   yes, when 0b has allowed it, the part exists and size and blocks fit each other and the part. The start mark goes first: from the first 02 until the end the updater is what starts, whatever happens.
 * touches: up; the first sector of the program when it is marked.
 * fails:   no; nothing of the flash was touched, or the mark's sector could not be cleared. */
static int begin(const uint8_t *m, int n) {
    const part_t *p = part_of(up.part); int may = up.may; up.may = 0; up.size = up.blocks = 0; if (n < 21 || !p || !may) return 0; uint32_t size = number(m + 4, 8), blocks = number(m + 12, 8), mark;
    if (!size || size > p->most || blocks != (size + BLOCK - 1) / BLOCK) return 0; if (flash_read(IMAGE, &mark, 4)) return 0; if (mark != 0xffffffff && flash_erase(IMAGE)) return 0;
    busy_ = 1; up.size = size; up.blocks = blocks; up.got = up.count = 0; up.some = 0; up.whole &= (uint8_t)~(1 << (p->id & 15 ? p->id : p->id >> 4 ? 3 : 0)); return 1;
}

/* 04: a block of a part.
 * needs:   m: a whole message of n bytes.
 * gives:   yes, when the block is in the flash, read back. The last block of a part may be filled up to 180 bytes, as the original program does it: only what the part still lacks is written. Yes also when it is the last one once more (its answer was lost): it is not written twice.
 * touches: up; the block's place in the part, and the sectors it is the first to enter.
 * fails:   no: wrong sum, wrong number, too long, too short, not begun, behind the announced end, or the flash refuses. Then the same block may be sent again. */
static int block(const uint8_t *m, int n) {
    const part_t *p = part_of(up.part); int k = (n - 8) / 2; if (!p || !up.size || n < 10 || n & 1 || k > BLOCK) return 0; uint8_t sum = 0; for (int i = 0; i < 2 * k; i++) sum = (uint8_t)(sum + m[5 + i]); if (sum != number(m + 5 + 2 * k, 2)) return 0;
    for (int i = 0; i < k; i++) raw_[i] = (uint8_t)number(m + 5 + 2 * i, 2); uint32_t crc = crc_of(0, raw_, (uint32_t)k); if (up.some && m[4] == up.last && crc == up.crc && (up.count & 127) != m[4]) return 1; int left = (int)(up.size - up.got); if ((up.count & 127) != m[4] || !left || (k < BLOCK && k != left)) return 0; if (k > left) k = left;
    uint32_t at = p->at + up.got, first = (at + SECTOR - 1) & ~(uint32_t)(SECTOR - 1); if (first < at + (uint32_t)k && flash_erase(first)) return 0;
    if (!p->id && !up.got) for (int i = 0; i < 4; i++) raw_[i] = 0xff;                       /* the mark is ours to set */
    if (flash_write(at, raw_, (uint32_t)k)) return 0; up.got += (uint32_t)k; up.count++; up.last = m[4]; up.crc = crc; up.some = 1; screen_say(T_busy, (int)(up.got / (up.size / 100 + 1))); return 1;
}

/* 05: is the part whole?
 * needs:   nothing.
 * gives:   yes, when exactly the announced bytes and blocks are written.
 * touches: up.whole.
 * fails:   no. */
static int part_done(void) { const part_t *p = part_of(up.part); if (!p || !up.size || up.got != up.size || up.count != up.blocks) return 0; up.whole |= (uint8_t)(1 << (p->id & 15 ? p->id : p->id >> 4 ? 3 : 0)); return 1; }

/* 09: the end of an update: mark the program and restart into it.
 * needs:   the program's part (00) whole in this session. Checked.
 * gives:   does not return when the mark is set.
 * touches: the start mark; the screen.
 * fails:   returns with "Not complete" on the screen; no answer, as there never was one to 09. */
static void finish(void) { if (up.whole & 1 && !flash_mark()) { screen_say(T_done, 100); waste(300000); restart(LEAVE); } screen_say(T_again, -1); }

/* 0b: which version the computer brings.
 * needs:   m: a whole message of n bytes.
 * gives:   the next 02 is allowed, for every version: ours takes any image that fits. The original's refused those before V1.5.2; the page asks the user instead.
 * touches: up.may.
 * fails:   a message without the flag 1 changes nothing. */
static void version(const uint8_t *m, int n) { if (n >= 7 && m[4] == 1) up.may = 1; }

/* 01: who is there.
 * needs:   nothing.
 * gives:   name, version and size of a block, laid out as the original's.
 * touches: USB.
 * fails:   dropped when nobody listens. */
static void hello(void) { uint8_t m[39] = { 0xf0, 0x7e, 0x48, 1 }; text(m + 4, "GP-200", 16); text(m + 20, "V1.0.6", 16); m[36] = BLOCK >> 4; m[37] = BLOCK & 15; m[38] = 0xf7; usb_send(m, 39); }

/* 07: the flash chip's number, in the original order (each four bytes turned round).
 * needs:   nothing.
 * gives:   16 half bytes.
 * touches: USB.
 * fails:   zeros when the chip does not say. */
static void chip_number(void) { uint8_t m[21] = { 0xf0, 0x7e, 0x48, 7 }, *t = m + 4; uint32_t v[2]; flash_number((uint8_t *)v); t = digits(t, v[0], 8); t = digits(t, v[1], 8); *t = 0xf7; usb_send(m, 21); }

/* 0a: which firmware is in the flash.
 * needs:   m: a whole message of n bytes.
 * gives:   "V1.8.2" out of the four letters at 0x20008, when asked with 01; an empty text otherwise.
 * touches: USB.
 * fails:   an empty text when the flash cannot be read. */
static void installed(const uint8_t *m, int n) { uint8_t o[22] = { 0xf0, 0x7e, 0x48, 10, n > 5 ? m[4] & 127 : 0 }; char v[4]; if (o[4] == 1 && !flash_read(IMAGE + 8, v, 4)) { char s[8] = { v[0], v[1], '.', v[2], '.', v[3], 0, 0 }; text(o + 5, s, 16); } o[21] = 0xf7; usb_send(o, 22); }

/* 20: what we can do beyond the original's.
 * needs:   nothing.
 * gives:   f0 7e 48 20, our protocol 02 (01: without 25), sectors of 4096 bytes as a power of two (0c), the version's text (16), f7.
 * touches: USB.
 * fails:   dropped when nobody listens. */
static void able(void) { uint8_t m[23] = { 0xf0, 0x7e, 0x48, 0x20, 2, 12 }; text(m + 6, "AR boot " BOOT_VERSION, 16); m[22] = 0xf7; usb_send(m, 23); }

/* 21: check sums of sectors, so that the computer sends only those that differ. f0 7e 48 21, place (8), how many (2, at most 16), f7.
 * needs:   m: a whole message of n bytes.
 * gives:   the same head, then a CRC-32 (8) for each sector.
 * touches: USB.
 * fails:   an answer without sums: a place outside the firmware's parts, or the flash cannot be read. */
static void sums(const uint8_t *m, int n) {
    uint8_t o[15 + 128] = { 0xf0, 0x7e, 0x48, 0x21 }, *t = o + 14; uint32_t at = n == 15 ? number(m + 4, 8) : 0, k = n == 15 ? number(m + 12, 2) : 0; digits(digits(o + 4, at, 8), k, 2);
    if (k && k <= 16 && !(at & (SECTOR - 1)) && part_at(at, k * SECTOR)) for (uint32_t i = 0, c; i < k; i++) { if (flash_crc(at + i * SECTOR, SECTOR, &c)) { t = o + 14; break; } t = digits(t, c, 8); } *t++ = 0xf7; usb_send(o, (int)(t - o));
}

/* 22: a whole sector. f0 7e 48 22, place (8), CRC-32 of the 4096 bytes (8), the bytes: seven at a time, first their high bits (that of the first byte lowest), f7.
 * needs:   m: a whole message of n bytes.
 * gives:   yes, when the sector holds exactly these bytes, read back. At the program's first sector the mark is left open. Sending it again does no harm.
 * touches: that sector; before it the start mark, as in 02.
 * fails:   no: wrong length, wrong sum, a place outside the parts, or the flash refuses. */
static int sector(const uint8_t *m, int n) {
    enum { PACKED = SECTOR + (SECTOR + 6) / 7 }; if (n != 21 + PACKED) return 0; uint32_t at = number(m + 4, 8), mark; const uint8_t *p = m + 20; if (at & (SECTOR - 1) || !part_at(at, SECTOR)) return 0;
    for (uint32_t i = 0; i < SECTOR; i += 7) { uint8_t high = *p++; for (uint32_t k = 0; k < 7 && i + k < SECTOR; k++) raw_[i + k] = (uint8_t)(*p++ | (high >> k & 1) << 7); } if (crc_of(0, raw_, SECTOR) != number(m + 12, 8)) return 0;
    busy_ = 1; if (at == IMAGE) memset(raw_, 0xff, 4); if (flash_read(IMAGE, &mark, 4)) return 0; if (mark != 0xffffffff && at != IMAGE && flash_erase(IMAGE)) return 0; return !flash_erase(at) && !flash_write(at, raw_, SECTOR);
}

/* 23: the end of a fast update. f0 7e 48 23, then for the parts 00 01 02 10 in turn length (8) and CRC-32 (8), f7. The first four bytes of the program count as ff.
 * needs:   m: a whole message of n bytes.
 * gives:   when all four parts in the flash have these sums and the program is marked: yes, then a restart into it.
 * touches: the start mark.
 * fails:   no, "Not complete" on the screen; the mark stays open, so the updater starts next time. */
static void whole(const uint8_t *m, int n) {
    static const uint8_t ID[4] = { 0, 1, 2, 0x10 }; int good = n == 69; uint32_t crc; for (int i = 0; good && i < 4; i++) { const part_t *p = part_of(ID[i]); uint32_t len = number(m + 4 + 16 * i, 8); good = len >= (i ? 1u : 64u) && len <= p->most;
        if (good && !i) { uint32_t h[16]; good = !flash_read(IMAGE, h, 64) && h[0] == 0xffffffff; crc = crc_of(0, h, 64); for (uint32_t a = 64; good && a < len;) { uint32_t k = len - a < SECTOR ? len - a : SECTOR; alive(); good = !flash_read(p->at + a, raw_, k); crc = crc_of(crc, raw_, k); a += k; } } else good = good && !flash_crc(p->at, len, &crc); good = good && crc == number(m + 12 + 16 * i, 8); }
    good = good && !flash_mark(); say(good); if (good) { screen_say(T_done, 100); waste(300000); restart(LEAVE); } screen_say(T_again, -1);
}

/* 24: how far the computer is, for the bar: percent in two half bytes. f0 7e 48 24 hh ll f7.
 * needs:   m: a whole message of n bytes.
 * gives:   the bar shows it. No answer.
 * touches: the screen.
 * fails:   a message of another length changes nothing. */
static void far(const uint8_t *m, int n) { if (n == 7) screen_say(T_busy, (int)number(m + 4, 2)); }

/* Writes the whole SDRAM but the screen's megabyte and reads it back, twice, with opposite bits.
 * needs:   nothing in the SDRAM that is still wanted; memory(): it is not cached.
 * gives:   0 when every word came back; else how many did not, at most 255.
 * touches: 0x80000000 to 0x81f00000; keeps the watchdog quiet.
 * fails:   see the value. */
static uint32_t ram(void) { uint32_t bad = 0; for (uint32_t turn = 0; turn < 2; turn++) for (int look = 0; look < 2; look++) for (uint32_t a = 0x80000000; a < FRAME; a += 4) { uint32_t v = (a * 0x9e3779b1u) ^ (turn ? ~0u : 0); if (!(a & 0xffff)) alive(); if (!look) IO(a) = v; else if (IO(a) != v && bad < 255) bad++; } return bad; }

/* 25: how the pedal is. f0 7e 48 25 xx f7; xx 01: the SDRAM is tested too, which takes some seconds.
 * needs:   m: a whole message of n bytes.
 * gives:   the head, then in half bytes: why the updater runs (2), tries (2), the firmware's sum as it should be (8) and as the start found it (8), which copy of the updater runs (1: 0 unknown, 1 first, 2 second), the chip's guard bits (8), the start's version (4); then what stands in the flash now, each 0 none, 1 without a sum, 2 whole, f damaged: start (1), first copy (1), second copy (1), firmware (1); keys that are down (8, the lowest 24 bits); bad words of the SDRAM (2), f f if not tested, f7.
 * touches: USB; with 01 the SDRAM.
 * fails:   dropped when nobody listens; a test under way during an installation is not done. */
static void health(const uint8_t *m, int n) {
    uint8_t o[53] = { 0xf0, 0x7e, 0x48, 0x25 }, *t = o + 4; uint32_t bad = n == 6 && m[4] == 1 && !busy_ ? ram() : 255; if (bad != 255 && bad > 254) bad = 254;
    t = digits(t, note_.why, 2); t = digits(t, note_.tries, 2); t = digits(t, note_.want, 8); t = digits(t, note_.got, 8); t = digits(t, note_.slot == SLOT_A ? 1 : note_.slot == SLOT_B ? 2 : 0, 1); t = digits(t, note_.guard, 8); t = digits(t, note_.version, 4);
    t = digits(t, (uint32_t)flash_own(), 1); t = digits(t, (uint32_t)flash_program(SLOT_A, BOOT - SLOT_A), 1); t = digits(t, (uint32_t)flash_program(SLOT_B, SLOT), 1); t = digits(t, (uint32_t)flash_program(IMAGE, 0x4a5000), 1); t = digits(t, panel(43) & 0xffffff, 8); t = digits(t, bad, 2); *t++ = 0xf7; usb_send(o, (int)(t - o));
}

/* 26: hand over to the USB downloader in the chip's ROM. f0 7e 48 26 52 4f 4d f7 ("ROM"), so that nothing does it by mistake.
 * needs:   m: a whole message of n bytes.
 * gives:   yes, then does not return: see rom(). Leaving it takes switching off and on, or a program that restarts.
 * touches: see rom().
 * fails:   another text or an installation under way: no. */
static void hand_over(const uint8_t *m, int n) { int y = n == 8 && m[4] == 'R' && m[5] == 'O' && m[6] == 'M' && !busy_; say(y); if (!y) return; for (int i = 0; i < 100; i++) { usb_turn(); waste(1000); } rom(); }

/* The other family of messages, f0 21 25 7e "GP-2" 1x and a length: what the original program and ours ask a running pedal. An updater answers one: "are you the updater".
 * needs:   m: a whole message of n bytes.
 * gives:   to length 12 00 00 00 the answer 0, by which the original program knows an updater. Reading the record's fields is not offered: writing them never was needed by anybody we have seen (docs/BOOTLOADER.md).
 * touches: USB.
 * fails:   everything else gets no answer. */
static void editor(const uint8_t *m, int n) { static const uint8_t ASK[4] = { 0x12, 0, 0, 0 }; if (n < 14) return; for (int i = 0; i < 4; i++) if (m[9 + i] != ASK[i]) return; uint8_t o[15] = { 0xf0, 0x21, 0x25, 0x7e, 'G', 'P', '-', '2', 0x12, 0x12, 0, 0, 0, 0, 0xf7 }; usb_send(o, 15); }

/* A message of the computer.
 * needs:   m: n bytes from f0 to f7, no byte between them above 7f (main.c sees to it).
 * gives:   it is carried out and answered.
 * touches: what the message asks for, never anything outside the four parts of the firmware.
 * fails:   what we do not know, 08 (the pedal's own record) among it, gets no answer and does nothing. */
void update_message(const uint8_t *m, int n) {
    if (n > 5 && m[1] == 0x21 && m[2] == 0x25) { editor(m, n); return; } if (n < 5 || m[1] != 0x7e || m[2] != 0x48) return;
    switch (m[3]) {
    case 1: hello(); break; case 2: { int y = begin(m, n); if (y) screen_say(T_busy, 0); say(y); break; } case 4: say(block(m, n)); break; case 5: say(part_done()); break;
    case 6: { static const uint8_t M[5] = { 0xf0, 0x7e, 0x48, 6, 0xf7 }; uint8_t w = up.whole; update_start(); up.whole = w; usb_send(M, 5); break; } case 7: chip_number(); break; case 9: finish(); break;
    case 10: installed(m, n); break; case 11: version(m, n); break; case 0x7f: if (n == 6) { up.part = m[4]; up.size = 0; usb_send(m, 6); } break;
    case 0x20: able(); break; case 0x21: sums(m, n); break; case 0x22: say(sector(m, n)); break; case 0x23: whole(m, n); break; case 0x24: far(m, n); break; case 0x25: health(m, n); break; case 0x26: hand_over(m, n); break; }
}
