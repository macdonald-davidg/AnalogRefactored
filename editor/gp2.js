// SPDX-FileCopyrightText: 2026 David G MacDonald
// SPDX-License-Identifier: GPL-3.0-or-later
// The GP-200's messages and preset files: build and read them. Works in a browser and in node. It has no connection to a pedal: it only makes and reads bytes.
// Message: F0 21 25 7E 'GP-2' | kind (11 query, 12 set / reply) | length lo, hi | offset lo, hi (7-bit pairs, decoded bytes) | nibbles, high first | F7
// A message is a list of records {u16 type, u16 length, data}. Sources.
(function (g) {
  const HEAD = [0xF0, 0x21, 0x25, 0x7E, 0x47, 0x50, 0x2D, 0x32], CHUNK = 183, QUERY = 0x11, SET = 0x12;
  const cat = (...a) => { const o = new Uint8Array(a.reduce((n, x) => n + x.length, 0)); let p = 0; for (const x of a) { o.set(x, p); p += x.length; } return o; };
  const u16 = (...v) => new Uint8Array(v.flatMap(x => [x & 255, x >> 8 & 255]));
  const u32 = v => new Uint8Array([v & 255, v >>> 8 & 255, v >>> 16 & 255, v >>> 24 & 255]);
  const f32 = v => new Uint8Array(new Float32Array([v]).buffer);
  const view = b => new DataView(b.buffer, b.byteOffset, b.byteLength);
  const record = (type, data) => cat(u16(type, data.length), data);

  function frames(kind, data) {                          // one message -> SysEx frames
    const o = [];
    for (let p = 0; p < data.length; p += CHUNK) {
      const part = data.subarray(p, p + CHUNK), f = new Uint8Array(14 + 2 * part.length);
      f.set(HEAD); f.set([kind, data.length & 127, data.length >> 7, p & 127, p >> 7], 8);
      part.forEach((b, i) => { f[13 + 2 * i] = b >> 4; f[14 + 2 * i] = b & 15; });
      f[f.length - 1] = 0xF7; o.push(f);
    }
    return o;
  }
  function parseFrame(f) {
    if (f.length < 14 || HEAD.some((b, i) => f[i] !== b) || f[f.length - 1] !== 0xF7) return null;
    const data = new Uint8Array((f.length - 14) >> 1);
    for (let i = 0; i < data.length; i++) data[i] = f[13 + 2 * i] << 4 | f[14 + 2 * i];
    return { kind: f[8], total: f[9] | f[10] << 7, offset: f[11] | f[12] << 7, data };
  }
  class Joiner {                                         // frames in, whole messages out
    constructor() { this.m = null; }
    push(f) {
      const q = parseFrame(f); if (!q || !q.data.length) return null;
      if (q.offset === 0) this.m = { kind: q.kind, data: new Uint8Array(q.total), have: 0 };
      const m = this.m; if (!m || m.kind !== q.kind || q.offset !== m.have || m.have + q.data.length > m.data.length) { this.m = null; return null; }
      m.data.set(q.data, q.offset); m.have += q.data.length;
      if (m.have < m.data.length) return null;
      this.m = null; return { kind: m.kind, data: m.data };
    }
  }
  function records(data) {
    const o = [], v = view(data); let p = 0;
    while (p + 4 <= data.length) { const n = v.getUint16(p + 2, true); if (p + 4 + n > data.length) return null; o.push({ type: v.getUint16(p, true), data: data.subarray(p + 4, p + 4 + n), at: p + 4 }); p += 4 + n; }
    return p === data.length ? o : null;
  }
  const spacer = record(0, new Uint8Array(4));           // the empty record the editor puts first
  const make = {                                         // messages, as decoded bytes; frames(kind, ...) turns them into SysEx
    identity: () => [QUERY, record(0x2001, new Uint8Array(0))],
    readPreset: slot => [QUERY, cat(record(0, u16(1, slot)), record(1, u16(slot, slot)))],
    readEdited: slot => [QUERY, cat(record(0, u16(0, slot)), record(1, u16(0xFFFF, slot)))],   // the preset being edited, not the saved one
    selectPreset: slot => [SET, record(0x1008, u16(0, slot))],
    knob: (block, place, id, value) => [SET, cat(spacer, record(5, cat(new Uint8Array([block, place, 0, 0]), u32(id), f32(value))))],
    toggle: (block, on) => [SET, cat(spacer, record(0x15, new Uint8Array([block, on ? 1 : 0, 0, 0])))],
    effect: (block, id) => [SET, cat(spacer, record(0x16, cat(new Uint8Array([block, 0, 0, 0]), u32(id))))],
  };

  // ------------------------------------------------------------------ preset files (.prst, 1224 bytes; those that carry a user IR are longer and are refused)
  const text = (b, n) => { let s = ""; for (let i = 0; i < n && b[i]; i++) s += String.fromCharCode(b[i]); return s; };
  function putText(b, s, n) { b.fill(0, 0, n); for (let i = 0; i < Math.min(s.length, n); i++) { const c = s.charCodeAt(i); b[i] = c < 256 ? c : 63; } }
  const sum = b => { let s = 0; for (let i = 0; i < b.length - 2; i++) s += b[i]; return s & 0xFFFF; };
  // Scenes (../engine/scenes.c): 380 bytes behind the patch, as the pedal keeps them. In a file they follow the 1224 bytes of the original format, behind the letters SCN1
  const FILE = 1224, SCENE = 380, TAG = [0x53, 0x43, 0x4E, 0x31], VOLUME = 165, OWN_MOST = 24, f24 = new DataView(new ArrayBuffer(4)), pack24 = x => { f24.setFloat32(0, x); return f24.getUint32(0) + 128 >>> 8; }, open24 = n => { f24.setUint32(0, n << 8 >>> 0); return f24.getFloat32(0); };
  function sceneRead(b) {                                  // the 380 bytes -> { now, used, on, ctrl, name, own: places in order, v: a Map for each scene }, or null
    if (!b || b[0] !== 0x5C || b[1] !== 1 || b[2] > 3 || b[3] > 15 || !(b[3] >> b[2] & 1)) return null; const v = view(b), own = []; for (let i = 0; i <= VOLUME; i++) if (b[48 + (i >> 3)] >> (i & 7) & 1) own.push(i); if (own.length !== b[69] || own.length > OWN_MOST) return null;
    const four = f => [0, 1, 2, 3].map(f); return { now: b[2], used: b[3], on: four(k => v.getUint16(4 + 2 * k, true)), ctrl: four(k => b[12 + k]), name: four(k => text(b.subarray(16 + 8 * k), 8)), own, v: four(k => new Map(own.map((i, c) => { const p = 70 + 3 * (OWN_MOST * k + c); return [i, open24(b[p] | b[p + 1] << 8 | b[p + 2] << 16)]; }))) };
  }
  function sceneWrite(s) {
    const b = new Uint8Array(SCENE), v = view(b); b.set([0x5C, 1, s.now, s.used]); for (const i of s.own) b[48 + (i >> 3)] |= 1 << (i & 7); b[69] = s.own.length;
    for (let k = 0; k < 4; k++) { putText(b.subarray(16 + 8 * k), s.name[k], 8); if (!(s.used >> k & 1)) continue; v.setUint16(4 + 2 * k, s.on[k], true); b[12 + k] = s.ctrl[k]; s.own.forEach((i, c) => { const n = pack24(s.v[k].get(i)), p = 70 + 3 * (OWN_MOST * k + c); b[p] = n & 255; b[p + 1] = n >> 8 & 255; b[p + 2] = n >> 16; }); } return b;
  }
  const many = u => (u & u - 1) !== 0;
  class Preset {
    constructor(file) {
      const all = Uint8Array.from(file), more = all.length === FILE + 4 + SCENE && TAG.every((x, i) => all[FILE + i] === x), b = more ? all.slice(0, FILE) : all, v = view(b); this.main = b; this.sc = more ? sceneRead(all.subarray(FILE + 4)) : null;
      if (text(b, 4) !== "TSRP" || text(b.subarray(16), 4) !== "2-PG") throw new Error("This is not a GP-200 preset file.");
      if (b.length !== 1224 || text(b.subarray(40), 4) !== "MRAP") throw new Error("This preset carries extra data (a user IR), which this page cannot handle yet.");
      if (sum(b) !== (b[1222] << 8 | b[1223])) throw new Error("The checksum is wrong: the file is damaged.");
      const r = records(b.subarray(48, 48 + v.getUint32(44, true))); if (!r) throw new Error("The records inside the file do not add up.");
      const one = t => r.find(q => q.type === t);
      this.head = one(2).data; this.order = one(8).data; this.blocks = r.filter(q => q.type === 0x14).map(q => q.data);
      if (this.blocks.length !== 11 || this.blocks.some((q, i) => q[0] !== i || q.length !== 68)) throw new Error("The effect blocks are not laid out as expected.");
    }
    // ---- scenes. What the patch itself holds is the scene on show (now); a place is 15 x block + place of the knob, 165 the volume
    get bytes() { const s = this.sceneBytes(); return s ? cat(this.main, Uint8Array.from(TAG), s) : this.main; }
    sceneAt(i) { return i === VOLUME ? this.level : this.value(i / 15 | 0, i % 15); }
    sceneKeep() { const s = this.sc; let on = 0, c = 0; for (let b = 0; b < 11; b++) on |= this.on(b) << b; for (let i = 0; i < 8; i++) c |= (this.ctrl(i).on !== 0) << i; s.on[s.now] = on | (this.loop.mode & 2 ? 0x8000 : 0); s.ctrl[s.now] = c; for (const i of s.own) s.v[s.now].set(i, this.sceneAt(i)); }
    sceneTidy() { const s = this.sc; this.sceneKeep(); s.own = s.own.filter(i => [0, 1, 2, 3].some(k => s.used >> k & 1 && pack24(s.v[k].get(i)) !== pack24(s.v[s.now].get(i)))); }                  // knobs alike in all scenes need no place
    sceneBytes() { const s = this.sc; if (!s || !many(s.used) && !s.now && !s.name.some(x => x)) return null; this.sceneTidy(); return sceneWrite(s); }
    get scenes() { const s = this.sc; return s ? { now: s.now, used: [0, 1, 2, 3].map(k => !!(s.used >> k & 1)), name: [...s.name], own: s.own.length, many: many(s.used) } : { now: 0, used: [true, false, false, false], name: ["", "", "", ""], own: 0, many: false }; }
    sceneOwns(i) { const s = this.sc; return !!s && many(s.used) && s.own.includes(i); }
    sceneMake() { if (!this.sc) { this.sc = { now: 0, used: 1, on: [0, 0, 0, 0], ctrl: [0, 0, 0, 0], name: ["", "", "", ""], own: [], v: [0, 1, 2, 3].map(() => new Map()) }; } this.sceneKeep(); return this.sc; }
    sceneCopy(k) { const s = this.sceneMake(); s.used |= 1 << k; s.on[k] = s.on[s.now]; s.ctrl[k] = s.ctrl[s.now]; s.v[k] = new Map(s.v[s.now]); }
    sceneGo(k) { const s = this.sceneMake(); if (k === s.now) return; if (!(s.used >> k & 1)) this.sceneCopy(k); s.now = k; for (let b = 0; b < 11; b++) this.setOn(b, s.on[k] >> b & 1); const l = this.loop; this.loop = { ...l, mode: l.mode & 1 | (s.on[k] & 0x8000 ? 2 : 0) }; for (let i = 0; i < 8; i++) this.recs(15).find(q => q[0] === i)[1] = s.ctrl[k] >> i & 1; for (const i of s.own) { const x = s.v[k].get(i); if (i === VOLUME) this.level = x; else this.setValue(i / 15 | 0, i % 15, x); } }
    sceneDrop(k) { const s = this.sc; if (!s || !(s.used >> k & 1) || !many(s.used)) return; if (k === s.now) { let n = k; do n = n + (k ? 3 : 1) & 3; while (!(s.used >> n & 1)); this.sceneGo(n); } s.used &= ~(1 << k); s.name[k] = ""; if (!many(s.used)) s.own = []; }
    sceneName(k, t) { this.sceneMake().name[k] = t.replace(/[^\x20-\x7e]/g, "?").slice(0, 8).trimEnd(); }
    sceneTurned(places, all) {                             // before knobs change by hand: from here on they are the scene's own; all: they become the same in every scene. False: 24 differ already
      const s = this.sc; if (!s || !many(s.used)) return true; if (all) { s.own = s.own.filter(i => !places.includes(i)); return true; } let add = places.filter(i => !s.own.includes(i)); if (s.own.length + add.length > OWN_MOST) { this.sceneTidy(); add = places.filter(i => !s.own.includes(i)); } if (s.own.length + add.length > OWN_MOST) return false;
      for (const i of add) for (let k = 0; k < 4; k++) s.v[k].set(i, this.sceneAt(i)); s.own = [...s.own, ...add].sort((a, b) => a - b); return true;
    }
    sceneSlot(b) { if (this.sc) this.sc.own = this.sc.own.filter(i => (i / 15 | 0) !== b); }                   // another effect: every scene starts with its usual values
    get name() { return text(this.head.subarray(16), 16); }
    set name(s) { putText(this.head.subarray(16), s, 16); }
    get chain() { return Array.from(this.order.subarray(4, 15)); }
    set chain(q) { if ([...q].sort((a, b) => a - b).some((x, i) => x !== i) || q.length !== 11) throw new Error("The chain needs each of the 11 blocks once."); this.order.set(q, 4); }
    on(b) { return this.blocks[b][1] === 1; }
    setOn(b, on) { this.blocks[b][1] = on ? 1 : 0; }
    effect(b) { return view(this.blocks[b]).getUint32(4, true); }
    value(b, place) { return view(this.blocks[b]).getFloat32(8 + 4 * place, true); }
    setValue(b, place, x) { view(this.blocks[b]).setFloat32(8 + 4 * place, x, true); }
    setEffect(b, e) { this.sceneSlot(b); view(this.blocks[b]).setUint32(4, e.id, true); for (let i = 0; i < 15; i++) this.setValue(b, i, 0); for (const k of e.knobs) this.setValue(b, k[5], k[4]); }
    get level() { return this.head[4]; }
    set level(x) { this.head[4] = x; }
    // the rest of the patch. A knob is named by its place in the patch (what the catalog calls "place"), not by its number in the list
    get tempo() { return view(this.head).getUint16(2, true); }
    set tempo(x) { view(this.head).setUint16(2, x, true); }
    get pan() { return view(this.head).getInt8(7); }
    set pan(x) { view(this.head).setInt8(7, x); }
    get page() { return this.head[6]; }
    get loop() { return { send: this.order[2], ret: this.order[3], levels: [this.head[10], this.head[12]], mode: this.head[14] }; }                       // mode: 0 parallel, 1 series, 2 more: off
    set loop(l) { this.order[2] = l.send; this.order[3] = l.ret; this.head[10] = l.levels[0]; this.head[12] = l.levels[1]; this.head[14] = l.mode; }
    recs(type) { return records(this.main.subarray(48, 48 + view(this.main).getUint32(44, true))).filter(q => q.type === type).map(q => q.data); }
    quick(i) { const d = this.recs(16).find(q => q[0] === i); return { slot: view(d).getInt8(1), place: d[2] }; }                                      // knobs 1 to 3 under the display; slot 11 patch volume, 12 tempo, -1 none
    setQuick(i, slot, place) { const d = this.recs(16).find(q => q[0] === i); d[1] = slot & 255; d[2] = place; }
    ctrl(i) { const d = this.recs(15).find(q => q[0] === i); return { on: d[1], mask: view(d).getUint32(4, true) }; }                                  // Ctrl 1 to 8: which blocks it switches
    setCtrl(i, mask) { view(this.recs(15).find(q => q[0] === i)).setUint32(4, mask, true); }
    exp(page, i) { const d = this.recs(12).find(q => q[0] === (page << 4 | i)), v = view(d); return { slot: v.getInt8(1), place: d[2], hi: v.getFloat32(4, true), lo: v.getFloat32(8, true) }; }          // page 0 pedal A, 1 pedal B, 2 the second pedal
    setExp(page, i, e) { const d = this.recs(12).find(q => q[0] === (page << 4 | i)), v = view(d); d[1] = e.slot & 255; d[2] = e.place; v.setFloat32(4, e.hi, true); v.setFloat32(8, e.lo, true); }
    copy() { return new Preset(this.save()); }
    plain() { const p = this.copy(); p.sc = null; return p; }                                                       // without scenes, for images that have none
    static fromPedal(data) {                               // the pedal's answer to a read -> the same bytes as in a file (no date)
      const r = records(data); if (!r) throw new Error("The pedal's answer does not add up."); const sc = r.find(q => q.type === 0x3004), body = cat(...r.filter(q => q.type && q.type !== 0x3004).map(q => record(q.type, q.data))); if (body.length !== 1168) throw new Error("The pedal's answer has an unexpected length.");
      const b = new Uint8Array(1224); b.set([0x54, 0x53, 0x52, 0x50]); b[11] = 6; b.set([0x32, 0x2D, 0x50, 0x47, 0, 1, 1], 16); b[32] = 0x28; b.set([0x94, 4, 0, 0, 0x4D, 0x52, 0x41, 0x50, 0x94, 4, 0, 0], 36); b.set(body, 48); b.set([0xC0, 4, 0, 0], 1216); b[48 + 4] = b[48 + 5] = b[48 + 92 + 4] = b[48 + 92 + 5] = 0;
      const s = sum(b); b[1222] = s >> 8; b[1223] = s & 255; const p = new Preset(b); if (sc) p.sc = sceneRead(sc.data); return p;
    }
    same(p) {                                              // equal in everything the pedal keeps; the filler bytes of the records hold leftovers and do not count
      const clean = q => { for (const r of records(q)) if (r.type === 2 || r.type === 8) r.data[15] = 0; else if ([0xc, 0xf, 0x10].includes(r.type)) r.data[2] = r.data[3] = 0; return q; }, a = clean(this.toPedal(0)), b = clean(p.toPedal(0)); return a.length === b.length && a.every((x, i) => x === b[i]);
    }
    toPedal(slot) {                                        // a file's content as the message the original editor sends to put it into a place
      const sc = this.sceneBytes(), r = records(this.main.subarray(48, 1216)).map(q => ({ type: q.type, data: Uint8Array.from(q.data) })); for (const q of r) if (q.type === 2 || q.type === 8) q.data.set(u16(slot)); return cat(record(0, u16(1, slot)), record(1, u16(slot, slot)), ...r.map(q => record(q.type, q.data)), ...(sc ? [record(0x3004, sc)] : []));
    }
    save() { const b = this.main, s = sum(b); b[1222] = s >> 8; b[1223] = s & 255; return this.bytes; }
  }
  function show(x, fmt, formats) {                        // a knob's value as the pedal writes it
    const f = formats[fmt]; if (!f) return String(+x.toFixed(2));
    if (f[0] === "list") return f[1][Math.min(Math.max(Math.round(x), 0), Math.max(f[1].length - 2, 0))];
    const p = f[1][0] || "%.0f"; if (f[1].includes("Off") && x === 0) return "Off";
    return p.replace(/%\.(\d)f/, (_, d) => x.toFixed(+d)).replace("%%", "%").replace(/%d/, Math.round(x));
  }
  const BEATS = ["1/1", "1/2", "1/2D", "1/2T", "1/4", "1/4D", "1/4T", "1/8", "1/8D", "1/8T", "1/16"];                                                    // a time or rate knob whose Sync is on
  // samples an effect holds the sound back, as its knobs stand (late in catalog.js: with a Dry knob in its upper half or a Mix in its lower one the guitar itself is there at once
  const held = (e, value) => { if (!e?.late) return 0; const [n, b] = e.late; return !b || (b > 0 ? value(b - 1) < 50 : value(-b - 1) > 50) ? n : 0; };
  const api = { frames, parseFrame, Joiner, records, record, make, Preset, show, BEATS, held, QUERY, SET };
  if (typeof module === "object") module.exports = api; else g.GP2 = api;
})(this);
