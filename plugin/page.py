#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""The plugin's page as one file with its lettering inside: page.py OUT.html [FONT_DIR]"""
import base64, os, re, sys
H = os.path.join(os.path.dirname(os.path.abspath(__file__)), "ui"); F = sys.argv[2] if len(sys.argv) > 2 else os.path.join(H, "../../fonts"); rd = lambda n: open(os.path.join(H, n), encoding="utf-8").read()
css = lambda m: "<style>\n" + re.sub(r'url\("fonts/([^"]+)"\)', lambda f: "url(data:font/ttf;base64," + base64.b64encode(open(os.path.join(F, f[1]), "rb").read()).decode() + ")", rd(m[1])) + "</style>"
def script(m): s = rd(m[1]); assert "</script" not in s.lower(), m[1]; return "<script>\n" + s + "</script>"
t = re.sub(r'<link rel="stylesheet" href="([^"]+)">', css, rd("index.html")); t = re.sub(r'<script src="([^"]+)"></script>', script, t); open(sys.argv[1], "w", encoding="utf-8").write(t); print(os.path.basename(sys.argv[1]), len(t.encode()), "bytes")
