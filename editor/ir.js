// SPDX-FileCopyrightText: 2026 David G MacDonald
// SPDX-License-Identifier: GPL-3.0-or-later
// An impulse response (samples at 44.1 kHz) -> the form the cabinet block plays: minimum phase, level-matched to the built-in ones, 256 samples at the full rate and 448 at a quarter of it (46 ms). The same steps as firmware/build/cabinets.py; ir_test.js compares the two.
(function (g) {
  const FS = 44100, HEAD = 256, FROM = 192, TAIL = 448, TAPS = 64, N = 1 << 16;
  function fft(re, im, back) {
    const n = re.length; for (let i = 1, j = 0; i < n; i++) { let b = n >> 1; for (; j & b; b >>= 1) j ^= b; j ^= b; if (i < j) { let t = re[i]; re[i] = re[j]; re[j] = t; t = im[i]; im[i] = im[j]; im[j] = t; } }
    for (let l = 2; l <= n; l <<= 1) { const h = l >> 1, a = (back ? 2 : -2) * Math.PI / l, c = new Float64Array(h), s = new Float64Array(h); for (let k = 0; k < h; k++) { c[k] = Math.cos(a * k); s[k] = Math.sin(a * k); } for (let i = 0; i < n; i += l) for (let k = 0; k < h; k++) { const p = i + k, q = p + h, x = re[q] * c[k] - im[q] * s[k], y = re[q] * s[k] + im[q] * c[k]; re[q] = re[p] - x; im[q] = im[p] - y; re[p] += x; im[p] += y; } }
    if (back) for (let i = 0; i < n; i++) { re[i] /= n; im[i] /= n; }
  }
  function minphase(x) {
    const r = new Float64Array(N), i = new Float64Array(N); r.set(x.subarray(0, N)); fft(r, i); let top = 0; const m = r.map((v, k) => { const a = Math.hypot(v, i[k]); if (a > top) top = a; return a; }); if (!(top > 0)) throw new Error("This file is silent.");
    for (let k = 0; k < N; k++) { r[k] = Math.log(Math.max(m[k], 1e-6 * top)); i[k] = 0; } fft(r, i, true); for (let k = 1; k < N / 2; k++) r[k] *= 2; for (let k = N / 2 + 1; k < N; k++) r[k] = 0; i.fill(0); fft(r, i); for (let k = 0; k < N; k++) { const e = Math.exp(r[k]), a = i[k]; r[k] = e * Math.cos(a); i[k] = e * Math.sin(a); } fft(r, i, true); return r;
  }
  function firwin(n, c) { const h = new Float64Array(n); let s = 0; for (let i = 0; i < n; i++) { const t = i - (n - 1) / 2, w = .54 - .46 * Math.cos(2 * Math.PI * i / (n - 1)); h[i] = w * (t === 0 ? c : Math.sin(Math.PI * c * t) / (Math.PI * t)); s += h[i]; } return h.map(v => v / s); }
  function convert(x) {                                    // mono samples at 44.1 kHz -> the block's bytes
    let p = 0; for (let i = 0; i < x.length; i++) if (Math.abs(x[i]) > Math.abs(x[p])) p = i; const from = Math.max(p - 400, 0), h = minphase(Float64Array.from(x.slice(from, from + 32768))).slice(0, 8192); for (let i = 0; i < 4096; i++) h[4096 + i] *= 1 - i / 4095;
    const r = new Float64Array(N), im = new Float64Array(N); r.set(h); fft(r, im); let a = 0, b = 0; for (let k = 1; k <= N / 2; k++) { const f = k * FS / N; if (f > 80 && f < 6000) { a += (r[k] * r[k] + im[k] * im[k]) / f; b += 1 / f; } } const lv = Math.sqrt(a / b); for (let i = 0; i < h.length; i++) h[i] /= lv;
    const w = i => i < FROM ? 1 : i < HEAD ? .5 + .5 * Math.cos(Math.PI * (i - FROM + .5) / (HEAD - FROM)) : 0, head = Array.from({ length: HEAD }, (_, i) => h[i] * w(i)), lead = (FROM - TAPS) / 4 * 4, q = firwin(255, 5000 / 22050), tail = Array.from({ length: TAIL }, (_, k) => { const m = lead + TAPS - 1 + 4 * k + 127; let s = 0; for (let j = 0; j < 255; j++) { const i = m - j; if (i >= 0 && i < h.length) s += q[j] * h[i] * (1 - w(i)); } return 4 * s; });
    const even = v => { const f = Math.floor(v), d = v - f; return d > .5 || d === .5 && f & 1 ? f + 1 : f; }, o = new Uint8Array(12 + 2 * (HEAD + TAIL)), v = new DataView(o.buffer), k = Math.max(1e-9, ...head.map(Math.abs)), t = Math.max(1e-9, ...tail.map(Math.abs)); o.set([0x4F, 0x43, 0x42, 0x31]); v.setFloat32(4, k / 32767, true); v.setFloat32(8, t / 32767, true); head.forEach((z, i) => v.setInt16(12 + 2 * i, even(z / k * 32767), true)); tail.forEach((z, i) => v.setInt16(12 + 2 * (HEAD + i), even(z / t * 32767), true)); return o;
  }
  const api = { convert }; if (typeof module === "object") module.exports = api; else g.IR = api;
})(this);
