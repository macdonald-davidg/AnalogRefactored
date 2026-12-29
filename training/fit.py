#!/usr/bin/env python3
# SPDX-FileCopyrightText: 2026 David G MacDonald
# SPDX-License-Identifier: GPL-3.0-or-later
"""Teach the amps' small network with curves that are cheap on the pedal, on the CPU (lstm.c); same material, loss and scores as material.py. Offline; captures and results stay outside the repository.

  fit.py prep VOICE...                       wants material.py render and render2 done
  fit.py train VOICE [--hidden 12] [--groups 1] [--rows 4|3] [--curves 0,0,0,0] [--minutes M] [--tag T] [--start FIT.npz]
Rows 3: the input gate is tied to the forget gate. Curves: input and output gate, forget gate, cell input, cell output (lstm.c)."""
import argparse, ctypes, json, os, subprocess, sys, tempfile, time
os.environ.setdefault("OMP_NUM_THREADS", "4")
import numpy as np, torch
HERE = os.path.dirname(os.path.abspath(__file__)); sys.path.insert(0, HERE); import material as AT  # noqa: E402
HOME, FS = AT.HOME, 44100; F = ctypes.POINTER(ctypes.c_float); p = lambda a: a.ctypes.data_as(F)
_L = None


def lib():
    global _L
    if _L is None: t = tempfile.NamedTemporaryFile(suffix=".so", delete=False).name; subprocess.run(["gcc", "-O3", "-march=native", "-ffast-math", "-fopenmp", "-shared", "-fPIC", "-o", t, os.path.join(HERE, "lstm.c"), "-lm"], check=True); _L = ctypes.CDLL(t); os.unlink(t)
    return _L


class Cell(torch.autograd.Function):
    @staticmethod
    def forward(ctx, W, wx, base, x, cfg, state):
        """x: T x B, base: Q x B -> h: T x H x B"""
        T, B = x.shape; H, G, R, k = cfg; h0, s0 = state if state else (np.zeros((H, B), np.float32), np.zeros((H, B), np.float32)); a = [np.ascontiguousarray(q.detach().numpy()) for q in (W, wx, base, x)]; h = np.empty((T, H, B), np.float32); keep = room((T, R + 2, H, B)) if T < 10000 else None         # long pieces are only ever scored
        lib().fwd(T, H, G, R, B, *k, *(p(q) for q in a), p(h0), p(s0), p(h), p(keep) if keep is not None else None); ctx.s = (a, keep, cfg); return torch.from_numpy(h)

    @staticmethod
    def backward(ctx, d):
        a, keep, (H, G, R, k) = ctx.s; T, B = a[3].shape; g = [np.zeros_like(q) for q in a[:3]]; d = np.ascontiguousarray(d.numpy()); lib().bwd(T, H, G, R, B, *k, p(a[0]), p(a[3]), p(keep), p(d), *(p(q) for q in g)); return *(torch.from_numpy(q) for q in g), None, None, None


class Fir(torch.autograd.Function):
    @staticmethod
    def forward(ctx, f, u): a = [np.ascontiguousarray(q.detach().numpy()) for q in (f, u)]; y = np.empty_like(a[1]); lib().fir(*u.shape, len(f), p(a[0]), p(a[1]), p(y)); ctx.s = a; return torch.from_numpy(y)

    @staticmethod
    def backward(ctx, d): f, u = ctx.s; d = np.ascontiguousarray(d.numpy()); du, df = np.empty_like(u), np.zeros_like(f); lib().firb(*u.shape, len(f), p(f), p(u), p(d), p(du), p(df)); return torch.from_numpy(df), torch.from_numpy(du)


class Net(torch.nn.Module):
    def __init__(s, H, nc, G=1, R=4, k=(0, 0, 0, 0), fir=48):
        super().__init__(); s.cfg = (H, G, R, k); n = H // G; Q = R * H; P = torch.nn.Parameter; s.W = P(torch.randn(Q, n) / n ** .5 * .5); s.wx = P(torch.randn(Q) * .5); s.wc = P(torch.randn(Q, nc) * .3); b = torch.zeros(Q); b[(R - 3) * H:(R - 2) * H] = 1.; s.b = P(b); s.o = P(torch.randn(H) / H ** .5); s.ob = P(torch.zeros(1)); s.dry = P(torch.zeros(1)); s.fir = P(torch.zeros(fir)); s.fir.data[0] = 1.; s.mask = None

    def line(s, x, c, state): return torch.einsum("thb,h->tb", Cell.apply(s.W if s.mask is None else s.W * s.mask, s.wx, s.b[:, None] + s.wc @ c.T, x, s.cfg, state), s.o) + s.ob + s.dry * x

    def forward(s, x, c, state=None):
        """x: T x B, c: B x nc -> T x B"""
        if len(x) > 20000:                                          # long signals in pieces, the state carried on
            B = x.shape[1]; state = [np.zeros((s.cfg[0], B), np.float32) for _ in "hs"]; y = torch.cat([s.line(q, c, state) for q in x.split(16384)])
        else: y = s.line(x, c, state)
        return Fir.apply(s.fir, y)


def prep(v):
    out = f"{HOME}/pre/{v}"
    if os.path.exists(out + ".json") and (os.path.exists(out + ".x2.npy") or not os.path.exists(HOME + "/ref2/x.npy")): return
    os.makedirs(HOME + "/pre", exist_ok=True); S = json.load(open(f"{HOME}/sets/{v}.json")); n0 = json.load(open(HOME + "/ref/split.json")); X = np.load(HOME + "/ref/x.npy", mmap_mode="r"); M = len(S["models"]); Y = np.lib.format.open_memmap(out + ".npy", "w+", np.float32, (M, len(X))); e = 0; p0 = AT.late(S["models"][0]["file"])[1]; J = [AT.late(m["file"]) for m in S["models"]]; j0 = min(j[0] for j in J)
    for i, m in enumerate(S["models"]): y, _ = AT.real(m, np.load(AT.ref(m["file"]))); Y[i] = AT.shift(y, J[i][0] - 1) * J[i][1] * p0; e += float(np.mean(Y[i, :n0] ** 2)); Y.flush()
    x2 = HOME + "/ref2/x.npy"
    if os.path.exists(x2):
        Z = np.stack([AT.shift(np.load(AT.ref(m["file"]).replace("/ref/", "/ref2/")), j[0] - 1) * j[1] * p0 for m, j in zip(S["models"], J)]); np.save(out + ".x2.npy", Z)
    json.dump(dict(scale=4 * (e / M) ** .5, c=[m["c"] for m in S["models"]], files=[os.path.basename(m["file"]) for m in S["models"]], n0=n0), open(out + ".json", "w")); print(v, M, "captures lined up", flush=True)


_BUF = {}
def room(shape):
    """the same memory every step, on a 64-byte boundary"""
    if shape not in _BUF: n = int(np.prod(shape)); a = np.zeros(n + 16, np.float32); o = -a.ctypes.data // 4 % 16; _BUF[shape] = a[o:o + n].reshape(shape)
    return _BUF[shape]


def steps(C):
    """pairs of captures next to each other along Gain, the other knobs alike"""
    o = []
    for i, c in enumerate(C):
        q = [(d[0] - c[0], j) for j, d in enumerate(C) if d[0] > c[0] and np.array_equal(d[1:], c[1:])]
        if q: o.append((i, min(q)[1]))
    return o


def esr(y, t): return ((y - t) ** 2).sum(0) / ((t ** 2).sum(0) + 1e-4)
def warm(net, f):
    """start from a fit with the smooth curves"""
    z = np.load(f)
    if "kind" in z.files and int(z["hidden"]) < net.cfg[0]:         # a smaller network inside the new one; the added units start faint
        H, G, R, k = net.cfg; h = int(z["hidden"]); assert G == 1 and R == 3 == int(z["rows"]); r = np.concatenate([np.arange(h) + q * H for q in range(R)])
        for q, w in net.named_parameters():
            a = torch.tensor(z["w_" + q])
            if q == "W": w.data[:, h:] *= .1; w.data[r[:, None], np.arange(h)] = a
            elif q in ("wx", "wc", "b"): w.data[r] = a
            elif q == "o": w.data *= .1; w.data[:h] = a
            else: w.data = a
        return float(z["scale"])
    if "kind" in z.files: [setattr(w, "data", torch.tensor(z["w_" + n])) for n, w in net.named_parameters()]; return float(z["scale"])
    H, G, R, k = net.cfg; n = H // G; ih, hh, b = z["w_rnn_weight_ih_l0"], z["w_rnn_weight_hh_l0"], z["w_rnn_bias_ih_l0"] + z["w_rnn_bias_hh_l0"]; assert G == 1 and int(z["hidden"]) == H; r = np.arange(4 * H) if R == 4 else np.arange(H, 4 * H); T = lambda a: torch.tensor(a.copy())
    net.W.data, net.wx.data, net.wc.data, net.b.data = T(hh[r]), T(ih[r, 0]), T(ih[r, 1:]), T(b[r]); net.o.data, net.ob.data, net.dry.data, net.fir.data = T(z["w_out_weight"][0]), T(z["w_out_bias"]), T(z["w_dry"]), T(z["w_fir"]); return float(z["scale"])


def train(v, a):
    prep(v); torch.manual_seed(a.seed); torch.set_num_threads(int(os.environ["OMP_NUM_THREADS"])); I = json.load(open(f"{HOME}/pre/{v}.json")); X = np.load(HOME + "/ref/x.npy", mmap_mode="r"); Y = np.load(f"{HOME}/pre/{v}.npy", mmap_mode="r"); n0, g = I["n0"], I["scale"]; C = np.array(I["c"], np.float32); M = len(C); k = tuple(int(q) for q in a.curves.split(","))
    net = Net(a.hidden, C.shape[1], a.groups, a.rows, k, a.fir)
    if a.start: g = warm(net, a.start)
    if a.diag:                                                      # these gates see their own unit only; f forget, g cell input, o output
        H = a.hidden; assert a.rows == 3 and a.groups == 1; net.mask = torch.ones_like(net.W)
        for q in a.diag: r = "fgo".index(q) * H; net.mask[r:r + H] = torch.eye(H)
    opt = torch.optim.Adam(net.parameters(), a.lr); rng = np.random.default_rng(1); W, N, B = 1000, a.seq, a.batch; cut = [0] + list(np.cumsum([5 * FS] * 3 + [6 * FS] * 3)); cut[-1] = len(X) - n0; xt = np.array(X[n0:], np.float32); pre = lambda y: y[1:] - .85 * y[:-1]
    X2 = np.load(HOME + "/ref2/x.npy") if os.path.exists(f"{HOME}/pre/{v}.x2.npy") else None; Y2 = np.load(f"{HOME}/pre/{v}.x2.npy", mmap_mode="r") if X2 is not None else None; n2 = json.load(open(HOME + "/ref2/split.json")) if X2 is not None else 0; ST = steps(C); E = 24 if X2 is not None else 0
    def fade(m): lib().blend(ctypes.c_float(m)); lib().tied(ctypes.c_float(m if a.tie else 0.))
    def score():
        r, r2 = np.zeros((M, 6)), np.zeros((M, 3)); c2 = [0, 6 * FS, 12 * FS, 16 * FS]
        with torch.no_grad():
            for i in range(0, M, 16):
                m = [min(i + j, M - 1) for j in range(16)]; run = lambda x: net(torch.from_numpy(np.repeat(x[:, None], 16, 1)), torch.from_numpy(C[m])).numpy(); o = run(xt); q = run(X2[n2:]) if E else None
                for j in range(min(16, M - i)):
                    t = np.array(Y[i + j, n0:]) / g; r[i + j] = [((o[s:e, j] - t[s:e]) ** 2).sum() / (t[s:e] ** 2).sum() for s, e in zip(cut[:-1], cut[1:])]
                    if E: t = np.array(Y2[i + j, n2:]) / g; r2[i + j] = [((q[s:e, j] - t[s:e]) ** 2).sum() / (t[s:e] ** 2).sum() for s, e in zip(c2[:-1], c2[1:])]
        return r, r2
    def batch():
        """lanes from the capture signal and from the second material; a third of them between two captures, where the aim is a mix of both"""
        m = rng.integers(0, M, B); c = C[m].copy(); x, t = np.empty((N + W, B), np.float32), np.empty((N, B), np.float32)
        for l in range(B):
            XX, YY, n = (X2, Y2, n2) if l < E else (X, Y, n0); i = rng.integers(0, n - N - W); x[:, l] = XX[i:i + N + W]; w = slice(i + W, i + N + W)
            if ST and rng.random() < a.between: p0, p1 = ST[rng.integers(len(ST))]; u = np.float32(rng.random()); c[l] = (1 - u) * C[p0] + u * C[p1]; t[:, l] = (1 - u) * YY[p0, w] + u * YY[p1, w]
            else: t[:, l] = YY[m[l], w]
        return torch.from_numpy(x), torch.from_numpy(c), torch.from_numpy(t / np.float32(g))
    t0 = time.time(); T = a.minutes * 60; best = (9e9, None); step = 0; nxt = T / 10; lr = a.lr; hist = []
    while True:
        f = (time.time() - t0) / T
        if f * T >= nxt or f >= 1:
            fade(1.); r, r2 = score(); s = float(np.nan_to_num(r, nan=99.).mean() + .3 * np.nan_to_num(r2, nan=99.).mean()); hist.append((round(100 * float(r.mean()), 2), round(100 * float(r2.mean()), 1))); nxt += T / 10
            if s < best[0]: best = (s, {q: w.detach().numpy().copy() for q, w in net.named_parameters()}, r, r2)
            elif f > .35 and s > 1.4 * best[0]:                     # lost its way: back to the best point, with smaller steps
                [w.data.copy_(torch.from_numpy(best[1][q])) for q, w in net.named_parameters()]; opt.state.clear(); lr *= .6; hist.append("back")
            if f < .31: best = (9e9, None)                          # still fading over: these do not count
            if f >= 1: break
        opt.param_groups[0]["lr"] = lr * min(1, step / 100 + .05) * (.5 * (1 + np.cos(np.pi * min(f, 1))) * .99 + .01); fade(min(1., f / .3) if a.start else 1.)
        x, c, t = batch(); o = net(x, c)[W:]; loss = esr(pre(o), pre(t)).clamp(max=4).mean() + .5 * esr(o, t).clamp(max=4).mean() + (3 * a.stft * AT.stft(o.T, t.T) if a.stft and step % 3 == 0 else 0); opt.zero_grad(); loss.backward(); n = torch.nn.utils.clip_grad_norm_(net.parameters(), 1.); step += 1; opt.step() if torch.isfinite(n) else None
    if a.tie: H = a.hidden; [best[1].__setitem__(q, best[1][q][H:]) for q in ("W", "wx", "wc", "b")]; a.rows = 3                 # the input gate's rows are no longer used
    if a.diag: best[1]["W"] = best[1]["W"] * net.mask.numpy()
    r = best[2]; out = f"{HOME}/fit/{v}-{a.tag}.npz"; np.savez(out, kind="own", hidden=a.hidden, groups=a.groups, rows=a.rows, curves=k, diag=a.diag, scale=g, c=C, esr=r, esr2=best[3], files=I["files"], **{"w_" + q: w for q, w in best[1].items()})
    print(f"{v} {a.tag}: {a.hidden} units, {a.groups} groups, {a.rows} rows, curves {k}, {step} steps in {time.time() - t0:.0f} s; error on unseen playing {100 * r.mean():.2f} % (plucks soft/mid/loud, guitar soft/mid/loud: {np.round(100 * r.mean(0), 1)}), held soft/loud and very loud plucks {np.round(100 * best[3].mean(0), 1)}; on the way {hist}", flush=True)


def gradcheck():
    for k in ((0, 0, 0, 0), (0, 2, 1, 1), (2, 2, 1, 0)):
        lib().blend(ctypes.c_float(.6)); lib().tied(ctypes.c_float(.3))
        for R, G in ((4, 1), (3, 2)):
            torch.manual_seed(0); net = Net(4, 1, G, R, k, 8); x = torch.randn(200, 16) * .5; c = torch.rand(16, 1); q = torch.randn(200, 16); f = lambda: float((net(x, c).double() * q).sum()); (net(x, c) * q).sum().backward()
            for n, w in net.named_parameters():
                d = torch.randn_like(w); e = 1e-3; w.data += e * d; u = f(); w.data -= 2 * e * d; l = f(); w.data += e * d; print(k, R, G, n, round((u - l) / 2 / e, 3), round(float((w.grad * d).sum()), 3))


def main():
    ap = argparse.ArgumentParser(); ap.add_argument("what", choices=("prep", "train", "gradcheck")); ap.add_argument("voices", nargs="*")
    for n, d in dict(hidden=12, groups=1, rows=4, fir=48, batch=64, seq=2048, seed=0).items(): ap.add_argument("--" + n, type=int, default=d)
    for n, d in dict(minutes=3., lr=.015, stft=.02, between=.35).items(): ap.add_argument("--" + n, type=float, default=d)
    ap.add_argument("--curves", default="0,0,0,0"); ap.add_argument("--tag", default="x"); ap.add_argument("--tie", action="store_true", help="with --start: fade a full network into one with the input gate tied to the forget gate"); ap.add_argument("--start"); ap.add_argument("--diag", default=""); a = ap.parse_args()
    if a.what == "gradcheck": return gradcheck()
    for v in a.voices: prep(v) if a.what == "prep" else train(v, a)


if __name__ == "__main__": main()
