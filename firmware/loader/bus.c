/* SPDX-FileCopyrightText: 2026 David G MacDonald */
/* SPDX-License-Identifier: GPL-3.0-or-later */
/* What the first part and the updater share: one command to the flash chip, and the check sum; the controller set up from nothing. */
#include "loader.h"
enum { INTR = FX + 0x14 };

/* One command to the flash chip.
 * needs:   seq a filled place of the table; n <= 256 and `data` that large, unless kind is PLAIN.
 * gives:   0 and, for IN, n bytes at `data`; the bus is free again.
 * touches: FlexSPI; the chip as the command says; `data` for IN.
 * fails:   -1 when the controller reports an error or nothing happens for about 20 ms; `data` is then worth nothing. */
int flash_do(uint32_t seq, uint32_t at, int kind, void *data, uint32_t n) {
    uint8_t *p = data; uint32_t left = n, i = 0; enum { WAIT = 2000000 }; put(FX + 0x80, 0, 0x80000000); IO(INTR) = 0x81e; put(FX + 0xbc, 0, 1); put(FX + 0xb8, 0, 1); IO(FX + 0xa0) = at; IO(FX + 0xa4) = seq << 16 | (kind ? n : 0); IO(FX + 0xb0) = 1;
    while (kind && left) {
        uint32_t m = left < 8 ? left : 8, s; for (i = 0; i < WAIT; i++) { s = IO(INTR); if (s & 0x80a || (kind == OUT ? s & 0x40 : m == 8 ? s & 0x20 : (IO(FX + 0xf0) & 255) * 8 >= m)) break; } if (i == WAIT || s & 0x80a) goto bad;
        for (uint32_t k = 0; k < 8; k += 4) { uint32_t w = 0; if (kind == OUT) { for (uint32_t b = 0; b < 4; b++) w |= (uint32_t)(k + b < m ? *p++ : 255) << 8 * b; IO(FX + 0x180 + k) = w; } else if (k < m) { w = IO(FX + 0x100 + k); for (uint32_t b = k; b < k + 4 && b < m; b++, w >>= 8) *p++ = (uint8_t)w; } }
        IO(INTR) = kind == OUT ? 0x40 : 0x20; left -= m;
    }
    for (i = 0; i < WAIT; i++) { uint32_t s = IO(INTR); if (s & 0x80a) goto bad; if (s & 1 && (IO(FX + 0xe0) & 3) == 3) { IO(INTR) = 1; return 0; } }
bad: IO(INTR) = 0x80a; put(FX + 0xbc, 0, 1); put(FX + 0xb8, 0, 1); return -1;
}

/* CRC-32 as everybody has it (zip, Ethernet), continued.
 * needs:   n bytes at `from`; crc 0 to begin, else what the last call gave.
 * gives:   the CRC of all so far.
 * touches: nothing.
 * fails:   never. */
uint32_t crc_of(uint32_t crc, const void *from, uint32_t n) { static const uint32_t T[16] = { 0, 0x1db71064, 0x3b6e20c8, 0x26d930ac, 0x76dc4190, 0x6b6b51f4, 0x4db26158, 0x5005713c, 0xedb88320, 0xf00f9344, 0xd6d6a3e8, 0xcb61b38c, 0x9b64c2b0, 0x86d3d2d4, 0xa00ae278, 0xbdbdf21c }; const uint8_t *p = from; crc = ~crc; while (n--) { crc ^= *p++; crc = crc >> 4 ^ T[crc & 15]; crc = crc >> 4 ^ T[crc & 15]; } return ~crc; }

/* Sets up the controller for the chip.
 * needs:   its pins set, its clock running; to run from the code memory: the flash window is gone for a moment.
 * gives:   the table of commands and the timing in place; the processor's window reads by order 6b on four lines. Order 0b stands at place 0, where the ROM has its own.
 * touches: FlexSPI, all of its settings.
 * fails:   never by itself; a chip that does not answer shows at the first command. */
void flash_start(void) {
    put(FX, 2, 1); for (int i = 0; i < 1000000 && IO(FX) & 1; i++) { }
    IO(FX) = 0xffff1002; IO(FX + 4) = 0xffffffff; IO(FX + 8) = 0x20000000; IO(FX + 0xc) = 0x70; for (uint32_t i = 0; i < 4; i++) { IO(FX + 0x20 + 4 * i) = i < 2 ? 0x800f0000 : 0x80000020; IO(FX + 0x60 + 4 * i) = i ? 0 : 0x2000; }          /* 8 MB on the first select, nothing on the others */
    IO(FX + 0x70) = 0x20063; IO(FX + 0x80) = 2; IO(FX + 0x94) = 1; IO(FX + 0xb8) = 0; IO(FX + 0xbc) = 0; IO(FX + 0xc0) = 0x100; put(FX, 2, 0);
    static const uint32_t T[][3] = { { 0, 0x0818040b, 0x24043008 }, { READ, 0x0818046b, 0x26043208 }, { ENABLE, 0x406, 0 }, { STATUS, 0x24040405, 0 }, { ERASE, 0x08180420, 0 }, { WRITE, 0x08180432, 0x2204 }, { NUMBER, 0x3020044b, 0x2404 } };          /* 0b, 6b, 06, 05, 20, 32, 4b */
    IO(FX + 0x18) = 0x5af05af0; IO(FX + 0x1c) = 2; for (uint32_t i = 0; i < 64; i++) IO(LUT + 4 * i) = 0; for (uint32_t i = 0; i < sizeof T / sizeof *T; i++) { IO(LUT + 16 * T[i][0]) = T[i][1]; IO(LUT + 16 * T[i][0] + 4) = T[i][2]; } IO(FX + 0x18) = 0x5af05af0; IO(FX + 0x1c) = 1;
}
