// SPDX-FileCopyrightText: 2026 David G MacDonald
// SPDX-License-Identifier: GPL-3.0-or-later
// node rescue_test.js PAGE.html [LOADER_OUT_DIR]      rescue.js against a model of the ROM's downloader (reference manual rev. 3, 9.9: reports 1 command, 2 data, 3 lock state, 4 answer), and what build.py put into the page. No device.
const fs = require("fs"), zlib = require("zlib"), R = require("./rescue.js"); let bad = 0; const say = (t, ok, x = "") => { console.log(`${ok ? "ok  " : "FAIL"} ${t} ${x}`); if (!ok) bad++; };
const text = fs.readFileSync(process.argv[2], "utf8"), F = JSON.parse(text.match(/RESCUE\.files = (\{.*?\});/)[1]), file = n => new Uint8Array(zlib.inflateRawSync(Buffer.from(F[n], "base64"))), dir = process.argv[3];
if (dir) for (const [n, f] of [["settings", `analogrefactored-rescue-${F.version}-sdram.bin`], ["updater", `analogrefactored-rescue-${F.version}.bin`], ["start", `analogrefactored-forward-${F.version}.bin`], ["boot", `analogrefactored-boot-${F.version}.bin`]]) say(`${n} in the page is the loader's own build`, Buffer.compare(Buffer.from(file(n)), fs.readFileSync(`${dir}/${f}`)) === 0, f);
class Fake {                                             // what: how it misbehaves
  constructor(what = "") { this.what = what; this.ram = new Uint8Array(0x80000); this.log = []; this.left = 0; this.started = 0; }
  say(id, v) { if (this.what === "dumb" || (this.what === "gone" && this.log.length > 2)) return; const b = new Uint8Array(id === 4 ? 64 : 4); new DataView(b.buffer).setUint32(0, v, true); setTimeout(() => this.rom.feed(id, b), 0); }
  lock() { this.say(3, this.what === "closed" ? 0x12343412 : 0x56787856); }
  async send(id, b) {
    if (id === 1) { if (b.length !== 16) throw new Error("command of " + b.length); const v = new DataView(b.buffer), c = v.getUint16(0); this.at = v.getUint32(2); this.left = this.size = v.getUint32(7); this.cmd = c; this.log.push(c.toString(16)); if (c === 0x0505) { this.lock(); this.say(4, 0xf0f0f0f0); } if (c === 0x0B0B) { this.lock(); this.started = this.at; if (this.what === "nostart") this.say(4, 0x33330000); } return; }
    if (id !== 2 || b.length !== 1024 || !this.left) throw new Error("data out of turn"); const n = Math.min(1024, this.left); this.ram.set(b.subarray(0, n), this.at - 0x20200000 + this.size - this.left); this.left -= n;
    if (!this.left) { this.lock(); this.say(4, this.what === "refuses" ? 0 : this.cmd === 0x0A0A ? 0x128A8A12 : this.what === "torn" ? 0x1111 : 0x88888888); }
  }
}
const go = async (what, which = "updater") => { const f = new Fake(what), r = f.rom = new R.Rom(f, 60); let e = null, k = 0; try { await r.up(file("settings"), file(which), x => { k = x; }); } catch (x) { e = x.message; } return { f, e, k }; };
(async () => {
  for (const w of ["updater", "start"]) { const { f, e, k } = await go("", w), p = file(w), s = file("settings"), v = new DataView(p.buffer, p.byteOffset); say(`${w}: settings first, then the program, then its start`, !e && f.log.join() === "505,a0a,404,b0b" && f.started === R.AT && k === 1, e || ""); say(`${w}: every byte where it belongs`, p.every((b, i) => f.ram[R.AT - 0x20200000 + i] === b) && s.every((b, i) => f.ram[R.SETTINGS - 0x20200000 + i] === b), `${p.length} bytes`); say(`${w}: has the head the ROM looks for`, v.getUint32(0, true) === 0x412000D1 && v.getUint32(20, true) === R.AT); }
  for (const [w, t] of [["closed", /signed/], ["dumb", /not answer/], ["gone", /not answer/], ["refuses", /refused the settings/], ["torn", /whole/], ["nostart", /refused to start/]]) { const { f, e } = await go(w); say(`${w}: says so`, t.test(e || ""), e); if (w !== "nostart") say(`${w}: starts nothing`, !f.started); }
  { const f = new Fake(""), r = f.rom = new R.Rom(f, 60); let n = 0; for (const [at, l] of [[0x60001000, 16], [0x20200000, 16], [0x2027ff00, 512]]) await r.put(at, new Uint8Array(l), false).catch(() => n++); say("nothing outside the chip's own memory", n === 3 && !f.log.length); }
  { const b = file("boot"); say("the boot loader carries nothing in the pedal's record", b.length === 0x20000 && b.subarray(0x4000, 0x6000).every(x => x === 255)); }
  console.log(bad ? `${bad} FAILED` : "ALL OK"); process.exit(bad ? 1 : 0);
})();
