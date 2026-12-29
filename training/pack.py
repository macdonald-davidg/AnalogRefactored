#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Trained amps (fit.py) -> tables for the AMP modules: `pack.py OUT.h LABEL=FIT.npz ...` (pass on only what the captures' makers allow).
Weights as 16-bit numbers with one scale per gate and per unit; the loudness of each voice is matched on a guitar clip at the middle of its Gain, and of a voice with one capture over all of it."""
import os, sys
import numpy as np
sys.path[:0] = [os.path.dirname(os.path.abspath(__file__))]
FS = 44100


def load(p):
    z = np.load(p); h = int(z["hidden"]); assert "kind" in z.files and int(z["rows"]) == 3 and int(z["groups"]) == 1, p + ": not a tied network (fit.py)"; w = {k: z["w_" + k].astype(np.float64) for k in ("W", "wx", "wc", "b", "o", "ob", "dry", "fir")}
    o = w["W"][2 * h:]; slim = not np.count_nonzero(o - np.diag(np.diag(o)))        # the output gate sees only its own unit (fit.py --diag o)
    return dict(h=h, rows=2 if slim else 3, ih=np.concatenate([w["wx"][:, None], w["wc"]], 1), hh=w["W"], b=w["b"], o=w["o"], ob=float(w["ob"][0]), dry=float(w["dry"][0]), fir=w["fir"], scale=float(z["scale"]), c=z["c"], esr=z["esr"], esr2=z["esr2"], files=list(z["files"]))


def run(n, x, c):
    """float64 reference; x: batch x time, c: batch x knobs"""
    H = n["h"]; B = len(x); h = np.zeros((B, H)); s = np.zeros((B, H)); y = np.zeros(x.shape); base = n["b"] + c @ n["ih"][:, 1:].T; wx, W = n["ih"][:, 0], n["hh"].T; sg = lambda v: 1 / (1 + np.exp(-v))
    for t in range(x.shape[1]):
        a = base + x[:, t:t + 1] * wx + h @ W; f, g, o = sg(a[:, :H]), np.tanh(a[:, H:2 * H]), a[:, 2 * H:]; s = f * s + (1 - f) * g; h = sg(o) * np.tanh(s); y[:, t] = h @ n["o"] + n["ob"] + n["dry"] * x[:, t]
    return np.stack([np.convolve(v, n["fir"])[:len(v)] for v in y]) * n["scale"]


def q16(a, axis):
    """-> int16 numbers, scales"""
    k = np.maximum(np.abs(a).max(axis), 1e-9) / 32767; return np.round(a / np.expand_dims(k, axis)).astype(int), k


LOW = {}          # voice -> dB in front of a voice made from one capture at Gain 0, where 20 less does not make it clean: LABEL@-45=FIT.npz


def fields(n, g, nm=""):
    """one network as the module wants it: whole numbers with their scales; g: a guitar clip, for the loudness. H: units, W in the order of the inner loop"""
    from material import loud
    H = n["h"]; mid = np.median(n["c"], 0); lv = loud(run(n, g[None], mid[None])[0]) - loud(g); nc = n["c"].shape[1]; w, kw = q16(n["hh"][:n["rows"] * H], 1); dg, kd = q16(np.diag(n["hh"][2 * H:])[None], 1); i3 = np.zeros((3 * H, 3)); i3[:, :1 + nc] = n["ih"]; ii, ki = q16(i3, 0); b, kb = q16(n["b"][None], 1); ow, ko = q16(n["o"][None], 1)
    one = len(n["c"]) == 1; dv = np.array([LOW.get(nm, -20.), 0., 20.]) if one else np.zeros(3); dr = np.interp(np.arange(9) / 4, [0, 1, 2], dv); mk = np.zeros(9)   # one capture: Gain is the network's input level; make: dB behind it at Gain 0, 12.5 ... 100, so that the guitar gets 3 dB louder over the travel
    if one: y = run(n, np.clip(g[None] * 10 ** (dr[:, None] / 20), -4, 4), np.repeat(mid[None], 9, 0)); mk = np.array([lv - loud(v) + loud(g) + 1.5 * d / 20 for v, d in zip(y, dr)])
    # order for the inner loop: gates apart, four units at a time, then the source unit
    W = np.concatenate([w[r:r + 4].T.ravel() for r in range(0, n["rows"] * H, 4)]); lo, hi = np.zeros(2), np.zeros(2); lo[:nc], hi[:nc] = n["c"].min(0), n["c"].max(0)
    return dict(H=H, kw=kw, ki=ki, kb=kb[0], ko=ko[0], kd=kd[0], fir=n["fir"] * n["scale"], dry=n["dry"], ob=n["ob"], lo=lo, hi=hi, level=10 ** ((3 - lv) / 20), make=mk, drive=dv, one=int(one), rows=n["rows"], w=W, d=dg.ravel(), ii=ii, b=b.ravel(), o=ow.ravel(), lv=lv)


def main():
    from material import guitar
    for i, a in enumerate(sys.argv[2:], 2):
        l, _, r = a.partition("="); nm, _, d = l.partition("@")
        if d: LOW[nm] = float(d); sys.argv[i] = nm + "=" + r
    nets = [(a.split("=", 1)[0], load(a.split("=", 1)[1])) for a in sys.argv[2:]]; HM = max(n["h"] for _, n in nets); K = len(nets[0][1]["fir"]); assert all(n["h"] in (12, 16) and len(n["fir"]) == K for _, n in nets); g = guitar(6); f = lambda v: "{ " + ", ".join(f"{q:.8g}f" if "." in f"{q:.8g}" or "e" in f"{q:.8g}" else f"{q:.8g}.0f" for q in np.ravel(v)) + " }"; I = lambda v: "{ " + ", ".join(map(str, np.ravel(v))) + " }"
    for nm, n in nets:                                               # a network can hum by itself without any input (Small American in 1.1.0: 22 kHz at -38 dB): such a one is trained again with another --seed
        for c in np.unique(np.stack([n["c"].min(0), np.median(n["c"], 0), n["c"].max(0)]), axis=0):
            for a in (0., 1e-3): y = run(n, a * np.sin(2 * np.pi * 110 / 44100 * np.arange(33075))[None], c[None])[0][-16384:]; Y = np.abs(np.fft.rfft(y * np.hanning(len(y)))) ** 2; h = 10 * np.log10(Y[len(Y) * 2 // 3:].sum() / (len(y) ** 2 / 8) + 1e-20); assert h < -75, f"{nm}: hums by itself, {h:.0f} dB above 15 kHz with {'silence' if not a else 'a very quiet note'}"
    with open(sys.argv[1], "w") as o:
        o.write(f"/* written by training/pack.py */\n#define NV {len(nets)}\n#define HU {HM}\n#define WR {max(n['rows'] for _, n in nets)}\n#define NFIR {K}\nstatic const struct {{ float kw[WR * HU], ki[3], kb, ko, kd, fir[NFIR], dry, ob, lo[2], hi[2], level, make[9], drive[3]; int one, hu, rows; int16_t w[HU * HU * WR], d[HU], in[3][3 * HU], b[3 * HU], o[HU]; }} net[NV] = {{\n")
        for nm, n in nets:
            q = fields(n, g, nm); I3 = q["ii"]; e8 = lambda k: f"{q[k]:.8g}f"
            o.write(f"    {{ {f(q['kw'])}, {f(q['ki'])}, {e8('kb')}, {e8('ko')}, {e8('kd')}, {f(q['fir'])}, {e8('dry')}, {e8('ob')}, {f(q['lo'])}, {f(q['hi'])}, {q['level']:.6g}f, {f(q['make'])}, {f(q['drive'])}, {q['one']}, {q['H']}, {q['rows']},\n      {I(q['w'])}, {I(q['d'])},\n      {{ {I(I3[:, 0])}, {I(I3[:, 1])}, {I(I3[:, 2])} }}, {I(q['b'])}, {I(q['o'])} }},   /* {nm} */\n"); print(f"   {nm:18} hidden {q['H']}{' slim' if n['rows'] == 2 else ''}, {len(n['files'])} captures, error energy on unseen playing: mean {n['esr'].mean() * 100:.1f} %, guitar {n['esr'][:, 3:].mean() * 100:.1f} %; level {q['lv']:+.1f} dB against the guitar")
        o.write("};\n")


if __name__ == "__main__": main()
