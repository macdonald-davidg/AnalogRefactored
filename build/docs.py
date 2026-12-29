# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""docs/EFFECTS.md from data/: every effect with its knobs, every voice, cabinet and factory patch of this build"""
import json, os
from . import cabinets, effects, tools
BLOCK = dict(PRE="PRE: boosters, compressors, pitch, special", WAH="WAH: wahs and moving filters", DST="DST: overdrive, distortion, fuzz", AMP="AMP: amplifiers", NR="NR: noise", CAB="CAB: cabinets", EQ="EQ: equalizers", MOD="MOD: modulation", DLY="DLY: delays", RVB="RVB: reverbs", VOL="VOL: volume")
HOW = dict(circuit="Circuit model", own_circuit="Circuit model, own design", classic="After a classic design", own="Own design", learned="Learned from recordings", responses="Impulse responses")
table = lambda head, rows: f"| {' | '.join(head)} |\n|{'---|' * len(head)}\n" + "\n".join("| " + " | ".join(str(x) for x in r) + " |" for r in rows) + "\n"


def write():
    from . import editor, image
    pack = editor.captures()
    E = [e for e in effects.load() if e.get("source")]; n = sum(e["slot"] not in ("AMP", "CAB") for e in E); voices = sum(len(e.get("voices", [])) for e in E); o = [f"# Effects\n\nEvery effect, amplifier voice and cabinet of this build: what it is, its knobs, how it was made. **{n} effects, {voices} amplifier voices, {cabinets.count()} cabinets, {len(pack)} captures.** Written by `python -m build docs` from `data/`; do not edit by hand.\n\nAll names are our own descriptions of a kind of sound. They do not say that a sound is, or equals, any product, and there is no connection with any company or person. See [NOTICES](../NOTICES.md). What a sound was inspired by, in general words: [HINTS](HINTS.md).\n",
        "## How to read it\n\n" + table(("Word", "Means"), [("circuit model", "the program calculates how an analog circuit of this kind behaves, part by part, from publicly available technical information and our own analysis"), ("after a classic design", "our own program for a well-known kind of device"), ("own design", "our own method, without a particular device in mind"), ("learned from recordings", "a small neural network that has learned from recordings: of the author's own amplifiers, or of others whose makers allow it, see the notices"), ("load", "usual share of the pedal's processor"), ("parts", "knobs that change a part of the circuit; at 0 they rest and the part is as built")])]
    for s, title in BLOCK.items():
        o.append(f"## {title}\n")
        for e in sorted((e for e in E if e["slot"] == s), key=lambda e: e["name"].lower()):
            o.append(f"### {e['name']}\n\n*{e['kind']}. {HOW[e['how']]}. Load about {e['load']:.0f} %.*\n\n{e['text']}\n"); K = e["knobs"]; own = [k for k in K if not k["part"] and not (e.get("voices") and k["name"] == "Voice")]
            o.append(table(("Knob", "Range", "What it does"), [(k["name"], ", ".join(k["values"]) if k["values"] else f"{k['min']:g} to {k['max']:g}", k["help"]) for k in own])); part = [k["name"] for k in K if k["part"]]
            if part: o.append("Parts: " + ", ".join(part) + ".\n")
            if e.get("voices"): o.append(table(("Voice", "Sound"), e["voices"]))
            elif e.get("captures"): o.append("Places 1 to 10 are for your own.\n\n" + table(("Place", "Capture", "Sound"), [(i + 11, *c) for i, c in enumerate(pack)]))
            elif s == "CAB": o.append(table(("Place", "Cabinet", "Speakers", "Sound"), [(i + 1, *c) for i, c in enumerate(cabinets.names())]))
            elif e.get("presets"): o.append("Starting points: " + "; ".join(p[0] for p in e["presets"]) + ".\n")
    by = {(e["slot"], e["id"]): e for e in effects.load()}; rows = []; P = image.played(effects.load())
    for i, p in enumerate(P):
        q = []
        for s, (m, k) in enumerate(p["blocks"]):
            sl = effects.SLOTS[s]
            if not p["on"] >> s & 1: continue
            if sl == "CAB": q.append(cabinets.names()[m][0]); continue
            e = by[sl, m]
            if e.get("source"): q.append(e["voices"][int(k[0]) - 1][0] if e.get("voices") else e["name"])
        rows.append((f"{i // 4 + 1:02d}-{'ABCD'[i % 4]}", p["name"], " > ".join(q)))
    o.append("## Factory patches\n\nThe blocks that are on, from PRE to VOL.\n\n" + table(("Place", "Name", "Blocks"), rows)); f = os.path.join(tools.ROOT, "docs", "EFFECTS.md"); os.makedirs(os.path.dirname(f), exist_ok=True); open(f, "w", encoding="utf-8").write("\n".join(o)); print(f"docs/EFFECTS.md: {len(E)} entries")
