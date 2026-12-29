# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""The editor's catalog (from data/) and the editor as one HTML file, lettering, boot loader and rescue programs inside."""
import base64, importlib.util, json, os, re, zlib
from . import cabinets, effects, image, tools
ED = os.path.join(tools.ROOT, "editor"); rd = lambda n: open(os.path.join(ED, n), encoding="utf-8").read(); data = lambda n: json.load(open(os.path.join(tools.ROOT, "data", n), encoding="utf-8"))


def captures():
    """name and words of each built-in capture"""
    p = image.captures(); words = data("catalog.json")["captures"]; n = [p[i:i + image.CAPTURE][16:40].split(b"\0")[0].decode("latin1") for i in range(0, len(p), image.CAPTURE)]; return [[x, words.get(x, "")] for x in n]


def catalog():
    """editor/catalog.js: everything there is to play, with words about it; the editor and the plugin read it"""
    E = effects.load(); C = data("catalog.json"); caps = captures(); out = []; js = lambda v: json.dumps(v, separators=(",", ":"), ensure_ascii=False)
    for e in E:
        k = [[q["name"], q["min"], q["max"], q["step"], q["start"], q["place"], q["format"], q["pair"], int(q["part"]), q["values"] or 0, q["help"]] for q in e["knobs"]]; o = dict(id=e["id"], slot=e["slot"], key=e["key"], name=e["name"], model=e["kind"], text=e["text"], cpu=e["load"], circuit=int(e["how"] in ("circuit", "own_circuit")), knobs=k); e.get("hint") and o.update(hint=e["hint"], **(dict(own=1) if e.get("own") else {})); [o.__setitem__(n, e[n]) for n in ("late", "group", "voices", "presets") if n in e]
        if not e.get("source"): o["none"] = 1
        if e.get("captures"): o["caps"] = caps; k[0][2] = 10 + len(caps); k[0][4] = min(k[0][4], k[0][2])
        out.append(o)
    cabs = [[cabinets.BASE + i, n, " x ".join(z.split("x")) + '"' if "x" in z else z, t] for i, (n, z, t) in enumerate(cabinets.names())] + [[0x0A100000 + i, f"User IR {i + 1}", "Yours", "A place for an impulse response of your own."] for i in range(20)]
    s = "// written by build/editor.py from data/; do not edit. knobs: name, min, max, step, start, place, format, pair (1t: note values when knob t is on; 2t: this is the Sync of knob t), 1 = a part value (0 is as built), names of the positions, what it does\n(function (g) { const c = {\nslots: " + js(effects.SLOTS) + ",\nformats: " + js(C["formats"]) + ",\ndrums: " + js(C["drums"]) + ",\ncabs: [\n" + ",\n".join(map(js, cabs)) + "\n],\nstock: {},\neffects: [\n" + ",\n".join(map(js, out)) + "\n] };\nif (typeof module === 'object') module.exports = c; else g.CATALOG = c; })(this);\n"
    open(os.path.join(ED, "catalog.js"), "w", encoding="utf-8").write(s); return len(out)


def loader():
    """the boot loader's own build, as a module"""
    s = importlib.util.spec_from_file_location("loader_build", os.path.join(tools.FW, "loader", "build.py")); L = importlib.util.module_from_spec(s); s.loader.exec_module(L); return L


def make(out):
    n = catalog(); font = lambda m: "url(data:font/ttf;base64," + base64.b64encode(open(os.path.join(tools.ROOT, "fonts", m[1]), "rb").read()).decode() + ")"; t = rd("index.html").replace('<link rel="stylesheet" href="style.css">', "<style>\n" + re.sub(r'url\("fonts/([^"]+)"\)', font, rd("style.css")) + "</style>")
    L = loader(); u, boot, *_ = L.build(); up, settings = L.rescue(u); pack = lambda b: base64.b64encode(zlib.compress(bytes(b), 9)[2:-4]).decode(); files = {"version": L.VERSION, **{k: pack(b) for k, b in (("settings", settings), ("updater", up), ("start", L.start_trial(True)), ("boot", boot))}}
    t = t.replace('<script src="fwpage.js">', "<script>RESCUE.files = " + json.dumps(files) + ';</script>\n<script src="fwpage.js">')
    def script(m): s = rd(m[1]); assert "</script" not in s.lower(), m[1]; return "<script>\n" + s + "</script>"
    t = re.sub(r'<script src="([^"]+)"></script>', script, t); open(out, "w", encoding="utf-8").write(t); print(f"{n} entries in the catalog\n{out}", len(t.encode()), "bytes")
