# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""The table of the built-in cabinets: 70 places with an impulse response each, 20 for the user's own. sound/cabinets/ holds the WAV files and cabinets.json: name, size, words, file of each, and which one the factory patches take for each cabinet of the author's own set."""
import json, os, struct
import numpy as np
from scipy.signal import firwin, resample_poly
from . import tools
FS = 44100; BASE = 0x0A010000; HEAD, FROM, TAIL, TAPS = 256, 192, 448, 64; START = (70., 50., 0., 50., 0., 90., 9000., 0.); LP = firwin(TAPS, 4300 / 22050)


def listed(): d = json.load(open(os.path.join(tools.SOUND, "cabinets", "cabinets.json"), encoding="utf-8")); return d if isinstance(d, dict) else dict(cabinets=d, for_patches=list(range(70)))
def count(): return len(listed()["cabinets"])
def names(): return [(c["name"], c["size"], c["text"]) for c in listed()["cabinets"]]          # for the image and the editor's catalog


def minimum_phase(H):
    n = 2 * (len(H) - 1); c = np.fft.irfft(np.log(np.maximum(H, 1e-6 * H.max()))); w = np.zeros(n); w[0] = w[n // 2] = 1; w[1:n // 2] = 2; return np.fft.irfft(np.exp(np.fft.rfft(c * w)))


def recorded(path):
    from scipy.io import wavfile
    import warnings
    with warnings.catch_warnings(): warnings.simplefilter("ignore"); fs, x = wavfile.read(path)
    x = x.astype(float) if x.ndim == 1 else x.astype(float).mean(1); g = np.gcd(FS, fs); x = resample_poly(x, FS // g, fs // g) if fs != FS else x; i = np.argmax(np.abs(x)); x = x[max(i - 400, 0):][:1 << 15]; return minimum_phase(np.abs(np.fft.rfft(x, 1 << 16)))


def packed(h):
    """a response as the cabinet effect wants it: made equally loud; the first 256 samples as they are, everything from 192 on, faded over, at a quarter of the rate"""
    h = h[:8192].copy(); h[4096:] *= np.linspace(1, 0, 4096); f = np.fft.rfftfreq(1 << 16, 1 / FS); w = (f > 80) & (f < 6000); h /= np.sqrt(np.mean(np.abs(np.fft.rfft(h, 1 << 16))[w] ** 2 / f[w]) / np.mean(1 / f[w]))
    w = np.ones(len(h)); w[FROM:HEAD] = .5 + .5 * np.cos(np.pi * (np.arange(HEAD - FROM) + .5) / (HEAD - FROM)); w[HEAD:] = 0; head = (h * w)[:HEAD]; lead = (FROM - TAPS) // 4 * 4; q = np.r_[np.convolve(h * (1 - w), firwin(255, 5000 / 22050))[127:], np.zeros(9000)]; t = 4 * q[lead + TAPS - 1::4][:TAIL]
    a, b = (max(np.abs(z).max(), 1e-9) for z in (head, t)); return b"OCB1" + struct.pack("<2f", a / 32767, b / 32767) + np.round(head / a * 32767).astype("<i2").tobytes() + np.round(t / b * 32767).astype("<i2").tobytes()


def table():
    """the third part of an image: 90 entries of 72 bytes, then a block of 4 KB for each"""
    ready = os.path.join(tools.SOUND, "cabinets", "table.bin")
    if os.path.exists(ready): return open(ready, "rb").read()
    N = names(); H = [recorded(os.path.join(tools.SOUND, "cabinets", c["file"])) for c in listed()["cabinets"]]; assert len(N) == 70 and all(len(n) <= 15 for n, *_ in N), "70 cabinets, names of at most 15 letters"; o = bytearray(b"\xff" * 0x48000); o[:16] = bytes.fromhex("a55affff0010001048025a48ffffffff")
    for i in range(90):
        n, z = N[i][:2] if i < 70 else ("User IR", ""); struct.pack_into("<BBHI16s16s8f", o, 16 + 72 * i, i, 0, i + 2 if i < 70 else 0, BASE + i if i < 70 else 0x0A100000 + i - 70, n.encode("latin1"), z.replace("x", " x ").encode("latin1") + b"\xa1\xb1" if z else b"", *START)
        if i < 70: b = packed(H[i]); o[4096 * (i + 2):4096 * (i + 2) + len(b)] = b
    return bytes(o)
