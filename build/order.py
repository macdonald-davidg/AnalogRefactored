# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Puts the instructions GCC made for an effect into the order in which the pedal's processor waits least. GCC does not know those rules: that a sum waits four cycles behind multiply-adds, and so on; rules.json holds them, measured on a pedal.
Nothing is calculated otherwise: only instructions that do not touch each other's results change places, inside a piece without jumps, so the sound stays the same bit for bit. effects.py uses it for effects whose flags hold "+order"."""
import collections, ctypes, functools, hashlib, json, os, re, subprocess, sys, tempfile
import capstone
from . import tools
H = os.path.dirname(os.path.abspath(__file__)); AS = tools.arm("as")


MD = capstone.Cs(capstone.CS_ARCH_ARM, capstone.CS_MODE_THUMB | capstone.CS_MODE_MCLASS); MD.detail = True; MD.skipdata = True


NAMES = {}


def regs(ids):
    o = set()
    for r in ids:
        n = NAMES.get(r) or NAMES.setdefault(r, MD.reg_name(r))
        if n[0] == "d" and n[1:].isdigit(): k = int(n[1:]); o |= {f"s{2 * k}", f"s{2 * k + 1}"}
        else: o.add("cpsr" if n.startswith(("cpsr", "apsr", "itstate")) else "fpscr" if n.startswith("fpscr") else n)
    return o


def info(i):
    """(class, latency, extra busy cycles, reads, writes, accumulator)"""
    if i.id == 0: return "int", 1, 0, set(), set(), None
    m = i.mnemonic; r, w = i.regs_access(); r, w = regs(r), regs(w); dbl = ".f64" in m; acc = None; ops = i.operands
    if m.startswith(("vldm", "vstm", "vpush", "vpop", "fldm", "fstm")):                       # capstone does not say which registers of the list are read or written
        base = regs([ops[0].reg]) if not m.startswith(("vpush", "vpop")) else {"sp"}; l_ = regs(x.reg for x in ops if x.type == 1) - base; ld = m.startswith(("vldm", "vpop", "fldm")); up = base if i.writeback or "sp" in base else set(); r, w = (base, l_ | up) if ld else (base | l_, up)
    if m.startswith(("vldr", "vldm", "vpop")): k, l, b = "fmem", 2, max(0, (len(w & {f's{j}' for j in range(32)}) - 1) // 2)
    elif m.startswith(("vstr", "vstm", "vpush")): k, l, b = "mem", 1, max(0, (len(r & {f's{j}' for j in range(32)}) - 1) // 2)
    elif m.startswith(("vfma", "vmla", "vfms", "vmls", "vfnm", "vnml")): k, l, b = "fp", 5 if not dbl else 8, 0 if not dbl else 3; acc = regs([ops[0].reg])
    elif m.startswith("vdiv"): k, l, b = "fp", 16 if not dbl else 30, 13 if not dbl else 28
    elif m.startswith("vsqrt"): k, l, b = "fp", 14 if not dbl else 28, 12 if not dbl else 26
    elif m.startswith("vmrs"): k, l, b = "int", 1, 0
    elif m.startswith("vmov"): k, l, b = "fp", 1 if not any(x[0] == "r" for x in r | w) else 2, 0
    elif m.startswith("vabs") or m.startswith("vneg") or m.startswith("vsel") or m.startswith(("vmax", "vmin")): k, l, b = "fp", 1, 0
    elif m[0] == "v": k, l, b = "fp", 3 if not dbl else 4, 0 if not dbl else 1
    elif m.startswith(("ldm", "pop")): k, l, b = "mem", 2, len(w) // 2
    elif m.startswith(("stm", "push")): k, l, b = "mem", 1, len(r) // 2
    elif m.startswith("ldr"): k, l, b = "mem", 2, 0
    elif m.startswith("str"): k, l, b = "mem", 1, 0
    elif m.startswith(("mul", "mla", "mls", "smul", "smla", "umul", "umla", "smlal", "smmul")): k, l, b = "mul", 2, 0
    elif m.startswith(("sdiv", "udiv")): k, l, b = "int", 8, 6
    elif m[0] == "b" and m.split(".")[0] not in ("bic", "bics", "bfi", "bfc") or m[:3] in ("cbz", "cbn", "tbb", "tbh"): k, l, b = "br", 1, 0
    else: k, l, b = "int", 1, 0
    return k, l, b, r, w, acc


PAIR = "add+add add+mul mul+mul fma+fma add+fma fma+mul add+int fma+int add+mov fma+mov add+ld ld+mul fma+ld fma+st ld+ld st+st".split()


LIKE = {"mul+int": "add+int", "int+mul": "add+int", "mul+mov": "add+mov", "mov+mul": "add+mov", "add+st": "add+ld", "mul+st": "ld+mul", "mov+mov": "add+mov", "int+mov": None, "mov+st": None, "ld+mov": None, "ld+st": "st+st", "imem+imem": "ld+ld", "int+mul_": None}


def kind(i):
    k = kind_(i); o = [x for x in i.operands if x.type == 3] if i.id else []; m = o[0].mem if o else None; return (*k, (m.base, m.disp, i.mnemonic.startswith(("st", "vst"))) if m and not m.index else None)


def kind_(i):
    """[class, latency's name or a number, busy cycles' name, reads, writes, accumulator, extra registers of a multiple transfer]"""
    k, l, b, r, w, acc = info(i); m = i.mnemonic
    if i.id == 0: return "int", 1, 0, r, w, None, 0
    if m.startswith(("vldr", "vldm", "vpop")): 
        n = len([x for x in w if x[0] == "s" and x != "sp"]); far = m.startswith("vldr") and i.operands[1].mem.base and MD.reg_name(i.operands[1].mem.base) == "pc"
        return ("ldi" if far else "ld" if m.startswith("vldr") and n == 1 else "ldd"), "ld", 1 if far else 0, r, w, None, n if m[2:4] != "dr" else 0
    if m.startswith(("vstr", "vstm", "vpush")): return "st", 1, 0, r, w, None, len([x for x in r if x[0] == "s" and x != "sp"]) if m[2:4] != "tr" else 0
    if ".f64" in m: return "fma", l, b, r, w, None, 0
    if acc: return "fma", "fma", 0, r, w, acc, 0
    if m.startswith("vdiv"): return "add", "div", "divbusy", r, w, None, 0
    if m.startswith("vsqrt"): return "add", "sqrt", "divbusy", r, w, None, 0
    if m.startswith(("vmul", "vnmul")): return "mul", "mul", 0, r, w, None, 0
    if m.startswith("vcvt"): return "add", "cvt", 0, r, w, None, 0
    if m.startswith(("vmax", "vmin", "vsel")): return "add", "minmax", 0, r, w, None, 0
    if m.startswith("vmrs"): return "int", 1, "flag", r, w, None, 0
    if m.startswith(("vmov", "vabs", "vneg")): return "mov", "cross" if any(x[0] == "r" for x in r | w) else "mov", 0, r, w, None, 0
    if m[0] == "v": return "add", "add", 0, r, w, None, 0
    if k == "mem": return "imem", l, b, r, w, None, 0
    return ("br" if k == "br" else "imul" if k == "mul" else "int"), l, b, r, w, None, 0


def pairs(a, b, V, memo={}):
    if a == "br": return False
    if "ldi" in (a, b): return False                                                         # a constant beside the code: that memory is busy with the code
    t = "+".join(sorted((a, b))); q = memo.get(t)
    if q is None:
        q = t if t in PAIR else LIKE.get(t, 0) or {"add+imem": "add+ld", "fma+imem": "fma+ld", "imem+mul": "ld+mul", "imem+ld": "ld+ld", "imem+st": "st+st", "imul+imul": False, "add+imul": "add+int", "imul+mul": "add+int", "add+ldd": "add+ld", "ldd+mul": "ld+mul", "fma+ldd": "fma+ld", "ld+ldd": False, "ldd+ldd": False, "imem+ldd": False, "ldd+st": False, "fma+imul": "fma+int"}.get(t, True); memo[t] = q
    return bool(V[q]) if isinstance(q, str) else q


RULESF = os.path.join(H, "rules.json")


def measured(memo={}):
    if not memo: memo.update(json.load(open(RULESF)))
    return memo


KINDS = "br int imul imem ldi ld ldd st fma add mul mov".split()


KINDS = "br int imul imem ldi ld ldd st fma add mul mov".split()


WHOLE = re.compile(r"^(bl|blx|bx|svc|dmb|dsb|isb|cpsi|push|pop|vpush|vpop|msr|mrs|wfi|ldrex|strex|clrex|udf|bkpt|tbb|tbh|vmsr)")           # these stay where they are


class Ins(ctypes.Structure): _fields_ = [(n, ctypes.c_int32) for n in "k lat isdiv busy many base disp store nr nw".split()] + [(n, ctypes.c_uint8 * 40) for n in ("r", "w", "acc")]


class Rules(ctypes.Structure): _fields_ = [(n, ctypes.c_int32) for n in "fwd divbusy gapadd gapmem gapmov divall back br wide ldm".split()] + [("pair", ctypes.c_uint8 * len(KINDS) * len(KINDS))]


@functools.lru_cache(None)
def lib():
    src = os.path.join(H, "order.c"); so = os.path.join(tempfile.gettempdir(), f"order_{os.getuid()}_{hashlib.sha256(open(src, 'rb').read()).hexdigest()[:16]}.so")
    if not os.path.exists(so): t = so + f".{os.getpid()}"; subprocess.run(["gcc", "-O2", "-shared", "-fPIC", "-w", "-o", t, src], check=True); os.replace(t, so)
    L = ctypes.CDLL(so); L.passes.restype = L.search.restype = ctypes.c_double; return L


@functools.lru_cache(None)
def rules(wary=False):
    """wary: a processor a little worse than measured; it breaks ties, so that the order does not lean on the last cycle of one rule"""
    V = dict(measured()["rules"]); wary and V.update(ld=2, back=6, fma=6, add=4, mul=4); r = Rules(*[V[n] for n, _ in Rules._fields_[:-1]])
    for a, x in enumerate(KINDS):
        for b, y in enumerate(KINDS): r.pair[a][b] = pairs(x, y, V, {})
    return r, V


REGS = {**{f"s{i}": i for i in range(32)}, **{f"r{i}": 32 + i for i in range(13)}, "sb": 41, "sl": 42, "fp": 43, "ip": 44, "sp": 45, "lr": 46, "pc": 47, "cpsr": 48, "fpscr": 49}


def ins(q, V):
    k, l, b, r, w, acc, many, at = q; val = lambda x: V[x] if isinstance(x, str) else x; o = Ins(); o.k = KINDS.index(k); o.lat = val(l); o.isdiv = b == "divbusy"; o.busy = 0 if b == "divbusy" else val(b); o.many = many; o.base = -1
    if at: o.base, o.disp, o.store = at[0], at[1], int(at[2])
    r = [x for x in r if x in REGS]; w = [x for x in w if x in REGS]; o.nr, o.nw = len(r), len(w)
    for i, x in enumerate(r): o.r[i] = REGS[x]; o.acc[i] = int(bool(acc) and x in acc)
    for i, x in enumerate(w): o.w[i] = REGS[x]
    return o


def touches(i):
    """what an instruction reads and writes for certain or perhaps; the union of two readings of it"""
    a = info(i); r, w = i.regs_access(); r, w = a[3] | regs(r), a[4] | regs(w); m = i.mnemonic
    if m.startswith(("vldm", "vstm")): r, w = set(a[3]), set(a[4])
    if m.startswith(("vcmp",)): w |= {"fpscr"}
    if m.startswith("vmrs"): r |= {"fpscr"}; w |= {"cpsr"}
    if m.startswith("vsel") or i.cc not in (0, 15): r |= {"cpsr"}; r |= w                       # under a condition: the old value may stay
    if i.update_flags: w |= {"cpsr"}
    if m.startswith(("adc", "sbc", "rrx", "ssat", "usat")): r |= {"cpsr"} if m[0] in "ar" or m.startswith("sbc") else set()
    if m.startswith(("movt", "bfi", "vmla", "vmls", "vfma", "vfms", "vfnm", "vnml", "vcvtt", "vins")): r |= w
    return r, w


def mem(i, val):
    """[(load or store, place, bytes)]: place = (which unknown address, distance) or None"""
    m = i.mnemonic; v = m[0] == "v"
    if not (m.startswith(("ldr", "str", "ldm", "stm", "vldr", "vstr", "vldm", "vstm", "ldrd", "strd", "pld"))): return None
    st = m.startswith(("st", "vst")); o = [x for x in i.operands if x.type == 3]
    if m.startswith(("ldm", "stm", "vldm", "vstm")):
        b = regs([i.operands[0].reg]); n = sum(len(regs([x.reg])) for x in i.operands[1:]); b = next(iter(b)); p = val.get(b, (b, 0)); down = "db" in m
        return st, (p[0], p[1] - 4 * n if down else p[1]), 4 * n
    if not o: return st, None, 0
    q = o[0].mem; b = MD.reg_name(q.base) if q.base else ""
    if b == "pc": return st, ("pc", q.disp), 0
    if q.index: return st, None, 0
    n = 8 if m.startswith(("ldrd", "strd")) or (v and MD.reg_name(i.operands[0].reg)[0] == "d") else 1 if m.startswith(("ldrb", "strb", "ldrsb")) else 2 if m.startswith(("ldrh", "strh", "ldrsh")) else 4; p = val.get(b, (b, 0)); after = i.post_index
    return st, (p[0], p[1] + (0 if after else q.disp)), n


def follow(i, w, val, n):
    """addresses that move by a known step"""
    m = i.mnemonic.split(".")[0]; o = i.operands
    if m in ("add", "adds", "addw", "sub", "subs", "subw") and len(o) in (2, 3) and o[-1].type == 2 and o[0].type == 1:
        d = MD.reg_name(o[0].reg); s = MD.reg_name(o[-2].reg) if len(o) == 3 else d; p = val.get(s, (s, 0)); val[d] = (p[0], p[1] + o[-1].imm * (1 if m[0] == "a" else -1)); return
    if m in ("mov", "movs") and len(o) == 2 and o[1].type == 1: s = MD.reg_name(o[1].reg); val[MD.reg_name(o[0].reg)] = val.get(s, (s, 0)); return
    up = None
    if i.writeback:
        if m.startswith(("ldm", "stm", "vldm", "vstm")): up = MD.reg_name(o[0].reg); step = 4 * sum(len(regs([x.reg])) for x in o[1:]) * (-1 if "db" in m else 1)
        else:
            q = [x for x in o if x.type == 3]
            if q and not q[0].mem.index: up = MD.reg_name(q[0].mem.base); step = q[0].mem.disp or next((x.imm for x in o if x.type == 2), 0)
        if up: p = val.get(up, (up, 0)); new = (p[0], p[1] + step)
    for x in w:
        if x[0] == "r" or x in ("sb", "sl", "fp", "ip", "lr", "sp"): val[x] = ((x, n), 0)              # from here on something unknown
    if up: val[up] = new


def region(L, loop, tries, near=False):
    """L: [(text lines, [capstone instructions])] -> new order, cycles before, cycles after"""
    r, V = rules(); r2, V2 = rules(True); n = len(L); T = []; val = {}
    for k, (_, I) in enumerate(L):
        rd, wr, mm = set(), set(), []
        for i in I:
            a, b = touches(i); rd |= a; wr |= b; q = mem(i, val); q and mm.append(q); follow(i, b, val, k)
        T.append((rd, wr, mm, any(WHOLE.match(i.mnemonic) for i in I)))
    dep = (ctypes.c_uint8 * (n * n))()
    def clash(p, q):
        if not (p[0] or q[0]): return False
        if p[1] is None or q[1] is None: return not any(x[1] and x[1][0] == "pc" for x in (p, q))
        if "pc" in (p[1][0], q[1][0]): return False
        return p[1][0] != q[1][0] or p[1][1] < q[1][1] + q[2] and q[1][1] < p[1][1] + p[2]
    for b in range(n):
        for a in range(b):
            A, B = T[a], T[b]
            if A[3] or B[3] or A[1] & (B[0] | B[1]) or A[0] & B[1] or any(clash(p, q) for p in A[2] for q in B[2]): dep[a * n + b] = 1
    if near:                                                                                         # constants beside the code must not move away from it
        for b in range(n):
            if any(p[1] and p[1][0] == "pc" for p in T[b][2]):
                for a in range(b): dep[a * n + b] = 1
    if L[-1][1][-1].group(capstone.arm.ARM_GRP_JUMP) or info(L[-1][1][-1])[0] == "br":
        for a in range(n - 1): dep[a * n + n - 1] = 1
    J = [kind(i) for _, I in L for i in I]; A = (Ins * len(J))(*[ins(q, V) for q in J]); st = [0]
    for _, I in L: st.append(st[-1] + len(I))
    o = (ctypes.c_int * n)(*range(n)); before = lib().passes(A, (ctypes.c_int * len(J))(*range(len(J))), len(J), ctypes.byref(r), int(loop)); after = lib().search(A, (ctypes.c_int * (n + 1))(*st), n, dep, ctypes.byref(r), ctypes.byref(r2), int(loop), tries, 12345, o)
    return (list(o), before, after) if after < before - 1e-9 else (list(range(n)), before, before)


CODE = re.compile(r"^\s+[a-z]"); LIST = re.compile(r"^\s*(\d+)\s+([0-9a-f]{4,8})\s+([0-9A-F]+)\s?(.*)$"); MORE = re.compile(r"^\s*(\d+)\s+(?:[0-9a-f]{4,8}\s+)?([0-9A-F]+)\s*$")


CODE = re.compile(r"^\s+[a-z]"); LIST = re.compile(r"^\s*(\d+)\s+([0-9a-f]{4,8})\s+([0-9A-F]+)\s?(.*)$"); MORE = re.compile(r"^\s*(\d+)\s+(?:[0-9a-f]{4,8}\s+)?([0-9A-F]+)\s*$")


CODE = re.compile(r"^\s+[a-z]"); LIST = re.compile(r"^\s*(\d+)\s+([0-9a-f]{4,8})\s+([0-9A-F]+)\s?(.*)$"); MORE = re.compile(r"^\s*(\d+)\s+(?:[0-9a-f]{4,8}\s+)?([0-9A-F]+)\s*$")


SILENT = re.compile(r"^\s*(@.*|#APP|#NO_APP|\.syntax unified|\.thumb|\.loc .*|\.p2align.*|)$")


def order(src, tries=6000, say=None, near=False):
    """assembler text -> the same with its pieces in a better order"""
    src = re.sub(r"(?m)^(\s*\d+:)[ \t]+(?=[a-z])", r"\1\n\t", src); src = re.sub(r"(?m)^(?=[a-z][a-z0-9.]*[ \t]+\S)", "\t", src)          # inline assembler: a label on a line of its own, and room in front
    with tempfile.TemporaryDirectory() as d:
        f = os.path.join(d, "a.s"); open(f, "w").write(src); t = subprocess.run([AS, "-mcpu=cortex-m7", "-mthumb", "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-aln", f, "-o", os.path.join(d, "a.o")], capture_output=True, text=True, check=True).stdout
    raw = collections.defaultdict(str)
    for l in t.splitlines():
        m = LIST.match(l) or MORE.match(l)
        if m: raw[int(m[1])] += m[3] if m.re is LIST else m[2]
    lines = src.split("\n"); out = []; piece = []; quiet = []; gain = [0., 0.]; label = None
    def flush():
        nonlocal piece, quiet
        if len(piece) > 2:
            last = piece[-1][1][-1]; loop = label is not None and last.id and info(last)[0] == "br" and re.search(r"\s" + re.escape(label) + r"b?\s*$", piece[-1][0][-1]); o, b, a = region(piece, bool(loop), tries, near); gain[0] += b; gain[1] += a; say and say(label, len(piece), bool(loop), b, a); piece = [piece[i] for i in o]
        for x, _ in piece: out.extend(x)
        out.extend(quiet); piece = []; quiet = []
    k = 0
    while k < len(lines):
        l = lines[k]; n = k + 1; c = l.split("@")[0].rstrip() if '"' not in l else l
        if SILENT.match(l) and ".p2align" not in l:
            if not piece: out.append(l)
            k += 1; continue
        if CODE.match(l) and n in raw and not c.strip().startswith("."):
            i = next(MD.disasm(bytes.fromhex(raw[n]), 0), None)
            if i is None or i.id == 0 or i.size != len(raw[n]) // 2: flush(); out.append(l); label = None; k += 1; continue
            if i.mnemonic.startswith("it") and set(i.mnemonic) <= set("ite"):                          # with those it rules
                m = len(i.mnemonic) - 1; t_, I = [l], [i]; k += 1; b = raw[n]
                while m:
                    if not SILENT.match(lines[k]): b += raw[k + 1]; t_.append(lines[k]); m -= 1
                    k += 1
                I = list(MD.disasm(bytes.fromhex(b), 0)); assert len(I) == len(t_), t_; piece.append((t_, I))
                if info(I[-1])[0] == "br" or any(x.mnemonic.startswith(("b", "pop")) and x.group(capstone.arm.ARM_GRP_JUMP) for x in I): flush(); label = None
                continue
            piece.append(([l], [i])); k += 1
            if info(i)[0] == "br" or i.group(capstone.arm.ARM_GRP_JUMP): flush(); label = None
            continue
        flush(); m = re.match(r"^([.\w$]+):", l); label = m[1] if m else label if l.strip().startswith((".p2align", ".align")) else None; out.append(l); k += 1
    flush(); return "\n".join(out), gain
