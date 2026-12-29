#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""The contracts of every function that runs on the pedal.   docs/CONTRACTS.md says what one is.
  contracts.py check                 every function has one, none is left over, none is older than its function
  contracts.py missing [PART]        what still needs one
  contracts.py show FILE             the functions of a file without one, with their text, for writing them
  contracts.py add FILE              reads lines from the keyboard: name | needs | gives | touches | fails     puts them into the file's contracts, with the fingerprint of the function as it is now
  contracts.py again FILE name ...   the function changed, its contract was looked at and still holds (or was edited): take the new fingerprint
  contracts.py docs                  docs/contracts/*.md
  contracts.py compiled              builds our program and compares: no function in it without a contract; writes docs/contracts/data.md, every table and variable with its place and size
Kept in firmware/contracts/, one file for each source file. The updater (firmware/loader) has its contracts in the source; its own contracts.py sees to them."""
import collections, glob, hashlib, os, re, sys
H = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, H); import cfuncs          # noqa: E402
ROOT = os.path.normpath(os.path.join(H, "..")); WORDS = ("needs", "gives", "touches", "fails")
PARTS = {"engine": ("engine/*.c", "engine/*.h"), "ui": ("ui/*.c", "ui/*.h"), "effects": ("effects/*/*.c", "effects/*/*.h"), "circuits": ("circuits/gen/*.c",)}
OUT = {"engine/jumps.h"}          # a table
IRQ = {"irq_tick", "irq_dma", "irq_uart", "irq_lcd", "irq_gpt", "irq_usb", "irq_pit", "irq_none", "e_frame", "panel_scan", "clock_tick"}


def files(part=None): return [os.path.relpath(f, ROOT) for p, g in PARTS.items() if part in (None, p) for x in g for f in sorted(glob.glob(os.path.join(ROOT, x))) if os.path.relpath(f, ROOT) not in OUT]
def mark(text): return hashlib.sha256(" ".join(cfuncs.blank(text).split()).encode() + "".join(re.findall(r'"(?:\\.|[^"\\\n])*"', text)).encode()).hexdigest()[:8]


def funcs(f):
    s = open(os.path.join(ROOT, f), encoding="utf-8", errors="replace").read(); n = collections.Counter(); o = collections.OrderedDict()
    for name, a, b, e, head in cfuncs.functions(s): n[name] += 1; o[name if n[name] == 1 else f"{name}#{n[name]}"] = dict(text=s[a:e], head=head, line=s.count("\n", 0, a) + 1, mark=mark(s[a:e]))
    return o


def store(f): return os.path.join(H, f.replace("/", "__") + ".txt")
def load(f):
    o = collections.OrderedDict()
    if os.path.exists(store(f)):
        for l in open(store(f), encoding="utf-8"):
            if l.strip() and l[0] != "#": p = [x.strip() for x in l.rstrip("\n").split(" | ")]; assert len(p) == 6, (f, l); o[p[0]] = dict(mark=p[1], **dict(zip(WORDS, p[2:])))
    return o
def save(f, c):
    os.makedirs(os.path.dirname(store(f)), exist_ok=True); order = {n: i for i, n in enumerate(funcs(f))}
    open(store(f), "w", encoding="utf-8").write(f"# contracts of firmware/{f}: name | fingerprint | needs | gives | touches | fails      (contracts.py)\n" + "".join(" | ".join([n, x["mark"], *(x[w] for w in WORDS)]) + "\n" for n, x in sorted(c.items(), key=lambda t: order.get(t[0], 1e9))))


def problems(part=None):
    miss, old, over, thin = [], [], [], []
    for f in files(part):
        a, c = funcs(f), load(f); miss += [(f, n) for n in a if n not in c]; over += [(f, n) for n in c if n not in a]; old += [(f, n) for n in a if n in c and c[n]["mark"] != a[n]["mark"]]; thin += [(f, n) for n in c if any(not c[n][w] for w in WORDS)]
    return miss, old, over, thin


def compiled():
    """what the compiler really put into the program, against the contracts; and the program's data"""
    import subprocess; sys.path[:0] = [H, os.path.join(ROOT, "..")]; from build import program as U; real = subprocess.run; rows = []
    def spy(cmd, **k):
        r = real(cmd, **k)
        if cmd[0].endswith("nm"): rows.extend(l.split() for l in real([cmd[0][:-2] + "readelf", "-sW", cmd[1]], check=True, capture_output=True, text=True).stdout.splitlines())
        return r
    subprocess.run = spy
    try: U.compiled("0.0.0")
    finally: subprocess.run = real
    rows = [(int(r[1], 16), int(r[2], 0), r[3], r[7]) for r in rows if len(r) == 8 and r[3] in ("FUNC", "OBJECT")]; bare = lambda n: re.sub(r"(\.(constprop|isra|part|cold|lto_priv)(\.\d+)?)+$", "", n)
    have = {n.split("#")[0] for f in files() for n in load(f)}; code = [r for r in rows if r[2] == "FUNC" and not r[3].endswith("_veneer")]; miss = sorted({bare(r[3]) for r in code} - have); lib = [n for n in miss if n.startswith("__")]; ours = [n for n in miss if n not in lib]
    print(f"{len(code)} functions in the program, {len(ours)} without a contract{': ' + ', '.join(ours) if ours else ''}; the compiler's own helpers: {', '.join(lib) or 'none'}")
    top, inside, puts, uses = {}, {}, collections.defaultdict(list), collections.defaultdict(list); tidy = lambda t: " ".join(t.split())
    for f in sorted({os.path.relpath(f, ROOT) for x in ("engine/*.[ch]", "ui/*.[ch]", "ui/*/*.[ch]", "engine/*/*.[ch]") for f in glob.glob(os.path.join(ROOT, x))} - {"engine/sim.c", "engine/fuzz.c"}):
        t = open(os.path.join(ROOT, f), encoding="utf-8", errors="replace").read(); q = t
        for name, a_, b_, e, head in cfuncs.functions(t):
            q = q[:a_] + re.sub(r"[^\n]", " ", q[a_:e]) + q[e:]
            body = cfuncs.blank(t[b_:e]); w_ = set(re.findall(r"(?:\+\+|--|&)\s*([A-Za-z_]\w*)|", body)) | set(re.findall(r"\b([A-Za-z_]\w*)(?:\[(?:[^\[\]]|\[[^\]]*\])*\]|\.\w+)*\s*(?:[-+*/%&|^]|<<|>>)?=(?!=)", body)) | set(re.findall(r"\b([A-Za-z_]\w*)(?:\[(?:[^\[\]]|\[[^\]]*\])*\]|\.\w+)*\s*(?:\+\+|--)", body)); [(puts if n in w_ else uses)[f, n].append(name) for n in set(re.findall(r"\b[A-Za-z_]\w*\b", body))]
            for m in re.finditer(r"\bstatic\b([^;]*);", t[b_:e]):
                for n in re.findall(r"\b([A-Za-z_]\w*)\b", re.sub(r"=\s*\{.*", "", m[1], flags=re.S)): inside.setdefault(n, []).append((f, t.count("\n", 0, b_ + m.start()) + 1, name))
        for m in re.finditer(r"^(?!\s|#|typedef|enum|return|/|\})(.*)$", q, re.M):
            line = m[1]
            if re.match(r"(AT|OWN|LOOP|PIECE)\(", line): continue
            code_ = re.sub(r"/\*.*?\*/", "", line); note = " ".join(tidy(x).strip("= ") for x in re.findall(r"/\*(.*?)\*/", line)); above = re.search(r"(?:^|\n)/\*([^\n]*)\*/[ \t]*\n$", q[:m.start()])
            plain = code_
            while (z := re.sub(r"\{[^{}]*\}", "", plain)) != plain: plain = z
            for n in re.findall(r"\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\]\s*)*(?=[=;,{]|__attribute__|$)", re.sub(r"=[^,;]*", "=", plain)): top.setdefault(n, (f, q.count("\n", 0, m.start()) + 1, tidy(re.split(r"=|\{", code_)[0])[:110], note or (above and tidy(above[1])) or ""))
        for m in re.finditer(r"^\}\s*([A-Za-z_]\w*)[^\n]*", q, re.M): top.setdefault(m[1], (f, q.count("\n", 0, m.start()) + 1, "a structure, its fields described there", ""))
    kind = lambda a: ("Program (from the flash, tables; never written)", 0) if a < U.WORK and a >= 0x80000000 else ("In the chip's code memory", 1) if a < 0x80000000 else ("Work memory (cleared at the start)", 2); obj = [(a, z, n) for a, z, t, n in rows if t == "OBJECT"]; found = 0
    def who(d, f, n): q = sorted({x for (g, m), l in d.items() if m == n and (g == f or g.split("/")[0] in (f.split("/")[0], "ui")) for x in l}); return ", ".join(q[:8]) + (f" and {len(q) - 8} more" if len(q) > 8 else "")
    L = ["# Contracts: data", "", "Every table and every variable of our program (engine and screens) as the compiler placed them; written by `firmware/contracts/contracts.py compiled`. The addresses are those of a build of the sources as they stand and move with every build. The rule for all of them: a table is never written; a variable is written only by the functions whose contract names it under *touches*; what the audio interrupt shares with the main loop is a single word, or is changed with interrupts off. *Written by* and *read by* are found by name in the text of the functions (`firmware/contracts/cfuncs.py`): a local variable of the same name can put a function there that never touches the piece, none is left out.", ""]
    for k in sorted({kind(o[0]) for o in obj}, key=lambda x: x[1]):
        q = sorted(o for o in obj if kind(o[0]) == k); L += [f"## {k[0]}", "", f"{len(q)} pieces, {sum(o[1] for o in q):,} bytes", "", "| Name | Address | Bytes | Where | Declared as | What | Written by | Read by |", "|---|---|---|---|---|---|---|---|"]
        for a, z, n in q:
            m = re.sub(r"\.\d+$", "", n); w = None if m != n else top.get(m); i = inside.get(m) if m != n else None; found += bool(w or i); L.append(f"| {n} | {a:08x} | {z:,} | " + (f"{w[0]}:{w[1]} | `{w[2]}` | {w[3]} | {who(puts, w[0], m)} | {who(uses, w[0], m)}" if w else (" or ".join(f"{x[0]}:{x[1]}" for x in i[:3]) + " | static in " + " or ".join(dict.fromkeys(x[2] + "()" for x in i[:3])) + " | see its contract | | ") if i else "inside a function | a constant of its own | | | ").replace("\n", " ").replace("||", "or") + " |")
        L.append("")
    open(os.path.join(ROOT, "..", "docs", "contracts", "data.md"), "w", encoding="utf-8").write("\n".join(L)); print(f"docs/contracts/data.md: {len(obj)} pieces, {found} found in the sources"); return bool(ours)


def docs():
    d = os.path.join(ROOT, "..", "docs", "contracts"); os.makedirs(d, exist_ok=True); every = {f: funcs(f) for f in files()}; home = collections.defaultdict(list); [home[n.split("#")[0]].append(f) for f in every for n in every[f]]
    call = re.compile(r"\b([A-Za-z_]\w*)\s*\("); uses = {(f, n): sorted({c for c in call.findall(cfuncs.blank(x["text"][x["text"].find("{"):])) if c in home and c != n}) for f in every for n, x in every[f].items()}; near = lambda f, c: f in home[c] or len(home[c]) == 1 or f.split("/")[0] in {h.split("/")[0] for h in home[c]}
    by = collections.defaultdict(set); [by[c].add(n) for (f, n), l in uses.items() for c in l if near(f, c)]; idx = ["# Contracts of every function that runs on the pedal", "", "Written by `firmware/contracts/contracts.py docs`; the contracts themselves are in `firmware/contracts/` (and, for the updater, in its source: [`bootloader-contracts.md`](../bootloader-contracts.md)). What a contract is and how it is kept: [`CONTRACTS.md`](../CONTRACTS.md).", "", "| Part | Files | Functions |", "|---|---|---|"]
    for p in PARTS:
        L = [f"# Contracts: {p}", "", "**needs**: the caller's duty. **gives**: what holds afterwards, and the value. **touches**: all it changes. **fails**: what it does when something goes wrong. The lines below them come from the source by themselves.", ""]; fs = [f for f in files(p) if every[f]]; k = 0
        for f in fs:
            c = load(f); L += [f"## {f}", ""]
            for n, x in every[f].items():
                q = c.get(n); k += 1; L += [f"### {n}", "", f"`{x['head']}`  (line {x['line']})", ""] + ([f"- **{w}**: {q[w]}" for w in WORDS] if q else ["- *no contract yet*"])
                u = [c_ for c_ in uses[f, n] if near(f, c_)]; b = sorted(by[n.split('#')[0]]) if p != "circuits" and p != "effects" else []; L += ["- calls: " + (", ".join(u) or "nothing of ours")] + (["- called by: " + (", ".join(b[:14]) + (f" and {len(b) - 14} more" if len(b) > 14 else ""))] if b else []) + (["- runs in an interrupt"] if n in IRQ else []) + [""]
        open(os.path.join(d, p + ".md"), "w", encoding="utf-8").write("\n".join(L)); idx.append(f"| [{p}]({p}.md) | {len(fs)} | {k} |")
    idx += ["", "Data: [`data.md`](data.md), every table and variable of the program with its place."]
    open(os.path.join(d, "README.md"), "w", encoding="utf-8").write("\n".join(idx) + "\n")


def main():
    a = sys.argv[1:] or ["check"]
    if a[0] == "check":
        m, o, v, t = problems(); [print(f"  no contract: {f} {n}") for f, n in m[:40]]; [print(f"  older than its function: {f} {n}") for f, n in o]; [print(f"  its function is gone: {f} {n}") for f, n in v]; [print(f"  thin: {f} {n}") for f, n in t]; n = sum(len(funcs(f)) for f in files()); print(f"{n} functions, {len(m)} without a contract, {len(o)} contracts out of date, {len(v)} left over"); return not (m or o or v or t)
    if a[0] == "missing":
        c = collections.Counter(f for f, _ in problems(a[1] if len(a) > 1 else None)[0]); [print(k, f) for f, k in c.items()]; print(sum(c.values())); return True
    if a[0] == "show": c = load(a[1]); [print(f"\n@{n}  {x['text']}") for n, x in funcs(a[1]).items() if n not in c]; return True
    if a[0] in ("add", "again"):
        f = a[1]; x = funcs(f); c = load(f); bad = 0
        for l in sys.stdin if a[0] == "add" else [n + " | " + " | ".join(c[n][w] for w in WORDS) for n in a[2:]]:
            if not l.strip(): continue
            p = [q.strip() for q in l.rstrip("\n").split(" | ")]
            if len(p) != 5 or p[0] not in x or any(not q for q in p[1:]): print("NOT TAKEN:", l[:120]); bad += 1; continue
            c[p[0]] = dict(mark=x[p[0]]["mark"], **dict(zip(WORDS, p[1:])))
        save(f, c); print(f"{f}: {len(c)} of {len(x)}, left: {[n for n in x if n not in c][:30]}"); return not bad
    if a[0] == "docs": docs(); return True
    if a[0] == "compiled": return not compiled()


if __name__ == "__main__": sys.exit(not main())
