// SPDX-FileCopyrightText: 2026 David G MacDonald
// SPDX-License-Identifier: GPL-3.0-or-later
// Firmware files and the updater in the pedal: checks a file, then sends it as the maker's program does. Knows nothing of the page.
// The updater lies in the first 128 KB of the flash, which nothing here can write. It answers whatever is wrong with the firmware: that is the recovery.
// What it does with a message was tried in emulation: it never looks at the number of a block, so a block whose answer was lost must not go out again; the part starts anew instead.
(function (g) {
  const KNOWN = {                                          // files we know by their SHA-256. run: as far as we know it runs on the board the user has; no: not to be installed
    c368618773097b07c556c951eb10792f9d57be929323366648eb6e083d0d23af: ["maker", "V1.8.2"], "7ea40d3e9ca5802b836846f745270e4cdc16d2058671b6b421cea30150a191f2": ["maker", "V1.8.0"], "368abaca27e5e9bba6997232b087b0d7494c935091d44adc88699b02643eed70": ["maker", "V1.7.4"], b84a04956cca0192a770a1c91aa5055060672390d42e45ddf17a8073ecd58d03: ["maker", "V1.6.3"],
    da6b0a6297f25ab0123335b6762a9fbf61c16011cf1528fb145f8fd46ffd68d9: ["maker", "V1.5.2", "old"], "26a717ac731f46f9d3d6d2ae03d6e56a264b4f876c763907c5a1d27ea3f78ea0": ["maker", "V1.5.0", "old"], "5394f53beadd0a08f48694aaad1d62dbb728755b6769747bf728db20f75e5c9a": ["maker", "V1.4.0", "old"], "8c1c0d1edbf7370652e17f95dda6eccd0c95fbfdce8617e89b5b543cfc7a307b": ["maker", "V1.3.0", "old"], "34793e0df32ab441eeb70a9f6ccd364c7ce2706ba0c7b551a8c7addd94849501": ["maker", "V1.2.1", "old"],
    c10322d513df58528080079d0069fded645a65058304e167b70e1833934bb140: ["maker", "V1.1.2", "old"], "47dce1e29c1de09efcd66040eae3bcc049680edf3f36d7d9b525a24d1b650d0f": ["maker", "V1.1.1", "old"], e92973af5b5ee3e20944452ad951471f32bc8ee85f4e34b2f316aab393a4222e: ["maker", "V1.0.4", "old"],
    "0b4108f63e287147d23a5ddfbe3118438624b0a51a96142ceb1f5d94de37ed31": ["ours", "AnalogRefactored 1.1.1"],
    "0c2c542ff9713c7e82a08d20e19309acf0c6913b8e74584a9628b20e283c9164": ["ours", "AnalogRefactored 1.1.2"],
    "2ac0b840baf77dd7e539a666f9ff84f0cc1049aadd07c08ea1adcf8094dec090": ["ours", "AnalogRefactored 1.1.3"],
    c4de4c286aa68c843eb084cf8f7ae8a6f5cab9a2f2cb65d4354e77742f853e37: ["ours", "AnalogRefactored 1.1.0"],     "f71963e177ea6ef3abb159cc76074df31b4e98125ea4483d2e042c692cf47876": ["ours", "AnalogRefactored 1.0.2"],     "0a11e942eb907ffc90f52fbf638951f1eb51b112bcea0874867ec690d2259272": ["ours", "AnalogRefactored 1.0.1"],     "9b7ae91b77ecf6f057c3e8f122d9a8e807a0471f000202f16e890184f55eea7c": ["ours", "AnalogRefactored 1.0.0"],     "31152f350677958cc63ab142de4a34aa4888efc00ff3a7fe050a2f432c174875": ["ours", "an early version"],     "b1f8f5ecee7f5fd7a195ef068a7d121f2dd3937465fb75261d0b7ad459134ef7": ["ours", "an early version"], "7761876be136d04e5df2fec6107f5c427d579733d7a4823c70cb3a7d00a19091": ["ours", "an early version"], "647b2ea8ecd712d99ff51db49da8c49e2a13fa59c7dd9048273d6d84fd3b9f1c": ["ours", "an early version"], "2404fa9657fb544d8e90e93b045b53e21244513ec1a1f1168daea714901822d5": ["ours", "an early version"], ada2f3e5fd2a883369b15c035f831c89e5177a9a5d95fb28fcdeb00a24a6ffb9: ["ours", "AnalogRefactored r34-A"], "1c54a96055a82b710eb696f5f5566ef344b9a88249a932cf6263cca1fe19be28": ["ours", "r33-B"], "753b05bff90ad1036a77b26dc804a533ffe92c5fe7624866c998fb385dafb20d": ["ours", "r32-A"],
  };
  const ascii = (b, at, n) => { let s = ""; for (let i = 0; i < n && b[at + i]; i++) s += String.fromCharCode(b[at + i]); return s; }, u32 = (b, at) => (b[at] | b[at + 1] << 8 | b[at + 2] << 16 | b[at + 3] << 24) >>> 0;
  const WIRE = [[0x00, 0, 0x4a5000, 0x20000], [0x01, 2, 0x53000, 0x700000], [0x02, 3, 0x20000, 0x4e0000], [0x10, 1, 0x200000 - 180, 0x500000]];          // id on the wire, line of the file's table, most bytes, place. This order: the end of one part may clear the first 4 KB of the next, which is written after it. Cabinets may not reach the user's own at 0x753000
  // ---- a file: everything that can be known without the pedal. Throws in plain words
  function parse(b) {
    const no = t => { throw new Error(t); };
    if (ascii(b, 0, 4) === "HTFW") no("This firmware is for another pedal (GP-5 or GP-50)."); if (b.length < 0x100 || ascii(b, 0, 4) !== "FRMW") no("This is not a firmware file for the GP-200."); if (ascii(b, 0x10, 16) !== "GP-200") no("This firmware is for another pedal: " + ascii(b, 0x10, 16));
    if (u32(b, 4) + 0x30 !== b.length) no("This file is not complete. Get it again."); let sum = 0; for (let i = 0x30; i < b.length; i++) sum = sum + b[i] & 255; if (sum !== b[14]) no("This file is damaged. Get it again.");
    const line = [0, 1, 2, 3].map(i => [u32(b, 0x30 + 8 * i) + 0x30, u32(b, 0x34 + 8 * i)]); let end = 0x50; for (const [a, n] of line) { if (a !== end || !n) no("This file is not put together like a firmware file."); end = a + n; } if (end !== b.length) no("This file is not put together like a firmware file.");
    const tag = ascii(b, 0x58, 4), sp = u32(b, 0x78), go = u32(b, 0x7c); if (!/^[VB]\d\d\d$/.test(tag)) no("This file has no version."); if (u32(b, 0x54) !== 0xffffffff || !(sp >= 0x20000000 && sp <= 0x20280000) || !(go & 1) || go >= 0x81000000) no("The pedal could not start this file.");
    const parts = WIRE.map(([id, k, most, at]) => ({ id, at, most, from: line[k][0], size: line[k][1], blocks: Math.ceil(line[k][1] / 180) }));
    return { bytes: b, tag, parts, big: parts.some(p => p.size > p.most), ours: tag[0] === "B", messages: parts.reduce((n, p) => n + p.blocks + 4, 3) };
  }
  // ---- who made it, and what is to be said about it
  function who(img, sha) {
    const k = KNOWN[sha]; if (k) return { maker: k[0], name: k[1], known: true, old: k[2] === "old" };
    return img.ours ? { maker: "ours", name: `AnalogRefactored ${img.tag[1]}.${img.tag[2]}.${img.tag[3]}`, known: false } : { maker: "?", name: "unknown, says it is " + img.tag, known: false };
  }
  const sx = (...a) => Uint8Array.from([0xF0, 0x7E, 0x48, ...a, 0xF7]), be = v => { const o = []; for (let s = 28; s >= 0; s -= 4) o.push(v >>> s & 15); return o; };
  const LET = new Set([0x01, 0x02, 0x04, 0x05, 0x06, 0x07, 0x09, 0x0B, 0x7F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26]);          // never 08: it writes the pedal's own record. From 20 on: only our own updater knows them (../loader/update.c)
  // ---- the fast way, for a pedal with our own updater: sums of its sectors first, then whole sectors of 4096 bytes, only those that differ, each with its CRC-32; at the end the sums of all four parts
  const CRC = Array.from({ length: 256 }, (_, i) => { let c = i; for (let k = 0; k < 8; k++) c = c & 1 ? c >>> 1 ^ 0xedb88320 : c >>> 1; return c >>> 0; }), crc32 = b => { let c = ~0; for (const x of b) c = c >>> 8 ^ CRC[(c ^ x) & 255]; return ~c >>> 0; }, S4 = 4096;
  const num = (a, i, n) => { let v = 0; for (let k = 0; k < n; k++) v = v * 16 + a[i + k]; return v; };
  function data(img, p) { const d = img.bytes.slice(p.from, p.from + p.size); if (!p.id) d.fill(255, 0, 4); return d; }          // the start mark is the updater's to set
  function sectors(img) { const o = []; for (const p of img.parts) { const d = data(img, p); for (let i = 0; i < d.length; i += S4) { const b = new Uint8Array(S4).fill(255); b.set(d.subarray(i, i + S4)); o.push({ at: p.at + i, b, crc: crc32(b) }); } } return o; }
  function sector(x) { const m = [...be(x.at), ...be(x.crc)]; for (let i = 0; i < S4; i += 7) { const q = x.b.subarray(i, i + 7); m.push(q.reduce((h, v, k) => h | (v >> 7) << k, 0), ...q.map(v => v & 127)); } return sx(0x22, ...m); }
  const WHY = ["", "the three keys were held", "the editor asked for it", "no complete firmware is installed", "the firmware is damaged", "the firmware did not start three times"], STATE = { 0: "none", 1: "there, carries no sum", 2: "whole", 15: "damaged" };
  function block(img, p, k) { const m = new Uint8Array(368), a = p.from + 180 * k, e = p.from + p.size; m.set([0xF0, 0x7E, 0x48, 4, k & 127]); let s = 0; for (let i = 0; i < 180; i++) { const x = a + i < e ? img.bytes[a + i] : 0xFF; m[5 + 2 * i] = x >> 4; m[6 + 2 * i] = x & 15; s += (x >> 4) + (x & 15); } m[365] = s >> 4 & 15; m[366] = s & 15; m[367] = 0xF7; return m; }
  const version = img => sx(0x0B, 1, ...[...img.tag].map(c => c.charCodeAt(0)));
  function* messages(img) { yield sx(1); for (const p of img.parts) { yield version(img); yield sx(0x7F, p.id); yield sx(2, ...be(p.size), ...be(p.blocks)); for (let k = 0; k < p.blocks; k++) yield block(img, p, k); yield sx(5, 0x7B); } yield sx(7); yield sx(9); }          // when nothing goes wrong

  class Updater {
    constructor(port, { wait = 6000 } = {}) { this.port = port; this.wait = wait; this.buf = null; this.want = null; this.again = 0; this.stop = false; }
    feed(bytes) { for (const b of bytes) { if (b >= 0xF8) continue; if (b === 0xF0) this.buf = [b]; else if (this.buf) { this.buf.push(b); if (b === 0xF7) { const m = this.buf; this.buf = null; if (m[1] === 0x7E && m[2] === 0x48) this.want?.(m); } else if (this.buf.length > 5000) this.buf = null; } } }
    put(m) { if (!(m[0] === 0xF0 && m[1] === 0x7E && m[2] === 0x48 && LET.has(m[3]))) throw new Error("This message is not one of an update."); this.port.send(m); }
    ask(m, kind, wait = this.wait) { return new Promise((ok, no) => { const t = setTimeout(() => { this.want = null; ok(null); }, wait); this.want = a => { if (a[3] !== kind) return; clearTimeout(t); this.want = null; ok(a); }; try { this.put(m); } catch (e) { clearTimeout(t); this.want = null; no(e); } }); }
    async hello(wait = 1500) { const a = await this.ask(sx(1), 1, wait); return a && a.length >= 39 ? { model: String.fromCharCode(...a.slice(4, 20)).replace(/\0.*$/s, "").trim(), version: String.fromCharCode(...a.slice(20, 36)).replace(/\0.*$/s, "").trim(), block: a[36] << 4 | a[37] } : null; }
    async able() { const a = await this.ask(sx(0x20), 0x20, 700); return a && a.length >= 23 ? { protocol: a[4], sector: 1 << a[5], name: String.fromCharCode(...a.slice(6, 22)).replace(/\0.*$/s, "") } : null; }          // null: the original's
    async health(memory = false, wait = memory ? 30000 : 8000) {                         // what our updater knows about the pedal; memory: it also tests its SDRAM, some seconds
      const a = await this.ask(sx(0x25, memory ? 1 : 0), 0x25, wait); if (!a || a.length < 52) return null; const g = num(a, 25, 8), st = i => STATE[a[37 + i]] ?? "unknown";
      return { why: WHY[num(a, 4, 2)] ?? "", tries: num(a, 6, 2), copy: a[24], guarded: !(g >>> 31) && (g & 0x7c) === 0x24, version: num(a, 33, 4), wanted: num(a, 8, 8), found: num(a, 16, 8), start: st(0), first: st(1), second: st(2), firmware: st(3), keys: num(a, 41, 8), memory: num(a, 49, 2) === 255 ? null : num(a, 49, 2) };
    }
    async fast(img, each) {
      const all = sectors(img), send = []; for (let i = 0; i < all.length;) { let n = 1; while (n < 16 && i + n < all.length && all[i + n].at === all[i].at + n * S4) n++; const a = await this.ask(sx(0x21, ...be(all[i].at), n >> 4, n & 15), 0x21); if (!a) return "no answer"; const known = a.length === 15 + 8 * n; for (let k = 0; k < n; k++) if (!known || num(a, 14 + 8 * k, 8) !== all[i + k].crc) send.push(all[i + k]); i += n; }
      if (send[0]?.at !== all[0].at) send.unshift(all[0]); this.sent = send.length;          // the program's first sector always: with it the start mark goes, and so nothing half new can start
      for (let k = 0; k < send.length; k++) { if (this.stop) throw Object.assign(new Error("Stopped."), { stopped: true }); let a = null; for (let t = 0; t < 4; t++) { a = await this.ask(sector(send[k]), 3); if (a?.[4] === 0x7F) break; this.again++; } if (!a) return "no answer"; if (a[4] !== 0x7F) return "a sector it did not take"; if (k % 8 === 0 || k + 1 === send.length) { const pc = Math.floor(100 * (k + 1) / send.length); this.put(sx(0x24, pc >> 4, pc & 15)); each?.((k + 1) / send.length); } }          // a sector may go out as often as needed: its place is in it
      const z = await this.ask(sx(0x23, ...img.parts.flatMap(p => [...be(p.size), ...be(crc32(data(img, p)))])), 3, Math.max(60000, 6 * this.wait)); return !z ? "no answer" : z[4] === 0x7F ? "ok" : "the whole does not fit its sums";
    }
    async part(img, p, tell) {                               // "ok", or what went wrong; then the part may start anew
      this.put(version(img)); const e = await this.ask(sx(0x7F, p.id), 0x7F); if (!e || e[4] !== p.id) return "no answer"; const s = await this.ask(sx(2, ...be(p.size), ...be(p.blocks)), 3); if (!s) return "no answer"; if (s[4] !== 0x7F) return "refused";
      for (let k = 0; k < p.blocks; k++) { if (this.stop) throw Object.assign(new Error("Stopped."), { stopped: true }); const m = block(img, p, k); let a = null; for (let t = 0; t < 4; t++) { a = await this.ask(m, 3); if (!a || a[4] === 0x7F) break; this.again++; } if (!a) return "no answer"; if (a[4] !== 0x7F) return "a block it did not take"; tell(k + 1); }          // refused: nothing was written, so again. No answer: it may have been written, so not again
      const z = await this.ask(sx(5, 0x7B), 3); return !z ? "no answer" : z[4] === 0x7F ? "ok" : "not the right number of blocks";
    }
    // Everything of the file, then the start mark. The mark goes out only when each part was confirmed whole; until then the pedal comes up in the updater by itself
    async install(img, each) {
      const h = await this.hello(); if (!h) throw new Error("The pedal's updater does not answer."); if (h.model !== "GP-200" || h.block !== 180) throw new Error(`This updater is not the GP-200's (${h.model}, ${h.block}). Nothing was sent.`); if (img.big) throw new Error("This firmware is larger than its place in the pedal.");
      if ((await this.able())?.protocol >= 1) { let r = ""; for (let t = 0; t < 3 && r !== "ok"; t++) { if (t) this.again++; r = await this.fast(img, each); } if (r !== "ok") throw new Error(`The pedal stopped answering properly (${r}). It is not harmed: its updater stays. Unplug it, switch it off and on, and start again.`); return { repeated: this.again, sectors: this.sent }; }
      const all = img.parts.reduce((n, p) => n + p.blocks, 0); let done = 0; await this.ask(sx(6), 6, 1000);          // forget what an earlier try left
      for (const p of img.parts) { let r = ""; for (let t = 0; t < 3; t++) { if (t) { this.again++; await this.ask(sx(6), 6, 1000); } r = await this.part(img, p, k => { if (k % 50 === 0 || k === p.blocks) each?.((done + k) / all); }); if (r === "ok" || r === "refused") break; } if (r === "refused") throw new Error(`The pedal does not take version ${img.tag}: it is older than what its updater allows.`); if (r !== "ok") throw new Error(`The pedal stopped answering properly (${r}). It is not harmed: its updater stays. Unplug it, switch it off and on, and start again.`); done += p.blocks; }
      await this.ask(sx(7), 7); this.put(sx(9)); return { repeated: this.again };
    }
  }
  const api = { KNOWN, parse, who, messages, Updater, sx, crc32 }; if (typeof module === "object") module.exports = api; else g.FIRMWARE = api;
})(typeof window === "object" ? window : globalThis);
