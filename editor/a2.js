// SPDX-FileCopyrightText: 2026 David G MacDonald
// SPDX-License-Identifier: GPL-3.0-or-later
// A NAM "A2" capture (the text of a .nam file) -> what a capture place of the pedal holds: its Lite network as it is, with a level so that all captures are equally loud. No training. a2_test.js compares the two.
(function (g) {
  const K = [...Array(14).fill(6), 15, 15, ...Array(7).fill(6)], S7 = [1, 3, 7, 17, 41, 101, 239], D = [...S7, ...S7, 1, 13, ...S7], NW = 1871, SIZE = 7564, FS = 48000, same = (a, b) => Array.isArray(a) && a.length === b.length && a.every((x, i) => x === b[i]);
  function lite(j) {                                       // the Lite network's weights; stops with words for anything else
    if (!j || typeof j !== "object" || !j.architecture) throw new Error("This is not a NAM file."); const old = "This is an older NAM capture without an A2 Lite network. The pedal plays A2 captures as they are; older ones have to be converted first.";
    const ms = j.architecture === "SlimmableContainer" ? (j.config?.submodels ?? []).map(m => m.model) : j.architecture === "WaveNet" ? [j] : [];
    for (const m of ms.filter(m => Array.isArray(m?.weights)).sort((a, b) => a.weights.length - b.weights.length)) {
      const l = m.config?.layers, a = l?.[0]; if (l?.length !== 1 || a.channels !== 3 || a.bottleneck !== 3 || !same(a.kernel_sizes, K) || !same(a.dilations, D) || m.weights.length !== NW || !Array.isArray(a.activation) || !a.activation.every(x => x?.type === "LeakyReLU" && x.negative_slope === .01) || a.head?.kernel_size !== 16 || Math.round(m.sample_rate ?? 48000) !== 48000) continue;
      if (Object.entries(a).some(([k, v]) => (k.endsWith("film") || k === "head1x1") && v?.active) || !(a.gating_mode ?? ["none"]).every(x => x === "none")) continue; const w = Float32Array.from(m.weights); if (w.every(x => Number.isFinite(x) && Math.abs(x) < 1e4)) return w;
    } throw new Error(old);
  }
  function run(w, x) {                                     // the network, silence before it
    const P = 6400, n = P + x.length, inp = new Float64Array(n); inp.set(x, P); let p = 0, u = [0, 1, 2].map(c => inp.map(v => v * w[c])); p = 3; const h = [0, 1, 2].map(() => new Float64Array(n));
    K.forEach((k, l) => {
      const d = D[l], W = p, b = W + 9 * k, m = b + 3, L = m + 3, lb = L + 9; p = lb + 3; const z = [0, 1, 2].map(c => inp.map(v => w[b + c] + w[m + c] * v)), v = [0, 1, 2].map(() => new Float64Array(n));
      for (let t = 0; t < k; t++) { const s = d * (k - 1 - t), [u0, u1, u2] = u; for (let c = 0; c < 3; c++) { const a0 = w[W + 3 * k * c + t], a1 = w[W + 3 * k * c + k + t], a2 = w[W + 3 * k * c + 2 * k + t], q = z[c]; for (let i = s, o = 0; i < n; i++, o++) q[i] += a0 * u0[o] + a1 * u1[o] + a2 * u2[o]; } }
      const [z0, z1, z2] = z; for (let c = 0; c < 3; c++) { const q = z[c], r = h[c]; for (let i = 0; i < n; i++) { if (!(q[i] > 0)) q[i] *= .01; r[i] += q[i]; } } for (let c = 0; c < 3; c++) { const a = w[L + 3 * c], a1 = w[L + 3 * c + 1], a2 = w[L + 3 * c + 2], e = w[lb + c], q = u[c], r = v[c]; for (let i = 0; i < n; i++) r[i] = q[i] + a * z0[i] + a1 * z1[i] + a2 * z2[i] + e; } u = v;
    });
    const y = new Float64Array(n).fill(w[p + 48]), sc = w[p + 49]; for (let c = 0; c < 3; c++) for (let t = 0; t < 16; t++) { const a = w[p + 16 * c + t], q = h[c], s = 15 - t; for (let i = s; i < n; i++) y[i] += a * q[i - s]; } return y.subarray(P).map(v => v * sc);
  }
  function pluck() { const n = 72000, x = new Float64Array(n), f = [82.41, 110, 146.83, 196, 246.94, 329.63, 220, 440], a = [1, .5, .8, .35, .9, .6, 1, .7]; for (let i = 0; i < 8; i++) for (let h = 1; h < 13; h++) { const e = a[i] * Math.sin(Math.PI * h * .13) / h; for (let k = 0; k < n - i * 9000; k++) { const t = k / FS; x[i * 9000 + k] += e * Math.sin(2 * Math.PI * f[i] * h * t) * Math.exp(-t * (2.5 + 1.2 * h)); } } const m = x.reduce((m, v) => Math.max(m, Math.abs(v)), 0); return x.map(v => v * .35 / m); }
  function loud(y) { const m = y.reduce((s, v) => s + v, 0) / y.length; let s = 0, a = 0, b = 0, c = 0, d = 0; for (const v of y) { const x = v - m, q = 1.53512485958697 * x + a; a = -2.69169618940638 * x + 1.69065929318241 * q + b; b = 1.19839281085285 * x - .73248077421585 * q; const r = q + c; c = -2 * q + 1.99004745483398 * r + d; d = q - .99007225036621 * r; s += r * r; } return 10 * Math.log10(s / y.length + 1e-20); }
  const nap = () => new Promise(k => setTimeout(k, 0)), lim = (x, a, b) => Math.min(b, Math.max(a, x));
  async function convert(text, name, step = () => {}) {    // -> the place's bytes. step(done, all) between the ten measurements
    let j; try { j = JSON.parse(text); } catch (e) { throw new Error("This is not a NAM file."); } const w = lite(j), x = pluck(), lx = loud(x); step(0, 10); await nap(); const lv = loud(run(w, x)) - lx, make = [];
    for (let d = -20; d <= 20; d += 5) { step(make.length + 1, 10); await nap(); make.push(lim(lv + lx - loud(run(w, x.map(v => lim(v * 10 ** (d / 20), -4, 4)))) + 1.5 * d / 20, -60, 60)); }
    const b = new Uint8Array(SIZE), v = new DataView(b.buffer); b.set([0x4F, 0x41, 0x32, 0x31]); v.setUint32(4, SIZE, true); for (let i = 0; i < Math.min(23, name.length); i++) { const c = name.charCodeAt(i); b[16 + i] = c > 31 && c < 127 ? c : 63; } v.setFloat32(40, 10 ** (lim(3 - lv, -40, 40) / 20), true); make.forEach((m, i) => v.setFloat32(44 + 4 * i, m, true)); w.forEach((x, i) => v.setFloat32(80 + 4 * i, x, true)); let s = 1; for (let i = 16; i < SIZE; i += 4) s = ((s << 5 | s >>> 27) + v.getUint32(i, true)) >>> 0; v.setUint32(8, s, true); return b;
  }
  const label = (text, file) => { let n = file.replace(/\.nam$/i, ""); const m = /\(([^()]{3,})\)\s*$/.exec(n); try { n = m ? m[1] : n; } catch (e) { /* the file's name */ } return n.replace(/[_\s]+/g, " ").trim().slice(0, 15); };
  const api = { convert, label, lite, run, pluck, loud }; if (typeof module === "object") module.exports = api; else g.A2 = api;
})(this);
