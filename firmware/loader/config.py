#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""The two blocks the chip's ROM reads before our first instruction: how to talk to the flash (0x0), and where the start is and how the SDRAM is set up (0x1000). Written from the register names of NXP's reference manual; the values are those this board needs.
  first()   512 bytes for flash 0x0
  second()  the bytes from flash 0x1000 on: entry, size, and the settings the ROM makes ("DCD")
The result is, byte for byte, what is in the pedal already (test_start.py compares): the ROM needs exactly this and we have proof that it works. So these two sectors never have to be written, neither when our boot loader comes in nor when the original goes back (engine/bootarea.c).
One thing in it does not fit: the waits of the SDRAM are for the 163.9 MHz the ROM leaves; our start sets longer ones before it raises the clock (start.c, quick()). The original's does not."""
import struct
CMD, ADDR, DUMMY, WRITE, READ = 1, 2, 12, 8, 9; ONE, FOUR = 0, 2                             # what a step of a flash order does; how many lines


def order(*steps):
    b = b"".join(struct.pack("<H", op << 10 | lines << 8 | v) for op, lines, v in steps); return b.ljust(16, b"\0")


def first():
    """the flash's description. Read on one line with order 0b, as the original's: the start switches to four lines by itself (start.c, wide())"""
    b = bytearray(512); put = lambda at, f, *v: struct.pack_into("<" + f, b, at, *v)
    put(0x0, "4sI", b"FCFB", 0x56010400); put(0xC, "BBB", 0, 3, 3)                           # its name and version; chip select held 3, set up 3 clocks
    put(0x40, "I", 0x51); put(0x44, "BBBB", 0, 4, 5, 0); put(0x50, "I", 0x800000); put(0x70, "I", 1000); put(0x7C, "HH", 15, 1)          # options of the controller; four lines, 100 MHz; 8 MB; time-out; the last pair belongs to another kind of chip and is ignored for ours, kept because this block is proven as it is
    T = {0: order((CMD, ONE, 0x0B), (ADDR, ONE, 24), (DUMMY, ONE, 8), (READ, ONE, 4)), 1: order((CMD, ONE, 5), (READ, ONE, 4)), 3: order((CMD, ONE, 6)), 5: order((CMD, ONE, 0x20), (ADDR, ONE, 24)), 9: order((CMD, ONE, 2), (ADDR, ONE, 24), (WRITE, ONE, 4)), 11: order((CMD, ONE, 0), (ADDR, ONE, 0), (WRITE, ONE, 0)), 15: order((CMD, ONE, 0), (ADDR, ONE, 0), (WRITE, ONE, 0))}
    for k, t in T.items(): b[0x80 + 16 * k:0x90 + 16 * k] = t
    for i, (n, k) in enumerate(((2, 1), (2, 3), (4, 5), (2, 9), (1, 11), (1, 15))): put(0x184 + 4 * i, "BB", n, k)          # for the other kind of chip too
    put(0x1C0, "III", 256, 4096, 1); return bytes(b)


CCM, MUX, PAD, SEMC = 0x400FC000, 0x401F8014, 0x401F8204, 0x402F0000
def second(size=0x1F7FFFFF):
    """entry, size and settings; for flash 0x1000. size: what the ROM is told the program measures (all of its window: it copies nothing)"""
    O = []; w = lambda a, v: O.append(("w", a, v)); wait = lambda: O.append(("until", SEMC + 0x3C, 1))
    for i in range(7): w(CCM + 0x68 + 4 * i, 0xFFFFFFFF)                                     # clocks for all
    w(0x400D8030, 0x2001); w(0x400D8100, 0x1D0000); w(CCM + 0x14, 0x10D40)                   # PLL 528 on; its third fraction 18/29 for the SDRAM: 327.7 MHz by 2
    for i in range(42): w(MUX + 4 * i, 0x10 if i == 39 else 0)                               # 42 pins to the SDRAM; the 40th, its data strobe, read back from the pin
    for i in range(42): w(PAD + 4 * i, 0x110F9)
    w(SEMC, 0x10000004); w(SEMC + 8, 0x30524); w(SEMC + 0xC, 0x6030524)                      # the controller, its queues
    for i, v in enumerate((0x8000001B, 0x8200001B, 0x8400001B, 0x8600001B, 0x90000021, 0xA0000019, 0xA8000017, 0xA900001B, 0x21)): w(SEMC + 0x10 + 4 * i, v)          # where the memories stand; ours is the first: 0x80000000, 32 MB
    w(SEMC + 4, 0x79A8); w(SEMC + 0x40, 0xF31)                                               # 16 bits, bursts of 8, 9 column bits, CAS 3
    w(SEMC + 0x44, 0x652922); w(SEMC + 0x48, 0x10920); w(SEMC + 0x4C, 0x50210A08)          # its waits, in cycles of 163.9 MHz
    w(SEMC + 0x80, 0x21); w(SEMC + 0x84, 0x888888); w(SEMC + 0x94, 2); w(SEMC + 0x98, 0)
    for k, cmd in enumerate((0xF, 0xC, 0xC, 0xA)):                                           # all rows closed, two refreshes, then its mode word: CAS 3, bursts of 8
        if k == 3: w(SEMC + 0xA0, 0x33)
        w(SEMC + 0x90, 0x80000000); w(SEMC + 0x9C, 0xA55A0000 | cmd); wait()
    w(SEMC + 0x4C, 0x50210A09)                                                               # and from now on it refreshes by itself
    b = b""; run = []
    def flush():
        nonlocal b, run
        if run: b += struct.pack(">BHB", 0xCC, 4 + 8 * len(run), 4) + b"".join(struct.pack(">2I", a, v) for a, v in run); run = []
    for k, a, v in O:
        if k == "w": run.append((a, v))
        else: flush(); b += struct.pack(">BHB2I", 0xCF, 12, 0x1C, a, v)
    flush(); b = struct.pack(">BHB", 0xD2, len(b) + 4, 0x41) + b; assert len(b) <= 1768
    return struct.pack("<8I", 0x412000D1, 0x60002000, 0, 0x60001030, 0x60001020, 0x60001000, 0, 0) + struct.pack("<4I", 0x60000000, size, 0, 0xFFFFFFFF) + b
