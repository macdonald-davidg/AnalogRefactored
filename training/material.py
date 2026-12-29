#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""The material a voice is trained with, and a capture's answers to it: material.py render|render2 SET.json. README.md says how."""
import hashlib, json, os, sys, types
import numpy as np
from scipy.signal import bilinear, lfilter, resample_poly
try: import torch
except ImportError: torch = None
HOME = os.path.expanduser(os.environ.get("AMPS_HOME", "~/amps")); FS = 44100; dev = "cuda" if torch and torch.cuda.is_available() else "cpu"; SWEEP, GUITAR = (os.environ.get(n, "") for n in ("SWEEP", "GUITAR"))



def wav(p):
    import wave
    w = wave.open(p); d = np.frombuffer(w.readframes(w.getnframes()), np.uint8); c, b = w.getnchannels(), w.getsampwidth()
    if b == 3: r = d.reshape(-1, 3).astype(np.int32); x = (((r[:, 0] | r[:, 1] << 8 | r[:, 2] << 16) ^ 0x800000) - 0x800000) / 8388608
    else: x = np.frombuffer(d.tobytes(), np.int16) / 32768
    return x[::c].astype(np.float64), w.getframerate()


def pluck(f0, dur, rng, bright=0.5):
    n = int(dur * FS)
    p = int(round(FS / f0))
    buf = rng.uniform(-1, 1, p)
    buf = np.convolve(buf, [bright, 1 - bright], "same")
    out = np.empty(n)
    for i in range(n):
        j = i % p
        out[i] = buf[j]
        buf[j] = 0.996 * 0.5 * (buf[j] + buf[(j + 1) % p])
    return out


def loud(x):
    """BS.1770 weighting (its analogue prototypes, at our sample rate), whole clip"""
    w = 2 * np.pi * 1681.97; q = .70718; vh, vb = 10 ** (3.99984 / 20), 10 ** (3.99984 / 20 * .49967)
    b, a = bilinear([vh, vb * w / q, w * w], [1, w / q, w * w], FS); y = lfilter(b, a, x); w = 2 * np.pi * 38.135; b, a = bilinear([1, 0, 0], [1, w / .50033, w * w], FS); y = lfilter(b, a, y)
    return -0.691 + 10 * np.log10(np.mean(y * y) + 1e-12)


def guitar(sec=6, start=50):
    """a piece of the guitar take at 44.1 kHz, for the loudness of a voice"""
    x, fs = wav(GUITAR); x = resample_poly(x, 147, 160)[int(start * FS):][:int(sec * FS) // 64 * 64]; return x * .35 / np.abs(x).max()


def signals():
    """training: the usual capture signal, plus quieter and louder plucked strings; test: other plucks, chords and a guitar clip, at three levels"""
    x, fs = wav(SWEEP); assert fs == 48000; rng = np.random.default_rng(5)
    def riff(seed, sec, levels):
        r = np.random.default_rng(seed); o = []
        for lv in levels:
            y = np.zeros(int(sec * FS)); t = 0
            while t < len(y) - FS // 2: n = r.choice([1, 1, 2, 3, 5]); f = r.choice([82.4, 98, 110, 123.5, 146.8, 164.8, 196, 220, 246.9, 293.7, 329.6, 392, 440, 659]); L = min(int(r.uniform(.15, 1.6) * FS), len(y) - t); p = sum(pluck(f * 2 ** (k / 12), L / FS + .01, r, r.uniform(.4, .95))[:L] for k in [0, 7, 12, 16, 19][:n]); y[t:t + L] += p * r.uniform(.3, 1); t += int(L * r.uniform(.4, 1.1))
            o.append(y / np.abs(y).max() * lv)
        return np.concatenate(o)
    g, gfs = wav(GUITAR); g = g[50 * gfs:68 * gfs]; g = g / np.abs(g).max(); g44 = resample_poly(g, 147, 160)
    return np.concatenate([resample_poly(x, 147, 160), riff(1, 10, (.05, .15, .35, .8))]), np.concatenate([riff(77, 5, (.08, .25, .7)), g44[:6 * FS] * .1, g44[6 * FS:12 * FS] * .3, g44[12 * FS:] * .8])


def signals2():
    """more material, for amp_fit.py: held notes and chords from quiet to far beyond the usual capture level (what a Gain knob in front of a capture asks for), loud plucks and guitar; -> training, test"""
    def held(seed, sec, lo, hi):
        r = np.random.default_rng(seed); o = []; n = 0
        while n < sec * FS:
            L = int(r.uniform(.12, .5) * FS); t = np.arange(L) / FS; f = float(np.exp(r.uniform(np.log(75), np.log(1300)))); k = [[0], [0], [0, 7], [0, 5], [0, 4, 7]][r.integers(5)]; y = sum(np.sin(2 * np.pi * f * 2 ** (q / 12) * t + r.uniform(0, 6.28)) + r.uniform(0, .6) * np.sin(4 * np.pi * f * 2 ** (q / 12) * t) for q in k); y *= np.exp(r.uniform(np.log(lo), np.log(hi))) / np.abs(y).max(); e = np.minimum(1, np.minimum(np.arange(L), np.arange(L)[::-1]) / 200); o.append(y * e); n += L
        return np.concatenate(o)[:int(sec * FS)]
    def plucks(seed, sec, lv):
        r = np.random.default_rng(seed); y = np.zeros(int(sec * FS)); t = 0
        while t < len(y) - FS // 2: f = r.choice([82.4, 110, 146.8, 196, 246.9, 329.6, 440, 587]); L = min(int(r.uniform(.2, 1.2) * FS), len(y) - t); y[t:t + L] += sum(pluck(f * 2 ** (k / 12), L / FS + .01, r, r.uniform(.4, .95))[:L] for k in [0, 7, 12][:r.integers(1, 4)]); t += int(L * r.uniform(.5, 1))
        return y / np.abs(y).max() * lv
    g, fs = wav(GUITAR); G = lambda a, b, lv: (lambda q: q / np.abs(q).max() * lv)(resample_poly(g[int(a * fs):int(b * fs)], 147, 160))
    return np.concatenate([held(1, 24, .01, 3.2), plucks(2, 5, 1.6), plucks(3, 5, 3.), G(0, 5, 1.6), G(30, 35, 3.)]), np.concatenate([held(71, 6, .05, .5), held(72, 6, .5, 2.5), plucks(73, 4, 2.)])


def capture(p):
    """a NAM capture as a network, on the GPU"""
    for m in ("tkinter", "tkinter.filedialog", "tkinter.messagebox", "tkinter.ttk"):
        class S(types.ModuleType):
            def __getattr__(s, n):
                if n.startswith("__"): raise AttributeError(n)
                return type(n, (), {})
        sys.modules.setdefault(m, S(m))
    c = json.load(open(p)); a2 = c["architecture"] == "SlimmableContainer"
    if a2: c = max((m["model"] for m in c["config"]["submodels"]), key=lambda m: len(m["weights"]))          # an A2 file: its full network, not the Lite one the pedal plays as it is
    from nam.models._from_nam import init_from_nam
    assert int(c.get("sample_rate") or 48000) == 48000; return init_from_nam(c).eval().to(dev)


def late(p):
    """-> (samples at 44.1 kHz by which a capture is late, polarity): its answer to a tiny click, where the amp is linear, against the minimum-phase answer with the same spectrum"""
    f = ref(p)[:-4] + ".late.json"
    if os.path.exists(f): return json.load(open(f))
    n = capture(p); best = (0, 0, 0)
    for a in (3e-4, 3e-3):                                                  # a few captures are uneven near zero: the click with the clearer answer counts
        x = torch.zeros(1, 24000, device=dev)
        with torch.no_grad(): r = n(x, pad_start=True)[0]; x[0, 12000] = a; y = n(x, pad_start=True)[0]; h = ((y - r) / a).double().cpu().numpy()[12000 - 64:12000 - 64 + 4096]
        N = 1 << 15; H = np.abs(np.fft.fft(h, N)); H = np.maximum(H, 1e-4 * H.max()); c = np.fft.ifft(np.log(H)).real; w = np.zeros(N); w[0] = w[N // 2] = 1; w[1:N // 2] = 2; m = np.exp(np.fft.fft(c * w)); X = np.fft.fft(h, N) * np.conj(m) * (np.abs(np.fft.fftfreq(N, 1 / 48000)) > 200); X /= np.abs(X) + 1e-3 * np.abs(X).max()
        U = 16; Z = np.zeros(N * U, complex); Z[:N // 2] = X[:N // 2]; Z[-N // 2:] = X[-N // 2:]; q = np.fft.ifft(Z).real; k = int(np.argmax(np.abs(q))); s = float(np.sign(q[k])); v = float(abs(q[k]) / np.sqrt(np.mean(q ** 2))); k = k - N * U if k > N * U // 2 else k
        if v > best[2]: best = ((k / U - 64) * 44100 / 48000, s, v)
    json.dump(best, open(f, "w")); return best


def shift(y, d):
    """earlier by d samples, parts of a sample included"""
    n = len(y); m = 1 << int(np.ceil(np.log2(n + 4096))); return np.fft.irfft(np.fft.rfft(y, m) * np.exp(2j * np.pi * np.fft.rfftfreq(m) * d), m)[:n].astype(np.float32)


def render(models):
    os.makedirs(HOME + "/ref", exist_ok=True); f = HOME + "/ref/x.npy"
    if not os.path.exists(f): tr, te = signals(); np.save(f, np.concatenate([tr, te]).astype(np.float32)); json.dump(len(tr), open(HOME + "/ref/split.json", "w"))   # this once in the unicorn environment
    X = np.load(f).astype(np.float64)
    for p in models:
        o = ref(p)
        if os.path.exists(o): continue
        net = capture(p); x = torch.tensor(resample_poly(X, 160, 147), dtype=torch.float32, device=dev); y = []; W = 1 << 19; R = 8192
        with torch.no_grad():
            for i in range(0, len(x), W): s = x[max(i - R, 0):i + W]; q = net(s[None], pad_start=True)[0] if i == 0 else net(s[None], pad_start=True)[0][R:]; y.append(q.float().cpu().numpy())
        y = resample_poly(np.concatenate(y).astype(np.float64), 147, 160)[:len(X)]; np.save(o, y.astype(np.float32)); print(os.path.basename(p), "rms", round(float(np.sqrt(np.mean(y ** 2))), 4), "peak", round(float(np.abs(y).max()), 3), flush=True)


def render2(models):
    """the captures' answers to the second set of material -> ref2"""
    d = HOME + "/ref2"; os.makedirs(d, exist_ok=True)
    if not os.path.exists(d + "/x.npy"): tr, te = signals2(); X = np.concatenate([tr, te]); np.save(d + "/x.npy", X.astype(np.float32)); json.dump(len(tr), open(d + "/split.json", "w"))   # run this once in the unicorn environment
    X = np.load(d + "/x.npy").astype(np.float64)
    for p in models:
        o = ref(p).replace("/ref/", "/ref2/")
        if os.path.exists(o): continue
        net = capture(p); x = torch.tensor(resample_poly(X, 160, 147), dtype=torch.float32, device=dev); y = []; W, R = 1 << 17, 8192
        with torch.no_grad():
            for i in range(0, len(x), W): s = x[max(i - R, 0):i + W]; q = net(s[None], pad_start=True)[0]; y.append((q if i == 0 else q[R:]).float().cpu().numpy())
        y = resample_poly(np.concatenate(y).astype(np.float64), 147, 160)[:len(X)]; np.save(o, y.astype(np.float32)); print(os.path.basename(p)[:60], "peak", round(float(np.abs(y).max()), 2), "finite", bool(np.isfinite(y).all()), flush=True)


def ref(p): return f"{HOME}/ref/{hashlib.sha1(open(p, 'rb').read()).hexdigest()[:12]}.npy"


def stft(y, t):
    o = 0
    for n in (256, 1024): w = torch.hann_window(n, device=y.device); a, b = (torch.stft(q, n, n // 4, window=w, return_complex=True).abs() + 1e-4 for q in (y, t)); o = o + (a.log() - b.log()).abs().mean() + ((a - b).norm() / b.norm())
    return o


def real(m, y): return y, None          # a capture is taken as it is


if __name__ == "__main__":
    S = json.load(open(sys.argv[2])); {"render": render, "render2": render2}[sys.argv[1]]([m["file"] for m in S["models"]])
