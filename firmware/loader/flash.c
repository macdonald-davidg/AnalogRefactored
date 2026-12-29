/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* The flash chip, W25Q64 behind the FlexSPI controller. Only commands we give it ourselves: what is read is read from the chip, never from a cache or a look ahead. */
#include "loader.h"
          /* commands, by their place in the controller's table: the same places as the original's */
static const part_t PART[] = { { 0x00, 0x20000, 0x4a5000 }, { 0x01, 0x700000, 0x80000 - 0x2d000 }, { 0x02, 0x4e0000, 0x20000 }, { 0x10, 0x500000, 0x200000 } };          /* the program, the cabinets (what the pedal keeps itself begins at 0x753000), the presets, the effects */

/* A part of the firmware by its number.
 * needs:   nothing.
 * gives:   the part, or 0 when there is none of that number.
 * touches: nothing.
 * fails:   never. */
const part_t *part_of(uint32_t id) { for (uint32_t i = 0; i < 4; i++) if (PART[i].id == id) return PART + i; return 0; }

/* The part a stretch of flash lies in.
 * needs:   nothing.
 * gives:   the part that holds all n bytes from `at` on; 0 when none does, also for n = 0 and sums that overflow. So the boot loader's place and the user's patches are never in a part.
 * touches: nothing.
 * fails:   never. */
const part_t *part_at(uint32_t at, uint32_t n) { for (uint32_t i = 0; i < 4; i++) if (n && at >= PART[i].at && at - PART[i].at < PART[i].most && n <= PART[i].most - (at - PART[i].at)) return PART + i; return 0; }

/* Waits until the chip has done what it was told.
 * needs:   flash_start().
 * gives:   0 when the chip is ready.
 * touches: nothing in the chip.
 * fails:   -1 after about 100,000 questions (over 0.5 s; a sector takes 0.4 s at the most by its data sheet) or on an error of the bus. */
static int ready(void) { for (int i = 0; i < 100000; i++) { uint8_t s[4]; if (flash_do(STATUS, 0, IN, s, 1)) return -1; if (!(s[0] & 1)) return 0; waste(5); } return -1; }

/* Reads from the chip itself.
 * needs:   flash_start(); at + n within the 8 MB.
 * gives:   0 and the n bytes at `to`.
 * touches: `to`.
 * fails:   -1; `to` is then worth nothing. */
int flash_read(uint32_t at, void *to, uint32_t n) { if (at > 0x800000 || n > 0x800000 - at) return -1; for (uint8_t *p = to; n;) { uint32_t m = n < PAGE ? n : PAGE; if (flash_do(READ, at, IN, p, m)) return -1; at += m; p += m; n -= m; } return 0; }

/* Clears one sector, unless it is clear already.
 * needs:   flash_start(); `at` on a sector's start, inside a part. Checked: NEED.
 * gives:   0 and 4096 bytes of ff, read back.
 * touches: that sector.
 * fails:   -1 when the chip does not answer or a byte is not ff afterwards; the sector's content is then unknown. */
int flash_erase(uint32_t at) {
    NEED(!(at & (SECTOR - 1)) && part_at(at, SECTOR)); uint32_t b[PAGE / 4]; for (int turn = 0; turn < 2; turn++) {
        int clear = 1; for (uint32_t i = 0; i < SECTOR; i += PAGE) { if (flash_read(at + i, b, PAGE)) return -1; for (uint32_t k = 0; k < PAGE / 4; k++) if (b[k] != 0xffffffff) clear = 0; }
        if (clear) return 0; if (turn || ready() || flash_do(ENABLE, 0, PLAIN, 0, 0) || flash_do(ERASE, at, PLAIN, 0, 0) || ready()) return -1; } return -1;
}

/* Writes the pages of a stretch and reads each back.
 * needs:   flash_start(); the stretch checked by the caller; cleared before.
 * gives:   0 when every byte in the flash equals `from`.
 * touches: exactly those n bytes of the flash.
 * fails:   -1 at the first page that does not answer or differs; pages before it are written. */
static int pages(uint32_t at, const uint8_t *from, uint32_t n) {
    uint8_t b[PAGE]; while (n) { uint32_t m = PAGE - (at & (PAGE - 1)); if (m > n) m = n; if (ready() || flash_do(ENABLE, 0, PLAIN, 0, 0) || flash_do(WRITE, at, OUT, (void *)(uintptr_t)from, m) || ready() || flash_read(at, b, m)) return -1;
        for (uint32_t i = 0; i < m; i++) if (b[i] != from[i]) return -1; at += m; from += m; n -= m; } return 0;
}

/* Writes into a part of the firmware.
 * needs:   the stretch inside one part (checked: NEED), cleared before; the start mark's four bytes are not among it unless they are ff.
 * gives:   0 when the flash holds the n bytes, read back.
 * touches: exactly those bytes.
 * fails:   -1, see pages(). */
int flash_write(uint32_t at, const void *from, uint32_t n) { NEED(part_at(at, n)); const uint8_t *p = from; for (uint32_t i = at; i < IMAGE + 4 && i - at < n; i++) NEED(p[i - at] == 0xff); return pages(at, p, n); }

/* Sets the start mark: from now on the firmware is started.
 * needs:   the whole firmware in the flash, and checked. The caller's duty; this function only looks that there is a program: the eight bytes free, a vector table's stack and start in their places.
 * gives:   0 and 5a5a5a5a at 0x20000.
 * touches: those four bytes.
 * fails:   -1 when there is no program or the mark cannot be read back; without a mark the updater starts next time. */
int flash_mark(void) {
    uint32_t h[10], v[2]; static const uint32_t MARK = STAY; if (flash_read(IMAGE, h, sizeof h) || (h[0] != 0xffffffff && h[0] != STAY) || h[1] != 0xffffffff || h[4] < IMAGE || h[4] > IMAGE + 0x1000 || !h[5] || h[5] > 0x78000 || h[6] || flash_read(h[4], v, 8)) return -1;
    if (v[0] < 0x20000000 || v[0] > 0x20280000 || !(v[1] & 1) || v[1] >= h[5]) return -1; return h[0] == STAY ? 0 : pages(IMAGE, (const uint8_t *)&MARK, 4);
}

/* The chip's own number.
 * needs:   flash_start(); 8 bytes at `to`.
 * gives:   the number, zeros if it cannot be had.
 * touches: `to`.
 * fails:   zeros. */
void flash_number(uint8_t *to) { if (flash_do(NUMBER, 0, IN, to, 8)) memset(to, 0, 8); }

/* CRC-32 of a stretch of the flash.
 * needs:   flash_start(); the stretch within the 8 MB.
 * gives:   0 and the CRC.
 * touches: *crc; keeps the watchdog quiet: 2 MB take a while.
 * fails:   -1 when it cannot be read; *crc is then worth nothing. */
int flash_crc(uint32_t at, uint32_t n, uint32_t *crc) { uint8_t b[PAGE]; *crc = 0; while (n) { alive(); uint32_t m = n < PAGE ? n : PAGE; if (flash_read(at, b, m)) return -1; *crc = crc_of(*crc, b, m); at += m; n -= m; } return 0; }

/* What stands at a program's place, read from the chip: the same question the start asks before it runs it (start.c, fetch()).
 * needs:   flash_start(); at: IMAGE, SLOT_A or SLOT_B; room: how much belongs to it.
 * gives:   0 no program, 1 one without a check sum of ours, 2 whole, -1 damaged.
 * touches: nothing; keeps the watchdog quiet.
 * fails:   0 when the flash cannot be read. */
int flash_program(uint32_t at, uint32_t room) {
    uint32_t h[10], v[16], c, none = 0; if (flash_read(at, h, sizeof h) || h[0] != STAY || h[1] != 0xffffffff || h[4] < at + 0x28 || h[4] >= at + room || h[5] < 64 || h[5] > 0x78000 || h[5] > at + room - h[4] || flash_read(h[4], v, sizeof v)) return 0; if (v[8] != SEAL) return v[8] | v[9] | v[10] ? -1 : 1;
    if (h[8] && (h[7] < at + 0x28 || h[7] >= at + room || h[8] > at + room - h[7])) return 0; c = crc_of(0, h + 4, 24); c = crc_of(c, v, 36); c = crc_of(c, &none, 4); c = crc_of(c, v + 10, 24);
    for (int k = 0; k < 2; k++) { uint32_t a = k ? h[7] : h[4] + 64, n = k ? h[8] : h[5] - 64; while (n) { uint8_t b[PAGE]; uint32_t m = n < PAGE ? n : PAGE; alive(); if (flash_read(a, b, m)) return 0; c = crc_of(c, b, m); a += m; n -= m; } } return c == v[9] ? 2 : -1;
}

/* Is the start itself, the flash's first 16 KB, as it was built? Its sum stands at their end.
 * needs:   flash_start().
 * gives:   2 whole, -1 damaged, 1 when it is not ours (the original's has no sum).
 * touches: nothing.
 * fails:   -1 when the flash cannot be read. */
int flash_own(void) { uint32_t t[4], c; if (flash_read(RECORD - 16, t, 16)) return -1; if (t[0] != SEAL) return 1; return !flash_crc(0, RECORD - 16, &c) && c == t[1] ? 2 : -1; }
