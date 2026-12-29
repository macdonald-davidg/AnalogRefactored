#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Draws the circuit an effect calculates, from its own netlist (specs/NAME.py): our drawing of our model.

  schematic.py NAME... | all        writes docs/schematics/NAME.svg, and with `all` the index docs/schematics/README.md
What is drawn is the reference circuit: every part, without the module's stand-ins. Halves of a pot are joined again, contacts of a switch say when they are closed, a value that hangs on several parts has a star and stands under the drawing.
Layout: elkjs (EPL-2.0): npm install elkjs in the folder ELKJS (default: this one). Node: the variable NODE or the PATH."""
import glob, json, os, re, subprocess, sys
H = os.path.dirname(os.path.abspath(__file__)); R = os.path.join(H, "..", ".."); P = H; sys.path[:0] = [P, os.path.join(P, "specs")]
OUT = os.environ.get("SCH_OUT") or os.path.join(R, "docs", "schematics"); NODE = os.environ.get("NODE", "node")
DN = dict(SI="1N914", GE="Ge", LED="LED", SCH="Schottky", NONE="none", BAT41="BAT41", N4007="1N4007", GLED="green LED", BODY="MOSFET body", GEL="Ge, leaky", GRN="green LED", GRID="grid", ZP33="2 x 3.3 V zener")


def num(x):
    for s, u in ((1, ""),): pass
    return f"{x:.4g}"


def ohm(k):
    r = k * 1000
    for f, u in ((1e6, "M"), (1e3, "k"), (1, "Ω")):
        if r >= f * .9995: return num(r / f) + u
    return num(r) + "Ω"


def farad(u):
    for f, n in ((1, "µ"), (1e-3, "n"), (1e-6, "p")):
        if u >= f * .9995: return num(u / f) + n
    return num(u * 1e6) + "p"


def henry(l): return num(l) + " H" if l >= 1 else num(l * 1000) + " mH"


class Draw:
    def __init__(self, sp):
        self.sp = sp; self.kv = [x["d"] for x in sp.knobs]; self.e = sp.env(self.kv); self.kn = {x["key"]: x for x in sp.knobs}; self.notes = []; self.seen = {}

    def keys(self, x): return [k for k in re.findall(r"[A-Za-z_]\w*", x) if k in self.kn]

    def expand(self, x):
        for _ in range(4):
            for n, y in self.sp.let: x = re.sub(rf"\b{n}\b", lambda m: y if re.fullmatch(r"\w+", y) else f"({y})", x)
        return x

    def val(self, x, unit): return unit(abs(self.sp.ev(x, self.e))) if self.sp.ev(x, self.e) else "0"

    def readable(self, x):
        x = re.sub(r"\b(lin|alog|rlog)\((100-)?(\w+)\)", lambda m: ("" if m[1] == "lin" else "log " if m[1] == "alog" else "reverse log ") + (("100 − " if m[2] else "") + self.kn[m[3]]["name"] if m[3] in self.kn else m[0]), x)
        x = re.sub(r"[A-Za-z_]\w*", lambda m: self.kn[m[0]]["name"] if m[0] in self.kn else m[0], x); return x.replace("*", " · ").replace("ifgt", "if>").replace("par(", "parallel(")

    def label(self, x, unit):
        """-> name, value"""
        if re.fullmatch(r"[A-Za-z_]\w*", x) and x in self.sp.col: return x, self.val(x, unit)
        try: return "", unit(float(x))
        except ValueError: pass
        y = self.expand(x); k = sorted(set(self.keys(y)))
        if len(k) == 1 and self.kn[k[0]]["kind"] == "switch":       # a part chosen by a switch: what it is in each position
            q = self.kn[k[0]]; z = []
            for v in range(int(q["lo"]), int(q["hi"]) + 1): kv = list(self.kv); kv[self.sp.keys.index(k[0])] = v; g = self.sp.ev(x, self.sp.env(kv)); z.append(f"{v}: " + ("open" if unit is ohm and g >= 5e4 else "a wire" if unit is ohm and g <= .01 else "none" if g == 0 else unit(abs(g))))
            y = f"{q['name']} " + ", ".join(z)
            if y not in self.seen: self.seen[y] = f"*{len(self.seen) + 1}"; self.notes.append(f"{self.seen[y]}  {y}")
            g = self.sp.ev(x, self.e); return self.seen[y], "open" if unit is ohm and g >= 5e4 else self.val(x, unit)
        if y not in self.seen: self.seen[y] = f"*{len(self.seen) + 1}"; self.notes.append(f"{self.seen[y]}  {self.readable(y)}   ({self.val(x, unit)} with the knobs at their start)")
        return self.seen[y], self.val(x, unit)

    def contact(self, x):
        """a switch written as a very small or very large resistor -> when it is closed, or None"""
        k = sorted(set(self.keys(self.expand(x))))
        if len(k) != 1 or self.kn[k[0]]["kind"] not in ("switch", "version") : return None
        q = self.kn[k[0]]; s = {}
        for v in range(int(q["lo"]), int(q["hi"]) + 1):
            kv = list(self.kv); kv[self.sp.keys.index(k[0])] = v; s[v] = self.sp.ev(x, self.sp.env(kv))
        if not all(z <= .05 or z >= 5e4 for z in s.values()) or len({z <= .05 for z in s.values()}) < 2: return None
        return f"{q['name']} {', '.join(str(v) for v, z in s.items() if z <= .05)}"

    def pots(self, net):
        """pairs of resistors that are the two parts of one pot"""
        rx = r"^(\w+)\*(?:\(1-(lin|alog|rlog)\((\w+)\)\)|(lin|alog|rlog)\((100-)?(\w+)\))(?:\+(.+))?$"; q = {}; used = {}; o = []
        for i, (tag, t, *a) in enumerate(net):
            m = t == "R" and re.match(rx, a[2])
            if m and m[1] in self.sp.col and (m[3] or m[6]) in self.kn: q.setdefault((m[1], m[3] or m[6]), []).append((i, a[0], a[1], bool(m[2]) or bool(m[5]), m[7], m[2] or m[4]))
        for (p, k), l in q.items():
            while len(l) >= 2:
                x = l.pop(0); y = next((z for z in l if z[3] != x[3] and set(z[1:3]) & set(x[1:3])), None)
                if not y: continue
                l.remove(y); top, low = (x, y) if x[3] else (y, x); w = next(iter({*x[1:3]} & {*y[1:3]} - {"0"}), None)
                if not w: continue
                far = lambda z: z[1] if z[2] == w else z[2]; ends = []
                for z in (top, low):
                    n = far(z)
                    if z[4] and not re.fullmatch(r"0?\.0\d*", z[4]): m2 = f"_{p}{len(o)}{len(ends)}"; used[z[0]] = ("R", m2, n, z[4]); n = m2
                    else: used[z[0]] = None
                    ends.append(n)
                o.append(("POT", ends[0], w, ends[1], f"{p} {self.val(p, ohm)} {dict(lin='lin', alog='log', rlog='rev log')[x[5]]}", self.kn[k]["name"]))
        return used, o

    def stage(self, st, first, lastone, no=0):
        net = [x for x in st["net"] if x[0] != "~"]; used, extra = self.pots(net); rail = {"VA", *self.sp.rails}; one = {}; parts = []
        find = lambda n: find(one[n]) if n in one else n
        todo = []
        for i, (tag, t, *a) in enumerate(net):
            if i in used:
                if used[i] is None: continue
                t, *a = used[i]
            todo.append((t, a))
        for t, a in todo:                                       # a wire written as a tiny resistor
            if t == "R" and re.fullmatch(r"0?\.0*\d*|0", a[2]) and float(a[2]) <= .003:
                x, y = find(a[0]), find(a[1])
                if x != y: one[y if x in ("0", "IN") or x in rail else x] = x if x in ("0", "IN") or x in rail else y
        for t, a in todo:
            n2 = dict(R=2, C=2, L=2, D=2, DP=2, DI=2, DPI=2, GV=2, DLY=2).get(t, 3); nd = [find(x) for x in a[:n2]]; a = a[n2:]
            if n2 == 2 and nd[0] == nd[1]: continue
            if t == "R":
                c = self.contact(a[0])
                if c: parts.append(("SW", nd, c, "")); continue
                k = self.keys(self.expand(a[0])); nm, v = self.label(a[0], ohm); parts.append(("RV" if k and self.kn[k[0]]["kind"] == "face" else "R", nd, nm, v))
            elif t == "C":
                nm, v = self.label(a[0], farad)
                if v != "0": parts.append(("C", nd, nm, v))
            elif t == "L": parts.append(("L", nd, *self.label(a[0], henry)))
            elif t in ("D", "DI", "DP", "DPI"):
                x = a[0].split("/")[0]; nm = ""
                if x[0] == "$":
                    nm = x[1:]; g = self.sp.ev(nm, self.e); nm = next((q["name"] for q in self.sp.knobs if q.get("part") == nm), "D"); x = self.sp.dl[int(g) - 1]
                parts.append(("DP" if t[:2] == "DP" else "D", nd, nm, "+".join((q.split("*")[0] + "×" if "*" in q else "") + DN[q.split("*")[-1]] for q in x.split("+"))))
            elif t in ("Q", "QA"):
                pnp = a[0] in ("P", "GP", "GPO"); ge = a[0][0] == "G"; h = self.sp.ev(a[1], self.e); parts.append(("PNP" if pnp else "NPN", [nd[1], nd[0], nd[2]], ("Ge " if ge else "") + ("PNP" if pnp else "NPN"), f"hFE {h:.0f}"))
            elif t in ("JN", "JS", "JP"): parts.append(("PJF" if t == "JP" else "NJF", [nd[1], nd[0], nd[2]], "FET", f"{self.sp.ev(a[0], self.e):.2g} mA/V², {self.sp.ev(a[1], self.e):.2g} V"))
            elif t in ("OA", "OS"): parts.append(("OP", nd, "", ""))
            elif t == "OTA": parts.append(("OP", nd, "OTA", ""))
            else: parts.append(("BOX", nd, t, ""))
        for t, *a in extra:
            nd = [find(x) for x in a[:3]]; parts.append(("POT", nd, a[4], a[3]))
        return dict(what=st.get("what", "the whole circuit"), parts=parts, out=find(st["out"]), rails=sorted(rail), src="input" if first else f"from {no}", dst="output" if lastone else f"to {no + 2}")

    def sheet(self, key):
        sp = self.sp; doc = [l.strip() for l in (sp.m.__doc__ or "").strip().splitlines()]; w = sp.whole; vers = list(sp.vers)
        o = dict(key=key, title=sp.name, sub=doc[0] if doc else "", stages=[self.stage(st, i == 0, i == len(w) - 1, i) for i, st in enumerate(w)])
        n = []
        if len(vers) > 1:
            n.append(f"Drawn: {vers[0]}. The other versions differ in:"); g = getattr(sp.m, "VERSIONS")
            for v in vers[1:]: n.append(f"   {v}: " + ", ".join(f"{a} {b}" for a, b in zip(g[v].split()[::2], g[v].split()[1::2])))
        n += self.notes; r = [f"{a} = {self.readable(b)}" for a, b in getattr(sp.m, "RAILS", {}).items()]
        n.append(f"VA: the supply behind its diode, {self.e['va']:.3g} V. " + ("; ".join(r) + " V." if r else "VB: half of it.")); o["notes"] = n; o["file"] = f"circuits/specs/{key}.py"
        d = " ".join(doc); i = d.find("Source"); o["src"] = re.split(r"(?<=\d)\. (?=[A-Z])|(?<=\))\. (?=[A-Z])", d[i:])[0].rstrip(".") + "." if i >= 0 else ""; return o


def main():
    import kit
    a = sys.argv[1:]; every = a == ["all"]; a = [os.path.basename(f)[:-3] for f in sorted(glob.glob(os.path.join(P, "specs", "*.py")))] if every else a; os.makedirs(OUT, exist_ok=True); s = [Draw(kit.Spec(k)).sheet(k) for k in a]
    r = subprocess.run([NODE, os.path.join(H, "draw.mjs"), OUT], input=json.dumps(s), text=True, capture_output=True); print(r.stdout[-3000:], r.stderr[-3000:]); r.check_returncode()
    if every:
        with open(os.path.join(OUT, "README.md"), "w") as f:
            f.write("# Our schematics\n\nThe circuits our effects calculate, drawn by `firmware/circuits/schematic.py` from the netlists in `firmware/circuits/specs/`. Written by the tool: change the netlist, not the drawing. Values are those of the first version of each effect; the rest stands under the drawing. They show our model with its simplifications, not anybody's drawing of a product.\n\nWithout a drawing: effects that are programs or follow what something does and not a circuit, effects whose C code was written by hand (`firmware/effects/`), amplifiers and cabinets.\n\n| Effect | Drawing |\n|---|---|\n")
            for q in s: f.write(f"| {q['title']} | [{q['key']}.svg]({q['key']}.svg) |\n")


if __name__ == "__main__": main()
