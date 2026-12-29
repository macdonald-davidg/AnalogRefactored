#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""The recovery screen of our own updater. No picture is kept: only the letters it uses, two bits a point, and the lines of text (screen.txt).
  picture.py [--png OUT.png]      writes gen/screen.h; the PNG is drawn from the same bytes by the same rules as screen.c
Letters: Barlow Condensed, Copyright 2017 The Barlow Project Authors, SIL Open Font License 1.1."""
import os, sys
from PIL import Image, ImageDraw, ImageFont
H = os.path.dirname(os.path.abspath(__file__)); F = os.path.join(H, "../../fonts/BarlowCondensed-"); Q = 8; W, HGT = 480, 272
INKS = {"orange": 0xFFA62B, "ink": 0xF4F1E8, "soft": 0xAEB6B8, "red": 0xFF6B5E}; BG = 0x0D1012; SIZES = {"big": ("Bold", 44), "text": ("SemiBold", 23)}


def main():
    rows = [l.rstrip("\n").split("|") for l in open(f"{H}/screen.txt") if l.strip() and l[0] != "#"]; bits = bytearray(); tabs = {}
    for k, (w, px) in SIZES.items():
        f = ImageFont.truetype(f"{F}{w}.ttf", px * Q); t = {}
        for c in sorted({c for r in rows if r[1] == k for c in r[4]}):
            x0, y0, x1, y1 = f.getbbox(c, anchor="ls"); x0, y0, x1, y1 = x0 // Q, y0 // Q, -(-x1 // Q), -(-y1 // Q); gw, gh = (x1 - x0, y1 - y0) if c != " " else (0, 0); p = []
            if gw: im = Image.new("L", (gw * Q, gh * Q), 0); ImageDraw.Draw(im).text((-x0 * Q, -y0 * Q), c, font=f, fill=255, anchor="ls"); p = [min(3, (v * 3 + 127) // 255) for v in im.resize((gw, gh), Image.BOX).tobytes()]
            p += [0] * (-len(p) & 3); t[c] = (gw, gh, x0, y0, round(f.getlength(c) * 4 / Q), len(bits)); bits += bytes(p[i] | p[i + 1] << 2 | p[i + 2] << 4 | p[i + 3] << 6 for i in range(0, len(p), 4))
        tabs[k] = t
    wide = lambda r: sum(tabs[r[1]][c][4] for c in r[4]) / 4
    for r in rows: assert 20 + wide(r) <= W - 12, (r[4], wide(r))
    o = "/* SPDX-FileCopyrightText: 2026 David G MacDonald */\n/* SPDX-FileCopyrightText: 2017 The Barlow Project Authors */\n/* SPDX-License-Identifier: GPL-3.0-or-later AND OFL-1.1 */\n/* written by picture.py. Letters: Barlow Condensed, Copyright 2017 The Barlow Project Authors, SIL Open Font License 1.1 */\ntypedef struct { char c; uint8_t w, h; int8_t x, y; uint8_t step; uint16_t at; } letter_t;          /* step: quarters of a point */\n"
    for k, t in tabs.items(): o += f"static const letter_t L_{k}[] = {{ " + ", ".join("{ %d, %d, %d, %d, %d, %d, %d }" % (ord(c), *g) for c, g in t.items()) + " };\n"
    o += f"static const uint8_t LETTERS[{len(bits)}] = {{ {','.join(map(str, bits))} }};\nenum {{ {', '.join('T_' + r[0] for r in rows)}, TEXTS }};\nstatic const struct {{ const letter_t *of; uint8_t n; uint32_t ink; uint8_t y; const char *s; }} TEXT[TEXTS] = {{\n" + "".join(f'    {{ L_{r[1]}, {len(tabs[r[1]])}, {INKS[r[2]]:#x}, {r[3]}, "{r[4]}" }},\n' for r in rows) + "};\n"
    os.makedirs(f"{H}/gen", exist_ok=True); open(f"{H}/gen/screen.h", "w").write(o); n = sum(map(len, tabs.values())); print(f"{n} letters, {len(bits)} bytes of points, {8 * n} of table, {sum(len(r[4]) + 1 for r in rows)} of text")
    if "--png" in sys.argv:
        views = [("ready", None), ("busy", .45), ("again", None), ("ready", None)]; out = Image.new("RGB", (2 * W + 8, 2 * HGT + 8), (90, 90, 90))
        for i, (state, bar) in enumerate(views):
            im = Image.new("RGB", (W, HGT), (BG >> 16, BG >> 8 & 255, BG & 255)); px = im.load()
            for r in rows:
                if r[0] not in ("title", "sub", "warn1", "warn2", "leave", state, ("", "", "damaged", "tries")[i]): continue
                x = 80; ink = INKS[r[2]]
                for c in r[4]:
                    w, h, gx, gy, st, at = tabs[r[1]][c]
                    for j in range(w * h):
                        k = bits[at + (j >> 2)] >> 2 * (j & 3) & 3; k and px.__setitem__((x // 4 + gx + j % w, int(r[3]) + gy + j // w), tuple(((BG >> s & 255) * (3 - k) + (ink >> s & 255) * k + 1) // 3 for s in (16, 8, 0)))
                    x += st
            if bar is not None: g = ImageDraw.Draw(im); g.rectangle((20, 150, 459, 161), fill=(0x3A, 0x44, 0x48)); g.rectangle((20, 150, 19 + int(440 * bar), 161), fill=(0xFF, 0xA6, 0x2B))
            out.paste(im, (i % 2 * (W + 8), i // 2 * (HGT + 8)))
        out.save(sys.argv[sys.argv.index("--png") + 1])


if __name__ == "__main__": main()
