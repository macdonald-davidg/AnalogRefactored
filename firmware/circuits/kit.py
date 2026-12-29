#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""The circuit kit: one short description (specs/<name>.py: parts, versions, knobs, netlist) becomes a C file for the pedal, and is compared with a slower, exact simulation of the same circuit.

  kit.py gen NAME        writes gen/NAME.c (python -m build circuits: all of them)
  kit.py quick NAME      builds it for this PC: voltages at rest, model against reference, level, how often the solver has to repeat

Netlist, one part per line, nodes first (0 ground; IN the stage's input; rails VA, VB...); formulas use part names, knob keys and LET names:
  R|C|L a b formula       OA + - out  ideal op-amp       OS + - out [mid swing]  op-amp that stops at its rails
  D a k DIODE   DP a b DIODE  antiparallel pair       Q c b e N|P|GN|GP hfe [leak mA]   QA the same, never saturating
  Q c b e GNO|GPO ...  as GN, GP, for one whose collector is mostly far from the base: its collector junction is only solved for while it conducts (NVO likewise)
  Q c b e NV hfe leak ge   germanium where the formula ge is above 0.5, else silicon: a circuit whose versions differ in it
  JN|JP d g s beta vto    JFET / MOSFET with both regions       JS d g s beta vto  N-JFET always in saturation
  DPI a b DIODE   as DP, for a pair that mostly carries nothing: only solved for while it does
  DIODE: names of DT joined with + for strings (2*SI, GE+SI), or $key for a diode knob
  "~" before a line: only in the module (a stand-in for what the next stage takes); "!": only in the reference (the true part)
The reference joins the stages' true parts to one circuit; each stage's IN is the node the stage before gives out.
"""
import argparse, ast, ctypes, importlib, importlib.util, json, math, os, re, subprocess, sys, tempfile
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
FS, VT = 44100, 0.02585
OFFF, INT, ONE, TWO = 43, 20, 138, 71
TUNE = os.path.join(HERE, "gen", "tune.json")
SLOTS = dict(PRE=0, WAH=1, DST=2, AMP=3, NR=4, CAB=5, EQ=6, MOD=7, DLY=8, RVB=9)
# saturation current mA, emission coefficient. SI, GE, LED, SCH: as in the earlier drives (own choices for typical parts). The others are set
# from typical data sheet points: BAT41 0.40 V at 1 mA, 1N4007 0.58 V, green LED 0.35 V above red. BODY: the
# GRID: the grid of a 12AX7 against its cathode, 3 uA at 0 V and 0.35 mA at 1 V (our choice)
# body diode of a 2N7000, 0.62 V at 1 mA; in the "MOSFET clippers" it is what conducts, because the diode in series blocks the channel's direction
DT = dict(GRID=(3e-3, 8.0), SI=(2.52e-6, 1.752), GE=(2e-4, 1.3), LED=(1.2e-15, 2.0), SCH=(1e-3, 1.05), NONE=(1e-30, 50.0), BAT41=(4e-7, 1.05), N4007=(7e-6, 1.8), GLED=(1.4e-18, 2.0),
          BODY=(1.2e-10, 1.05), GEL=(1.5e-3, 1.5), GRN=(1.6e-17, 2.0),
          ZP33=(1.44e-4, 14.8))      # two 3.3 V zener diodes back to back (BZB984-C3V3): data sheet: 3.3 V at 5 mA, 85 ohms there, 350 at 1 mA, 5 uA at 1 V; with the other one forwards 4.0 V at 5 mA, 3.4 at 1, 2.5 at .1
DLIST = ["SI", "GE", "LED", "SCH", "NONE", "2*SI", "BODY+GE"]               # what a Diodes knob selects, from 1
BJTS = dict(N=(1, 2.0e-11, 5.0), P=(-1, 2.0e-11, 5.0), GN=(1, 5.5e-3, None), GP=(-1, 5.5e-3, None), NV=(1, None, None), GNO=(1, 5.5e-3, None), GPO=(-1, 5.5e-3, None), NVO=(1, None, None))     # sign, Is mA, reverse gain: as in fuzzref.py
LEAKY = lambda t: t[-1] != "O" and (BJTS[t][1] or 1) > 1e-6


def diode(s):
    """One exponential for a string of diodes: exact where the current is well above every Is."""
    n = l = 0.0
    for t in s.split("+"):
        k, _, d = t.rpartition("*"); i, m = DT[d]; k = float(k or 1); n += k * m; l += k * m * math.log(i)
    return math.exp(l / n), n


def value(name, s):
    """'4k7', '100n', '2u2', '470R', '1M' -> kOhm (R*, P*), uF (C*), else the plain number"""
    m = re.fullmatch(r"([\d.]*)([RkMpnu]|)(\d*)", s)
    if not m: return float(s)
    x = float(m[1] + ("." + m[3] if m[3] and m[2] else m[3] if m[3] else "") or 0)
    return x * {"": 1, "R": 1e-3, "k": 1, "M": 1e3, "p": 1e-6, "n": 1e-3, "u": 1}[m[2]]


def P(text):
    t = text.split(); return {a: value(a, b) for a, b in zip(t[::2], t[1::2])}


# ------------------------------------------------------------------------------------------------ knobs
def F(name, key, d=50, lo=0): return dict(name=name, key=key, lo=0, hi=100, step=1, d=d, fmt=INT, kind="face", test=(lo, 100))
def SW(name, key, n, d=0): return dict(name=name, key=key, lo=0, hi=n, step=1, d=d, fmt=INT, kind="switch", test=tuple(i for i in range(n + 1) if i != d))
def PK(name, parts, scale, lo, hi, step=1, test=None):
    """a part knob: 0 leaves the part(s) as the version has them"""
    return dict(name=name, key="k_" + parts.split()[0], parts=parts.split(), scale=scale, plo=lo, lo=0, hi=hi, step=step, d=0, fmt=ONE if step < 1 else OFFF, kind="part",
                test=test or (max(lo, step, hi * .03), hi))
def DK(name, part): return dict(name=name, key="k_" + part, part=part, lo=0, hi=len(DLIST), step=1, d=0, fmt=OFFF, kind="diode", test=(1, 2, 3, 5))
def SUP(lo=5, hi=18): return dict(name="Supply V", key="supply", plo=lo, lo=0, hi=hi, step=1, d=0, fmt=OFFF, kind="supply", test=(lo + 1, hi))


FUN = dict(lin=lambda k: min(max(k, 0), 100) / 100, alog=lambda k: (2 ** (min(max(k, 0), 100) * .0633985000288463) - 1) / 80, min=min, max=max,
           ifgt=lambda a, b, x, y: x if a > b else y, par=lambda a, b: a * b / (a + b) if a > 0 and b > 0 else max(a, b), sqrt=lambda x: math.sqrt(max(x, 0)), abs=abs)
FUN["pw153"] = lambda x: x ** 1.53
FUN["powb"] = lambda b, x: b ** x
FUN["powm"] = lambda x: x ** -0.8
FUN["rlog"] = lambda k: 1 - FUN["alog"](100 - k)
CF = dict(lin="k_lin", alog="k_alog", rlog="k_rlog", min="k_min", max="k_max", ifgt="k_ifgt", par="k_par", sqrt="fsqrt", abs="__builtin_fabsf", pw153="k_pw153", powm="k_powm", powb="k_powb")
PW = 0.002


def cfl(x): s = repr(float("%.9g" % x)); return s + "f"


HB_N, HB_TBW = 4, 0.040         # base rate <-> 2x: all-pass sections per path; transition width / oversampled rate


HB_N2, HB_TBW2 = 2, 0.140       # 2x <-> 4x: only 0..22 kHz must stay clean, so it can be short


def halfband(nc, tbw):
    k = math.tan((1 - tbw * 2) * math.pi / 4) ** 2
    kk = math.sqrt(math.sqrt(1 - k * k)); e = 0.5 * (1 - kk) / (1 + kk); e4 = e ** 4
    q = e * (1 + e4 * (2 + e4 * (15 + 150 * e4)))
    order = nc * 2 + 1
    out = []
    for c in range(1, nc + 1):
        num = sum((-1) ** i * q ** (i * (i + 1)) * math.sin((2 * i + 1) * c * math.pi / order) for i in range(8)) * q ** 0.25
        den = 0.5 + sum((-1) ** i * q ** (i * i) * math.cos(2 * i * c * math.pi / order) for i in range(1, 8))
        ww = (num / den) ** 2
        x = math.sqrt((1 - ww * k) * (1 - ww / k)) / (1 + ww)
        out.append((1 - x) / (1 + x))
    return out


class Spec:
    def __init__(self, key):
        sys.path.insert(0, os.path.join(HERE, "specs")); m = importlib.import_module(key)
        if not hasattr(m, "PARTS"): q = importlib.util.spec_from_file_location("spec_" + key, os.path.join(HERE, "specs", key + ".py")); m = importlib.util.module_from_spec(q); q.loader.exec_module(m)          # factory.py is also the list of factory patches
        self.m = m; self.key = key
        g = lambda n, d=None: getattr(m, n, d)
        self.name, self.slot, self.mid = g("NAME"), g("SLOT", "DST"), 0x01000000 + g("ID"); self.os = g("OS", 1); self.out = g("OUT", 1.0); self.ing, self.outg = g("INGAIN"), g("OUTGAIN");      # INGAIN, OUTGAIN: formulas, factors before and after the circuit
        self.drop = g("VDROP", .25)
        base = P(g("PARTS")); self.vers = {n: {**base, **P(t)} for n, t in g("VERSIONS", {"Standard": ""}).items()}; self.col = list(base)
        for n, v in self.vers.items(): assert set(v) == set(base), (n, set(v) ^ set(base))
        k = list(g("KNOBS")); f = next((i for i, x in enumerate(k) if x["kind"] not in ("face",)), len(k))
        if len(self.vers) > 1: k.insert(f, dict(SW("Version", "version", len(self.vers) - 1), kind="version"))
        self.knobs = k; self.keys = [x["key"] for x in k]; assert len(k) <= 15 and len(set(self.keys)) == len(k), len(k)
        for x in k: assert len(x["name"]) <= 10, x["name"]
        self.let = [tuple(s.strip() for s in l.split("=", 1)) for l in g("LET", "").strip().splitlines() if l.strip()]
        self.rails = {"VB": "va/2", **g("RAILS", {})}

        def parse(st):
            net = []
            for l in st["net"].strip().splitlines():
                l = l.split("#")[0].strip()
                if not l: continue
                tag = l[0] if l[0] in "~!" else ""; net.append((tag, *l.lstrip("~!").split()))
            return dict(st, net=net)
        self.stages = [dict(parse(st), at=i) for i, st in enumerate(g("STAGES"))]
        # REFNET: a pedal with its own RUN code (a control circuit, an LFO) gives the whole circuit for the reference separately
        self.whole = [parse(dict(net=g("REFNET"), out=g("REFOUT", "out")))] if g("REFNET") else self.stages
        self.dl = DLIST + g("DX", []); self.dpar = sorted({a[1:].split("/")[0] for st in self.stages + self.whole for l in st["net"] for a in l[2:] if a[0] == "$"})     # diode choices: the knob's, then the spec's own
        self.params = [(x["name"].encode(), x["lo"], x["hi"], x["step"], x["d"], x["fmt"]) for x in k]
        self.spec = dict(mid=self.mid, name=self.name.encode(), cat=self.slot.encode(), params=self.params)

    # ---- the rules of the knobs, in float64: the C file has the same ones
    def env(self, kv):
        kn = dict(zip(self.keys, kv)); ver = int(kn.get("version", 0)); r = dict(self.vers[list(self.vers)[ver]]); v = 9.0; e = {}
        for x in self.knobs:
            q = kn[x["key"]]
            if x["kind"] == "part" and q > 0:
                for n in x["parts"]: r[n] = min(max(q, x["plo"]), x["hi"]) * x["scale"]
            if x["kind"] == "supply" and q > 0: v = min(max(q, x["plo"]), x["hi"])
        for d in self.dpar:
            if d in r: e["$" + d] = diode(self.dl[int(kn.get("k_" + d, 0) or r[d]) - 1])
        e.update(FUN); e.update(r); e.update(kn); e.update(ver=ver, va=v - self.drop, PW=PW)
        for n, x in self.rails.items(): e[n] = self.ev(x, e)
        e["VA"] = e["va"]
        for n, x in self.let: e[n] = self.ev(x, e)
        for d in self.dpar:
            if d not in r: e["$" + d] = diode(self.dl[int(e[d]) - 1])         # chosen by a LET formula
        return e

    @staticmethod
    def ev(x, e): return float(eval(x, {"__builtins__": {}}, e))

    def isknob(self, x):
        """does the formula hang on a knob directly (a pot: it never disappears) or only on parts (0: no such part)?"""
        if not hasattr(self, "dyn"):
            self.dyn = set(self.keys)
            for n, y in self.let:
                if self.isknob(y): self.dyn.add(n)
        return bool({n.id for n in ast.walk(ast.parse(x)) if isinstance(n, ast.Name)} & self.dyn)

    def resistance(self, x, e): v = self.ev(x, e); return max(v, PW) if self.isknob(x) else v

    def dio(self, t, e):
        t, _, d = t.partition("/"); i, n = e[t] if t[0] == "$" else diode(t); return (max(i / self.ev(d, e), 1e-30) if d else i), n

    def bjt(self, a, e):
        s, i, br = BJTS[a[0] if a[0][:2] != "NV" else "GN" if self.ev(a[3], e) > .5 else "N"]; h = self.ev(a[1], e); lk = self.ev(a[2], e) if len(a) > 2 else 0
        return s, i, h, br if br else (h + 1) * i / max(lk - i, .05 * i)

    def flat(self, e, upto=None):
        """The whole circuit for refsim.c -> elements, node names"""
        T = dict(DI=5, DPI=6, GV=0, R=0, C=1, L=2, OA=3, OS=4, D=5, DP=6, Q=7, QA=7, JN=8, JP=8, JS=8, OTA=9, DLY=10); names, out, rl = [], [], ["VA"] + [n for n in self.rails]
        def nd(a, i):
            if a == "0": return -1
            if a in rl: return -3 - rl.index(a)
            while a == "IN":
                if i == 0: return -2
                i -= 1; a = self.whole[i]["out"]
            q = f"{i}.{a}"
            if q not in names: names.append(q)
            return names.index(q)
        for i, st in enumerate(self.whole[:upto]):
            for tag, k, *a in st["net"]:
                if tag == "~": continue
                nn = dict(R=2, C=2, L=2, D=2, DP=2, DLY=2, GV=2, DI=2, DPI=2).get(k, 3); no = [nd(z, i) for z in a[:nn]] + [-1] * (3 - nn); a = a[nn:]; p = []
                if k == "DLY": no = [no[0], -1, no[1]]; p = [self.ev(a[0], e)]
                if k == "GV": p = [1 / self.ev(a[0], e)]
                if k == "R": p = [self.resistance(a[0], e)]
                elif k in ("C", "L"): p = [self.ev(a[0], e)]
                elif k in ("D", "DP", "DI", "DPI"): p = list(self.dio(a[0], e))
                elif k == "OS":
                    sw = self.ev(a[1], e) if len(a) > 1 else max(e["va"] / 2 - 1.2, .5); p = [self.ev(a[0], e) if a else e["VB"], sw, sw / 55]
                elif k in ("Q", "QA"): s, *q = self.bjt(a, e); p = [*q, s]
                elif k in ("JN", "JP", "JS"): p = [self.ev(a[0], e), self.ev(a[1], e), -1.0 if k == "JP" else 1.0]
                elif k == "OTA": p = [nd(a[0], i), self.ev(a[1], e)]
                if k in "RCL" and (p[0] == 0 if k == "L" else p[0] <= 0): continue            # a negative L: the middle leg of two coupled windings
                out.append((T[k], *no, p))
        st = self.whole[:upto][-1]; o = nd(st["out"], len(self.whole[:upto]) - 1)
        return out, names, [e[n] for n in rl], o

    def reference(self, kv, vin, fs, upto=None):
        e = self.env(kv); els, names, rails, o = self.flat(e, upto)
        class El(ctypes.Structure): _fields_ = [("t", ctypes.c_int), ("n", ctypes.c_int * 3), ("p", ctypes.c_double * 5)]
        q = (El * len(els))()
        for s, (t, a, b, c, p) in zip(q, els): s.t = t; s.n[:] = [a, b, c]; s.p[:len(p)] = p
        d = lambda x: np.ascontiguousarray(x, float); vin = d(vin) * (self.ev(self.ing, e) if self.ing else 1.0); y = np.empty(len(vin)); dc = np.empty(96); r = d(rails); pt = lambda x: x.ctypes.data_as(ctypes.c_void_p)
        assert len(names) + sum(x[0] in (3, 4, 10) for x in els) <= 96 and len(els) < 199
        bad = reflib().refsim(q, len(els), len(names), pt(r), len(r), pt(vin), len(vin), ctypes.c_double(fs), o, pt(y), pt(dc))
        self.dc = {n: float(v) for n, v in zip(names, dc)}; self.bad = bad; return y * self.ev(self.outg, e) if self.outg and upto is None else y

    # ---- the module's C file
    def cx(self, x):
        def g(n):
            if isinstance(n, ast.BinOp): return f"({g(n.left)} {dict(Add='+', Sub='-', Mult='*', Div='/')[type(n.op).__name__]} {g(n.right)})"
            if isinstance(n, ast.UnaryOp): return f"(-{g(n.operand)})"
            if isinstance(n, ast.Constant): return cfl(n.value)
            if isinstance(n, ast.Call): return f"{CF[n.func.id]}({', '.join(g(a) for a in n.args)})"
            if n.id in self.col: return f"r[M_{n.id}]"
            if n.id in self.keys: return f"p[P_{n.id.upper()}]"
            if n.id in ("va", "VA"): return "va"
            if n.id in self.rails: return f"v_{n.id}"
            if n.id == "ver": return "(float)ver"
            assert n.id in [a for a, _ in self.let], n.id
            return f"l_{n.id}"
        s = g(ast.parse(x, mode="eval").body); return s[1:-1] if s[0] == "(" and s[-1] == ")" and ast.unparse(ast.parse(x)).count("(") == 0 and s.count("(") == 1 else s

    def ports(self, net):
        """port types in order; the collector junctions come last"""
        t = []
        for tag, k, *a in net:
            t += dict(GV=["CV"], D=["CJ"], DP=["CA"], OS=["CA"], OI=[], DPI=[], Q=["CJ"], QA=["CJ"], JN=["CF", "CF"], JP=["CF", "CF"], JS=["CF"]).get(k, [])
        return tuple(t) + ("CJ",) * sum(x[1] in ("Q", "DI") for x in net) + ("CA",) * sum(x[1] in ("OI", "DPI") for x in net)

    def idle(self, net):
        """how many collector junctions, the last ports, are mostly off: silicon ones. A germanium one always leaks"""
        o = sum(x[1] in ("OI", "DPI") for x in net)                          # OI: an op-amp (OS) whose output is mostly between its limits (form "ops"); those ports come last of all
        if not self.form.get("idle", 1): return o
        n = o + sum(x[1] == "DI" for x in net)                      # DI: a diode that hardly ever conducts; before them
        for x in reversed(self.late(net)):
            if LEAKY(x[5]): break
            n += 1
        return n

    def skips(self, net, pt):
        """are the idle ports left out? All of them only if they are op-amps' alone"""
        n = self.idle(net); return 0 < n < len(pt) or n == len(pt) == sum(x[1] in ("OI", "DPI") for x in net) > 0

    def late(self, net):
        """the transistors whose collector junction is a port, in the order of those ports: germanium first"""
        q = [x for x in net if x[1] == "Q"]; return sorted(q, key=lambda x: (not LEAKY(x[5]), x[1:] not in self.often))

    def between(self, net):
        """how many of the idle ports, the first ones, conduct often (0: no size between)"""
        n = sum(x[1:] in self.often for x in net); return n if 0 < n < self.idle(net) else 0

    def zeros(self, st, net, nodes):
        """Which matrix entries of a stage can differ from zero. Nodes hang together through passive parts and op-amps; rails, ground and IN are stiff."""
        stiff = {"0", "IN", "VA", "VB", "MID", *self.rails}; up = {n: n for n in nodes}; feeds = set()
        def find(a):
            while up[a] != a: a = up[a]
            return a
        def join(a, b): up[find(a)] = find(b)
        inj, port, cap = [], [], []
        for _, k, *a in net:
            if k in ("R", "C", "L", "CX"):
                if not {a[0], a[1]} & stiff: join(a[0], a[1])
                if "IN" in a[:2]: feeds |= {a[0], a[1]} - {"IN"}
                if k in "CL": cap.append(a[:2])
            if k in ("OA", "OS", "OI"):
                q = [z for z in a[:3] if z not in stiff]
                for z in q[1:]: join(q[0], z)
                if "IN" in a[:3]: feeds |= set(q)
                if k == "OS": port.append((a[2], "0")); inj.append(q)
            if k in ("D", "DP", "GV"): port.append(a[:2]); inj.append(a[:2])
            if k in ("Q", "QA"): c, b, e = a[:3]; port.append((b, e)); inj.append([c, b, e])
            if k in ("JN", "JP", "JS"): d, g, s = a[:3]; port += [(g, s)] + [(g, d)] * (k != "JS"); inj += [[d, s]] * (1 + (k != "JS"))
        for _, _, c, b, e, *_ in self.late(net): port.append((b, c)); inj.append([c, b, e])
        for x in net:
            if x[1] == "DI": port.append(x[2:4]); inj.append(x[2:4])
        for x in net:
            if x[1] == "OI": port.append((x[4], "0")); inj.append([z for z in x[2:5] if z not in stiff])
            if x[1] == "DPI": port.append(x[2:4]); inj.append(x[2:4])
        C = lambda q: {find(z) for z in q if z not in stiff}; F_ = C(feeds); P_, I_, M_, O_ = [C(q) for q in port], [C(q) for q in inj], [C(q) for q in cap], C([st["out"]])
        np_, nm = len(port), len(cap); inn = lambda q: "IN" in q
        z = self.none and self.none[st["at"]]; ok = lambda n, *i: not z or bool(z[n][i])      # (probe)
        K = [[bool(P_[i] & I_[j]) and ok("K", i, j) for j in range(np_)] for i in range(np_)]; FL = [[i == j or K[i][j] for j in range(np_)] for i in range(np_)]
        for i in range(np_):
            for j in range(i + 1, np_):
                for k in range(i + 1, np_): FL[j][k] |= FL[j][i] and FL[i][k]
        bits = lambda q: sum(1 << i for i, x in enumerate(q) if x)
        return dict(mask=tuple(tuple(K[i][j] + 2 * FL[i][j] for j in range(np_)) for i in range(np_)), d=[bits(P_[i] & m and ok("D", i, k) for k, m in enumerate(M_)) for i in range(np_)], c=[bits(m & I and ok("C", k, i) for i, I in enumerate(I_)) for k, m in enumerate(M_)],
                    a=[bits(i == j or M_[i] & M_[j] and ok("A", i, j) for j in range(nm)) for i in range(nm)], e=bits((inn(port[i]) or P_[i] & F_) and ok("E", i) for i in range(np_)), b=bits((inn(cap[i]) or M_[i] & F_) and ok("B", i) for i in range(nm)),
                    l=bits(m & O_ and ok("L", i) for i, m in enumerate(M_)), q=bits(I & O_ and ok("Q", i) for i, I in enumerate(I_)), o=int(bool(O_ & F_) and ok("O", 0)), tap=(bits(z["Lt"][i] for i in range(nm)), bits(bool(z) and z["Qt"][i] for i in range(np_)), int(bool(z and z["To"][0]))) if st.get("tap") and z else (2 ** nm - 1, 2 ** np_ - 1, 1) if st.get("tap") else None)

    def built(self):
        """the stages as the module has them: capacitors that make no difference (form "cut": "stage.line" -> open or short, see trim) are gone or frozen at their bias"""
        q, op = self.form.get("cut", {}), self.form.get("ops", ()); return [dict(st, net=[(x[0], "CX", *x[2:]) if q.get(f"{n}.{i}") == "short" else (x[0], "OI", *x[2:]) if x[1] == "OS" and n in op else x for i, x in enumerate(st["net"]) if q.get(f"{n}.{i}") != "open"]) for n, st in enumerate(self.stages)]

    @property
    def often(self):
        """the transistors that saturate often: a size of the solver of their own (CMID). form "often":"""
        q = self.form.get("often", ()); return {x[1:] for st in self.stages for x in st["net"] if x[1] == "Q" and f"{st['at']}.{x[2]}" in q}

    form = {}; none = None                                         # none: matrix entries that are zero although the netlist does not show it, see probe

    def probe(self, path):
        """Entries that are zero for every setting although the circuit hangs together there (an op-amp passes nothing backwards): found by building the matrices for
        many settings, every knob at its ends and 300 random ones. -> per stage, the masks to take away"""
        t = tempfile.mkdtemp(); names = ("A", "B", "C", "D", "E", "L", "O", "Q"); n = len(self.stages); tap = any(q.get("tap") for q in self.stages); names += ("Lt", "Qt", "To") if tap else ()
        open(t + "/w.c", "w").write(f'#include "{path}"\nvoid *st(void) {{ return &S; }}\nint dims[3] = {{ NET_M, NET_P, sizeof(net_t) }};\n'
                                    f'int offs[{len(names) + 1}] = {{ {", ".join(f"offsetof(net_t, {q})" for q in names)}, offsetof(net_t, j.K) }};\n#ifdef NET_MODAL\nint modal = offsetof(net_t, T);\n#else\nint modal = 0;\n#endif\n')
        subprocess.run(["gcc", "-O1", "-w", "-shared", "-fPIC", "-mfma", "-ffp-contract=off", "-o", t + "/w.so", t + "/w.c", "-lm"], check=True); L = ctypes.CDLL(t + "/w.so"); L.st.restype = ctypes.c_void_p
        M, P, Z = (ctypes.c_int * 3).in_dll(L, "dims"); of = list((ctypes.c_int * (len(names) + 1)).in_dll(L, "offs")); shp = [(M, M), (M,), (M, P), (P, M), (P,), (M,), (1,), (P,), *([(M,), (P,), (1,)] if tap else []), (P, P)]
        mo = ctypes.c_int.in_dll(L, "modal").value; tie = [np.eye(M, dtype=bool) for _ in range(n)]
        rng = np.random.default_rng(7); base = knobs(self); sets = [base] + [knobs(self, **k) for _, k in mods(self)] + [knobs(self, version=i) for i in range(len(self.vers)) if len(self.vers) > 1]
        sets += [[float(np.float32(rng.choice([r[1], r[2], rng.uniform(r[1], r[2]), r[4]]))) for r in self.params] for _ in range(300)]; top = [[np.zeros(q) for q in shp] for _ in range(n)]
        for kv in sets:
            L.ctl((ctypes.c_float * 15)(*kv), None); L.proc((ctypes.c_float * 128)(), 64, (ctypes.c_float * 15)(*kv), 0, ctypes.byref(ctypes.c_uint8(1)), ctypes.byref(ctypes.c_float(500)))
            for i in range(n):
                if mo: tie[i] |= np.frombuffer(ctypes.string_at(L.st() + i * Z + mo, 4 * M * M), np.float32).reshape(M, M) != 0
                for k, q in enumerate(shp): top[i][k] = np.maximum(top[i][k], np.abs(np.frombuffer(ctypes.string_at(L.st() + i * Z + of[k], 4 * int(np.prod(q))), np.float32).reshape(q)))
        out = [dict(zip((*names, "K"), [q > (1e-9 if n_ == "A" else 1e-7) for n_, q in zip((*names, "K"), z)])) for z in top]          # A: what a slow capacitor gets from another adds up over a second: 1e-7 of it was -52 dB in the sound of Rock
        for z, t_ in zip(out, tie):                                         # states that turn into each other (net_modes): an eigenvector may be another one of the group at a setting not tried here, so they count together
            G = np.linalg.matrix_power((t_ | t_.T).astype(float), M) > 0; g = G.astype(int); z["D"] = z["D"].astype(int) @ g > 0; z["C"] = g @ z["C"].astype(int) > 0; z["B"] = g @ z["B"].astype(int) > 0; z["L"] = g @ z["L"].astype(int) > 0
            if tap: z["Lt"] = g @ z["Lt"].astype(int) > 0
            z["A"] = z["A"] | ((g @ (z["A"] & ~G).astype(int) @ g > 0) & ~G) | (G & np.array([[bool((z["A"] & G)[np.ix_(G[i], G[i])].sum() > G[i].sum()) and G[i].sum() > 1 and bool((t_ & ~np.eye(M, dtype=bool))[np.ix_(G[i], G[i])].any()) for _ in range(M)] for i in range(M)]))
        return out

    def generate(self):
        """write gen/<name>.c in the form that tune.json has for it"""
        if getattr(self.m, "SMALL", False): return self.write()
        t = json.load(open(TUNE)); return self.shape(t.get(self.key, {}))


    def shape(self, form):
        """write the C file in this form, with the entries that are always zero found afresh: "cut" and "ops" change which ports and capacitors there are and their order"""
        self.none = None; self.form = {k: v for k, v in form.items() if k in ("cut", "ops", "often", "modal")}; self.none = self.probe(self.write()); self.form = form; return self.write()


    def write(self):
        tight = self.form.get("tight", 0); o = []; w = o.append; K = self.key; m = self.m; stages = self.built(); nst = len(stages); info = []; rates = self.form.get("rates")       # log2 of each stage's oversampling, rising then falling; none: all at self.os
        if rates: assert not getattr(m, "RUN", "") and len(rates) == nst
        for st in stages:
            net = [x for x in st["net"] if x[0] != "!"]; nodes = ["IN"]; rl = ["VA", *self.rails]
            for _, k, *a in net:
                nn = dict(R=2, CX=2, C=2, L=2, D=2, DP=2, GV=2, DI=2, DPI=2).get(k, 3)
                for z in a[:nn]:
                    if z != "0" and z not in nodes and not (z in rl and k in "RC"): nodes.append(z)
                if k in ("OS", "OI") and "VB" not in nodes and len(a) < 4: nodes.append("VB")
                if k in ("OS", "OI") and len(a) > 3 and "MID" not in nodes: nodes.append("MID")
            info.append((net, nodes, sum(x[1] in "CL" for x in net), self.ports(net), sum(x[1] in ("OA", "OS", "OI") for x in net), self.zeros(st, net, nodes)))
        w(f"/* SPDX-FileCopyrightText: 2026 David G MacDonald */\n/* SPDX-License-Identifier: GPL-3.0-or-later */\n/* {self.name}: written by firmware/circuits/kit.py from specs/{K}.py; do not edit. */")

        if getattr(m, "SMALL", False): w('#pragma GCC optimize("Os")                                           /* a small slot */')
        else: w("")                                                      # until 2026-12-24 a pragma here kept GCC from sorting instructions:
        w(f"#define PW {cfl(PW)}\n#define N_VER {len(self.vers)}\nenum {{ " + ", ".join("M_" + c for c in self.col) + ", M_N };")
        w("static const float parts[N_VER][M_N] = {")
        for n, v in self.vers.items(): w(f"    {{ /* {n} */ " + ", ".join(cfl(v[c]) for c in self.col) + " },")
        w("};")
        for nm, nc, tb in (("hb_coef", HB_N, HB_TBW), ("hb_coef2", HB_N2, HB_TBW2)):
            w(f"#define {'HB_N' if nc == HB_N else 'HB_N2'} {nc}\nstatic const float {nm}[{2 * nc}] __attribute__((unused)) = {{ " + ", ".join(cfl(c) for c in halfband(2 * nc, tb)) + " };")
        if self.dpar:
            w("static const float dio[][2] = { " + ", ".join("{ %s, %s }" % tuple(cfl(z) for z in diode(d)) for d in self.dl) + " };")
        w(f"#ifndef OS_LOG2\n#define OS_LOG2 {self.os}\n#endif" + (("\n#define PEDAL_RATES" + "".join(f"\n#ifndef RATE{n}\n#define RATE{n} {r}\n#endif\n#define RT{n} (RATE{n} < OS_LOG2 ? RATE{n} : OS_LOG2)" for n, r in enumerate(rates))) if rates else "") + f"\n#define NK {len(self.knobs)}\nenum {{ " + ", ".join("P_" + k.upper() for k in self.keys) + " };")
        w(f"#define NET_N {max(len(i[1]) + i[4] for i in info)}\n#define NET_M {max(max(i[2] for i in info), 1) + 2 * bool(getattr(m, 'TURN', None))}\n#define NET_P {max(max(len(i[3]) for i in info), 1)}" + (f"\n#define NET_S {max(sum(x[1] == 'CX' for x in i[0]) for i in info)}" if any(x[1] == "CX" for i in info for x in i[0]) else ""))
        w(f"#ifndef NET_WORK\n#define NET_WORK {getattr(m, 'WORK', 300 if getattr(m, 'SMALL', False) else 200)}\n#endif"); [w(f"#ifndef NET_{q}\n#define NET_{q} {getattr(m, q)}\n#endif") for q in ("EXTRA", "LAST", "SKIP") if hasattr(m, q)]; w("#define NET_RESCUE\n#define NET_PLAIN\n#define CSLOW 30\n#define CMAXIT 30" if getattr(m, "SMALL", False) else ("" if os.environ.get("NOMODAL") or not self.form.get("modal", 1) or max(i[2] for i in info) < 2 else "#define NET_MODAL\n") + ("#define NET_TAP\n" if any(q.get("tap") for q in stages) else "") + "#define NET_CUR\n#define NET_RESCUE\n#define CSLOW 8\n#define CMAXIT 20" + (f"\n#define NET_TIGHT {int(tight)}" if tight >= 1 else "") + ("\n#define COFFMAX 1" if self.form.get("off") else "") + ("\n#define NET_OPSOFF" if any(x[1] in ("OI", "DPI") for st in stages for x in st["net"]) else "") + f"\n#define NET_CALL {self.form.get('call', 'static')}")
        if getattr(m, "EASE", 0): w(f"#ifndef CLOOSE\n#define CLOOSE {cfl(m.EASE)}\n#endif                                               /* a costly circuit: samples that need many iterations may stop earlier */")
        if getattr(m, "CTOL", 0): w(f"#ifndef CTOL\n#define CTOL {cfl(m.CTOL)}\n#endif")
        if getattr(m, "CFTOL", 0): w(f"#ifndef CFTOL\n#define CFTOL {cfl(m.CFTOL)}\n#endif")
        tk = getattr(m, "TURN", None)                                 # the knob of a pot that moves all the time: its two halves are left to net_turn
        if tk: assert getattr(m, "SMALL", False) and nst == 1 and not getattr(m, "RUN", ""); w("#define NET_TURN")
        w('#include "../../effects/sdk/kit.h"')
        if not any(i[3] for i in info): w("#error a circuit without a junction")
        arr = {}; small = getattr(m, "SMALL", False); hd = "net_fast.h" if small else "net_cur.h"
        for i in info:
            ni = self.idle(i[0]); ky = (i[3], i[5]["mask"], ni, self.between(i[0]))
            if i[3] and ky not in arr:
                arr[ky] = f"newton{len(arr)}"
                w(f"#define CK {arr[ky]}\n#define CP {len(i[3])}\n#define CMASK {{ " + ", ".join("{ " + ", ".join(map(str, z)) + " }" for z in i[5]["mask"]) + f" }}\n#define CTYPE {{ {', '.join(i[3])} }}" + (f"\n#define CIDLE {ni}" + (f"\n#define CMID {ky[3]}" if ky[3] else "") if self.skips(i[0], i[3]) else "") + ("\n#define CSMALL" if tight % 1 and ni and len(i[3]) < max(len(z[3]) for z in info) else "") + f'\n#include "../../effects/sdk/{hd}"')
        nx = lambda i: arr.get((i[3], i[5]["mask"], self.idle(i[0]), self.between(i[0])), "0")
        first = next((n for n, i in enumerate(info) if i[2]), 0)
        w(f"static struct {{ net_t s[{nst}]; int ver;{' float was[NK];' if tk else ''} }} S;")
        if getattr(m, "STATE", ""): w(m.STATE.strip("\n"))
        w(f"__attribute__((used)) const uint16_t layout[4] = {{ sizeof(S), offsetof(__typeof__(S), s[{first}].x), {info[first][2]}, OS_LOG2 }};")
        w('static void design(const float *p, int full);\nstatic void run(float *x, int n);\n' + ("#define PEDAL_LOW\nstatic void run_low(float *x, int n);\n" if any(st.get("low") for st in stages) else "") + '#include "../../effects/sdk/pedal.h"\n')
        w("#pragma GCC push_options\n#pragma GCC optimize(\"Os\")\nstatic void design(const float *p, int full)\n{\n    float r[M_N], va = 9.0f;")
        w(f"    int ver = {'pick(p[P_VERSION], N_VER)' if len(self.vers) > 1 else '0'};\n    for (int i = 0; i < M_N; i++)\n        r[i] = parts[ver][i];")
        for x in self.knobs:
            if x["kind"] == "part":
                for n in x["parts"]: w(f"    popt(p[P_{x['key'].upper()}], {cfl(x['plo'])}, {cfl(x['hi'])}, {cfl(x['scale'])}, &r[M_{n}]);")
            if x["kind"] == "supply": w(f"    popt(p[P_SUPPLY], {cfl(x['plo'])}, {cfl(x['hi'])}, 1.0f, &va);")
        for d in self.dpar:
            if d not in self.col: continue
            kd = "k_" + d
            if kd in self.keys: w(f"    int n_{d} = pick(p[P_{kd.upper()}], {len(DLIST) + 1});\n    const float *d_{d} = dio[(n_{d} ? n_{d} : (int)r[M_{d}]) - 1];")
            else: w(f"    const float *d_{d} = dio[(int)r[M_{d}] - 1];")
        w(f"    va -= {cfl(self.drop)};\n    if (ver != S.ver) {{                                             /* start at rest */\n        full = 1;\n        clear();\n    }}\n    S.ver = ver;")
        body = []; b = body.append
        for n, x in self.let: b(f"    const float l_{n} = {self.cx(x)};" + (f"\n    const float *d_{n} = dio[(int)l_{n} - 1];" if n in self.dpar else ""))
        for n, (st, (net, nodes, nm, pt, _, zz)) in enumerate(zip(stages, info)):
            no = lambda z: "0" if z == "0" else str(nodes.index(z) + 1); rl = ["VA", *self.rails]; rv = lambda z: "va" if z == "VA" else f"v_{z}"
            b(f"\n    /* {n + 1}: {st.get('what', '')} | nodes " + " ".join(f"{i + 1} {z}" for i, z in enumerate(nodes)) + " */")
            b(f"    net_begin(2.0 * 44.1{'' if st.get('low') else f' * (1 << RT{n})' if rates else ' * (1 << OS_LOG2)'}, {len(nodes)});\n    net_in(1, {self.cx(self.ing) if self.ing and n == 0 else '1.0f'}, {self.cx(st['dc']) if st.get('dc') else '0.0f'});")
            for z in nodes:
                if z in rl: b(f"    net_rail({no(z)}, {rv(z)}, 1e-6f);")
            late = {}; last = []; late_o = []; halves = []
            for tag, k, *a in net:
                if k == "R":
                    v = self.cx(a[2]); v = f"pot({v})" if self.isknob(a[2]) else v; x, y = a[:2]
                    if x in rl and x not in nodes: x, y = y, x
                    if tk and tk in re.findall(r"\w+", a[2]): b(f"    net_res({no(x)}, {no(y)}, T_MID);"); halves.append((v, f"    net_cap({no(x)}, {no(y)}, 0.0f);")); continue
                    b(f"    net_rail({no(x)}, {rv(y)}, {v});" if y in rl and y not in nodes else f"    net_res({no(x)}, {no(y)}, {v});")
                elif k == "CX":
                    x, y = ("0" if z in rl and z not in nodes else z for z in a[:2]); b(f"    net_short({no(x)}, {no(y)}, {self.cx(a[2])});")
                elif k in "CL":
                    x, y = ("0" if z in rl and z not in nodes else z for z in a[:2]); b(f"    net_{'cap' if k == 'C' else 'ind'}({no(x)}, {no(y)}, {self.cx(a[2])});")
                elif k in ("D", "DP", "DI", "DPI"):
                    t, _, dv = a[2].partition("/"); q = [f"d_{t[1:]}[0]", f"d_{t[1:]}[1]"] if t[0] == "$" else [cfl(z) for z in diode(t)]
                    q = (f"k_max({q[0]} / {self.cx(dv)}, 1e-30f)" if dv else q[0]) + ", " + q[1]; ({"DI": last, "DPI": late_o}.get(k, body).append)(f"    net_dio({'CA' if k in ('DP', 'DPI') else 'CJ'}, {no(a[0])}, {no(a[1])}, {q});")
                elif k == "GV": b(f"    net_var({no(a[0])}, {no(a[1])}, {self.cx(a[2])});")
                elif k == "OA": b(f"    net_opamp({no(a[0])}, {no(a[1])}, {no(a[2])});")
                elif k in ("OS", "OI"):
                    b = (lambda q: late_o.append(q)) if k == "OI" else body.append
                    if len(a) > 3: b(f"    net_rail({no('MID')}, {self.cx(a[3])}, 1e-6f);")
                    b(f"    net_opsat({no(a[0])}, {no(a[1])}, {no(a[2])}, {no('MID' if len(a) > 3 else 'VB')}, {self.cx(a[4]) if len(a) > 4 else 'k_max(0.5f * va - 1.2f, 0.5f)'});"); b = body.append
                elif k in ("Q", "QA"):
                    s, i, br = BJTS[a[3]]; h = self.cx(a[4]); ci = cfl(i or 0)
                    if a[3][:2] == "NV":
                        g_ = self.cx(a[6]); ci = f"k_ifgt({g_}, 0.5f, {cfl(BJTS['GN'][1])}, {cfl(BJTS['N'][1])})"; i = BJTS["GN"][1]
                        br = f"k_ifgt({g_}, 0.5f, ({h} + 1.0f) * {cfl(i)} / k_max({self.cx(a[5])} - {cfl(i)}, {cfl(.05 * i)}), {cfl(BJTS['N'][2])})"
                    elif br is None: br = f"({h} + 1.0f) * {cfl(i)} / k_max({self.cx(a[5]) if len(a) > 5 else '0.0f'} - {cfl(i)}, {cfl(.05 * i)})"
                    else: br = cfl(br)
                    b(f"    net_bjta({s}, {no(a[0])}, {no(a[1])}, {no(a[2])}, {ci}, {h});")
                    if k == "Q": late[tag, k, *a] = (f"    net_bjtc({s}, {no(a[0])}, {no(a[1])}, {no(a[2])}, {ci}, {br});")
                elif k in ("JN", "JP"): b(f"    net_fet({1 if k == 'JN' else -1}, {no(a[0])}, {no(a[1])}, {no(a[2])}, {self.cx(a[3])}, {self.cx(a[4])});")
                elif k == "JS": b(f"    net_jsat({no(a[0])}, {no(a[1])}, {no(a[2])}, {self.cx(a[3])}, {self.cx(a[4])});")
            for x in self.late(net): b(late[x])
            for x in last + late_o: b(x)
            g = (cfl(self.out) + (f" * ({self.cx(self.outg)})" if self.outg else "")) if n == nst - 1 else "1.0f"; gs = "0"
            assert not st.get("guess") or not late_o and len(st["guess"]) == len(pt), f"stage {n + 1}: one guess per port, collector junctions last"
            if st.get("guess"): b(f"    const float g{n}[] = {{ {', '.join(self.cx(x) for x in st['guess'])} }};"); gs = f"g{n}"
            if any(q.get("tap") for q in stages): b(f"    net_tap = {no(st['tap']) if st.get('tap') else 0};")
            b(f"    net_finish(&S.s[{n}], {nx(info[n]) if small else len(pt) - self.idle(net) if self.skips(net, pt) else len(pt)}, {no(st['out'])}, {g}, full, {gs});")
        if tk:
            assert len(halves) == 2 and "va" not in halves[0][0] + halves[1][0]; mid = max(float(v["PW1" if "PW1" in v else "PX"]) for v in self.vers.values()) / 2
            body = [f"    int same = !full;\n    for (int i = 0; i < NK; i++)\n        if (i != P_{tk.upper()}) {{\n            same &= dsp_bits(p[i]) == dsp_bits(S.was[i]);\n            S.was[i] = p[i];\n        }}\n    if (!same) {{"] + [q.replace("T_MID", cfl(mid)) for q in body[:-1]] + [q for _, q in halves] + body[-1:]
            body += [f"    S.s[0].tg = {cfl(1 / mid)};\n    }}\n    net_turn(&S.s[0], 1.0f / {halves[0][0]}, 1.0f / {halves[1][0]}, !same);"]
        txt = "\n".join(body); used_ = txt + getattr(m, "DESIGN", "")
        for n, x in self.rails.items():
            if re.search(rf"\bv_{n}\b", used_): w(f"    const float v_{n} = {self.cx(x)};")
        w(txt)
        if getattr(m, "DESIGN", ""): w(m.DESIGN.strip("\n"))
        w("}\n#pragma GCC pop_options\n"); fn = {}
        def run(i):
            z = i[5]; rows = lambda q: "(const uint32_t[]){ " + (", ".join(map(str, q)) or "0") + " }"; ky = nx(i)
            return f"net_fstep(c, x[i], {i[2]}, {len(i[3])}, {ky}, {rows(z['d'])},\n                         {rows(z['c'])},\n                         {rows(z['a'])}, {z['e']}u, {z['b']}u, {z['l']}u, {z['q']}u, {z['o']}" + (")" if small else f", {self.idle(i[0]) if self.skips(i[0], i[3]) else 0})")
        if getattr(m, "RUN", ""):                                   # the pedal's own loop: STEP0(in), STEP1(in)... are its circuits
            for n, i in enumerate(info):
                tp = i[5]["tap"]; w(f"#define STEP{n}(in{', tap' if tp else ''}) " + run(i).replace("net_fstep(c, x[i],", f"net_ftap(&S.s[{n}], (in), (tap), {tp[0]}u, {tp[1]}u, {tp[2]}," if tp else f"net_fstep(&S.s[{n}], (in),").replace("\n", " \\\n"))
            w(m.RUN.strip("\n")); path = os.path.join(HERE, "gen", K + ".c"); open(path, "w").write("\n".join(o) + "\n"); return path
        for i in info:
            s = run(i)
            if s not in fn:
                fn[s] = f"run{len(fn)}"; w(f"static __attribute__((noinline)) void {fn[s]}(net_t *restrict c, float *restrict x, int n)\n{{\n    for (int i = 0; i < n; i++)\n        x[i] = {s};\n}}\n")
        w("static void run(float *x, int n)\n{\n    net_left = NET_WORK;" + ("" if small else " net_extra = NET_EXTRA;")); low = next((n for n, st in enumerate(stages) if st.get("low")), nst)
        at = "0"
        for n, i in enumerate(info):
            if rates and n <= low:
                to = f"RT{n}" if n < low else "0"
                w(f"    rate(x, n, {at}, {to});"); at = to
            if n == low: w("}\n\nstatic void run_low(float *x, int n)\n{")
            w(f"    {fn[run(i)]}(&S.s[{n}], x, n{f' << RT{n}' if rates and n < low else ''});")
            if rates and n == nst - 1 and n < low: w(f"    rate(x, n, {at}, 0);")
            if stages[n].get("clip"): lo, hi = stages[n]["clip"]; w(f"    for (int i = 0; i < n; i++)\n        x[i] = clampf(x[i], {cfl(lo)}, {cfl(hi)});")
        w("}")
        path = os.path.join(HERE, "gen", K + ".c"); open(path, "w").write("\n".join(o) + "\n"); return path


_ref = None


def reflib():
    global _ref
    if _ref is None:
        t = tempfile.NamedTemporaryFile(suffix=".so", delete=False).name
        subprocess.run(["gcc", "-O2", "-shared", "-fPIC", "-o", t, os.path.join(HERE, "refsim.c"), "-lm"], check=True); _ref = ctypes.CDLL(t); os.unlink(t)
    return _ref


class Host:
    """the generated C file compiled for this PC (fused multiply-adds as in the pedal, no other contraction)"""
    libs = {}

    def __init__(self, sp, kv, log2=None, defs=()):
        k = (sp.key, log2, defs)
        if k not in self.libs:
            t = tempfile.NamedTemporaryFile(suffix=".so", delete=False).name
            subprocess.run(["gcc", "-O2", "-Wall", "-Wextra", "-shared", "-fPIC", "-mfma", "-ffp-contract=off", *([f"-DOS_LOG2={log2}"] if log2 is not None else []), *defs, *flags(sp.key), "-o", t, os.path.join(HERE, "gen", sp.key + ".c"), "-lm"], check=True); self.libs[k] = ctypes.CDLL(t); os.unlink(t)
        self.L = self.libs[k]; self.p = (ctypes.c_float * 15)(*kv); self.en = ctypes.c_uint8(1); self.L.ctl(self.p, None)

    def block(self, inter):
        y = np.array(inter, np.float32); self.L.proc(y.ctypes.data_as(ctypes.c_void_p), ctypes.c_uint16(64), self.p, None, ctypes.byref(self.en)); return y

    def run(self, x): x = np.repeat(np.asarray(x, np.float32), 2); return np.concatenate([self.block(x[i:i + 128]) for i in range(0, len(x) // 128 * 128, 128)])[::2].astype(float)


def flags(key):
    """the flags of data/effects.json that change how the effect counts"""
    E = json.load(open(os.path.join(HERE, "..", "..", "data", "effects.json"), encoding="utf-8")); return [f for e in E if e["key"] == key for f in e["flags"] if f.startswith("-D")]


def harmonics(y, k, n, m=1):
    A = np.abs(np.fft.rfft(y[-n * m:])) / (n * m / 2)
    return np.array([A[k * i] if k * i < n * 20000 / FS else 1e-12 for i in (1, 2, 3, 5, 7)])


def alias_db(y, k, h):
    """Energy that is not on a harmonic of bin k, re the total, below 20 kHz and below 5 kHz."""
    P = np.abs(np.fft.rfft(y[-h:] * np.blackman(h))) ** 2
    on = np.zeros(len(P), bool)
    for i in range(0, len(P) // k + 1):
        on[max(0, i * k - 3):i * k + 4] = True
    out = []
    for lim in (20000, 5000):
        e = int(lim * h / FS)
        out.append(10 * np.log10(P[:e][~on[:e]].sum() / P.sum() + 1e-30))
    return out


def guitar(n):
    """A synthetic power chord riff, peak 0.25: test signal for level and cost only."""
    t = np.arange(n) / FS; x = np.zeros(n)
    for st, f0 in ((0, 82.4), (0.25, 110.0), (0.5, 146.8), (0.75, 220.0)):
        i = int(st * FS)
        if i >= n: break
        tt = t[i:] - t[i]
        for r in (1, 1.498, 2):
            for h in range(1, 9):
                x[i:] += np.sin(2 * np.pi * f0 * r * h * tt + h) / h ** 1.3 * np.exp(-tt * (2 + h)) * (tt < 0.25)
    return 0.25 * x / np.abs(x).max()


def fixed(sp, kv):
    """the knobs with the oscillator stopped (HOLD), for comparisons with the reference"""
    kv = list(kv)
    for a, b in getattr(sp.m, "HOLD", {}).items(): kv[sp.keys.index(a)] = float(b)
    return kv


def knobs(sp, **k):
    v = [float(np.float32(x["d"])) for x in sp.knobs]
    for a, b in k.items(): v[sp.keys.index(a)] = float(np.float32(b))
    return v


def mods(sp):
    """every knob at its ends, one at a time"""
    return [(f"{x['name']} {t:g}", {x["key"]: t}) for x in sp.knobs if x["kind"] != "version" for t in x["test"]]


def compare(c):
    sp, kv, f, amp = c; sp = SP; osr, nb = 16, getattr(sp.m, "SETTLE", 40); n = 64 * nb; h = n // 2; k = max(1, round(f * h / FS)); f = k * FS / h
    kv = fixed(sp, kv); ref = sp.reference(kv, amp * np.sin(2 * np.pi * f * np.arange(n * osr) / (FS * osr)), FS * osr); bad = sp.bad
    y = Host(sp, kv).run(amp * np.sin(2 * np.pi * f * np.arange(n) / FS)) / sp.out
    A, B = harmonics(y, k, h), harmonics(ref, k, h, osr); db = lambda q: 20 * np.log10(np.maximum(q, 1e-9))
    return db(A) - db(B), db(B / max(B[0], 1e-12)), 20 * np.log10(max(B[0], 1e-12) / amp), bad


SP = None


def pool(sp, jobs):
    global SP
    from multiprocessing import get_context
    SP = sp; reflib(); Host(sp, knobs(sp))
    with get_context("fork").Pool() as p: return p.map(compare, [(None, *j) for j in jobs], chunksize=1)


def model(sp, full=True):
    """model against reference -> worst driven error, largest errors printed"""
    vn = list(sp.vers); V = [dict(version=i) if len(vn) > 1 else {} for i in range(len(vn))]; g = getattr(sp.m, "GAINKEY", sp.keys[0]); am0 = getattr(sp.m, "AMP", 1.0)
    fr = (60, 120, 300, 1000, 3000, 8000); ss = [(vn[i], knobs(sp, **v), f, 1e-4 * am0) for i, v in enumerate(V) for f in fr]; dr = []
    for i, v in enumerate(V):
        for f, am, d in ((110, .05, 60), (110, .3, 100), (1000, .1, 50), (330, .5, 20), (2500, .3, 80), (500, .02, 40)):
            dr.append((f"{vn[i]} {g} {d}", knobs(sp, **v, **{g: d}), f, am))
    M = mods(sp) if full else mods(sp)[:2 * sum(x["kind"] == "face" for x in sp.knobs)]
    for l, k in M:
        for f, am in ((220, .1), (1000, .2)): dr.append((l, knobs(sp, **k), f, am))
        for f in (300, 3000): ss.append((l, knobs(sp, **k), f, 1e-5 * am0))
    for f in (220, 2500): dr.append(("hot input", knobs(sp), f, 2.0))
    r = pool(sp, [s[1:] for s in ss + dr]); rs, rd = r[:len(ss)], r[len(ss):]
    print("   small signal: gain in dB at 60, 120, 300, 1000, 3000, 8000 Hz")
    for i in range(len(vn)):
        q = rs[6 * i:6 * i + 6]; print(f"     {i} {vn[i]:16} circuit {[round(float(z[2]), 1) for z in q]}  error {[round(float(z[0][0]), 2) for z in q]}")
    if full:
        for (l, _, f, _a), z in list(zip(ss, rs))[6 * len(vn):]: print(f"     {l:18} {f} Hz circuit {z[2]:.1f} error {z[0][0]:.2f}")
    print("   driven: error of harmonics 1, 2, 3, 5, 7 where above -50 dB re the fundamental"); worst = []
    for (l, _, f, am), (e, rel, _g, bad) in zip(dr, rd):
        idx = [i for i in range(5) if rel[i] > -50 and np.isfinite(e[i])] or [0]; worst.append((round(max(abs(float(e[i])) for i in idx), 2), l, f, am))
        if full or worst[-1][0] > 1: print(f"     {l:24} {f:5.0f} Hz {am:5.3f} V  H {[(1, 2, 3, 5, 7)[i] for i in idx]} level {[round(float(rel[i])) for i in idx]} error {[round(float(e[i]), 2) for i in idx]}")
    worst.sort(reverse=True); wb = sum(z[3] for z in r)
    sw = max((abs(float(z[0][0])), s[0], s[2]) for s, z in zip(ss, rs))
    print(f"   worst small-signal error {sw[0]:.2f} dB ({sw[1]}, {sw[2]} Hz); driven, {len(dr)} cases: median {np.median([w[0] for w in worst]):.2f} dB, worst five {worst[:5]}; "
          f"reference samples without a solution {wb}")
    return worst[0][0], sw[0], float(np.median([w[0] for w in worst]))


def solver(sp):
    c = None; rng = np.random.default_rng(1); n = 64 * 200; tt = np.arange(n) / FS; un = []; g = getattr(sp.m, "GAINKEY", sp.keys[0])
    H = lambda kv: Host(sp, kv, None, ("-DNET_COUNT",)); c = (ctypes.c_int * 64).in_dll(H(knobs(sp)).L, "net_its")
    tones = [a * np.sin(2 * np.pi * f * tt) for a in (.05, .3, 2.0) for f in (110, 440, 2494, 4975, 9000)]
    V = [dict(version=i) if len(sp.vers) > 1 else {} for i in range(len(sp.vers))]; vs = [knobs(sp, **v, **{g: d}) for v in V for d in (50, 100)]
    rk = [[float(np.float32(rng.uniform(r[1], r[2]) if rng.random() < .5 else r[4])) for r in sp.params] for _ in range(100)]
    for nm, ks, xs in (("riff", vs, [guitar(n)]), ("tones to 2 V", vs, tones), ("random knobs, tones", rk, [tones[i] for i in (2, 7, 12)]), ("random knobs, 0 dB noise", rk, [rng.standard_normal(n)])):
        for i in range(64): c[i] = 0
        for kv in ks:
            h = H(kv)
            for x in xs: h.run(x)
        a = np.array(c[:]); q = max(a.sum(), 1); un.append(int(a[0]))
        print(f"   junction solver, {nm}: {q:,} calls, iterations mean {(a * np.arange(64)).sum() / q:.2f}, above 10 in {100 * a[11:].sum() / q:.3f} %, unsolved {a[0]}")
    return un


lv = lambda y: 20 * np.log10(np.sqrt(np.mean(np.square(y[len(y) // 4:]))) + 1e-12)


def rest(sp):
    for i, n in enumerate(sp.vers):
        sp.reference(knobs(sp, **(dict(version=i) if len(sp.vers) > 1 else {})), np.zeros(1), 7e5)
        print(f"   {n}: " + ", ".join(f"{k} {v:.3f}" for k, v in sp.dc.items()))


def levels(sp):
    xg = guitar(FS // 64 * 64); o = {}
    for i, n in enumerate(sp.vers): o[n] = round(float(lv(Host(sp, knobs(sp, **(dict(version=i) if len(sp.vers) > 1 else {}))).run(xg))), 1)
    print(f"   output level, default knobs, synthetic riff ({lv(xg):.1f} dB rms in): {o}"); return o


def quick(sp):
    print("rest voltages (reference):"); rest(sp); model(sp, False); levels(sp); solver(sp)


# ------------------------------------------------------------------------------------------------ the full check


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter); ap.add_argument("what", choices=("gen", "quick")); ap.add_argument("name"); a = ap.parse_args(); sp = Spec(a.name); print(sp.generate())
    if a.what == "quick": quick(sp)


if __name__ == "__main__":
    main()
