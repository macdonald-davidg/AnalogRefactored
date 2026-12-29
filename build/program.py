# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""The firmware's program: engine/ and ui/ in one block for the large memory, the audio code for the fast one, and the first part of an image around them."""
import os, struct, tempfile, zlib
from . import tools
FLAGS = "-mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard -O2 -std=gnu11 -ffreestanding -fno-builtin -nostdlib -fno-common -fno-tree-loop-distribute-patterns -fno-strict-aliasing -fno-math-errno -Wall -Wextra -Wdouble-promotion -Wno-misleading-indentation -Wno-unused-function -Werror".split()
PARTS = ("ui/start.c", "ui/ui.c", "engine/engine.c", "engine/core.c")
AT, AT_END, WORK, WORK_END = 0x800E0000, 0x803C0000, 0x81320000, 0x813BA000          # the block and its variables in the large memory
FAST = ((0x17000, 0x17BA0), (0x12A00, 0x15800)); DRUMS = (0x8003580C, 0x800D6B50)          # places in the fast memory; the drum sounds in the large one
CODE, CODE_END, LARGE = 0x78, 0x22291, 0x22309          # the file: where the fast memory's part begins and how long it is; where the large memory's part begins
HEAD = (0xFFFFFFFF, 0xFFFFFFFF, 0, 0, 0x20028, CODE_END, 0, 0x422B9, 0x3DD6BD, 0x80000000); END = 0x3FF9C8; STOPS = 0x55266          # what the updater and the boot loader read first; up to STOPS a gap is an instruction that stops the processor, behind it zeros
VECTORS = {15: "irq_tick", 16: "irq_dma", 36: "irq_uart", 58: "irq_lcd", 116: "irq_gpt", 129: "irq_usb", 138: "irq_pit"}; START = {0x4E8: "reset_", 0x21ED4: "boot", 0x8002155C: "cap_data"}          # interrupts; three fixed addresses that something jumps to: the start, and the capture player's way to the user's places


def compiled(version, writes_boot=True):
    """-> the block, the two pieces of fast code, addresses. writes_boot: may this firmware put another boot loader in (asked at the pedal)?"""
    with tempfile.TemporaryDirectory() as t:
        open(f"{t}/p.ld", "w").write(f"SECTIONS {{ . = {AT:#x}; .text : {{ KEEP(*(.head)) *(.text*) *(.rodata*) . = ALIGN(4); }} .data : {{ *(.data*) . = ALIGN(32); _image_end = .; }} .fast1 {FAST[0][0]:#x} : {{ _f1 = .; *(.fast1.0) *(.fast1) . = ALIGN(4); _f1e = .; }} .fast2 {FAST[1][0]:#x} : {{ _f2 = .; *(.fast2*) . = ALIGN(4); _f2e = .; }} .bss {WORK:#x} (NOLOAD) : {{ _bss = .; *(.bss*) *(COMMON) . = ALIGN(4); _end = .; }} /DISCARD/ : {{ *(.ARM*) *(.comment) *(.note*) }} }}")
        elf = f"{t}/p.elf"; tools.run(tools.arm("gcc"), *FLAGS, *(["-DBOOT_OPEN"] if writes_boot else []), f'-DIMAGE="{version}"', "-T", f"{t}/p.ld", "-Wl,-e,0", "-Wl,--no-warn-rwx-segments", "-o", elf, *[os.path.join(tools.FW, p) for p in PARTS], "-lgcc"); b, f1, f2, sy = tools.cut(elf, ".text", ".data"), tools.cut(elf, ".fast1"), tools.cut(elf, ".fast2"), tools.symbols(elf)
    b += bytes(-len(b) & 31); assert sy["_f1e"] <= FAST[0][1] and sy["_f2e"] <= FAST[1][1] and sy["e_frame"] & ~1 == FAST[0][0] and sy["_image_end"] <= AT + len(b) and sy["_end"] <= WORK_END, "a part of the program does not fit its place"; return b, f1, f2, sy


def place(a): return CODE + a if a < CODE_END else LARGE + a - 0x80000000


def part(block, f1, f2, sy, drums, version):
    """the first part of an image, 0x50 to END. block: the program and what lies behind it. The first word of vector 8 to 10 is the check sum the boot loader looks at"""
    assert AT + len(block) <= AT_END and len(drums) <= DRUMS[1] - DRUMS[0]; d = bytearray(b"\xfe\xde" * (END // 2)); d[STOPS:] = bytes(END - STOPS); struct.pack_into("<10I", d, 0x50, *HEAD); d[0x58:0x5C] = ("B" + version.replace(".", "")).encode()
    v = [sy[VECTORS.get(i, "irq_none")] | 1 for i in range(176)]; v[0], v[1], v[14] = 0x20008000, 0x4E9, FAST[0][0] | 1; v[7] = v[8] = v[9] = v[10] = v[13] = 0; struct.pack_into("<176I", d, CODE, *v); d[place(AT):place(AT) + len(block)] = block; d[place(DRUMS[0]):place(DRUMS[0]) + len(drums)] = drums
    for (a, _), f in zip(FAST, (f1, f2)): d[place(a):place(a) + len(f)] = f
    for a, n in START.items(): at = place(a); d[at:at + (10 if a & 2 else 8)] = struct.pack("<HH", 0xF8DF, 0xF004 if a & 2 else 0xF000) + (b"\0\0" if a & 2 else b"") + struct.pack("<I", sy[n] | 1)
    n = len(bytes(d[LARGE:LARGE + HEAD[8]]).rstrip(b"\0")) + 63 & ~31; struct.pack_into("<I", d, 0x70, n); struct.pack_into("<I", d, CODE + 28, n)          # the zeros at the end stay out of what the boot loader copies
    a, b = CODE, LARGE; struct.pack_into("<3I", d, CODE + 32, 0x31584452, 0, 6); struct.pack_into("<I", d, CODE + 36, zlib.crc32(bytes(d[0x60:0x78]) + bytes(d[a:a + CODE_END]) + bytes(d[b:b + n]))); return bytes(d[0x50:])
