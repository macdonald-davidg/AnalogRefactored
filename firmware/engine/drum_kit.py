#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""The sounds of our drum machine: 660 KB in place of the original bank (0x8003580c .. 0x800d6b50 in the firmware).
  drum_kit.py fetch | build | wav       fetch: build: wav: each sound decoded, to listen to
Acoustic sounds: Virtuosity Drums (Versilian Studios, Karoryfer Samples, Virtuosity Musical Instruments; CC0 1.0). Electronic ones are made here by formula.
Each sound is mixed from its microphones to one channel at 44.1 kHz and packed 32 samples to 33 bytes: one of four predictors (2 bits), a shift, 32 signed 8-bit remainders."""
import json, math, os, struct, subprocess, sys
import numpy as np
from scipy import signal
H = os.path.dirname(os.path.abspath(__file__)); D = os.environ.get("DRUMS", os.path.join(os.path.dirname(os.path.abspath(__file__)), "../../sound/drums")); URL = "https://raw.githubusercontent.com/sfzinstruments/virtuosity_drums/master/Samples/"
FS = 44100; ROOM = 0x800D6B50 - 0x8003580C; FILT = [(0, 0), (60, 0), (122, -60), (115, -52)]
# name: (group, loudest velocity this one is for, seconds, level dB, {mic path: gain}); the same group is one instrument, softest first; two for the same velocity take turns
def kit(p, n, **m): return {f"{k}/{p}/{k}_{p}_{n}.flac": v for k, v in m.items()}
def perc(p, n, **m): return {f"perc/{k}/{p}/{n}_{dict(oh='Overhead', close='Close', mid='Mid', room='Room')[k]}.wav": v for k, v in m.items()}
SOUNDS = [
    ("kick soft", "K", 80, .34, -4, kit("kick", "snoff_vl2_rr1", kickmic=1, mid=.5)), ("kick", "K", 127, .42, 0, kit("kick", "snoff_vl4_rr2", kickmic=1, mid=.5)),
    ("kick 2", "K", 127, .40, 0, kit("kick", "snoff_vl4_rr3", kickmic=1, mid=.5)),
    ("ghost", "S", 45, .16, -16, kit("snare", "center_vl6", snaremic=1, oh=.6)), ("snare soft", "S", 84, .26, -8, kit("snare", "center_vl17", snaremic=1, oh=.7, room=.3)), ("snare", "S", 112, .36, -2, kit("snare", "center_vl31", snaremic=1, oh=.7, room=.4)), ("snare 2", "S", 112, .34, -2, kit("snare", "center_vl30", snaremic=1, oh=.7, room=.4)), ("snare hard", "S", 127, .42, 0, kit("snare", "rimshot_vl8", snaremic=1, oh=.7, room=.4)),
    ("stick", "X", 127, .16, -5, kit("snare", "crossstick_vl13", snaremic=1, oh=.6)),
    ("hat soft", "H", 70, .10, -16, kit("hh", "closed_vl2_rr1", oh=1, mid=.4)), ("hat", "H", 104, .13, -11, kit("hh", "closed_vl3_rr2", oh=1, mid=.4)), ("hat 2", "H", 104, .13, -11, kit("hh", "closed_vl3_rr3", oh=1, mid=.4)), ("hat hard", "H", 127, .16, -8, kit("hh", "closed_vl4_rr1", oh=1, mid=.4)),
    ("hat half", "h", 127, .42, -9, kit("hh", "half_vl3_rr1", oh=1, mid=.4)), ("hat open", "O", 127, .62, -8, kit("hh", "open_vl3_rr1", oh=1, mid=.4)), ("hat foot", "P", 127, .10, -14, kit("hh", "pedal_vl3_rr1", oh=1, mid=.4)),
    ("ride soft", "R", 84, .9, -14, kit("ride", "ride_vl2_rr1", oh=1, mid=.4)), ("ride", "R", 127, 1.25, -10, kit("ride", "ride_vl3_rr2", oh=1, mid=.4)), ("bell", "B", 127, 1.0, -9, kit("ride", "bell_vl2_rr1", oh=1, mid=.4)),
    ("crash", "C", 127, 2.1, -4, kit("crash", "crash_vl3_rr1", oh=1, mid=.5, room=.3)),
    ("tom high", "T", 127, .45, -2, kit("htom", "center_vl13", mid=1, oh=.6)), ("tom low", "t", 127, .6, -1, kit("ltom", "center_vl13", mid=1, oh=.6)),
    ("cowbell", "W", 127, .28, -10, perc("cowbell", "Cowbell1_Normal_v3_rr2", close=1, mid=.4)), ("tambourine", "M", 127, .2, -13, perc("tambourine", "Tamb1_Shake_rr5", close=1, mid=.4)), ("shaker", "Q", 127, .14, -17, perc("shaker", "LShaker_Shake1D_rr1", close=1)),
    ("claves", "V", 127, .16, -11, perc("claves", "Claves1_Hit_v3_rr5", close=1, mid=.5)), ("conga", "G", 127, .4, -6, perc("conga", "Conga_22_HitN_101_127_rr5", close=1, mid=.5)), ("tumba", "g", 127, .5, -5, perc("tumba", "Tumba_24_HitN_101_127_rr1", close=1, mid=.5)),
    ("deep kick", "E", 127, .5, 0, "deep"), ("machine snare", "N", 127, .22, -2, "snare"), ("clap", "L", 127, .22, -4, "clap"), ("machine hat", "e", 127, .06, -12, "hat"), ("machine open hat", "z", 127, .34, -11, "open"),
]


def fetch():
    for s in SOUNDS:
        if isinstance(s[5], str): continue
        for p in s[5]:
            f = f"{D}/src/{p}"
            if os.path.exists(f): continue
            os.makedirs(os.path.dirname(f), exist_ok=True); r = subprocess.run(["curl", "-sfL", "-m", "120", "-o", f + ".part", URL + p]); print("ok " if not r.returncode else "MISSING", p)
            if not r.returncode: os.rename(f + ".part", f)


def formula(k, n):
    t = np.arange(n) / FS; r = np.random.default_rng(5); w = r.standard_normal(n); hp = lambda x, f, o=2: signal.sosfilt(signal.butter(o, f, "high", fs=FS, output="sos"), x); bp = lambda x, a, b: signal.sosfilt(signal.butter(2, [a, b], "band", fs=FS, output="sos"), x)
    if k == "deep": f = 47 + 150 * np.exp(-t / .012) + 40 * np.exp(-t / .05); return np.tanh(1.8 * np.sin(2 * np.pi * np.cumsum(f) / FS) * np.exp(-t / .17)) + .25 * hp(w, 2500) * np.exp(-t / .0025)
    if k == "snare": return .7 * np.sin(2 * np.pi * np.cumsum(185 + 90 * np.exp(-t / .01)) / FS) * np.exp(-t / .06) + .35 * np.sin(2 * np.pi * 331 * t) * np.exp(-t / .035) + .55 * hp(w, 1400) * np.exp(-t / .06)
    if k == "clap": e = sum(np.where(t >= d, np.exp(-(t - d) / .006), 0) for d in (0, .010, .021)) + np.where(t >= .031, np.exp(-(t - .031) / .055), 0) * .8; return bp(w, 900, 3200) * e
    q = sum(signal.square(2 * np.pi * f * t) for f in (3 * 205.3, 3 * 304.4, 3 * 369.6, 3 * 522.7, 3 * 540, 3 * 800)); return hp(q / 6 + .2 * w, 7000, 4) * np.exp(-t / (.016 if k == "hat" else .12))


def sound(s):
    import soundfile as sf; name, g, top, sec, db, src = s; n = int(sec * FS) // 32 * 32
    if isinstance(src, str): x = formula(src, n)
    else:
        parts = []
        for p, v in src.items():
            y, fs = sf.read(f"{D}/src/{p}", always_2d=True); y = y.mean(1); y = signal.resample_poly(y, FS, fs) if fs != FS else y; parts.append(v * y / max(np.sqrt((y[:FS // 2] ** 2).mean()), 1e-6))
        m = max(map(len, parts)); x = sum(np.pad(p, (0, m - len(p))) for p in parts)
        a = int(np.argmax(abs(x) > .05 * abs(x).max())); x = x[max(a - 40, 0):]; x = np.pad(x, (0, max(0, n - len(x))))[:n]; x = signal.sosfilt(signal.butter(2, 32 if g in "KtTg" else 90 if g in "SX" else 250, "high", fs=FS, output="sos"), x)
        if g == "K": x = signal.sosfilt(signal.butter(1, 6500, fs=FS, output="sos"), x); x = x / abs(x).max(); x = np.tanh(1.5 * x)
        if g == "S": x = x / abs(x).max(); x = np.tanh(1.6 * x)
        if g == "C" or g in "RBO": x = np.tanh(1.2 * x / abs(x).max())
        x[:16] *= np.linspace(0, 1, 16)
    f = int(n * .35); x = x.copy(); x[-f:] *= np.cos(np.linspace(0, np.pi / 2, f)) ** 2; return x / abs(x).max() * 10 ** (db / 20) * .98


def pack(x):
    """best of the four predictors for each block, with the decoder's own arithmetic"""
    x = np.round(x * 32767).astype(int).tolist(); h1 = h2 = 0; out = bytearray(); err = 0
    for b in range(0, len(x), 32):
        best = None
        for fi, (c1, c2) in enumerate(FILT):
            lo = 0
            for sh in range(lo, 9):
                p1, p2, e, r = h1, h2, 0, []
                lim = 1 << sh >> 1
                for v in x[b:b + 32]:
                    q = p1 * c1 + p2 * c2 >> 6; d = v - q + lim >> sh
                    if not -128 <= d <= 127: r = None; break
                    y = q + (d << sh); y = max(-32768, min(32767, y)); e += (y - v) ** 2; r.append(d); p2, p1 = p1, y
                if r is not None:
                    if best is None or e < best[0]: best = (e, fi, sh, r, p1, p2)
                    break
        e, fi, sh, r, h1, h2 = best; err += e; out += bytes([fi << 4 | sh]) + struct.pack("32b", *r)
    return bytes(out), 10 * math.log10(sum(v * v for v in x) / max(err, 1))


def unpack(b):
    h1 = h2 = 0; o = []
    for i in range(0, len(b), 33):
        c1, c2 = FILT[b[i] >> 4]; sh = b[i] & 15
        for d in struct.unpack_from("32b", b, i + 1): y = max(-32768, min(32767, (h1 * c1 + h2 * c2 >> 6) + (d << sh))); o.append(y); h2, h1 = h1, y
    return np.array(o, np.int16)


def build():
    """bank: u32 0 (the original player then finds no sounds and stays silent), magic, count; count x {u32 offset, u16 blocks, u8 group letter, u8 loudest velocity}; the packed sounds"""
    head = 12 + 8 * len(SOUNDS); at = head; tab = b""; body = b""
    for s in SOUNDS:
        b, snr = pack(sound(s)); tab += struct.pack("<IHBB", at, len(b) // 33, ord(s[1]), s[2]); at += len(b); body += b; print(f"{s[0]:18} {s[1]} to {s[2]:3} {len(b) // 33 * 32 / FS * 1000:6.0f} ms {len(b):7} bytes, packing noise {-snr:6.1f} dB")
    b = struct.pack("<I4sI", 0, b"ODK1", len(SOUNDS)) + tab + body; print(f"{len(b)} of {ROOM} bytes"); assert len(b) <= ROOM; open(f"{D}/kit.bin", "wb").write(b)


def wav():
    from scipy.io import wavfile; b = open(f"{D}/kit.bin", "rb").read(); os.makedirs(f"{D}/wav", exist_ok=True)
    for i, s in enumerate(SOUNDS): o, n = struct.unpack_from("<IH", b, 12 + 8 * i); wavfile.write(f"{D}/wav/{i:02}_{s[0].replace(' ', '_')}.wav", FS, unpack(b[o:o + 33 * n]))


if __name__ == "__main__": {"fetch": fetch, "build": build, "wav": wav}[sys.argv[1]]()
