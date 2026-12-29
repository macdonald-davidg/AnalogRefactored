#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""patterns.txt -> gen/patterns.h: each style as three bars (A, B, F) of two-byte hits {step, voice + 32 * loudness}. Checks lengths, voices and that names and order are the firmware's (ui/drums.txt)."""
import os, re, sys
H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, H)
VOICES = "KSXHhOPRBCTtWMQVGgENLez"; LOUD = "omxX"


def parse():
    kinds, cur = [], None
    for l in open(f"{H}/patterns.txt"):
        l = l.rstrip("\n")
        if not l or l[0] == "#": continue
        if l[0] == "[": cur = []; kinds.append((l[1:-1], cur)); continue
        c = [x.strip() for x in l.split("|")]; steps, per = map(int, c[1].split("/")); swing = int(c[2]); bars = []; first = {}; crash = "C1" in c[3].split()
        for k, b in enumerate((c[3:] + ["", ""])[:3]):
            v = dict(first) if k else {}
            for w in b.split():
                if w == "C1": continue
                a, s = w.split(":"); assert a in VOICES, (c[0], a)
                if s == "=": v.pop(a, None); continue
                assert len(s) == steps and set(s) <= set("." + LOUD), (c[0], w, len(s), steps); v[a] = s
            if not k: first = v
            bars.append(sorted((i, VOICES.index(a), LOUD.index(ch)) for a, s in v.items() for i, ch in enumerate(s) if ch != "."))
        cur.append((c[0], steps, per, swing, crash, bars))
    return kinds


def main():
    k = parse(); want = [(a, [x.strip() for x in b.split(",")]) for a, b in re.findall(r"^(\w+): (.*)$", open(f"{H}/../ui/drums.txt").read(), re.M)]; assert [(a, [s[0] for s in b]) for a, b in k] == want, [(a, b) for (a, b), w in zip([(a, [s[0] for s in b]) for a, b in k], want) if (a, b) != w]
    at = 0; hits, tab = [], []
    for _, l in k:
        for n, steps, per, sw, crash, bars in l:
            at = []
            for b in bars:
                if b in [bars[i] for i in range(len(at))]: at.append(at[[bars[i] for i in range(len(at))].index(b)]); continue
                at.append((len(hits), len(b))); hits += b
            tab.append("{%d,%d,%d,%d,{%s},{%s}}" % (steps, per, sw, crash, ",".join(str(a) for a, _ in at), ",".join(str(n) for _, n in at)))
    os.makedirs(f"{H}/gen", exist_ok=True); open(f"{H}/gen/patterns.h", "w").write("/* SPDX-FileCopyrightText: 2026 David G MacDonald */\n/* SPDX-License-Identifier: GPL-3.0-or-later */\n/* made by pattern_gen.py */\n#define VOICES \"%s\"\nstatic const uint8_t HITS[][2] = {%s};\nstatic const style_t STYLES[] = {\n%s };\n" % (VOICES, ",".join("{%d,%d}" % (i, v | l << 5) for i, v, l in hits), ",\n".join(tab))); names = [s[0] for _, b in k for s in b]; first = [sum(len(b) for _, b in k[:i]) for i in range(len(k) + 1)]; open(f"{H}/gen/drum_names.h", "w").write("/* SPDX-FileCopyrightText: 2026 David G MacDonald */\n/* SPDX-License-Identifier: GPL-3.0-or-later */\n/* made by pattern_gen.py */\nstatic const char *const GENRE[] = {%s};\nstatic const uint8_t FIRST[] = {%s};\nstatic const char *const STYLE[] = {%s};\n" % (",".join(f'"{a}"' for a, _ in k), ",".join(map(str, first)), ",".join(f'"{n}"' for n in names))); print(len(tab), "styles", len(hits), "hits", 2 * len(hits) + 16 * len(tab), "bytes")


if __name__ == "__main__": main()
