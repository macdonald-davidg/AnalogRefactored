#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Every function defined in a C file, wherever on a line it stands: for the contracts.   functions(text) -> [(name, start, brace, end, head)]; start: the first character of the definition, brace: its {, end: behind its }.
Knows: several functions on a line; functions made by a macro (MAKERS); names put together by a macro (CPT(CK, x) -> CK_x); braces opened differently under #if and #else (each branch is counted from where the #if stood)."""
import re
KEY = {"if", "for", "while", "switch", "return", "sizeof", "do", "else", "asm", "__asm", "__attribute__", "defined"}
MAKERS = re.compile(r"\b(GET|SET|PIECE|LOOP)\s*\(\s*([A-Za-z_]\w*)")              # macros that make a whole function; its name is their first argument


def blank(s):                                                            # the same length, with comments, strings and lines of the preprocessor as spaces
    o = list(s)
    def out(a, b):
        for i in range(a, b):
            if o[i] != "\n": o[i] = " "
    for m in re.finditer(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])+\'', s, re.S): out(*m.span())
    t = "".join(o)
    for m in re.finditer(r"^[ \t]*#(?:[^\n\\]|\\.|\\\n)*", t, re.M | re.S): out(*m.span())
    return "".join(o)


def turns(s):                                                            # where a branch of the preprocessor begins or ends
    o = {}; c = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m[0]), s, flags=re.S)
    for m in re.finditer(r"^[ \t]*#[ \t]*(if|ifdef|ifndef|else|elif|endif)\b", c, re.M): o[m.start()] = m[1]
    return o


def functions(s):
    t = blank(s); at = turns(s); out = []; n = len(t); last = 0
    def step(i, d, st):                                                  # the depth behind character i
        k = at.get(i)
        if k in ("if", "ifdef", "ifndef"): st.append(d)
        elif k in ("else", "elif") and st: d = st[-1]
        elif k == "endif" and st: st.pop()
        return d + (t[i] == "{") - (t[i] == "}")
    i = 0; depth = 0; st = []
    while i < n:
        c = t[i]
        if depth == 0 and c in "GSPL" and (i == 0 or not (t[i - 1].isalnum() or t[i - 1] == "_")) and (m := MAKERS.match(t, i)):
            d = 0; e = t.index("(", i)
            while e < n:
                d += (t[e] == "(") - (t[e] == ")"); e += 1
                if not d: break
            out.append((m[2], i, i, e, " ".join(s[i:e].split())[:160])); i = last = e; continue
        if c == "{" and depth == 0:
            h = t[last:i]; name = None; k = i - 1
            while k >= last and t[k].isspace(): k -= 1
            if k >= last and t[k] == ")":
                d = 0; q = k
                while q >= last:
                    d += (t[q] == ")") - (t[q] == "(")
                    if not d: break
                    q -= 1
                m = re.search(r"\bCPT\s*\(\s*(\w+)\s*,\s*(\w+)\s*\)\s*$|\bCF_\s*\(\s*(\w+)\s*\)\s*$", t[last:q]); name = (f"CF_{m[3]}" if m[3] else f"{m[1]}_{m[2]}") if m else (m := re.search(r"([A-Za-z_]\w*)\s*$", t[last:q])) and m[1]
                if not name and (m := re.match(r"\s*(?:__attribute__\s*\(\((?:[^()]|\([^()]*\))*\)\)\s*|static\s+|INL\s+)*[\w ]*?[ *]([A-Za-z_]\w*)\s*\(", h)): name = m[1]          # brackets that differ from branch to branch
            if name and name not in KEY and not re.search(r"(?<![=!<>])=(?!=)", h):
                a = last
                while a < i and t[a].isspace(): a += 1
                e = i; d = 0; sub = list(st)
                while e < n:
                    d = step(e, d, sub) if e != i else 1; d = 0 if t[e] == "}" and t[e - 1] == "\n" else d; e += 1          # a } at the very left ends a function, whatever the branches did
                    if not d and t[e - 1] == "}":
                        z = [p for p in at if p >= e]                    # another branch may close it once more
                        break
                out.append((name, a, i, e, " ".join(t[a:i].split()))); st = sub; i = last = e; continue
        new = step(i, depth, st);
        if depth == 0 and c == ";": last = i + 1
        depth = 0 if c == "}" and (not i or t[i - 1] == "\n") else max(0, new); i += 1
        if depth == 0 and c == "}":
            j = i
            while j < n and t[j].isspace(): j += 1
            if not (j < n and (t[j] in ";,=" or t[j].isalpha() or t[j] == "_")): last = i
    return out
