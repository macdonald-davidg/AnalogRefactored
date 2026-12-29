# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Effects: each one is a C file with two functions, ctl() (a knob has moved) and proc() (64 frames of sound), compiled for the place its block has in the memory, with a head and a list of its knobs in front. data/effects.json says which there are."""
import json, os, struct, tempfile
from concurrent.futures import ProcessPoolExecutor
from . import order, tools
FLAGS = "-mcpu=cortex-m7 -mthumb -mfpu=fpv5-d16 -mfloat-abi=hard -O2 -std=c11 -ffreestanding -fno-builtin -nostdlib -fno-common -ffp-contract=off -fno-tree-loop-distribute-patterns -fno-exceptions -Wall -Wextra -Wdouble-promotion -Werror".split()
SLOTS = "PRE WAH DST AMP NR CAB EQ MOD DLY RVB VOL".split()
# code: address, room; fast memory: address, room; large memory: address, room. firmware/engine/host.c (ROOM) has to say the same
ROOMS = [(209408, 16384, 538984448, 58368, 2170265600, 353280), (225792, 8192, 539042816, 17408, 2170618880, 0), (233984, 21504, 539060224, 26624, 2170618880, 143360), (255488, 162816, 539240448, 0, 2170762240, 143360), (418304, 8192, 539240448, 16384, 2170905600, 0), (426496, 13312, 539256832, 32768, 2170905600, 120832), (439808, 10240, 539289600, 1024, 2171026432, 0), (450048, 16384, 539290624, 58368, 2171026432, 353280), (466432, 12288, 539348992, 3072, 2171379712, 4234240), (478720, 12288, 539086848, 153600, 2175613952, 614400), (491008, 512, 539353088, 0, 2176228352, 0)]
# what a circuit needs only when a knob moves lies in the large memory: the loader copies what follows an effect's code there. The fast memory is for what plays
COLD = """design design.* popt popt.* net_begin net_st net_res net_rail net_in net_cap net_short net_ind net_port net_put net_dio net_jsat net_opamp net_opsat net_var net_fet net_bjta net_bjtc net_gauss net_at net_solve net_offset net_axes net_root net_into net_modes net_finish net_bias clog2d k_alog k_pw153 k_powb k_powm""".split()
COLD_AT = {0x33200: (0x815ba000, 0x56400), 0x39200: (0x81610400, 0x23000), 0x6de00: (0x81673c00, 0x56400)}
NOTHING = bytes.fromhex("704700bf") * 2          # the effect None: two functions that do nothing


def load():
    """the list of all effects. A sound folder may bring amplifiers of its own: more.json there has them in the same form, "at" is the place in the list; one whose recordings ("needs") are not there is left out"""
    E = json.load(open(os.path.join(tools.ROOT, "data", "effects.json"), encoding="utf-8")); p = os.path.join(tools.SOUND, "more.json")
    if os.path.exists(p): [E.insert(e["at"], e) for e in json.load(open(p, encoding="utf-8"))]
    return [e for e in E if not e.get("needs") or os.path.exists(os.path.join(tools.SOUND, e["needs"]))]


def compiled(e, captures=0):
    """-> code, what follows it for the large memory, addresses of ctl and proc"""
    code, room, fast, fast_room, large, large_room = ROOMS[SLOTS.index(e["slot"])]
    if e["slot"] == "AMP": fast_room = e.get("fast") or 0x6000; room -= fast_room; fast = code + room                 # this block has no fast memory of its own: the top of its code memory serves
    src = os.path.join(tools.FW, e["source"]); cold = COLD_AT.get(code) if e["source"].startswith("circuits/gen/") and "#define NET_CUR" in open(src, encoding="utf-8").read() else None
    late = " ".join(f"*(.text.{n}) *(.text.{n}.constprop*) *(.text.{n}.isra*) *(.text.{n}.part*)" for n in COLD if n[-1] != "*") + " *(.rodata.parts) *(.rodata.dio)"
    script = f"""MEMORY {{ {f"COLD (rx) : ORIGIN = {cold[0]:#x}, LENGTH = {cold[1]:#x}" if cold else ""} ITCM (rx) : ORIGIN = {code:#x}, LENGTH = {room:#x}
  OCRAM (rw) : ORIGIN = {fast:#x}, LENGTH = {max(fast_room, 4):#x} SDRAM (rw) : ORIGIN = {large:#x}, LENGTH = {max(large_room, 4):#x} DTCM (rw) : ORIGIN = 0x20000400, LENGTH = 0x5400 }}
SECTIONS {{ {f".cold : {{ {late} . = ALIGN(4); }} > COLD" if cold else ""} .text : {{ KEEP(*(.text.ctl)) KEEP(*(.text.proc)) *(.text*) *(.rodata*) }} > ITCM .data : {{ *(.data*) }} > OCRAM
  .slow (NOLOAD) : {{ *(.bss.sdram*) }} > SDRAM .quick (NOLOAD) : {{ *(.bss.quick*) }} > DTCM .bss (NOLOAD) : {{ *(.bss*) *(COMMON) }} > OCRAM /DISCARD/ : {{ *(.comment) *(.ARM.attributes) *(.note*) }} }}"""
    defines = [f"-D{x}" for x in e["defines"]] + ([f'-DNETS="{os.path.join(tools.SOUND, e["needs"])}"'] if e.get("needs") else []) + ([f"-DBUILTIN={captures}"] if e.get("captures") else [])
    with tempfile.TemporaryDirectory() as t:
        open(f"{t}/m.ld", "w").write(script); own = [x for x in e["flags"] if x[0] != "+"]; gcc = tools.arm("gcc"); o = f"{t}/m.o"
        if "+order" in e["flags"]:
            tools.run(gcc, *FLAGS, *own, *defines, "-ffunction-sections", "-S", "-o", f"{t}/m.s", src); text = open(f"{t}/m.s").read()
            for near in (False, True):                       # the second time constants stay near the code that reads them, for effects where moving things took them out of reach
                open(f"{t}/n.s", "w").write(order.order(text, near=near)[0])
                try: tools.run(gcc, *FLAGS, *own, "-c", "-o", o, f"{t}/n.s", capture_output=not near); break
                except Exception:
                    if near: raise
        else: tools.run(gcc, *FLAGS, *own, *defines, "-ffunction-sections", "-c", "-o", o, src)
        elf = f"{t}/m.elf"; tools.run(gcc, *FLAGS, "-T", f"{t}/m.ld", "-Wl,-e,0", "-o", elf, o, "-lgcc"); sy = tools.symbols(elf); assert not tools.cut(elf, ".data"), e["name"] + ": variables that are not zero at the start have no place"
        b = tools.cut(elf, ".text"); c = tools.cut(elf, ".cold") if cold else b""
    return b, c, sy["ctl"], sy["proc"]


def record(e, code=b"", cold=b"", ctl=0, proc=0):
    """the module as it lies in the image: head, description, knobs, names, code"""
    k = e["knobs"]; name = e["short"].encode("latin1") + b"\0"; n = 0x4C + 24 * len(k); at = [n + len(name) + len(e["slot"]) + 1]; words = [q["name"].encode("latin1") + b"\0" for q in k]
    for w in words: at.append(at[-1] + len(w))
    start = at[-1] + 3 & ~3; code += bytes(-len(code) & 3) if cold else b""; total = start + len(code) + len(cold) + 3 & ~3; m = bytearray(total); fast = e["memory"]
    struct.pack_into("<9I4s", m, 0, 0, total, start, len(code), 0x34, e["id"], fast, ctl | 1 if ctl else 0, proc | 1 if proc else 0, b"\xaa\x55\xaa\xff"); struct.pack_into("<IIIiII", m, 0x34, e["id"], n, n + len(name), -1, len(k), 0x4C)
    m[n:n + len(name)] = name; m[n + len(name):at[0]] = e["slot"].encode() + b"\0"
    for i, (q, w) in enumerate(zip(k, words)): struct.pack_into("<I4f4B", m, 0x4C + 24 * i, at[i], q["min"], q["max"], q["step"], q["start"], q["place"], q["role"], q["pair"], q["format"]); m[at[i]:at[i] + len(w)] = w
    m[start:start + len(code)] = code; m[start + len(code):start + len(code) + len(cold)] = cold; return bytes(m)


def one(a):
    e, captures = a; at = ROOMS[SLOTS.index(e["slot"])][0]; return record(e, *compiled(e, captures)) if e.get("source") else record(e, NOTHING, b"", at, at + 4)


def modules(E, captures=0, jobs=os.cpu_count()):
    """every effect compiled -> records, in the order of the list. Processes, not threads: order.py's C part keeps its tables in fixed places"""
    with ProcessPoolExecutor(jobs) as x: return list(x.map(one, [(e, captures) for e in E]))


def library(E, M):
    """the effect library: a head, the lists of the eleven blocks, the modules"""
    by = [[i for i, e in enumerate(E) if e["slot"] == s] for s in SLOTS]; n = 0x44 + sum(4 + 4 * len(b) for b in by); n += -n & 3; h = bytearray(n); at = n; body = b""; t = 0x44; struct.pack_into("<5I", h, 4, 0x44, n, 0, 1, 11)
    for s, b in enumerate(by):
        struct.pack_into("<I", h, 0x18 + 4 * s, t); struct.pack_into("<I", h, t, len(b)); t += 4
        for i in b: struct.pack_into("<I", h, t, at); t += 4; at += len(M[i]); body += M[i]
    return bytes(h) + body
