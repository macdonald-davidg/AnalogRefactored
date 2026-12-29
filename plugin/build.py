#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Builds the plugin's parts into out/plugin.
  build.py fx [--jobs N]            every effect: C -> WebAssembly -> C again, a table of them, the data (cabinets, captures)
  build.py bundle                   the plugin for Windows: out/plugin/out/win-VERSION
  build.py linux OUT.so SRC... | win OUT.dll SRC... [-- FLAGS]      links the effects with the given sources
Needs: zig (python -m pip install ziglang), and in the folder PLUGIN_DEP (default out/plugin/dep) wabt 1.0.42 and the interfaces: docs/PLUGIN.md."""
import glob, hashlib, json, os, re, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
H = os.path.dirname(os.path.abspath(__file__)); G = os.path.dirname(H); R = os.environ.get("PLUGIN_OUT", G + "/out/plugin"); O = R + "/fx"; DEP = os.environ.get("PLUGIN_DEP", R + "/dep"); W = DEP + "/wabt"; ZIG = [sys.executable, "-m", "ziglang"]; sys.path[:0] = [p for p in (G,) if p not in sys.path]
import importlib; cabinets, effects_, image, editor = (importlib.import_module("build." + n) for n in ("cabinets", "effects", "image", "editor")); SOUND = importlib.import_module("build.tools").SOUND          # the folder build/ of this repository, not this file
SYMS = {"cabs": ["cab_table", "cab_ir"], "nam": ["cap_library", "cap_store"]}; FULL = {"glassy_drive", "touch_amp", "mid_drive"}          # these play in their full builds here, the pedal has lighter ones


def catalog():
    """what the plugin offers, in the shape of the editor's catalog: every effect of data/effects.json with its knobs"""
    editor.catalog(); t = open(G + "/editor/catalog.js", encoding="utf-8").read(); i = t.index("const c = {") + 10; j = t.index("\nif (typeof module"); s = re.sub(r"(?m)^(slots|formats|drums|cabs|stock|effects): ", r'"\1": ', t[i:j].rstrip(";")); c = json.loads(s); return dict(e=c["effects"], f=c["formats"], s=c["slots"], c=c["cabs"])


def one(a):
    k, src, defs, need = a; d = f"{O}/{k}"; os.makedirs(d, exist_ok=True); D = ["-D" + x for x in defs] + ([f'-DNETS="{os.path.join(SOUND, need)}"'] if need else [])
    dep = subprocess.run(["gcc", "-MM", *D, src], capture_output=True, text=True, check=True).stdout.replace("\\\n", " ").split(":", 1)[1].split(); mark = hashlib.sha256(b"4" + repr(D).encode() + b"".join(open(f, "rb").read() for f in dep) + open(H + "/glue.c", "rb").read() + open(H + "/board.h", "rb").read()).hexdigest()
    if os.path.exists(d + "/mark") and open(d + "/mark").read() == mark: return k, 0, ""
    x = ["-Wl,--export=" + s for s in ["ctl", "proc", "__heap_base", *SYMS.get(k, [])]]
    r = subprocess.run([*ZIG, "cc", "--target=wasm32-freestanding", "-O2", "-w", "-ffp-contract=off", "-fno-math-errno", "-fno-builtin-memset", "-mbulk-memory", "-mnontrapping-fptoint", "-nostdlib", *D, "-Wl,--no-entry", *x, "-Wl,--import-symbols", "-Wl,-z,stack-size=262144", "-o", d + "/m.wasm", src], capture_output=True, text=True)
    if r.returncode: return k, 1, r.stderr[-400:]
    r = subprocess.run([W + "/bin/wasm2c", "--module-name=fx" + k, "-o", f"{d}/fx{k}.c", d + "/m.wasm"], capture_output=True, text=True)
    if r.returncode: return k, 2, r.stderr[-400:]
    c = open(f"{d}/fx{k}.c").read(); h = open(f"{d}/fx{k}.h").read(); c = c.replace(f'#include "fx{k}.h"', f'#include "fx{k}.h"\n#define w2c_env_fmaf(e, a, b, c) __builtin_fmaf(a, b, c)\n#define w2c_env_fma(e, a, b, c) __builtin_fma(a, b, c)', 1); open(f"{d}/fx{k}.c", "w").write(c)
    imp = set(re.findall(r"w2c_env_(\w+)\(", h)) - {"fmaf", "fma"}; n = lambda f: re.search(rf"w2c_fx{k}_{f}\(w2c_fx{k}\*([^)]*)", h)[1].count(",")
    if imp: return k, 3, f"needs {imp}"
    t = open(H + "/glue.c").read(); sy = " ".join(f"if (n == {i}) return *w2c_fx{k}_{s.replace('_', '0x5F', 1) if s[0] == '_' else s}(&u->m);" for i, s in enumerate(SYMS.get(k, [])))
    for a, b in (("@K@", k), ("@ENV@", str(int("struct w2c_env*" in h))), ("@NCTL@", str(n("ctl"))), ("@NPROC@", str(n("proc"))), ("@SYMS@", sy)): t = t.replace(a, b)
    open(d + "/glue.c", "w").write(t); open(d + "/mark", "w").write(mark); return k, 0, ""


q = lambda s: '"' + s.replace("\\", "\\\\").replace('"', '\\"') + '"'
def table(C, names):
    """fx_table.c: what board.h calls FX"""
    o = ['/* written by build.py */\n#include "board.h"\n']; lists = {}; rows = []
    def lst(l):
        t = tuple(l)
        if t not in lists: lists[t] = f"L{len(lists)}"; o.append(f"static const char *const {lists[t]}[] = {{ {', '.join(map(q, t))} }};\n")
        return lists[t]
    for e, k in names:
        kn = []
        for n, lo, hi, st, dv, ix, fm, pair, part, l, _ in e["knobs"]:
            f = C["f"].get(str(fm)); base = int(lo)
            if e.get("voices") and n == "Voice": l = [v[0] for v in e["voices"]]
            elif not l and f and f[0] == "list": l = [f[1][min(base + i, len(f[1]) - 2)] for i in range(int(hi - lo) + 1)]
            kn.append(f"    {{ {q(n)}, {lo!r}f, {hi!r}f, {st!r}f, {dv!r}f, {ix}, {pair}, {part}, {q(f[1][0] if f and f[0] == 'printf' else '%.0f')}, {lst(l) if l else 0}, {len(l) if l else 0} }},\n".replace("0f,", "0f,"))
        fl = lambda s: re.sub(r"(?<![\w.\"])(-?\d+)f\b", r"\1.0f", s); o.append(f"static const bknob_t K_{k}[] = {{\n" + "".join(map(fl, kn)) + "};\n"); o.append(f"void *fx_{k}_make(void), fx_{k}_drop(void *), fx_{k}_ctl(void *, const float *, uint32_t), fx_{k}_proc(void *, float *, const float *, const float *, int, uint32_t); uint32_t fx_{k}_room(void *, uint32_t), fx_{k}_sym(void *, int); char *fx_{k}_mem(void *);\n")
        rows.append(f"  {{ 0x{e['id']:08x}, {q(e['key'])}, {q(e['name'])}, {C['s'].index(e['slot'])}, {len(kn)}, K_{k}, fx_{k}_make, fx_{k}_drop, fx_{k}_ctl, fx_{k}_proc, fx_{k}_room, fx_{k}_mem, fx_{k}_sym }},\n")
    caps = next(e for e in C["e"] if e["key"] == "nam")["caps"]; o.append("const fx_t FX[] = {\n" + "".join(rows) + f"}};\nconst int NFX = {len(rows)}, NCAP = {len(caps)};\nconst char *const CABNAME[70] = {{ {', '.join(q(c[1]) for c in C['c'][:70])} }}, *const CAPNAME[] = {{ {', '.join(q(c[0]) for c in caps) or "0"} }};\n"); s = "".join(o); s = s.replace("void *fx_", "void *fx_"); return re.sub(r"void \*(fx_(\w+?)_make)\(void\), fx_\2_drop", r"void *\1(void); void fx_\2_drop", s)


def data():
    """data.S: the cabinet table and the built-in captures"""
    cab, cap = R + "/cabs.bin", R + "/caps.bin"; open(cab, "wb").write(cabinets.table()); open(cap, "wb").write(image.captures())
    return '#if defined(__APPLE__)\n#define S(n) _##n\n.const_data\n#elif defined(_WIN32)\n#define S(n) n\n.section .rdata,"dr"\n#else\n#define S(n) n\n.section .rodata\n#endif\n' + "".join(f".globl S({n})\n.globl S({n}N)\n.balign 16\nS({n}): .incbin \"{f}\"\nS({n}E):\n.balign 4\nS({n}N): .long S({n}E) - S({n})\n" for n, f in (("CABS_", cab), ("CAPS_", cap))) + '#if defined(__linux__)\n.section .note.GNU-stack,"",%progbits\n#endif\n'


def effects(jobs):
    os.makedirs(O, exist_ok=True); C = catalog(); by = {e["id"]: e for e in effects_.load()}; todo = []; names = []
    for e in C["e"]:
        if e.get("none"): continue
        m = by[e["id"]]; k = re.sub(r"[^a-z0-9]", "", m["key"]); k = "n" + k if k[0].isdigit() else k; assert k not in [n for _, n in names], k; todo.append((k, os.path.join(G, "firmware", m["source"]), [] if m["key"] in FULL else [d for d in m["defines"]], m.get("needs"))); names.append((e, k))
    with ThreadPoolExecutor(jobs) as ex: r = list(ex.map(one, todo))
    bad = [x for x in r if x[1]]; print(len(r), "effects,", len(bad), "failed", bad[:5])
    if bad: sys.exit(1)
    open(O + "/table.c", "w").write(table(C, names)); open(O + "/data.S", "w").write(data()); json.dump([k for _, k in names], open(O + "/names.json", "w"))


def objects(target, extra=(), jobs=12):
    """the effects and the table compiled for a target -> list of object files"""
    d = f"{R}/obj-{target}"; os.makedirs(d, exist_ok=True); cc = ["gcc"] if target.startswith("linux") else [*ZIG, "cc", "--target=x86_64-windows-gnu"]; fl = ["-O2", "-w", "-ffp-contract=off", "-fno-math-errno", "-fno-strict-aliasing", *(["-mavx2", "-mfma"] if target.startswith("linux") else ["-mcpu=x86_64_v3"]), "-DWASM_RT_MEMCHECK_BOUNDS_CHECK=1", "-DWASM_RT_USE_MMAP=0", "-DWASM_RT_TRAP_HANDLER=board_trap", "-DWASM_RT_NONCONFORMING_UNCHECKED_STACK_EXHAUSTION=1", f"-I{W}/include", f"-I{W}/share/wabt/wasm2c", f"-I{H}", *extra]; js = []
    for k in json.load(open(O + "/names.json")): js += [(f"{O}/{k}/fx{k}.c", f"{d}/{k}.o", [f"-I{O}/{k}"]), (f"{O}/{k}/glue.c", f"{d}/{k}.g.o", [f"-I{O}/{k}"])]
    js += [(O + "/table.c", d + "/table.o", []), (O + "/data.S", d + "/data.o", []), (f"{W}/share/wabt/wasm2c/wasm-rt-impl.c", d + "/rt.o", []), (f"{W}/share/wabt/wasm2c/wasm-rt-mem-impl.c", d + "/rtm.o", [])]
    def c(j):
        s, o, i = j; m = hashlib.sha256(repr(cc + fl).encode() + open(s, "rb").read() + b"".join(open(x, "rb").read() for x in sorted(glob.glob(os.path.dirname(s) + "/fx*.h"))) + open(H + "/board.h", "rb").read()).hexdigest()          # the headers as well: the glue holds the size of the effect's memory
        if os.path.exists(o) and os.path.exists(o + ".m") and open(o + ".m").read() == m: return None
        r = subprocess.run([*cc, *(f for f in fl if not (s.endswith(".S") and f.startswith("-W"))), *i, "-fPIC" if target.startswith("linux") else "-g0", "-c", "-o", o, s], capture_output=True, text=True)
        if r.returncode: return s + "\n" + r.stderr[-900:]
        open(o + ".m", "w").write(m)
    with ThreadPoolExecutor(jobs) as ex: e = [x for x in ex.map(c, js) if x]
    if e: print(len(e), "did not compile\n" + "\n".join(e[:2])); sys.exit(1)
    return [o for _, o, _ in js], cc, fl


def bundle(version="1.1.2"):
    """out/win-VERSION : Blank Board.vst3 (a folder) and Blank Board (a folder with the .clap), each with Microsoft's WebView2Loader.dll beside it"""
    import shutil
    w = f"{R}/out/win-{version}"; os.makedirs(w, exist_ok=True); D = DEP; subprocess.run([sys.executable, H + "/page.py", w + "/page.html"], check=True); open(w + "/page.S", "w").write(f'.section .rdata,"dr"\n.globl PAGE_\n.globl PAGE_N\nPAGE_: .incbin "{w}/page.html"\nPAGE_E:\n.balign 4\nPAGE_N: .long PAGE_E - PAGE_\n'); o, cc, cf = objects("win"); rs = w + "/o.rsp"; open(rs, "w").write("\n".join(o)); os.makedirs(w + "/inc", exist_ok=True); open(w + "/inc/EventToken.h", "w").write("#pragma once\ntypedef struct EventRegistrationToken { __int64 value; } EventRegistrationToken;\n"); v3 = w + "/Blank Board.vst3/Contents/x86_64-win"; cl = w + "/Blank Board"
    for d in (v3, cl): os.makedirs(d, exist_ok=True); shutil.copy(D + "/wv/build/native/x64/WebView2Loader.dll", d)
    for f, src, inc in ((v3 + "/Blank Board.vst3", "vst3.c", "vst3_c_api"), (cl + "/Blank Board.clap", "clap.c", "clap/include")):
        subprocess.run([*cc, *cf, "-s", "-shared", "-o", f, *(H + "/" + x for x in ("board.c", "plug.c", "window.c", src)), w + "/page.S", "@" + rs, f"-I{w}/inc", f"-I{D}/{inc}", f"-I{D}/wv/build/native/include", "-lole32", "-lshell32", "-lgdi32", "-luser32", "-luuid"], check=True, stderr=subprocess.DEVNULL if "-v" not in sys.argv else None); print(os.path.basename(f), os.path.getsize(f) // 1024, "KB", hashlib.sha256(open(f, "rb").read()).hexdigest()[:12])
        for x in ("board.lib", "board.pdb"): x = os.path.join(os.path.dirname(f), x); os.path.isfile(x) and os.unlink(x)          # what the linker leaves


def main():
    a = sys.argv[1:]
    if a[0] == "bundle": return bundle()
    if a[0] == "fx": effects(int(a[a.index("--jobs") + 1]) if "--jobs" in a else 12); return
    fl = a[a.index("--") + 1:] if "--" in a else []; a = a[:a.index("--")] if "--" in a else a; o, cc, cf = objects({"linux": "linux", "win": "win"}[a[0]]); rs = a[1] + ".rsp"; open(rs, "w").write("\n".join(o)); shared = [] if a[1].endswith((".exe", ".test")) else ["-shared"]
    subprocess.run([*cc, *cf, "-Wall", "-Wextra", *(["-fPIC"] if a[0] == "linux" else []), *shared, "-o", a[1], *a[2:], "@" + rs, *fl, "-lm", *(["-lpthread"] if a[0] == "linux" else [])], check=True); print(a[1], os.path.getsize(a[1]) // 1024, "KB")


if __name__ == "__main__": main()
