// SPDX-FileCopyrightText: 2026 David G MacDonald
// SPDX-License-Identifier: GPL-3.0-or-later
// The live half of the editor: talks to a pedal over any port that can send and receive SysEx (Web MIDI in the page, an emulated pedal in live_test.js).
// Locks. 0 read: only questions. 1 play: changes the patch being edited, which choosing another patch undoes, and the settings a person turns on the Setup page (the pedal keeps those). 2 store: writes to the pedal's memory; the page opens it for one job at a time, and what was there is read first.
// A diagnostics image (../diag/, its version is 100 and more) keeps no patches and takes four messages more: test programs and their questions (lab.js).
// Everything goes out through send(), which refuses any message that is not on the list for the lock that is open. One question at a time; every one waits for its answer.
(function (g) {
  const G = typeof module === "object" ? require("./gp2.js") : g.GP2, { frames, records, record, make, QUERY, SET } = G;
  const cat = (...a) => { const o = new Uint8Array(a.reduce((n, x) => n + x.length, 0)); let p = 0; for (const x of a) { o.set(x, p); p += x.length; } return o; };
  const u16 = (...v) => new Uint8Array(v.flatMap(x => [x & 255, x >> 8 & 255])), view = b => new DataView(b.buffer, b.byteOffset, b.byteLength), spacer = record(0, new Uint8Array(4));
  const text = (b, n) => { let s = ""; for (let i = 0; i < n && b[i]; i++) s += String.fromCharCode(b[i]); return s; }, chars = (s, n) => { const o = new Uint8Array(n); for (let i = 0; i < Math.min(s.length, n - 1); i++) { const c = s.charCodeAt(i); o[i] = c > 31 && c < 127 ? c : 63; } return o; };
  const ASK = new Set([0, 1, 7, 12, 15, 16, 0x1000, 0x1002, 0x1004, 0x1006, 0x1007, 0x1008, 0x1009, 0x100e, 0x1012, 0x2001, 0x3000, 0x3001, 0x3002, 0x3003, 0x3005, 0x3007, 0x3008, 0x3010, 0x3011, 0x3100, 0x3101]), LAB = new Set([0x3102, 0x3103, 0x3104, 0x3105]), TELL = [new Set(), new Set([0, 5, 6, 8, 12, 15, 16, 0x15, 0x16, 0x1001, 0x1005, 0x1008, 0x100f, 0x1011, 0x3003, 0x3004, 0x3005, 0x3006]), new Set([7, 0x100a, 0x1013, 0x1015, 0x100c, 0x2003, 0x2009])],
    GLOBAL = new Set([0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12, 14, 15, 16, 17, 18, 19, 20, 21, 24, 30, 31, 32, 33, 34, 35, 36, 40]),          // of the global settings: not 23 and 41 (delete), not 39 (reset)
    PART = new Set([2, 8, 0xc, 0xf, 0x10, 0x14, 0x3004]);
  const whole = r => r.length > 30 && r[0].type === 0 && r[1].type === 1 && r.slice(2).every(q => PART.has(q.type));     // a whole patch for a place
  const sum4 = b => { let s = 0; for (const x of b) s += x; return new Uint8Array([s & 255, s >>> 8 & 255, s >>> 16 & 255, s >>> 24]); }, place = s => s >= 0 && s < 256;

  const status = d => { const v = view(d); return { in: v.getFloat32(0, true), out: v.getFloat32(4, true), cpu: v.getFloat32(8, true), cpuTop: v.getFloat32(12, true), over: d[16] === 1, drums: d[17] === 1, page: d[18], changed: d[19] === 1, slot: v.getUint16(20, true), tempo: v.getUint16(22, true), master: v.getFloat32(24, true), ...(d.length >= 32 ? { scene: d[28], scenes: d[29], all: d[30] === 1 } : {}) }; };
  class Pedal {
    constructor(port, { wait = 1200, gap = 0, now = Date.now } = {}) { this.port = port; this.wait = wait; this.gap = gap; this.now = now; this.lock = 0; this.join = new G.Joiner(); this.buf = null; this.line = Promise.resolve(); this.open = null; this.onchange = null; this.onlog = null; this.head = null; }
    // ---- bytes in: whole or split SysEx, in any pieces
    feed(bytes) {
      for (const b of bytes) {
        if (b >= 0xF8) continue; if (b === 0xF0) this.buf = [b]; else if (this.buf) { if (b >= 0x80 && b !== 0xF7) { this.buf = null; continue; } this.buf.push(b); if (this.buf.length > 600) this.buf = null; else if (b === 0xF7) { const m = this.join.push(Uint8Array.from(this.buf)); this.buf = null; if (m) this.message(m); } }
      }
    }
    message(m) {
      const r = records(m.data); this.onlog?.("in", m.data); if (!r) return; const w = this.open;
      if (w) { const a = w.want(r, m.data); if (a !== undefined && a !== null && a !== false) { this.open = null; w.done(a); if (w.quiet) return; } }
      for (const q of r) this.notice(q);
    }
    notice(q) {                                              // what the pedal tells by itself, or as an echo
      const d = q.data, v = view(d), f = x => this.onchange?.(x);
      if (q.type === 5 && d.length >= 12) f({ what: "knob", block: d[0], place: d[1], value: v.getFloat32(8, true) });
      else if (q.type === 0x15 && d.length >= 2) f({ what: "on", block: d[0], on: d[1] === 1 });
      else if (q.type === 0x16 && d.length >= 8) f({ what: "effect", block: d[0], id: v.getUint32(4, true) });
      else if (q.type === 0x1008 && d.length >= 4 && v.getUint16(0, true) === 0) f({ what: "patch", slot: v.getUint16(2, true) });
      else if (q.type === 8 && d.length >= 15) f({ what: "order", order: Array.from(d.subarray(4, 15)), send: d[2], ret: d[3] });
      else if (q.type === 6 && d.length >= 4) f({ what: ["volume", "tempo", "genre", "loopsend", "loopreturn", "loopmode", "pan"][v.getUint16(0, true)], value: v.getInt16(2, true) });
      else if (q.type === 12 && d.length >= 12) f({ what: "exp", page: d[0] >> 4, i: d[0] & 15, slot: v.getInt8(1), place: d[2], hi: v.getFloat32(4, true), lo: v.getFloat32(8, true) });
      else if (q.type === 15 && d.length >= 8) f({ what: "ctrl", i: d[0], on: d[1], mask: v.getUint32(4, true) });
      else if (q.type === 16 && d.length >= 3) f({ what: "quick", i: d[0], slot: v.getInt8(1), place: d[2] });
      else if (q.type === 0x1008 && d.length >= 4) f({ what: "setting", sub: v.getUint16(0, true), value: v.getInt16(2, true) });
      else if (q.type === 0x3003 && d.length >= 4) f({ what: "our", sub: v.getUint16(0, true), value: v.getInt16(2, true) });
      else if (q.type === 0x1005 && d.length >= 8) f({ what: "geq", k: v.getUint16(0, true), value: v.getFloat32(4, true) });
      else if (q.type === 0x100f && d.length >= 4) f({ what: "foot", set: d[0], n: d[2], fn: v.getInt8(3) });
      else if (q.type === 0x1001 && d.length >= 4) f({ what: ["drum", "drumvol", "drumbpm"][v.getUint16(0, true)], value: v.getUint16(2, true) });
      else if (q.type === 0x1011 && d.length >= 4 && v.getUint16(0, true) === 0) f({ what: "drums", on: v.getUint16(2, true) === 1 });
      else if (q.type === 0x2003 && d.length >= 20) f({ what: "saved", slot: v.getUint16(0, true), name: text(d.subarray(4), 16) });
      else if (q.type === 0x3005 && d.length >= 4) f({ what: "scene", how: v.getUint16(0, true), n: v.getUint16(2, true) });
      else if (q.type === 0x3001 && d.length >= 28) f({ what: "status", ...status(d) });
      else if (q.type === 0x2005 && d.length >= 4) f({ what: "reset", done: v.getUint16(0, true) >= 100 });
      else if (q.type === 0x1011 && d.length >= 4 && v.getUint16(0, true) === 1) f({ what: "changed", yes: v.getUint16(2, true) === 1 });
    }
    // ---- bytes out
    async send(kind, data) {
      const r = records(data); if (!r || !r.length) throw new Error("not a message"); const ok = kind === QUERY ? r.every(q => ASK.has(q.type)) : kind === SET && ([1, 2].some(l => l <= this.lock && r.every(q => TELL[l].has(q.type))) || this.lock > 1 && whole(r) || this.ours >= 100 && r.every(q => LAB.has(q.type)));
      if (!ok) throw new Error(kind === SET && ([1, 2].some(l => r.every(q => TELL[l].has(q.type))) || whole(r)) ? "This is locked. Allow it first." : "This message is not on the list of what the editor may send.");
      if (kind === SET && r.some(q => q.type === 0x1008 && !GLOBAL.has(view(q.data).getUint16(0, true)) || q.type === 0x1011 && view(q.data).getUint16(0, true) !== 0)) throw new Error("This setting is not on the list of what the editor may change.");
      this.onlog?.("out", data); this.busy = (this.busy || 0) + 1; const mine = (this.wire || Promise.resolve()).then(async () => { for (const f of frames(kind, data)) { this.port.send(f); if (this.gap) await new Promise(k => setTimeout(k, this.gap)); } }).finally(() => { this.busy--; }); this.wire = mine.catch(() => {}); await mine;          // whole messages one behind the other: a piece of another one in between would spoil both
    }
    ask(kind, data, want, { wait = this.wait, what = "an answer", quiet = false } = {}) {
      const go = () => new Promise((done, no) => { const t = setTimeout(() => { if (this.open === w) this.open = null; no(new Error(`The pedal did not send ${what}.`)); }, wait), w = { want, quiet, done: x => { clearTimeout(t); done(x); } }; this.open = w; this.send(kind, data).catch(e => { clearTimeout(t); this.open = null; no(e); }); });
      const p = this.line.then(go, go); this.line = p.catch(() => {}); return p;
    }
    // The one message that starts the pedal's updater (the original firmware knows it too). Not on any list: only the page for firmware asks for it
    toUpdater() { for (const f of frames(SET, record(0x2000, new Uint8Array(4)))) this.port.send(f); }
    tell(kind, data) { const p = this.line.then(() => this.send(kind, data)); this.line = p.catch(() => {}); return p; }
    // ---- questions
    async identity() { const d = await this.ask(...make.identity(), r => r[0].type === 0x2001 && r[0].data.length >= 4 && r[0].data, { what: "its identity" }); return [view(d).getUint16(0, true), view(d).getUint16(2, true)]; }
    async patchNow() { return this.ask(QUERY, record(0x1008, u16(0, 0)), r => { const q = r.find(q => q.type === 0x1008 && q.data.length >= 4 && view(q.data).getUint16(0, true) === 0); return q ? view(q.data).getUint16(2, true) + "" : null; }, { what: "the patch number", quiet: true }).then(Number); }
    async nameOf(slot) { return this.ask(QUERY, record(7, cat(u16(slot, 0), new Uint8Array(16))), r => { const q = r.find(q => q.type === 7 && view(q.data).getUint16(0, true) === slot); return q ? { n: text(q.data.subarray(4), 16) } : null; }, { what: "a patch name" }).then(async x => x.n.length === 15 ? (await this.read(slot)).name : x.n); }                 // this answer has room for 15 letters, a name may have 16
    async names(from, to, each) { for (let s = from; s < to; s++) each(s, await this.nameOf(s)); }
    async read(slot, edited = false) {
      const [k, d] = edited ? make.readEdited(slot) : make.readPreset(slot), m = await this.ask(k, d, (r, raw) => r.length > 12 && r.some(q => q.type === 0x14) && Uint8Array.from(raw), { what: "the patch", wait: 3 * this.wait, quiet: true }); return G.Preset.fromPedal(m);
    }
    edited(slot) { return this.read(slot, true); }
    async captures() { const o = []; for (let i = 0; i < 10; i++) o.push(await this.ask(QUERY, record(0x1012, cat(u16(i, 0), new Uint8Array(20))), r => { const q = r.find(q => q.type === 0x1012 && q.data.length >= 24 && view(q.data).getUint16(0, true) === i); return q ? { state: view(q.data).getUint16(2, true), name: text(q.data.subarray(8), 16), a2: view(q.data).getUint32(4, true) === 0x3132414F } : null; }, { what: "the capture names" })); return o; }
    async image() { try { const d = await this.ask(QUERY, record(0x3000, new Uint8Array(4)), r => { const q = r.find(q => q.type === 0x3000 && q.data.length >= 20); return q ? q.data : null; }, { wait: 500, what: "its version" }); this.ours = view(d).getUint16(0, true); return text(d.subarray(4), 16); } catch (e) { this.ours = 0; return null; } }          // images from r18 on; older ones and the original's do not answer
    // ---- the boot loader's 128 KB, from 0.9.1 on (../engine/bootarea.c)
    async boot() {                                         // null: this firmware does not say
      try { const d = await this.ask(QUERY, record(0x3010, new Uint8Array(4)), r => { const q = r.find(q => q.type === 0x3010 && q.data.length >= 40); return q ? q.data : null; }, { wait: 2500, what: "its boot loader" }), v = view(d), x = v.getUint32(8, true), g = v.getUint32(12, true), why = v.getUint32(16, true);
        return { whose: ["unknown", "original", "ours"][v.getUint16(0, true)], version: x ? v.getUint16(0, true) === 1 ? "V1.0.6" : `${x >> 4}.${x & 15}` : "", firmware: v.getInt16(2, true), open: v.getUint16(4, true) === 1, guarded: !(g >>> 31), why: why & 0x90 ? "watchdog" : why & 1 ? "power" : "restart", start: v.getUint32(20, true), updater: v.getUint32(24, true), staged: v.getUint32(28, true) }; } catch (e) { return null; }
    }
    async bootCopy(each) { const o = new Uint8Array(0x20000); for (let i = 0; i < 256; i++) { o.set(await this.ask(QUERY, record(0x3011, u16(i, 0)), r => { const q = r.find(q => q.type === 0x3011 && q.data.length >= 516 && view(q.data).getUint16(0, true) === i); return q ? Uint8Array.from(q.data.subarray(4, 516)) : null; }, { what: "a piece of its boot loader" }), 512 * i); each?.((i + 1) / 256); } return o; }
    // Hands the pedal another boot loader and asks it to take it. It looks at every byte of it, and then the one who stands at the pedal is asked there. Not on any list: only the page for firmware calls it
    async bootOffer(b, crc, each) {
      const go = (type, d, what, wait) => { const run = () => new Promise((ok, no) => { const w = { want: r => { const q = r.find(q => q.type === type && q.data.length >= 4); return q ? { n: view(q.data).getUint16(0, true) } : null; }, quiet: true, done: x => { clearTimeout(t); ok(x.n); } }, t = setTimeout(() => { if (this.open === w) this.open = null; no(new Error(`The pedal did not answer (${what}).`)); }, wait); this.open = w; for (const f of frames(SET, record(type, d))) this.port.send(f); }), p = this.line.then(run, run); this.line = p.catch(() => {}); return p; };
      if (b.length !== 0x20000) throw new Error("A boot loader has 131,072 bytes."); for (let i = 0; i < 256; i++) { const n = await go(0x3012, cat(u16(i, 0), b.subarray(512 * i, 512 * i + 512)), "a piece", 2000); if (n !== i) throw new Error("The pedal answered something else."); each?.((i + 1) / 256); }
      const r = await go(0x3013, cat(u16(0, 0), u16(crc & 65535, crc >>> 16)), "the offer", 6000); return ["", "This firmware does not write boot loaders. That needs an image made for it.", "It is not a boot loader we know, or it does not fit this pedal.", "It did not arrive whole. Try again.", "The firmware in the pedal is not whole. Install it again first."][r] ?? "Refused.";
    }
    status() { if (this.ours && !this.busy && !this.open) this.send(QUERY, record(0x3001, new Uint8Array(4))).catch(() => {}); }                              // asks and does not wait: the answer comes as a notice. Never between the pieces of another message
    // ---- how much each effect takes (images from r21 on). tone 1: a guitar inside the pedal plays, the outputs are silent, for three seconds from each question on; 2: that ends
    async costs(tone = 0) { return this.ask(QUERY, record(0x3008, u16(tone, 0)), r => { const q = r.find(q => q.type === 0x3008 && q.data.length >= 88); if (!q) return null; const v = view(q.data); return Array.from({ length: 11 }, (_, i) => [v.getUint32(8 * i, true), v.getUint32(8 * i + 4, true)]); }, { what: "what its effects take" }); }
    async speed(each) {                                      // the pieces of engine/speed.c: [cycles for the whole, loops, how much more the slowest of five took]; and eight registers
      const some = n => this.ask(QUERY, record(0x3007, u16(n, 0)), r => { const q = r.find(q => q.type === 0x3007 && q.data.length >= 68 && view(q.data).getUint16(0, true) === n); if (!q) return null; const v = view(q.data); return { all: v.getUint16(2, true), l: Array.from({ length: 8 }, (_, i) => [v.getUint32(4 + 8 * i, true), v.getUint16(8 + 8 * i, true), v.getUint16(10 + 8 * i, true)]) }; }, { what: "its speed" });
      const o = [], reg = (await some(0x1000)).l.map(x => x[0]); for (let n = 0, all = 1; n < all; n += 8) { const a = await some(n); all = a.all; o.push(...a.l); each?.(o.length / all); if (o.length >= all) o.length = all; } return { registers: reg, pieces: o };
    }
    async measure(list, each, stop = () => false, pause = t => new Promise(k => setTimeout(k, t))) {          // list: [block, id, name]. One effect at a time, all else off; the patch on show is chosen anew at the end, as it is stored
      const slot = +await this.patchNow(), o = []; const speed = await this.speed(x => each?.(x * .05, "The processor"));
      try { for (let b = 0; b < 11; b++) await this.toggle(b, false); await this.costs(1);
        for (let i = 0; i < list.length && !stop(); i++) { const [b, id, name] = list[i]; each?.(.05 + .95 * i / list.length, name); if (i && list[i - 1][0] !== b) await this.toggle(list[i - 1][0], false); await this.effect(b, id); await this.toggle(b, true); await this.costs(1); await pause(260); await this.costs(1); await pause(260); const c = (await this.costs(1))[b]; o.push({ block: b, id, name, mean: c[0], most: c[1] }); }
      } finally { await this.costs(2); await this.choose(slot); }
      return { speed, effects: o };
    }
    async names32(n) { return this.ask(QUERY, record(0x3002, u16(n, 0)), r => { const q = r.find(q => q.type === 0x3002 && view(q.data).getUint16(0, true) === n && q.data.length >= 516); return q ? Array.from({ length: 32 }, (_, i) => text(q.data.subarray(4 + 16 * i), 16)) : null; }, { what: "the patch names" }); }
    async allNames(each) { if (this.ours) for (let n = 0; n < 8; n++) (await this.names32(n)).forEach((t, i) => each(32 * n + i, t)); else await this.names(0, 256, each); }
    async settings() {                                       // everything on the Setup page in one answer
      const r = await this.ask(QUERY, record(0x1006, new Uint8Array(4)), r => r.some(q => q.type === 0x1007) && r.some(q => q.type === 0x1004) && r.map(q => ({ type: q.type, data: Uint8Array.from(q.data) })), { what: "its settings", wait: 3 * this.wait }), one = t => r.find(q => q.type === t).data, s = one(0x1007), v = view(s), h = o => v.getInt16(o, true), g = view(one(0x1004)), dr = view(one(0x1002));
      const o = { 1: h(6), 2: h(8), 3: h(10), 4: h(12), 5: h(14), 6: h(16), 7: h(18), 8: h(20), 9: h(22), 14: h(28), 15: h(30), 16: h(32), 17: h(34), 18: h(36), 19: h(38), 20: h(40), 21: h(42), 12: v.getInt8(45), 24: h(48), 40: s[57], 30: h(58), 31: h(60), 32: h(62), 33: h(64), 34: h(66), 35: h(68), 36: h(70) };
      const our = {}; if (this.ours) for (let k = 0; k < 12; k++) our[k] = await this.ask(QUERY, record(0x3003, u16(k, 0)), r => { const q = r.find(q => q.type === 0x3003 && view(q.data).getUint16(0, true) === k); return q ? { x: view(q.data).getInt16(2, true) } : null; }, { what: "a setting" }).then(q => q.x);
      return { set: o, our, geq: Array.from({ length: 31 }, (_, i) => g.getFloat32(4 * i, true)), feet: r.filter(q => q.type === 0x100e).map(q => Array.from(new Int8Array(q.data.buffer, q.data.byteOffset + 20, 20))), drum: { index: dr.getUint16(0, true), bpm: dr.getUint16(2, true), vol: dr.getUint16(4, true) }, drums: one(0x1000)[0] === 1 };
    }
    async irs() { const o = []; for (let i = 0; i < 20; i++) o.push(await this.ask(QUERY, record(0x1009, cat(u16(i, 0), new Uint8Array(20))), r => { const q = r.find(q => q.type === 0x1009 && q.data.length >= 24 && view(q.data).getUint16(0, true) === i); return q ? { state: view(q.data).getUint16(2, true), name: text(q.data.subarray(8), 16) } : null; }, { what: "the names of your cabinets" })); return o; }          // state 1: empty
    // ---- lock 1: settings the pedal keeps
    setting(sub, x) { return this.tell(SET, record(0x1008, u16(sub, x & 0xffff))); }
    our(sub, x) { return this.tell(SET, record(0x3003, u16(sub, x & 0xffff))); }
    geq(k, x) { const d = new Uint8Array(8), v = view(d); v.setUint16(0, k, true); v.setFloat32(4, x, true); return this.tell(SET, record(0x1005, d)); }
    foot(set, n, fn) { return this.tell(SET, record(0x100f, Uint8Array.of(set, 0, n, fn & 255))); }
    drum(what, x) { return this.tell(SET, record(0x1001, u16(what, x))); }                   // 0 style, 1 volume, 2 tempo
    drums(on) { return this.tell(SET, record(0x1011, u16(0, on ? 1 : 0))); }
    // ---- lock 1: the patch being edited
    level(sub, x) { return this.tell(SET, cat(spacer, record(6, u16(sub, Math.round(x) & 0xffff)))); }                                                        // 0 volume, 1 tempo, 3 and 4 levels of the FX loop, 5 its mode, 6 pan
    quick(i, slot, at) { return this.tell(SET, cat(spacer, record(16, Uint8Array.of(i, slot & 255, at, 0)))); }
    ctrl(i, mask) { const d = new Uint8Array(8); d[0] = i; view(d).setUint32(4, mask, true); return this.tell(SET, cat(spacer, record(15, d))); }
    exp(page, i, e) { const d = new Uint8Array(12), v = view(d); d[0] = page << 4 | i; d[1] = e.slot & 255; d[2] = e.slot < 0 ? 0 : e.place; v.setFloat32(4, e.hi, true); v.setFloat32(8, e.lo, true); return this.tell(SET, cat(spacer, record(12, d))); }
    async become(slot, now, want) {                          // turns the patch being edited (now) into another (want) by single steps, reads back what the pedal has then. Nothing is stored
      for (let b = 0; b < 11; b++) {
        if (now.effect(b) !== want.effect(b)) { await this.effect(b, want.effect(b)); for (let k = 0; k < 15; k++) now.setValue(b, k, NaN); }
      }
      if (now.chain.join() !== want.chain.join() || now.loop.send !== want.loop.send || now.loop.ret !== want.loop.ret) await this.order(want);
      const w = want.loop, n = now.loop; for (let i = 0; i < 2; i++) if (w.levels[i] !== n.levels[i]) await this.level(3 + i, w.levels[i]); if (w.mode !== n.mode) await this.level(5, w.mode);
      if (now.level !== want.level) await this.level(0, want.level); if (now.pan !== want.pan) await this.level(6, want.pan); if (now.tempo !== want.tempo) await this.level(1, want.tempo);
      for (let i = 0; i < 8; i++) if (now.ctrl(i).mask !== want.ctrl(i).mask) await this.ctrl(i, want.ctrl(i).mask);
      for (let i = 0; i < 9; i++) { const a = now.exp(i / 3 | 0, i % 3), b = want.exp(i / 3 | 0, i % 3); if (JSON.stringify(a) !== JSON.stringify(b)) await this.exp(i / 3 | 0, i % 3, b); }
      for (let i = 0; i < 3; i++) { const a = now.quick(i), b = want.quick(i); if (a.slot !== b.slot || a.place !== b.place) await this.quick(i, b.slot, b.place); }
      for (let b = 0; b < 11; b++) for (const [k, moves] of this.knobs ? this.knobs(b, want.effect(b)) : []) { const x = want.value(b, k); if (now.value(b, k) === x) continue; await this.knob(b, k, want.effect(b), x); if (moves != null) now.setValue(b, moves, NaN); }          // knobs(block, effect): places, each Sync before the time it governs, with that one's place: the pedal sets it anew
      for (let b = 0; b < 11; b++) if (now.on(b) !== want.on(b)) await this.toggle(b, want.on(b));
      { const s = want.sceneBytes(); if (this.ours >= 3 && (s || now.sceneBytes())) await this.tell(SET, record(0x3004, s || new Uint8Array(380))); }                  // last: the steps before have made knobs the scene's own
      return this.edited(slot);
    }
    // ---- scenes (images from r20 on): how 0 go to, 1 knobs change all scenes, 2 remove, 3 copy the one on show there, 4 this knob alike in all (block, 11 for the volume, and place)
    scene(how, n) { return this.tell(SET, record(0x3005, u16(how, n))); }
    sceneName(n, t) { return this.tell(SET, record(0x3006, cat(u16(n, 0), chars(t, 9).subarray(0, 8)))); }
    knob(b, k, id, x) { return this.tell(...make.knob(b, k, id, x)); }
    toggle(b, on) { return this.tell(...make.toggle(b, on)); }
    effect(b, id) { return this.tell(...make.effect(b, id)); }
    order(p) { return this.tell(SET, cat(spacer, record(8, Uint8Array.from(p.order)))); }
    volume(x) { return this.tell(SET, cat(spacer, record(6, u16(0, Math.max(0, Math.min(100, Math.round(x)))))) ); }
    choose(slot) { if (!place(slot)) throw new Error("There is no such place."); return this.tell(...make.selectPreset(slot)); }
    // ---- lock 2: the pedal's memory
    async save(slot, name, keep) {                           // the patch being edited, as it is on the pedal, into a place; keep(old) gets what was there first
      if (!place(slot)) throw new Error("There is no such place."); if (this.lock < 2) throw new Error("This is locked. Allow it first."); await keep(await this.read(slot)); await this.tell(SET, record(0x2003, cat(u16(slot, 0), chars(name, 20)))); const p = await this.read(slot); if (p.name !== text(chars(name, 20), 16)) throw new Error("The place does not hold the patch after saving."); return p;
    }
    async write(slot, p, keep) {                             // a preset file into a place
      if (!place(slot)) throw new Error("There is no such place."); if (this.lock < 2) throw new Error("This is locked. Allow it first."); const old = await this.read(slot); await keep(old); const d = (this.ours >= 3 ? p : p.plain()).toPedal(slot); await this.tell(SET, d); const q = await this.read(slot); if (!(this.ours >= 3 ? p : p.plain()).same(q)) throw new Error("What the pedal holds now differs from what was sent. Put the old patch back from the copy."); return q;
    }
    async rename(slot, name, keep) { if (!place(slot)) throw new Error("There is no such place."); if (this.lock < 2) throw new Error("This is locked. Allow it first."); await keep(await this.read(slot)); await this.tell(SET, record(7, cat(u16(slot, 0), chars(name, 20)))); const q = await this.read(slot); if (q.name !== text(chars(name, 17), 16)) throw new Error("The pedal did not take the new name."); return q; }
    async clear(slot, keep) { if (!place(slot)) throw new Error("There is no such place."); if (this.lock < 2) throw new Error("This is locked. Allow it first."); await keep(await this.read(slot)); await this.tell(SET, record(0x2009, u16(slot, 0))); return this.read(slot); }
    async cabinet(slot, name, body) {                        // an impulse response in our form (ir.js), 0x1000 bytes, into one of the twenty places
      if (!(slot >= 0 && slot < 20)) throw new Error("There are twenty places for cabinets of your own."); if (body.length > 0x1000 || text(body, 4) !== "OCB1") throw new Error("This is not a cabinet made with our converter."); const b = new Uint8Array(0x1000); b.set(body);
      const ok = await this.ask(SET, record(0x100a, cat(u16(slot, 0), sum4(b), chars(name, 16), b)), r => { const q = r.find(q => q.type === 0x100b && view(q.data).getUint16(0, true) === slot); return q ? { ok: view(q.data).getUint16(2, true) } : null; }, { wait: 15000, what: "that it has stored the cabinet" }); if (ok.ok !== 1) throw new Error("The pedal refused the cabinet.");
    }
    async capture(slot, name, body) {                        // one of ours (capture.py), 0x2000 bytes, into a capture place
      if (!(slot >= 0 && slot < 10)) throw new Error("There are ten places for captures."); if (body.length > 0x2000 || !["OCP1", "OA21"].includes(text(body, 4))) throw new Error("This is not a capture the pedal can play."); if (text(body, 4) === "OA21" && !(this.ours >= 2)) throw new Error("NAM A2 captures need AnalogRefactored on the pedal."); const b = new Uint8Array(0x2000); b.set(body);
      const ok = await this.ask(SET, record(0x1013, cat(u16(slot, 0), sum4(b), chars(name, 17).subarray(0, 16), b)), r => { const q = r.find(q => q.type === 0x1014 && view(q.data).getUint16(0, true) === slot); return q ? { ok: view(q.data).getUint16(2, true) } : null; }, { wait: 15000, what: "that it has stored the capture" }); if (ok.ok !== 1) throw new Error("The pedal refused the capture.");
    }
  }
  const api = { Pedal, ASK, TELL }; if (typeof module === "object") module.exports = api; else g.LIVE = api;
})(this);
