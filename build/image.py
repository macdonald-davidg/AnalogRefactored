# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""A firmware file, written from nothing: a head, the program, the effect library, the cabinets, the factory patches. docs/IMAGE.md describes it."""
import json, os, struct
from . import cabinets, effects, program, tables, tools
ROOMY = 0x198000; MOVE = (7, 8, 9, 0, 3, 6, 1); ROOM = 0x1F0000          # the library may have 2 MB: what is in its way goes behind the program, list by list, and then drives from the end of theirs, until this much is left
CAPTURE = 2508


def spread(lib, at):
    """the library without the effects that go behind the program, those effects as one piece for address at"""
    lib = bytearray(lib); u = lambda o: struct.unpack_from("<I", lib, o)[0]; L = [[u(u(0x18 + 4 * s) + 4 + 4 * i) for i in range(u(u(0x18 + 4 * s)))] for s in range(11)]; size = lambda m: u(m + 4) + 3 & ~3; left = len(lib); go = set()
    for s in MOVE:
        if left > ROOMY: go |= {(s, i) for i in range(len(L[s]))}; left -= sum(map(size, L[s]))
    for i in reversed(range(1, len(L[2]))):
        if left > ROOMY: go.add((2, i)); left -= size(L[2][i])
    first = min(m for l in L for m in l); h = lib[:first]; body, far = bytearray(), bytearray()
    for s, l in enumerate(L):
        for i, m in enumerate(l):
            q = lib[m:m + size(m)]
            if (s, i) in go: v = at + len(far); far += q + bytes(-len(q) & 31)
            else: v = first + len(body); body += q
            struct.pack_into("<I", h, u(0x18 + 4 * s) + 4 + 4 * i, v)
    return h + body, bytes(far)


def played(E):
    """the 128 factory patches as this build plays them: a voice that is not in it takes the substitute of data/substitutes.json (the one chosen for this patch, else the one for that voice), a cabinet the one that sounds most like it; a block without one stays empty ("lost")"""
    P = json.load(open(os.path.join(tools.ROOT, "data", "patches.json"), encoding="utf-8")); have = {(e["slot"], e["id"]): e for e in E}; none = {e["slot"]: e["id"] for e in E if not e.get("source")}; S = json.load(open(os.path.join(tools.ROOT, "data", "substitutes.json"), encoding="utf-8")); near = cabinets.listed()["for_patches"]
    for n, p in enumerate(P):
        p["lost"] = 0
        for s, (i, k) in enumerate(p["blocks"]):
            sl = effects.SLOTS[s]; k = list(k) + [0.] * (15 - len(k))
            if sl == "CAB": i = near[i]
            elif (sl, i) not in have:
                stand = S.get("patches", {}).get(str(n)) if sl == "AMP" else None; a, to, gain = (stand[1], stand[0], stand[2]) if stand and (sl, stand[0]) in have else (S["voices"].get(f"{i}/{k[0]:g}"), S["amplifier"], None); new = have.get((sl, to))
                if a and new:
                    names = S["knobs"][str(p["blocks"][s][0])]; old = dict(zip(names, k)); i = to; k = [0.] * 15
                    for j in range(3):                                   # the knobs under the display keep what they turn, by its name: the other amplifier may count its knobs differently
                        if p["knobs"][j] == s: p["knobs"][3 + j] = [z["name"] for z in new["knobs"]].index(names[p["knobs"][3 + j]])
                    for z in new["knobs"]: k[z["place"]] = old.get(z["name"], z["start"])
                    k[0] = float(a); k[1] = k[1] if gain is None else float(gain); k[8] = float(S["volume"].get(str(n), k[8]))
                else: i = none.get(sl, 0); k = [0.] * 15; p["on"] &= ~(1 << s); p["lost"] += 1
            p["blocks"][s] = i, k
        for j in range(3):
            s, k = p["knobs"][j], p["knobs"][3 + j]; e = s < 11 and s != 5 and have.get((effects.SLOTS[s], p["blocks"][s][0])); assert not e or k < len(e["knobs"]), f"patch {n}, {p['name']}: knob {j + 1} turns nothing"
    return P


def patches(E):
    """the factory patches as the pedal keeps them: 128 records of 1 KB; the fourth part of an image -> it, blocks that are lost"""
    P = played(E); o = bytearray(b"\xff" * 0x20000)
    for n, p in enumerate(P):
        q = bytearray(0x400); struct.pack_into("<HHHHH16s", q, 0, 0x5AA5, 3, 0xFFFF, 0x3D0, n, p["name"].encode("latin1")); q[0x3D0:] = b"\xff" * 0x30; q[0x1E] = 50; struct.pack_into("<H", q, 0x20, 120); on = p["on"]; q[0x28:0x33] = bytes(range(11)); struct.pack_into("<I", q, 0x24, on)
        for s, (i, k) in enumerate(p["blocks"]): struct.pack_into("<I", q, 0x34 + 4 * s, i + cabinets.BASE * (s == 5)); struct.pack_into("<15f", q, 0x60 + 60 * s, *k)
        q[0x2F4:0x2F6] = b"\x04\x04"; q[0x2F9:0x2FF] = bytes(p["knobs"])
        for j in range(9): struct.pack_into("<bbH2f", q, 0x300 + 12 * j, {0: 10, 3: 1}.get(j, -1), 0, 0, 0., 100.)          # expression pedals: EXP 1 the volume, EXP 2 the wah
        for c, s in enumerate((0, 2, 4, 7, 8, 9)): q[0x36C + c] = on >> s & 1; struct.pack_into("<I", q, 0x374 + 4 * c, 1 << s)          # footswitches
        q[0x394] = p["kind"]; o[0x400 * n:0x400 * n + 0x400] = q
    return bytes(o), sum(p["lost"] for p in P)


def captures():
    p = os.path.join(tools.SOUND, "captures.pack"); b = open(p, "rb").read() if os.path.exists(p) else b""; assert len(b) % CAPTURE == 0; return b


def make(version, out, writes_boot=True):
    E = effects.load(); pack = captures(); tables.write(E); lib = effects.library(E, effects.modules(E, len(pack) // CAPTURE)); block, f1, f2, sy = program.compiled(version, writes_boot); drums = os.path.join(tools.SOUND, "drums", "kit.bin")
    if not os.path.exists(drums): raise SystemExit("The drum sounds are missing: python firmware/engine/drum_kit.py fetch, then build (docs/BUILDING.md)")
    lib, far = spread(lib, program.AT + len(block)); at = program.AT + len(block) + len(far); assert not at & 31; first = program.part(block + far + pack + bytes(-len(pack) & 31), f1, f2, sy, open(drums, "rb").read(), version)
    lib += bytes(-len(lib) & 31); lib += struct.pack("<4sII", b"OCPK", len(pack) // CAPTURE, at) if pack else b""; struct.pack_into("<I", lib, 0xC, len(lib)); struct.pack_into("<I", lib, 0, sum(lib[4:struct.unpack_from("<I", lib, 4)[0]])); assert len(lib) <= ROOM, "the effect library is too large"
    factory, missing = patches(E); parts = [first, bytes(lib), cabinets.table(), factory]; b = bytearray(0x50); b[:4] = b"FRMW"; b[8:10] = bytes([0, 3]); b[10:12] = b"\0\x08"; b[16:22] = b"GP-200"; b[32:36] = b"\x01\x02EX"; w = []
    for p in parts: w += [len(b) - 0x30, len(p)]; b += p
    struct.pack_into("<8I", b, 0x30, *w); struct.pack_into("<I", b, 4, len(b) - 0x30); b[14] = sum(b[0x30:]) & 255; os.makedirs(out, exist_ok=True); f = os.path.join(out, f"AnalogRefactored_{version}.bin"); open(f, "wb").write(b)
    print(f"{sum(bool(e.get('source')) for e in E)} effects and amplifiers, {len(pack) // CAPTURE} captures, {cabinets.count()} cabinets; library {len(lib)} bytes, program {len(block)}" + (f"; {missing} blocks of the factory patches left empty: their sound is not in this build" if missing else "")); return f
