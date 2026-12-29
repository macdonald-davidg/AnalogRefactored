#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""gen/tuner_fir.h: the tuner's decimation filter and its table for looking between two points"""
import math, os
from scipy import signal
H = os.path.dirname(os.path.abspath(__file__)); os.makedirs(H + "/gen", exist_ok=True); h = signal.firwin(96, 2700, window=("kaiser", 8), fs=44100); h /= h.sum(); rows = []
for e in range(8):
    w = [(math.sin(math.pi * x) / (math.pi * x) if abs(x) > 1e-12 else 1) * (.5 + .5 * math.cos(math.pi * x / 8.5)) for x in (j - 7 - e / 8 for j in range(16))]; rows.append("{" + ",".join("%.8ef" % (v / sum(w)) for v in w) + "}")
open(H + "/gen/tuner_fir.h", "w").write("/* SPDX-FileCopyrightText: 2026 David G MacDonald */\n/* SPDX-License-Identifier: GPL-3.0-or-later */\n/* made by tuner_gen.py */\nstatic const float FIR[48] = {%s};\nstatic const float SINC[8][16] = {%s};\n" % (",".join("%.8ef" % v for v in h[:48]), ",\n".join(rows)))
