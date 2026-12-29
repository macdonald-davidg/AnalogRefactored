#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Our boot loader, built. Offline: writes files, touches no pedal.   build.py OUT_DIR
Refuses when a function has no contract (contracts.py), the compiler warns, or something does not fit. Out come
  analogrefactored-updater-N.bin   the updater as it stands at flash 0x6000, with the head the start looks for; the same bytes moved belong at 0x13000. It also works behind the original start
  analogrefactored-boot-N.bin      all 128 KB but the pedal's own record (0x4000 to 0x5fff), which is left as ff and must never be written with them"""
import hashlib, json, os, shutil, struct, subprocess, sys, tempfile, zlib
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H]; import config, contracts          # noqa: E402
CC = os.path.join(os.environ.get("ARM_TOOLCHAIN") or os.path.dirname(shutil.which("arm-none-eabi-gcc") or sys.exit("The Arm GNU toolchain is missing: docs/BUILDING.md")), "arm-none-eabi-"); VERSION = "1.1"; A, B, SLOT, HEAD, SEAL = 0x6000, 0x13000, 0xD000, 0x28, 0x31584452
FLAGS = "-mcpu=cortex-m7 -mthumb -mfloat-abi=soft -Os -std=gnu11 -ffreestanding -fno-builtin -nostdlib -fno-common -ffunction-sections -fdata-sections -fno-tree-loop-distribute-patterns -fno-strict-aliasing -fno-delete-null-pointer-checks -fstack-usage -Wall -Wextra -Werror -Wno-misleading-indentation -Wno-unused-const-variable".split() + [f'-DBOOT_VERSION="{VERSION}"', f"-DSTART_VERSION={int(VERSION.replace('.', ''), 16):#x}"]
UPDATER = ("SECTIONS { . = 0; .text : { KEEP(*(.vectors)) *(.text*) *(.rodata*) *(.data*) . = ALIGN(4); _end = .; } .bss 0x20000000 (NOLOAD) : { _bss = .; *(.bss*) . = ALIGN(4); _bss_end = .; } .shared 0x20200000 (NOLOAD) : { _shared = .; *(.shared*) . = ALIGN(4); _shared_end = .; } }", ("main", "chip", "bus", "flash", "usb", "screen", "update"), (".text",))
START = ("SECTIONS { .first 0x60002000 : { KEEP(*(.vectors)) *(.first*) . = ALIGN(4); } .text 0x20240000 : AT(LOADADDR(.first) + SIZEOF(.first)) { _text = .; *(.text*) *(.rodata*) *(.data*) . = ALIGN(4); _text_end = .; } _flash_text = LOADADDR(.text); .bss (NOLOAD) : { _sbss = .; *(.bss*) . = ALIGN(4); _sbss_end = .; } }", ("start", "chip", "bus"), (".first", ".text"))
RESCUE = ("SECTIONS { .first 0x20250000 : { KEEP(*(.vectors)) *(.first*) *(.text*) *(.rodata*) *(.data*) . = ALIGN(4); } .bss (NOLOAD) : { _sbss = .; *(.bss*) . = ALIGN(4); _sbss_end = .; } }", ("start", "chip", "bus"), (".first",), "-DRESCUE")
TRIAL = (START[0].replace(".first 0x60002000", ".first 0x20250000"), START[1], START[2], "-DTRIAL")
HELPERS = {"__aeabi_uldivmod", "__udivmoddi4", "__aeabi_idiv0", "__aeabi_ldiv0"}


def program(what):
    """compiles one of the two: its bytes, its symbols, the functions the compiler saw"""
    ld, parts, out, *more = what
    with tempfile.TemporaryDirectory() as t:
        open(f"{t}/l.ld", "w").write(ld); c = [f"{H}/{x}.c" for x in parts]
        subprocess.run([CC + "gcc", *FLAGS, *more, "-T", f"{t}/l.ld", "-Wl,-e,0", "-Wl,--gc-sections", "-Wl,--no-warn-rwx-segments", "-o", f"{t}/u.elf", *c, "-lgcc"], check=True, cwd=t); subprocess.run([CC + "objcopy", "-O", "binary", *[x for n in out for x in ("-j", n)], f"{t}/u.elf", f"{t}/u.bin"], check=True)
        subprocess.run([CC + "gcc", *[x for x in FLAGS if x != "-Os"], "-O0", "-w", *more, "-T", f"{t}/l.ld", "-Wl,--no-warn-rwx-segments", "-Wl,--unresolved-symbols=ignore-all", "-o", f"{t}/all.elf", *c, "-lgcc"], check=True, cwd=t, capture_output=True)
        has = {l.split()[7] for l in subprocess.run([CC + "readelf", "-sW", f"{t}/all.elf"], check=True, capture_output=True, text=True).stdout.splitlines() if " FUNC " in l and not l.rstrip().endswith("_veneer")}
        return open(f"{t}/u.bin", "rb").read(), {l.split()[2]: int(l.split()[0], 16) for l in subprocess.run([CC + "nm", f"{t}/u.elf"], check=True, capture_output=True, text=True).stdout.splitlines() if len(l.split()) == 3}, has


def seal(at, tag, one, two=b"", can=0, gap=0):
    """a program with its head and its sum: vector 8 says that there is one, 9 is the CRC-32 over the head's last six words and all of the program with 9 as zero, 10 what it can. The firmware's images get theirs in the same way (build/program.py)"""
    one = bytearray(one); assert len(one) >= 64; struct.pack_into("<3I", one, 32, SEAL, 0, can); head = struct.pack("<6I", at + HEAD, len(one), 0, *((at + HEAD + len(one) + gap, len(two), 0x80000000) if two else (0, 0, 0)))
    struct.pack_into("<I", one, 36, zlib.crc32(head + one + two)); return struct.pack("<4I", 0x5A5A5A5A, 0xFFFFFFFF, int.from_bytes(tag, "little"), 0) + head + one + bytes(gap) + two


def rescue(up):
    """what the chip's own USB downloader takes into the RAM when nothing in the flash starts: for 0x20240000 the head it looks for (IVT, as at flash 0x1000), at 0x20250000 the start as RESCUE, at 0x20260000 the updater; and the SDRAM's settings, which come first"""
    code, sy, _ = program(RESCUE); assert len(code) < 0x8000 and sy["_sbss_end"] < 0x20260000; b = bytearray(0x20000 + len(up)); b[:48] = struct.pack("<8I", 0x412000D1, 0x20250000, 0, 0, 0x20240020, 0x20240000, 0, 0) + struct.pack("<4I", 0x20240000, len(b), 0, 0xFFFFFFFF)
    b[0x10000:0x10000 + len(code)] = code; b[0x20000:] = up; return bytes(b), config.second()[48:]


def trial():
    """two files: the start to be tried; and the rescue program whose updater, instead of restarting, leaves the pedal to the downloader again"""
    up = seal(A, b"R" + VERSION.replace(".", "").zfill(3).encode(), program((*UPDATER, "-DTRIAL"))[0]); assert len(up) <= SLOT; return start_trial(), rescue(up)[0]


ELSEWHERE = 0x4A0000          # in the firmware's part of the flash, behind every firmware there is
def elsewhere():
    """the same trial with the start lying in the flash: 4 KB for ELSEWHERE, and the small program for the RAM that begins it there"""
    at = 0x60000000 + ELSEWHERE; b, _, _ = program((START[0].replace("0x60002000", hex(at)), START[1], START[2], f"-DTABLE={at:#x}u")); assert len(b) <= 0x1000; code, _, _ = program((RESCUE[0], RESCUE[1], RESCUE[2], "-DRESCUE", f"-DSTUB={at:#x}u", "-Wno-unused-function", "-Wno-unused-variable"))
    p = bytearray(0x10000 + len(code)); p[:48] = struct.pack("<8I", 0x412000D1, 0x20250000, 0, 0, 0x20240020, 0x20240000, 0, 0) + struct.pack("<4I", 0x20240000, len(p), 0, 0xFFFFFFFF); p[0x10000:] = code; return b + b"\xff" * (0x1000 - len(b)), bytes(p)


def start_trial(forward=False):
    """the start, to be tried on a pedal out of the RAM: brought there like the rescue program; nothing is written. What it finds in the flash it starts. forward: for the editor's page: an earlier request for the updater, or tries counted, are forgotten first"""
    code, sy, _ = program((*TRIAL, "-DFORWARD") if forward else TRIAL); assert 0x20250000 + len(code) <= 0x20280000 - 0x200 and sy["_sbss_end"] < 0x20250000; b = bytearray(0x10000 + len(code)); b[:48] = struct.pack("<8I", 0x412000D1, 0x20250000, 0, 0, 0x20240020, 0x20240000, 0, 0) + struct.pack("<4I", 0x20240000, len(b), 0, 0xFFFFFFFF); b[0x10000:] = code; return bytes(b)


def build():
    assert contracts.main(), "a function without a contract"; code, su, has = program(UPDATER); first, ss, has2 = program(START); named = {x[1] for x in contracts.read()[0]}; assert (has | has2) - named <= HELPERS and named <= has | has2, ("contracts and compiler disagree", (has | has2) ^ named); print(f"the compiler sees the same {len(named)} functions")
    # the start has to fit one sector, 0x2000: writing that one is the only moment in which a power cut would leave the pedal without a start (engine/bootarea.c)
    ups = [seal(at, b"R" + VERSION.replace(".", "").zfill(3).encode(), code) for at in (A, B)]; assert len(ups[0]) <= SLOT and su["_bss_end"] < 0x20007000 and su["_shared_end"] <= 0x20202000 and len(first) <= 0x1000 and ss["_sbss_end"] < 0x20270000, "does not fit"
    b = bytearray(b"\xff" * 0x20000); b[:512] = config.first(); b[0x200:0x1000] = bytes(0xE00); c = config.second(); b[0x1000:0x1000 + len(c)] = c; assert 0x1000 + len(c) <= 0x2000; b[0x2000:0x2000 + len(first)] = first; b[0x3FF0:0x4000] = struct.pack("<4I", SEAL, zlib.crc32(bytes(b[:0x3FF0])), int(VERSION.replace(".", ""), 16), 0)
    for at, u in zip((A, B), ups): b[at:at + len(u)] = u
    return ups[0], bytes(b), su, ss, len(first)


if __name__ == "__main__":
    u, b, su, ss, n = build(); os.makedirs(sys.argv[1], exist_ok=True); print(f"start {n} bytes, updater {len(u)} (twice), of 131072; work memory of the updater {su['_bss_end'] - 0x20000000}, shared {su['_shared_end'] - 0x20200000}")
    r, d = rescue(u); t, t2 = trial(); e, e2 = elsewhere()
    for name, x in ((f"analogrefactored-rescue-{VERSION}.bin", r), (f"analogrefactored-rescue-{VERSION}-sdram.bin", d), (f"analogrefactored-trial-{VERSION}.bin", t), (f"analogrefactored-forward-{VERSION}.bin", start_trial(True)), (f"analogrefactored-trial-install-{VERSION}.bin", t2), (f"analogrefactored-elsewhere-{VERSION}.bin", e), (f"analogrefactored-elsewhere-stub-{VERSION}.bin", e2), (f"analogrefactored-updater-{VERSION}.bin", u), (f"analogrefactored-boot-{VERSION}.bin", b)): f = os.path.join(sys.argv[1], name); open(f, "wb").write(x); print(f"{f}\nsha256 {hashlib.sha256(x).hexdigest()}")
    json.dump({k: v for k, v in ss.items()}, open(os.path.join(sys.argv[1], "start-symbols.json"), "w")); print("NOT on any pedal")
