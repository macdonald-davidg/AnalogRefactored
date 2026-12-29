#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Write gen/font.h: Barlow Condensed (SIL Open Font License 1.1, The Barlow Project Authors) as 4-bit glyphs in the sizes the screens use.
Usage:"""
import os, sys
from PIL import Image, ImageDraw, ImageFont
H = os.path.dirname(os.path.abspath(__file__)); D = sys.argv[1] if len(sys.argv) > 1 else os.path.join(H, "../../fonts")
ALL = [chr(c) for c in range(32, 127)] + list("°µΩ−·…×")
SIZES = [("F16", "SemiBold", 16, ALL), ("F19", "SemiBold", 19, ALL), ("F23", "SemiBold", 23, ALL), ("F28", "Bold", 28, ALL), ("F34", "SemiBold", 34, ALL), ("F44", "Bold", 44, ALL), ("F72", "Bold", 68, list("ARacdefglnort")), ("F124", "Bold", 124, list("#-0123456789ABCDEFG"))]
Q = 8                                                   # drawn eight times as large, then averaged: the font's own hints close the dot of the i
bits, tabs, total = [], [], 0
for name, w, px, chars in SIZES:
    f = ImageFont.truetype(os.path.join(D, f"BarlowCondensed-{w}.ttf"), px * Q); asc, desc = f.getmetrics(); rows = []; cap = round(-f.getbbox("H", anchor="ls")[1] / Q)
    for c in sorted(chars):
        x0, y0, x1, y1 = f.getbbox(c, anchor="ls"); x0, y0, x1, y1 = x0 // Q, y0 // Q, -(-x1 // Q), -(-y1 // Q); gw, gh = max(0, x1 - x0), max(0, y1 - y0); off = len(bits)
        if gw and gh:
            im = Image.new("L", (gw * Q, gh * Q), 0); ImageDraw.Draw(im).text((-x0 * Q, -y0 * Q), c, font=f, fill=255, anchor="ls"); im = im.resize((gw, gh), Image.BOX); px4 = [min(15, (v * 15 + 127) // 255) for v in im.tobytes()]
            for y in range(gh):
                r = px4[y * gw:(y + 1) * gw] + [0] * (gw & 1); bits += [r[i] | r[i + 1] << 4 for i in range(0, len(r), 2)]
        rows.append(f"{{{ord(c)},{gw},{gh},{x0},{y0},{round(f.getlength(c) * 16 / Q)},{off}}}")
    tabs.append((name, rows, asc, desc, cap)); total += len(rows)
with open(os.path.join(H, "gen", "font.h"), "w") as o:
    o.write("/* SPDX-FileCopyrightText: 2017 The Barlow Project Authors */\n/* SPDX-License-Identifier: OFL-1.1 */\n/* written by gen_font.py. Barlow Condensed, Copyright 2017 The Barlow Project Authors, SIL Open Font License 1.1 */\ntypedef struct { unsigned short c; unsigned char w, h; short x, y; unsigned short adv; unsigned off; } glyph_t;\ntypedef struct { const glyph_t *g; short n, cap; } font_t;\n")
    o.write(f"static const unsigned char GBITS[{len(bits)}] = {{\n" + ",\n".join(",".join(map(str, bits[i:i + 48])) for i in range(0, len(bits), 48)) + "};\n")
    for n, rows, a, d, cap in tabs: o.write(f"static const glyph_t G_{n}[] = {{{','.join(rows)}}};\nstatic const font_t {n} = {{ G_{n}, {len(rows)}, {cap} }};\n")
print(f"{total} glyphs, {len(bits)} bytes of pictures")
