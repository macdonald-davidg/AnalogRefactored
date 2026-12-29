# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""firmware/ui/gen/tables.h: what the screens say about each effect, from data/effects.json"""
import os
from . import effects, tools
q = lambda s: '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'


def write(E):
    lists, rows = {}, []; lst = lambda l: lists.setdefault(tuple(l), len(lists)); order = [e for s in effects.SLOTS for e in E if e["slot"] == s]; named = [(e, [(a, lo, lst(l)) for a, lo, l in e["screen"]["lists"]]) for e in order]; o = []; w = o.append
    w("/* written by build/tables.py from data/effects.json; do not edit */"); w("typedef struct { unsigned char knob; signed char lo; unsigned char list, n; } enum_t;")
    w("typedef struct { unsigned id; const char *model, *full; unsigned char cpu, group, nenum; unsigned short part, first, late; signed char blend; } about_t;          /* model: what it is; part: a bit for each knob that is a part value; late: samples the effect holds the sound back; blend: only while its own voice leads: n: knob n - 1 is a Mix, -n: a Dry */")
    L = list(lists); [w(f"static const char *const L{i}[] = {{ {', '.join(map(q, l))} }};") for i, l in enumerate(L)]; w("static const char *const *const LISTS[] = { " + ", ".join(f"L{i}" for i in range(len(L))) + " };"); w("static const enum_t ENUMS[] = {"); n = 0; first = {}
    for e, l in named:
        first[e["id"]] = n
        for a, lo, i in l: w(f"  {{ {a}, {lo}, {i}, {len(L[i])} }},"); n += 1
    w("};\nstatic const about_t ABOUT[] = {")
    for e in sorted(order, key=lambda e: e["id"]): s = e["screen"]; w(f"  {{ 0x{e['id']:08x}, {q(s['kind'])}, {q(s['name']) if s['name'] else 0}, {s['load']}, {s['group']}, {len(s['lists'])}, 0x{s['parts']:04x}, {first[e['id']]}, {s['late']}, {s['blend']} }},")
    w("};\n#define N_ABOUT %d\n#define ABOUT_EFFECTS \"%d\"          /* for the About page: without amplifiers, cabinet and None */" % (len(order), sum(e["slot"] not in ("AMP", "CAB") and bool(e.get("source")) for e in order)))
    p = os.path.join(tools.FW, "ui", "gen", "tables.h"); os.makedirs(os.path.dirname(p), exist_ok=True); open(p, "w", encoding="utf-8").write("\n".join(o) + "\n")
