// SPDX-FileCopyrightText: 2026 David G MacDonald
// SPDX-License-Identifier: GPL-3.0-or-later
// The way back when nothing in the pedal's flash starts any more: the USB downloader in the ROM of its processor (NXP i.MX RT1060 reference manual rev. 3, chapter 9.9; seen as the HID device 1fc9:0135).
// It takes a program into the RAM and starts it: our updater, or our boot loader's start. Nothing here writes to the flash. The same as ../loader/rescue/sdp.cs, for a browser (WebHID).
(function (root) {
  const WHO = [{ vendorId: 0x1fc9, productId: 0x0135 }], AT = 0x20240000, SETTINGS = 0x20230000, LOW = 0x20208000, HIGH = 0x20280000, big = v => [v >>> 24, v >>> 16 & 255, v >>> 8 & 255, v & 255];
  // needs: port.send(report id, bytes) as a promise; feed(report id, bytes) called for whatever comes.   gives: up(files) = the program runs.   fails: an Error in words for the user
  class Rom {
    constructor(port, wait = 5000) { this.port = port; this.wait = wait; this.got = []; this.want = null; }
    feed(id, bytes) { const r = { id, b: Uint8Array.from(bytes) }; if (this.want && this.want.id === id) { const w = this.want; this.want = null; w.ok(r.b); } else this.got.push(r); }
    take(id, ms = this.wait) { const i = this.got.findIndex(r => r.id === id); if (i >= 0) { const [r] = this.got.splice(i, 1); return Promise.resolve(r.b); } return new Promise(ok => { const t = setTimeout(() => { this.want = null; ok(null); }, ms); this.want = { id, ok: b => { clearTimeout(t); ok(b); } }; }); }
    async command(what, at = 0, size = 0, format = 0) { this.got = []; await this.port.send(1, Uint8Array.from([what >> 8, what & 255, ...big(at), format, ...big(size), 0, 0, 0, 0, 0])); }
    async word(ms) { const b = await this.take(4, ms); return b && b.length >= 4 ? new DataView(b.buffer).getUint32(0, true) : null; }
    async open() { const b = await this.take(3); if (!b) throw new Error("The pedal's processor does not answer. Switch the pedal off and on and try again."); const v = new DataView(b.buffer).getUint32(0, true); if (v === 0x12343412) throw new Error("This processor takes only programs signed by its maker. It cannot be started from here."); return v === 0x56787856; }
    async status() { await this.command(0x0505); await this.open(); return this.word(); }
    // bytes into the chip's own RAM; settings: register settings the ROM makes itself
    async put(at, file, settings, each) {
      if (at < LOW || at + file.length > HIGH) throw new Error("Only the chip's own memory may be written."); await this.command(settings ? 0x0A0A : 0x0404, at, file.length);
      for (let i = 0; i < file.length; i += 1024) { const b = new Uint8Array(1024); b.set(file.subarray(i, i + 1024)); await this.port.send(2, b); each?.(Math.min(1, (i + 1024) / file.length)); }
      await this.open(); const a = await this.word(2 * this.wait); if (settings ? a !== 0x128A8A12 && a !== 0x12828212 : a !== 0x88888888) throw new Error(settings ? "The pedal's processor refused the settings of its memory." : "The program did not arrive whole. Switch the pedal off and on and try again.");
    }
    async up(settings, program, each) { await this.status(); await this.put(SETTINGS, settings, true); await this.put(AT, program, false, each); await this.command(0x0B0B, AT); await this.open(); if (await this.word(1500) !== null) throw new Error("The pedal's processor refused to start the program."); }
  }
  const api = { WHO, AT, SETTINGS, Rom, files: null };          // files: { version, settings, updater, start, boot }, each deflated and in base64; build.py puts them in
  if (typeof module !== "undefined") module.exports = api; else root.RESCUE = api;
})(typeof window === "undefined" ? globalThis : window);
