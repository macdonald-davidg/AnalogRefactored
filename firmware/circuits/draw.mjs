// SPDX-FileCopyrightText: 2026 David G MacDonald
// SPDX-License-Identifier: GPL-3.0-or-later
// Sheets as JSON from schematic.py on stdin -> one SVG each into the folder given. Our own symbols; elkjs places the parts and routes the wires.
import { createRequire } from "node:module"; import { writeFileSync, readFileSync } from "node:fs";
const ELK = createRequire(process.env.ELKJS ? process.env.ELKJS + "/" : import.meta.url)("elkjs"), elk = new ELK(), dir = process.argv[2], esc = s => String(s).replace(/&/g, "&amp;").replace(/</g, "&lt;");
const T = (x, y, s, c = "", a = "middle") => s ? `<text x="${x}" y="${y}" text-anchor="${a}" class="${c}">${esc(s)}</text>` : "";
const L = d => `<path d="${d}"/>`, F = d => `<path d="${d}" class="f"/>`, wide = (...s) => Math.max(0, ...s.map(q => q.length * 6.2));
const zig = (x, y) => L(`M${x} ${y}l3 -6 6 12 6 -12 6 12 6 -12 6 12 3 -6`), zigv = (x, y) => L(`M${x} ${y}l-6 3 12 6 -12 6 12 6 -12 6 12 6 -6 3`);
const gnd = (x, y) => L(`M${x} ${y}v6m-9 0h18m-15 4h12m-8 4h4`), rail = (x, y, n) => L(`M${x} ${y}v-8m-8 0h16`) + T(x, y - 12, n, "r");
/* a two-pole part lying down (36 long) or standing (36 tall) */
const two = {
  R: h => h ? zig(0, 0) : zigv(0, 0), RV: h => h ? zig(0, 0) + L("M6 12L28 -11") + F("M30 -13l-6 2 4 4z") : zigv(0, 0) + L("M-12 29L11 7") + F("M13 5l-2 6 -4 -4z"),
  C: h => h ? L("M0 0h15m0 -10v20m6 -20v20m0 -10h15") : L("M0 0v15m-10 0h20m-20 6h20m-10 0v15"), L: h => h ? L("M0 0a6 6 0 0 1 12 0a6 6 0 0 1 12 0a6 6 0 0 1 12 0") : L("M0 0a6 6 0 0 1 0 12a6 6 0 0 1 0 12a6 6 0 0 1 0 12"),
  D: h => h ? L("M0 0h11m14 -8v16m0 -8h11") + F("M11 -8v16l14 -8z") : L("M0 0v11m-8 14h16m-8 0v11") + F("M-8 11h16l-8 14z"),
  DP: h => h ? L("M0 0h4v-9h7m14 -7v14m0 -7h7v9h4M4 0v9h7m0 -7v14m14 -7h7v-9") + F("M11 -16v14l14 -7zM25 2v14l-14 -7z") : L("M0 0v4h-9v7m-7 14h14m-7 0v7h9v4M0 4h9v7m-7 0h14m-7 14v7h-9") + F("M-16 11h14l-7 14zM2 25h14l-7 -14z"),
  SW: h => h ? L("M0 0h9m18 0h9M11 -1L26 -10") + F("M9 0a2 2 0 1 0 4 0a2 2 0 1 0 -4 0M24 0a2 2 0 1 0 4 0a2 2 0 1 0 -4 0") : L("M0 0v9m0 18v9M1 11L10 26") + F("M-2 10a2 2 0 1 0 4 0a2 2 0 1 0 -4 0M-2 26a2 2 0 1 0 4 0a2 2 0 1 0 -4 0"),
};
two.BOX = h => L("M0 0h4v-9h28v18h-28v-9m28 0h4");
const three = {   // pins: base/gate/+ first
  NPN: { w: 44, h: 48, p: [[0, 24, "WEST"], [30, 0, "NORTH"], [30, 48, "SOUTH"]], d: L("M0 24h14m0 -11v22M14 19L30 10V0M14 29L30 38V48") + F("M29 37.500l-8 -1 4 -6z") },
  PNP: { w: 44, h: 48, p: [[0, 24, "WEST"], [30, 48, "SOUTH"], [30, 0, "NORTH"]], d: L("M0 24h14m0 -11v22M14 19L30 10V0M14 29L30 38V48") + F("M15 18.500l8 -0.500 -4 -6z") },
  NJF: { w: 44, h: 48, p: [[0, 30, "WEST"], [30, 0, "NORTH"], [30, 48, "SOUTH"]], d: L("M0 30h14M14 11v26M14 16h16V0M14 30h16v18") + F("M13 30l-8 -4v8z") },
  PJF: { w: 44, h: 48, p: [[0, 30, "WEST"], [30, 48, "SOUTH"], [30, 0, "NORTH"]], d: L("M0 30h14M14 11v26M14 16h16V0M14 30h16v18") + F("M4 30l8 -4v8z") },
  TRI: { w: 52, h: 48, p: [[0, 24, "WEST"], [30, 0, "NORTH"], [30, 48, "SOUTH"]], d: `<circle cx="30" cy="24" r="17"/>` + L("M0 24h20m3 0h3m3 0h3m3 0h3M30 0v14m-8 0h16M22 34v-2h16v4M30 48V32") },
  OP: { w: 58, h: 48, p: [[0, 36, "WEST"], [0, 12, "WEST"], [58, 24, "EAST"]], d: L("M0 12h8M0 36h8M8 0v48l42 -24zM50 24h8M12 12h7M12 36h7M15.500 32.500v7") },
  POT: { w: 50, h: 40, p: [[14, 0, "NORTH"], [44, 20, "EAST"], [14, 40, "SOUTH"]], d: `<g transform="translate(14 2)">${zigv(0, 0)}</g>` + L("M14 0v2M14 38v2M24 20h20") + F("M21 20l7 -4v8z") },
};
function order(st) {                                    // how far a node is from the input: decides what lies left
  const adj = new Map, add = (a, b) => { (adj.get(a) ?? adj.set(a, new Set).get(a)).add(b); }, dead = new Set(["0", ...st.rails]), d = new Map([["IN", 0]]), q = ["IN"];
  for (const [t, n] of st.parts) if (t === "OP") { add(n[0], n[2]); add(n[1], n[2]); add(n[1], n[0]); } else if (t in three && t !== "POT") { add(n[0], n[1]); add(n[0], n[2]); add(n[1], n[2]); add(n[2], n[1]); } else for (const a of n) for (const b of n) if (a !== b) add(a, b);
  while (q.length) { const a = q.shift(); for (const b of adj.get(a) ?? []) if (!d.has(b) && !dead.has(b)) { d.set(b, d.get(a) + 1); q.push(b); } }
  d.set(st.out, Math.max(...d.values()) + 1); return n => d.get(n) ?? 50;
}
async function stage(st, no) {
  const far = order(st), dead = n => n === "0" || st.rails.includes(n), nodes = [], pins = new Map, pin = (net, id, right) => (pins.get(net) ?? pins.set(net, []).get(net)).push([id, right]);
  const put = (w, h, ports, d) => { const id = "n" + nodes.length; nodes.push({ id, width: w, height: h, d, ports: ports.map(([x, y, s, net, right], i) => (pin(net, `${id}p${i}`, right), { id: `${id}p${i}`, x, y, width: 0, height: 0, layoutOptions: { "elk.port.side": s } })), layoutOptions: { "elk.portConstraints": "FIXED_POS" } }); };
  const at = (x, y, s) => `<g transform="translate(${x} ${y})">${s}</g>`;
  put(10, 20, [[10, 10, "EAST", "IN", true]], L("M0 4h4l6 6l-6 6h-4z") + T(12, -5, st.src, "s", "end")); if (!st.parts.some(p => p[1].includes("IN"))) return null;
  for (const [t, n, a, b] of st.parts) {
    if (t === "TAG") { const w = wide(a) + 16; put(w, 14, [[0, 7, "WEST", n[0], false]], L("M0 7h8") + T(11, 11, a, "r", "start")); continue; }
    if (two[t]) {
      const lo = n.filter(dead), lab = wide(a, b);
      if (lo.length === 2) continue;
      if (lo.length === 1) {                            // standing, with its ground or supply at the end
        const g = lo[0] === "0", live = n.find(x => !dead(x)), flip = t === "D" && (n[0] === live) !== g ? true : false, body = flip ? `<g transform="translate(0 36) scale(1 -1)">${two[t](false)}</g>` : two[t](false), w = 40 + lab;
        const o = t === "DP" ? 34 : t === "C" || t === "D" ? 28 : 24, tx = T(o, g ? 22 : 38, a, "n", "start") + T(o, g ? 34 : 50, b, "", "start");
        if (g) put(w, 62, [[14, 0, "NORTH", live, false]], at(14, 4, body) + L("M14 0v4") + gnd(14, 40) + tx);
        else put(w, 66, [[14, 66, "SOUTH", live, false]], at(14, 24, body) + rail(14, 24, lo[0]) + L("M14 60v6") + tx);
      } else {
        const back = far(n[0]) > far(n[1]), [l, r] = back ? [n[1], n[0]] : n, w = Math.max(44, lab + 6), x = (w - 36) / 2, body = t === "D" && back ? `<g transform="translate(36 0) scale(-1 1)">${two[t](true)}</g>` : two[t](true), up = t === "DP" ? 6 : 0;
        put(w, 48 + 2 * up, [[0, 34 + up, "WEST", l, false], [w, 34 + up, "EAST", r, true]], at(x, 34 + up, body) + L(`M0 ${34 + up}h${x}M${x + 36} ${34 + up}H${w}`) + T(w / 2, t === "DP" ? 5 : 9, a, "n") + T(w / 2, t === "DP" ? 15 : 20, b));
      }
    } else {
      const q = three[t], lab = wide(a, b) + 6, W = q.w + (t === "OP" ? 0 : lab), top = 26, bot = 22; let d = at(0, top, q.d), ports = [];
      q.p.forEach(([x, y, s], i) => {
        const net = n[i];
        if (!dead(net)) { const out = t === "OP" ? i === 2 : t === "POT" ? (s === "EAST") : i > 0; let X = x, Y = y + top; if (s === "NORTH") { d += L(`M${x} ${top}V0`); Y = 0; } if (s === "SOUTH") { d += L(`M${x} ${top + q.h}v${bot}`); Y = top + q.h + bot; } if (s === "EAST" && t === "POT") { d += L(`M${x} ${y + top}H${W}`); X = W; } ports.push([X, Y, s, net, out]); }
        else if (s === "EAST") d += L(`M${x} ${y + top}h8`) + (net === "0" ? gnd(x + 8, y + top) : T(x + 11, y + top + 4, net, "r", "start"));
        else if (net === "0") d += s === "SOUTH" ? gnd(x, y + top) : s === "NORTH" ? at(x, y + top, `<g transform="scale(1 -1)">${gnd(0, 0)}</g>`) : `<g transform="translate(${x} ${y + top})">${L("M0 0h-4v4m-6 0h12m-9 3h6")}</g>`;
        else d += s === "NORTH" ? rail(x, y + top, net) : s === "SOUTH" ? at(x, y + top, L("M0 0v8m-8 0h16") + T(0, 19, net, "r")) : T(x + 6, y + top - 3, net, "r", "end") ;
      });
      const lx = t === "OP" ? 30 : q.w; if (t === "POT") d += T(26, top + 5, b, "n", "start") + T(26, top + (dead(n[1]) ? 47 : 34), a, "", "start"); else if (t === "OP") d += a.length > 5 ? T(30, top + 54, a, "n") : T(26, top + 27, a, "n"); else d += T(lx, top + 21, a, "n", "start") + T(lx, top + 33, b, "", "start");
      put(W, top + q.h + bot, ports, d);
    }
  }
  put(10, 20, [[0, 10, "WEST", st.out, false]], L("M0 4h4l6 6l-6 6h-4z") + T(8, -4, st.dst, "s", "middle"));
  for (const [net, l] of [...pins]) if (l.length === 1) { const right = l[0][1], w = wide(net) + 16; put(w, 14, [right ? [0, 7, "WEST", net, false] : [w, 7, "EAST", net, true]], right ? L("M0 7h8") + T(11, 11, net, "r", "start") : L(`M${w} 7h-8`) + T(w - 11, 11, net, "r", "end")); }   // goes on elsewhere
  const edges = []; let dots = 0; const E = (s, t) => edges.push({ id: "e" + edges.length, sources: [s], targets: [t] });
  for (const [net, l] of pins) {
    if (l.length < 2) continue;
    if (l.length === 2 && l[0][1] !== l[1][1]) { const s = l.find(q => q[1]), t = l.find(q => !q[1]); E(s[0], t[0]); continue; }
    if (l.length === 2) { E(l[0][0], l[1][0]); continue; }
    const id = "j" + dots++; nodes.push({ id, width: 5, height: 5, ports: [["w", 0], ["e", 5]].map(([q, x]) => ({ id: id + q, x, y: 2.5, width: 0, height: 0, layoutOptions: { "elk.port.side": q === "w" ? "WEST" : "EAST" } })), layoutOptions: { "elk.portConstraints": "FIXED_POS" }, d: F("M0 2.500a2.500 2.500 0 1 0 5 0a2.500 2.500 0 1 0 -5 0"), dot: 1 }); for (const [p, right] of l) right ? E(p, id + "w") : E(id + "e", p);
  }
  const g = await elk.layout({ id: "g", children: nodes, edges, layoutOptions: { "elk.algorithm": "layered", "elk.direction": "RIGHT", "elk.edgeRouting": "ORTHOGONAL", "elk.layered.spacing.nodeNodeBetweenLayers": "16", "elk.spacing.nodeNode": "14", "elk.layered.spacing.edgeNodeBetweenLayers": "9", "elk.layered.spacing.edgeEdgeBetweenLayers": "9", "elk.spacing.edgeNode": "9", "elk.spacing.edgeEdge": "9", "elk.layered.nodePlacement.strategy": "NETWORK_SIMPLEX", "elk.layered.thoroughness": "30", "elk.padding": "[top=20,left=" + Math.max(20, wide(st.src) - 4) + ",bottom=10,right=" + (20 + wide(st.dst) / 2) + "]" } });
  let s = ""; for (const e of g.edges) for (const c of e.sections ?? []) s += L("M" + [c.startPoint, ...(c.bendPoints ?? []), c.endPoint].map(p => { const j = [e.sources[0], e.targets[0]]; return `${p.x} ${p.y}`; }).join("L"));
  for (const n of g.children) { s += `<g transform="translate(${n.x} ${n.y})">${n.d}</g>`; }
  return { w: g.width, h: g.height, s, what: `${no}  ${st.what}`.trim() };
}
const wrap = (s, n) => { const o = []; let l = ""; for (const w of s.split(" ")) { if ((l + " " + w).length > n) { o.push(l); l = "      " + w; } else l = l ? l + " " + w : w; } o.push(l); return o; };
for (const sh of JSON.parse(readFileSync(0, "utf8"))) {
  try {
    const p = []; let i = 0; for (const st of sh.stages) { const q = await stage(st, sh.stages.length > 1 ? ++i : ""); if (q) p.push(q); }
    const W = Math.max(760, ...p.map(q => q.w)) + 40; let y = 78, s = T(20, 32, sh.title, "h", "start"); y = 52; for (const l of wrap(sh.sub, Math.floor((W - 40) / 6.1))) { s += T(20, y, l.trim(), "", "start"); y += 14; } y += 12;
    for (const q of p) { s += T(20, y + 10, q.what, "t", "start") + `<g transform="translate(20 ${y + 16})">${q.s}</g>`; y += q.h + 44; }
    const n = [...sh.notes, sh.src].flatMap(q => wrap(q, Math.floor((W - 40) / 6.1))); for (const l of n) { s += T(20, y, l, "", "start"); y += 15; }
    s += T(20, y + 8, `Our model of the circuit, drawn from firmware/${sh.file} by firmware/circuits/schematic.py`, "s", "start"); y += 24;
    writeFileSync(`${dir}/${sh.key}.svg`, `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${Math.ceil(W)} ${Math.ceil(y)}" width="${Math.ceil(W)}" height="${Math.ceil(y)}"><style>rect{fill:#fff}path,circle{stroke:#1b2a41;stroke-width:1.400;fill:none;stroke-linejoin:round;stroke-linecap:round}.f{fill:#1b2a41;stroke-width:.6}text{font:10px "DejaVu Sans Mono","Consolas",monospace;fill:#333;white-space:pre}.n{font-weight:bold;fill:#0b5394}.r{fill:#a61c00;font-weight:bold}.s{fill:#777}.h{font-size:18px;font-weight:bold;fill:#111}.t{font-size:12px;font-weight:bold;fill:#111}</style><rect width="100%" height="100%"/>${s}</svg>\n`.replace(/(<path d="|<g transform=")([^"]*)/g, (m, x, y) => x + y.replace(/(\d+\.\d\d)\d+/g, "$1")));
  } catch (e) { console.log(sh.key, "FAILED", e.stack.slice(0, 300)); }
}
