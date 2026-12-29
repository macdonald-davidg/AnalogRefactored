#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Every function has a contract, or nothing is built.   contracts.py [--list OUT.md]
Looks at each function defined in *.c here: the comment right above it must hold needs, gives, touches and fails, each with words behind it (loader.h says what they mean)."""
import glob, os, re, sys
H = os.path.dirname(os.path.abspath(__file__)); WORDS = ("needs", "gives", "touches", "fails")
DEF = re.compile(r"^(?!typedef|enum|struct|extern|#|/| |\}|static (?:const )?struct)(?:FIRST )?(?:__attribute__\(\((?:[^()]|\([^()]*\))*\)\) )?(?:static )?(?:const )?[a-z_][\w ]*?\**\s?\**(\w+)\((?!\*)[^;{]*\) ?\{", re.M)


def read():
    out, bad = [], []
    for f in sorted(f for f in glob.glob(H + "/*.c") if not f.endswith("_test.c")):
        s = open(f).read()
        for m in DEF.finditer(s):
            before = s[:m.start()].rstrip("\n"); c = before[before.rfind("/*"):] if before.endswith("*/") and "\n\n" not in s[len(before):m.start()] else ""; k = {w: re.search(rf"^\W*{w}:\s*(.*?)(?=^\W*(?:{'|'.join(WORDS)}):|\*/)", c, re.M | re.S) for w in WORDS}
            miss = [w for w in WORDS if not k[w] or len(k[w][1].strip(" *\n")) < 2]; name = f"{os.path.basename(f)}: {m[1]}"; miss and bad.append(f"{name} lacks {', '.join(miss)}"); head = c.split("needs:")[0].strip("/* \n").replace("\n * ", " ")
            out.append((os.path.basename(f), m[1], s[m.start():m.end()].rstrip("{ "), head, {w: re.sub(r"\s*\n \*\s*", " ", k[w][1]).strip(" *") if k[w] else "" for w in WORDS}))
    return out, bad


def main():
    o, bad = read(); print(f"{len(o)} functions, {len(bad)} without a whole contract"); [print("  " + b) for b in bad]
    if "--list" in sys.argv:
        L = ["# Contracts of our boot loader", "", "Written by `firmware/loader/contracts.py` from the source; change them there. needs: the caller's duty. gives: what holds afterwards. touches: all it changes. fails: what it does when something goes wrong.", ""]; last = ""
        for f, n, d, h, k in o:
            if f != last: L += [f"## {f}", ""]; last = f
            L += [f"### `{d}`", ""] + ([h, ""] if h else []) + [f"- **{w}**: {k[w]}" for w in WORDS] + [""]
        open(sys.argv[sys.argv.index("--list") + 1], "w").write("\n".join(L))
    return not bad


if __name__ == "__main__": sys.exit(not main())
