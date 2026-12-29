# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Netlist pieces that several fuzz circuits share: a transistor stage with feedback from collector to base, with or without diodes, and the last stage.
base(): what the next stage's base looks like while its diodes rest, a stand-in only the module has (the reference joins the real stages): the feedback parts divided by the stage's gain."""


def base(r, rb, rf, cf, rc, re, h, node="z"):
    a = f"(0.55*{rc}/({re}+0.06))"; return f"~R {node} zb {r}\n~R zb 0 par(par({rf}/{a},{rb}),{h}*({re}+0.06))\n~C zb 0 {cf}*{a}\n"


def gain(cin, rin, rb, rf, cf, rc, re, h, rail="VA", ce="", clip="", out=""):
    """IN - cin - rin - base; rb to ground, rf and cf collector to base, rc to the rail, re (ce across it); clip = (series cap, one diode, other diode)"""
    n = f"C IN a {cin}\nR a b {rin}\nR b 0 {rb}\nR c b {rf}\nC c b {cf}\nR {rail} c {rc}\nR e 0 {re}\nQ c b e N {h}\n" + (f"C e 0 {ce}\n" if ce else "")
    if clip: n += f"C b h {clip[0]}\n" + (f"DP h c {clip[1]}\n" if len(clip) == 2 else f"D h c {clip[1]}\nD c h {clip[2]}\n")
    return n + out


def pot(c, p, top, low, cn, nxt):
    """collector - c - pot (top part, lower part with its resistor) - wiper w, and what the next stage takes"""
    return f"C c t {c}\nR t w {p}*(1-{top})\nR w 0 {p}*{top}+{low}\n~C w z {cn}\n" + nxt


def load(c, nxt): return f"~C c z {c}\n" + nxt


def last(cin, r1, r2, rc, re, co, vol, h, rail="VA", node="x", ce=""):
    return f"C {node} b {cin}\nR {rail} b {r1}\nR b 0 {r2}\nR {rail} c {rc}\nR e 0 {re}\n{ce}Q c b e N {h}\nC c o {co}\nR o out {vol[0]}*(1-{vol[1]})\nR out 0 {vol[0]}*{vol[1]}\n"


def joined(stages, what="the whole circuit"):
    """the stages of a chain as one stage, solved together: the stand-ins go (not the last one's), stage n's nodes get its number, its IN is the node before. Exact, but dearer"""
    net, inp = "", "IN"
    for i, st in enumerate(stages):
        m = lambda q: inp if q == "IN" else q if q == "0" or q.startswith("V") or q == "out" else "suvwxyz"[i] + q
        for l in st["net"].splitlines():
            t = l.split()
            if not t or t[0][0] == "~" and i < len(stages) - 1: continue
            c = 3 if t[0].lstrip("~")[:1] in "QJ" or t[0] in ("OA", "OS") else 2; net += " ".join([t[0], *map(m, t[1:1 + c]), *t[1 + c:]]) + "\n"
        inp = m(st["out"])
    return [dict(what=what, out=inp, net=net)]
