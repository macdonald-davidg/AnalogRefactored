// SPDX-FileCopyrightText: 2026 David G MacDonald
// SPDX-License-Identifier: GPL-3.0-or-later
// What the pages are built from: elements, the turning knob, questions, zip files, the store in the browser. Nothing here knows the pedal.
const $ = id => document.getElementById(id);
function el(tag, props = {}, ...kids) { const e = document.createElement(tag); for (const [k, v] of Object.entries(props)) if (v == null) continue; else if (k === "style" && typeof v === "object") for (const s in v) e.style.setProperty(s, v[s]); else if (k in e && k !== "list") e[k] = v; else e.setAttribute(k, v); e.append(...kids.flat().filter(x => x != null && x !== false && x !== 0)); return e; }
const fill = (box, ...kids) => box.replaceChildren(...kids.flat().filter(x => x != null && x !== false && x !== true && x !== "" && x !== 0));
const clamp = (x, a, b) => Math.min(b, Math.max(a, x));

// ---- a knob as the pedal draws it. o: label, help, lo, hi, step, value, start, text(x), set(x), log (Hz: turns by ratio), locked. Drag up and down, wheel, arrow keys, double click for the start value, click the figure to type one
const ARC = (a, b) => { const p = t => { const w = (135 + 270 * t) * Math.PI / 180; return `${(56 + 50 * Math.cos(w)).toFixed(2)} ${(56 + 50 * Math.sin(w)).toFixed(2)}`; }; return b - a < .002 ? "" : `M${p(a)}A50 50 0 ${b - a > 2 / 3 ? 1 : 0} 1 ${p(b)}`; };
function dial(o) {
  let x = o.value; const ns = "http://www.w3.org/2000/svg", svg = document.createElementNS(ns, "svg"), back = document.createElementNS(ns, "path"), lit = document.createElementNS(ns, "path"); svg.setAttribute("viewBox", "0 0 112 100"); back.setAttribute("class", "arc"); lit.setAttribute("class", "arc lit"); back.setAttribute("d", ARC(0, 1)); svg.append(back, lit);
  const val = el("button", { className: "val", type: "button", tabIndex: -1, title: "Click to type a value" }), lab = el("span", { className: "lab", textContent: o.label, title: o.help || "" }), box = el("div", { className: "dial" }, svg, val, lab);
  const lg = o.log && o.lo > 0, to = v => o.hi === o.lo ? 0 : lg ? Math.log(v / o.lo) / Math.log(o.hi / o.lo) : (v - o.lo) / (o.hi - o.lo), from = t => lg ? o.lo * (o.hi / o.lo) ** t : o.lo + t * (o.hi - o.lo), snap = v => { const s = lg ? (v < 200 ? 1 : v < 2000 ? 10 : 50) : o.step || 0; if (s) v = lg ? Math.round(v / s) * s : o.lo + Math.round((v - o.lo) / s) * s; return clamp(+v.toFixed(6), o.lo, o.hi); };
  const show = () => { const t = clamp(to(x), 0, 1), z = o.lo < 0 && o.hi > 0 ? to(0) : 0, s = o.text(x); lit.setAttribute("d", ARC(Math.min(t, z), Math.max(t, z))); val.textContent = s; val.className = "val" + (s.length > 9 ? " longer" : s.length > 5 ? " long" : ""); box.classList.toggle("asbuilt", s === "As built"); svg.setAttribute("aria-valuenow", x); svg.setAttribute("aria-valuetext", s); };
  const put = v => { v = snap(v); if (v === x) return; x = v; show(); o.set(x); }, step = n => { if (lg) { const a = x; let v = snap(x * 1.03 ** n); if (v === a) v = a + Math.sign(n); put(v); } else put(x + n * (o.step || (o.hi - o.lo) / 100)); };
  svg.setAttribute("role", "slider"); svg.setAttribute("aria-label", o.label); svg.setAttribute("aria-valuemin", o.lo); svg.setAttribute("aria-valuemax", o.hi);
  if (o.locked) { svg.setAttribute("aria-disabled", "true"); val.disabled = true; } else {
    svg.setAttribute("tabindex", "0"); let y = null, t0 = 0, y0 = 0, far = false, soon = 0;
    svg.addEventListener("pointerdown", e => { e.preventDefault(); svg.focus(); svg.setPointerCapture(e.pointerId); y = y0 = e.clientY; far = false; t0 = to(x); box.dataset.held = 1; o.grab?.(); }); svg.addEventListener("pointermove", e => { if (y == null || !far && Math.abs(e.clientY - y0) < 3) return; far = true; t0 = clamp(t0 + (y - e.clientY) / (e.shiftKey ? 1200 : 220), 0, 1); y = e.clientY; put(from(t0)); });
    const up = e => { if (y == null) return; y = null; delete box.dataset.held; const q = svg.getBoundingClientRect(); clearTimeout(soon); if (!far && e.type === "pointerup" && Math.hypot(e.clientX - q.left - q.width / 2, e.clientY - q.top - q.height / 2) < q.width * .33) soon = setTimeout(type, 280); };          /* a click on the figure, and no second one: type it */ svg.addEventListener("pointerup", up); svg.addEventListener("pointercancel", up); svg.addEventListener("wheel", e => { e.preventDefault(); step(e.deltaY < 0 ? 1 : -1); }, { passive: false }); svg.addEventListener("dblclick", () => { clearTimeout(soon); if (o.start != null) put(o.start); });
    svg.addEventListener("keydown", e => { const n = { ArrowUp: 1, ArrowRight: 1, ArrowDown: -1, ArrowLeft: -1, PageUp: 10, PageDown: -10 }[e.key]; if (n) step(n); else if (e.key === "Home") put(o.lo); else if (e.key === "End") put(o.hi); else if (e.key === "Backspace" || e.key === "Delete") { if (o.start != null) put(o.start); } else if (/^[\d.-]$/.test(e.key)) type(e.key); else return; e.preventDefault(); });
    const type = first => { const i = el("input", { className: "type", value: first ?? String(+x.toFixed(2)), "aria-label": o.label }); let over = false; const end = ok => { if (over) return; over = true; i.remove(); const v = parseFloat(i.value.replace(",", ".")); if (ok && Number.isFinite(v)) put(v); svg.focus(); }; i.onkeydown = e => { e.stopPropagation(); if (e.key === "Enter") end(true); else if (e.key === "Escape") { e.preventDefault(); end(false); } }; i.onblur = () => end(true); box.append(i); i.focus(); if (!first) i.select(); }; val.onclick = () => type();
  }
  show(); box.dial = { get value() { return x; }, move(v) { if (box.dataset.held || v === x) return; x = v; show(); } }; return box;
}
// ---- a choice among names: buttons side by side for two or three, else a list. o: label, help, options [[value, name]], value, set, locked
function pick(o) {
  let x = o.value; const lab = el("span", { className: "lab", textContent: o.label, title: o.help || "" }), box = el("div", { className: "pick" + (o.options.some(p => p[1].length > 12) ? " wide" : "") }, lab);
  if (o.options.length <= 3 && o.options.every(p => p[1].length < 13)) { const b = o.options.map(([v, n]) => el("button", { type: "button", textContent: n, disabled: !!o.locked, onclick: () => { if (x === v) return; x = v; show(); o.set(v); } })), show = () => b.forEach((k, i) => k.setAttribute("aria-pressed", o.options[i][0] === x)); show(); box.append(el("div", { className: "seg", role: "group", "aria-label": o.label }, b)); box.dial = { get value() { return x; }, move(v) { x = v; show(); } }; }
  else { const s = el("select", { disabled: !!o.locked, "aria-label": o.label }, o.options.map(([v, n]) => el("option", { value: v, textContent: n }))); s.value = x; s.onchange = () => { x = +s.value; o.set(x); }; box.append(s); box.dial = { get value() { return x; }, move(v) { x = v; s.value = v; } }; }
  return box;
}
function tabs(names, now, go) { const b = el("div", { className: "tabs", role: "tablist" }); names.forEach(([k, n]) => b.append(el("button", { type: "button", role: "tab", textContent: n, "aria-selected": k === now, onclick: () => go(k) }))); b.onkeydown = e => { const d = { ArrowRight: 1, ArrowLeft: -1 }[e.key]; if (!d) return; const l = [...b.children], i = l.indexOf(document.activeElement); l[(i + d + l.length) % l.length].focus(); }; return b; }

// ---- questions: ask({title, body: [elements], yes, no}) -> true or false
function ask({ title, body = [], yes = "OK", no = "Cancel", danger }) {
  const d = el("dialog", { "aria-label": title }, el("form", { method: "dialog", className: "stack" }, el("h3", { textContent: title }), ...body, el("div", { className: "row end" }, no && el("button", { value: "no", textContent: no }), el("button", { value: "yes", className: danger ? "go warn" : "go", textContent: yes })))); document.body.append(d); d.returnValue = "no"; d.showModal();
  return new Promise(k => d.addEventListener("close", () => { d.remove(); k(d.returnValue === "yes"); }));
}
// ---- a long job with a way to stop it: work(step(done, all, text)) ; step throws when stopped
async function job(title, work, still) {                       // still: no way to stop it
  let stop = false; const p = el("progress", { max: 1, value: 0 }), t = el("p", { className: "dim", textContent: "Starting" }), d = el("dialog", { "aria-label": title }, el("div", { className: "stack", style: { width: "min(460px,80vw)" } }, el("h3", { textContent: title }), p, t, !still && el("div", { className: "row end" }, el("button", { textContent: "Stop", onclick: () => { stop = true; } })))); d.addEventListener("cancel", e => { e.preventDefault(); stop = true; }); document.body.append(d); d.showModal();
  try { return await work((n, all, text) => { if (stop) throw Object.assign(new Error("Stopped."), { stopped: true }); p.max = all; p.value = n; t.textContent = text; }); } finally { d.close(); d.remove(); }
}

// ---- files
function down(name, bytes) { const a = el("a", { href: URL.createObjectURL(new Blob([bytes])), download: name.replace(/[\\/:*?"<>|]/g, "_") }); a.click(); setTimeout(() => URL.revokeObjectURL(a.href), 5000); }
function files(accept, many) { return new Promise(k => { const i = el("input", { type: "file", accept, multiple: !!many }); i.onchange = () => k([...i.files]); i.oncancel = () => k([]); i.click(); }); }
const CRC = Uint32Array.from({ length: 256 }, (_, n) => { for (let k = 0; k < 8; k++) n = n & 1 ? n >>> 1 ^ 0xEDB88320 : n >>> 1; return n; }), crc = b => { let c = ~0; for (const x of b) c = CRC[(c ^ x) & 255] ^ c >>> 8; return ~c >>> 0; };
function zip(list) {
  const o = [], dir = []; let at = 0;
  for (const [n, b] of list) { const nm = new TextEncoder().encode(n), h = new DataView(new ArrayBuffer(30)); [[0, 0x04034b50, 4], [4, 20, 2], [6, 0x800, 2], [12, 0x21, 2], [14, crc(b), 4], [18, b.length, 4], [22, b.length, 4], [26, nm.length, 2]].forEach(([p, v, k]) => k > 2 ? h.setUint32(p, v, true) : h.setUint16(p, v, true)); const c = new Uint8Array(46); c.set([0x50, 0x4b, 1, 2, 20, 0]); c.set(new Uint8Array(h.buffer, 4, 26), 6); new DataView(c.buffer).setUint32(42, at, true); dir.push(c, nm); o.push(new Uint8Array(h.buffer), nm, b); at += 30 + nm.length + b.length; }
  const len = dir.reduce((n, x) => n + x.length, 0), e = new DataView(new ArrayBuffer(22)); e.setUint32(0, 0x06054b50, true); e.setUint16(8, list.length, true); e.setUint16(10, list.length, true); e.setUint32(12, len, true); e.setUint32(16, at, true); return new Blob([...o, ...dir, new Uint8Array(e.buffer)]);
}
async function unzip(b, wanted = /\.prst$/i, most = 65536) {                // -> [[name, bytes]]; from the directory at the end. At most 4000 files, each of at most `most` bytes: a patch has 1224
  const v = new DataView(b.buffer, b.byteOffset, b.byteLength), o = []; let e = b.length - 22; while (e >= 0 && v.getUint32(e, true) !== 0x06054b50) e--; if (e < 0) throw new Error("This is not a zip file."); let p = v.getUint32(e + 16, true); const n = Math.min(v.getUint16(e + 10, true), 4000);
  for (let i = 0; i < n; i++) { if (p + 46 > b.length || v.getUint32(p, true) !== 0x02014b50) throw new Error("The zip file is damaged."); const how = v.getUint16(p + 10, true), sum = v.getUint32(p + 16, true), size = v.getUint32(p + 20, true), full = v.getUint32(p + 24, true), nl = v.getUint16(p + 28, true), at = v.getUint32(p + 42, true), name = new TextDecoder().decode(b.subarray(p + 46, p + 46 + nl)); p += 46 + nl + v.getUint16(p + 30, true) + v.getUint16(p + 32, true); if (!wanted.test(name) || /(^|\/)(\._|__MACOSX)/.test(name) || full > most || at + 30 > b.length) continue;
    const s = at + 30 + v.getUint16(at + 26, true) + v.getUint16(at + 28, true); let d = b.slice(s, s + size); if (how === 8) { const r = new Blob([d]).stream().pipeThrough(new DecompressionStream("deflate-raw")).getReader(), a = []; let got = 0; for (;;) { const { done, value } = await r.read(); if (done) break; got += value.length; if (got > most) throw new Error("A file in the zip is too large."); a.push(value); } d = new Uint8Array(await new Blob(a).arrayBuffer()); } else if (how) throw new Error("The zip file is packed in a way this page does not know."); if (crc(d) !== sum) throw new Error(`"${name}" in the zip file is damaged.`); o.push([name.replace(/^.*\//, ""), d]); }
  return o;
}

// ---- the store in this browser: patches kept on purpose, and copies of whatever a save replaced
const store = {
  db: null, async open() { return this.db ??= await new Promise((k, no) => { const r = indexedDB.open("gp200", 1); r.onupgradeneeded = () => r.result.createObjectStore("patches", { keyPath: "id", autoIncrement: true }); r.onsuccess = () => k(r.result); r.onerror = () => no(r.error); }); },
  async run(mode, f) { const d = await this.open(), t = d.transaction("patches", mode), q = f(t.objectStore("patches")); return new Promise((k, no) => { t.oncomplete = () => k(q.result); t.onerror = t.onabort = () => no(t.error || new Error("The browser could not store it.")); }); },
  add(x) { return this.run("readwrite", s => s.add({ when: Date.now(), ...x })); }, all() { return this.run("readonly", s => s.getAll()); }, drop(id) { return this.run("readwrite", s => s.delete(id)); },
  async trim(n = 1500) { const l = (await this.all()).filter(x => x.kind !== "kept"); for (const x of l.slice(0, Math.max(0, l.length - n))) await this.drop(x.id); },          // automatic copies: the last 1500; what was kept on purpose stays
};

// ---- meters: the pedal's own manner (../ui/ui.c, meter_step): jump up, fall 24 dB a second, the peak stays three seconds, OVER for three seconds
class Meter {
  constructor(c, low) { this.c = c; this.low = low; this.reset(); } reset() { this.bar = this.peak = this.top = -100; this.at = this.was = this.over = 0; this.red = false; }
  feed(v, over) { const t = performance.now(), d = v > 1e-5 ? 20 * Math.log10(v) : -100; this.fall(t); if (d > this.bar) this.bar = d; if (d >= this.peak) { this.peak = d; this.at = t; } if (d > this.top) this.top = d; if (over) { this.red = true; this.over = t; } }
  fall(t) { const s = Math.min((t - this.was) / 1000, .5); this.was = t; this.bar -= 24 * s; if (t - this.at > 3000) this.peak = Math.max(this.peak - 24 * s, this.bar); if (this.red && t - this.over > 3000) { this.red = false; this.top = -100; } }
  draw() {
    const t = performance.now(); this.fall(t); const c = this.c, r = devicePixelRatio || 1, W = 66, H = 268; if (c.width !== W * r) { c.width = W * r; c.height = H * r; } const g = c.getContext("2d"), css = getComputedStyle(document.documentElement), dim = css.getPropertyValue("--dim"); g.setTransform(r, 0, 0, r, 0, 0); g.clearRect(0, 0, W, H); const y0 = 34, h = 206, px = h / -this.low, Y = d => y0 - d * px, zone = (d, lit) => d >= -4 ? lit ? "#ff3020" : "#3a0806" : d >= -12 ? lit ? "#ffe030" : "#363006" : lit ? "#20f030" : "#082408", say = v => v < -60 ? "−" : (v < 0 ? "−" : "") + Math.abs(v).toFixed(1); g.font = '600 15px "Barlow Condensed", sans-serif';
    g.fillStyle = this.red ? "#ff3020" : zone(this.top, 0); g.fillRect(14, 2, 52, 20); g.fillStyle = this.red ? "#fff" : this.top < -60 ? dim : zone(this.top, 1); g.textAlign = "center"; g.fillText(this.red ? "OVER" : say(this.top), 40, 17); g.textAlign = "right"; g.fillStyle = dim; for (let d = 0; d >= this.low; d -= 2) { g.fillRect(d % 4 ? 33 : 30, Y(d), d % 4 ? 5 : 8, 1); if (d % (this.low < -30 ? 8 : 4) === 0) g.fillText(d === this.low ? "dB" : -d, 26, Y(d) + 5); }
    for (const [a, b] of [[0, -4], [-4, -12], [-12, this.low]]) { const m = clamp(this.bar, b, a); g.fillStyle = zone(b, 0); g.fillRect(42, Y(a), 24, Y(m) - Y(a)); g.fillStyle = zone(b, 1); g.fillRect(42, Y(m), 24, Y(b) - Y(m)); } if (this.peak > this.low) { g.fillStyle = zone(this.peak, 1); g.fillRect(42, Y(Math.min(this.peak, 0)), 24, 2); } g.fillStyle = this.peak < -60 ? dim : zone(this.peak, 1); g.fillText(say(this.peak), 66, H - 6);
  }
}
