/* MI64 level data, read from the player's own Mission: Impossible (USA) N64 ROM.
   Nothing from the game ships with this file: archives, levels, scripts, maps, textures and models
   are all decoded here from the ROM the player chooses. */
(function (G) {
'use strict';
const ROM_SHA1 = '7546d5df1fc93fed8205a066f1333fd7dd50c1e1';
const ARC = { maps: 0x8FFCC0, chars: 0x487550, items: 0x801470, models: 0x310280 };
// Water surfaces are drawn by game code, not stored with maps; height from objects that float on them.
const WATER = { 2: -100 };
// Standard standing pose: 22 joint matrices (row-vector, 4x4) taken from a guard in the running game.
const POSE = [[-0.048744, 0.00148, -0.010971, 0.0, -0.011075, -0.006546, 0.048306, 0.0, 0.0, 0.049545, 0.00671, 0.0, 0.0, 84.484406, 0.0, 1.0], [-0.046737, -0.004028, -0.017274, 0.0, -0.0175, 0.002579, 0.046756, 0.0, -0.002871, 0.049759, -0.003811, 0.0, -0.000281, 94.988113, 1.425539, 1.0], [-0.046721, 0.002396, -0.017633, 0.0, -0.011727, 0.033051, 0.035612, 0.0, 0.013369, 0.03743, -0.030328, 0.0, -2.487927, 137.989746, -1.877685, 1.0], [-0.048404, 0.001205, -0.012428, 0.0, -0.012496, -0.004028, 0.048244, 0.0, 0.000163, 0.04982, 0.004196, 0.0, 0.856184, 147.347641, -9.460379, 1.0], [-0.046559, -0.007553, -0.016579, 0.0, -0.017725, 0.008301, 0.046001, 0.0, -0.004194, 0.048721, -0.010415, 0.0, -0.000281, 94.988113, 1.425539, 1.0], [-0.010047, 0.003693, 0.048832, 0.0, -0.006051, 0.049377, -0.004972, 0.0, -0.048589, -0.006912, -0.009477, 0.0, -3.178153, 131.8703, -6.462905, 1.0], [-0.041694, 0.015381, -0.02288, 0.0, 0.0235, -0.001877, -0.044087, 0.0, -0.014428, -0.047531, -0.005652, 0.0, -21.599398, 129.250305, -10.053971, 1.0], [-0.034057, 0.02449, -0.027197, 0.0, 0.034807, 0.033142, -0.01375, 0.0, 0.011279, -0.028305, -0.039631, 0.0, -29.232471, 104.103683, -13.05171, 1.0], [-0.033575, 0.023331, -0.028774, 0.0, 0.03655, 0.02713, -0.02066, 0.0, 0.005985, -0.034912, -0.035276, 0.0, -24.489172, 92.211853, -29.697595, 1.0], [-0.046683, -0.000488, -0.017891, 0.0, -0.017725, 0.008316, 0.046001, 0.0, 0.00252, 0.049286, -0.007935, 0.0, -0.000281, 94.988113, 1.425539, 1.0], [0.015162, -0.002151, -0.047583, 0.0, 0.008174, 0.049316, 0.000373, 0.0, 0.046929, -0.007889, 0.015304, 0.0, 1.912307, 132.308456, -4.587523, 1.0], [-0.04698, -0.012451, -0.01167, 0.0, 0.016379, -0.023361, -0.041054, 0.0, 0.004775, -0.042404, 0.026043, 0.0, 19.137668, 129.410721, 1.035035, 1.0], [-0.039603, -0.014893, 0.026622, 0.0, -0.027478, -0.001556, -0.041726, 0.0, 0.013246, -0.047699, -0.006946, 0.0, 21.677933, 106.890518, 14.865781, 1.0], [-0.048941, -0.005295, 0.008713, 0.0, -0.009894, 0.014084, -0.046934, 0.0, 0.002523, -0.047668, -0.014834, 0.0, 27.129443, 87.283981, 12.007895, 1.0], [-0.01109, -0.006546, 0.048302, 0.0, -1.5e-05, 0.049545, 0.006706, 0.0, -0.04874, 0.001465, -0.010986, 0.0, 0.0, 84.484406, 0.0, 1.0], [-0.048766, 6.1e-05, -0.011008, 0.0, 0.011008, 0.000626, -0.048766, 0.0, 8.7e-05, -0.049988, -0.000624, 0.0, -7.752183, 84.718918, -1.74678, 1.0], [-0.046166, -0.00206, -0.019064, 0.0, 0.019067, -0.01001, -0.045108, 0.0, -0.001959, -0.048935, 0.010042, 0.0, -7.688077, 44.272263, -2.26378, 1.0], [-0.046061, -0.000687, -0.019399, 0.0, 0.019385, 0.000916, -0.046065, 0.0, 0.000989, -0.049973, -0.000574, 0.0, -9.215656, 6.0, 5.591778, 1.0], [0.011075, 0.006546, -0.048306, 0.0, -1.5e-05, 0.049545, 0.006706, 0.0, 0.04874, -0.001465, 0.010986, 0.0, 0.0, 84.484406, 0.0, 1.0], [-0.048272, -0.001938, -0.012866, 0.0, 0.010236, 0.024902, -0.042119, 0.0, 0.00804, -0.043304, -0.023646, 0.0, 7.752489, 84.249191, 1.745156, 1.0], [-0.046214, -0.000687, -0.019061, 0.0, 0.018639, -0.012222, -0.044748, 0.0, -0.004036, -0.048462, 0.011558, 0.0, 14.295686, 49.036819, -17.482441, 1.0], [-0.046615, -0.003052, -0.017794, 0.0, 0.017972, -0.012604, -0.044909, 0.0, -0.001742, -0.048279, 0.012847, 0.0, 11.17627, 11.661682, -8.567733, 1.0]];

let rom = null;
const cache = new Map();

const u32 = (b, o) => ((b[o] << 24) >>> 0) + (b[o + 1] << 16) + (b[o + 2] << 8) + b[o + 3];
const s16 = (b, o) => { const v = (b[o] << 8) | b[o + 1]; return v & 0x8000 ? v - 0x10000 : v; };
const u16 = (b, o) => (b[o] << 8) | b[o + 1];
const i32 = (b, o) => u32(b, o) | 0;
const f32bits = v => { const dv = new DataView(new ArrayBuffer(4)); dv.setInt32(0, v); return dv.getFloat32(0); };
const latin1 = b => { let s = ''; for (let i = 0; i < b.length; i += 8192) s += String.fromCharCode.apply(null, b.subarray(i, i + 8192)); return s; };

// ---------- ROM ----------
function normalize(buf) {
  const b = new Uint8Array(buf);
  if (b[0] === 0x80 && b[1] === 0x37) return b;
  const o = new Uint8Array(b.length);
  if (b[0] === 0x37 && b[1] === 0x80) { for (let i = 0; i + 1 < b.length; i += 2) { o[i] = b[i + 1]; o[i + 1] = b[i]; } return o; }
  if (b[0] === 0x40 && b[1] === 0x12) { for (let i = 0; i + 3 < b.length; i += 4) { o[i] = b[i + 3]; o[i + 1] = b[i + 2]; o[i + 2] = b[i + 1]; o[i + 3] = b[i]; } return o; }
  throw new Error("This file isn't an N64 ROM.");
}
async function sha1hex(b) {
  if (!(G.crypto && crypto.subtle)) return null;
  const h = await crypto.subtle.digest('SHA-1', b);
  return Array.from(new Uint8Array(h), x => x.toString(16).padStart(2, '0')).join('');
}
async function load(buf) {
  const b = normalize(buf);
  const name = latin1(b.subarray(0x20, 0x34)).trim();
  if (!/^MISSION IMPOSSIBLE/.test(name)) throw new Error("This ROM isn't Mission: Impossible (it says \"" + name + '").');
  if (b[0x3E] !== 0x45) throw new Error('This is a non-USA version of Mission: Impossible. The editor needs the USA ROM.');
  const h = await sha1hex(b);
  if (h && h !== ROM_SHA1) throw new Error('This Mission: Impossible ROM is a different revision or modified (SHA-1 ' + h.slice(0, 12) + '…). The editor needs the original USA ROM.');
  rom = b; cache.clear();
  return { name, sha1: h };
}

// ---------- Burp archives ----------
function archive(off) {
  const k = 'a' + off; if (cache.has(k)) return cache.get(k);
  if (latin1(rom.subarray(off, off + 4)) !== 'Burp') throw new Error('No archive at 0x' + off.toString(16));
  const n = u32(rom, off + 4), ents = [];
  for (let i = 0; i < n; i++) { const p = off + 8 + 20 * i; ents.push({ us: u32(rom, p), ps: u32(rom, p + 4), id: u32(rom, p + 8), o: u32(rom, p + 12), fl: u32(rom, p + 16) }); }
  const a = { off, n, ents }; cache.set(k, a); return a;
}
function file(arc, i) {
  const k = 'f' + arc + ':' + i; if (cache.has(k)) return cache.get(k);
  const e = archive(arc).ents[i]; let d = null;
  if (e && e.us) {
    const raw = rom.subarray(arc + e.o, arc + e.o + e.ps);
    d = (e.fl & 0x04000000) ? fflate.inflateSync(raw, { out: new Uint8Array(e.us) }) : raw.slice();
  }
  cache.set(k, d); return d;
}
function findArchives() {
  const out = [];
  for (let i = 0; i + 8 < rom.length; i += 4) {
    if (rom[i] !== 0x42 || rom[i + 1] !== 0x75 || rom[i + 2] !== 0x72 || rom[i + 3] !== 0x70) continue;
    const n = u32(rom, i + 4); if (!(n > 0 && n < 4096)) continue;
    let ok = true;
    for (let k = 0; k < n && ok; k++) {
      const p = i + 8 + 20 * k, ps = u32(rom, p + 4), z = u32(rom, p + 8), o = u32(rom, p + 12);
      ok = z === 0 && o >= 8 + n * 20 && i + o + ps <= rom.length;
    }
    if (ok) out.push(i);
  }
  return out;
}

// ---------- small helpers ----------
let crcT = null;
function crc32(b) {
  if (!crcT) { crcT = new Uint32Array(256); for (let i = 0; i < 256; i++) { let c = i; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; crcT[i] = c >>> 0; } }
  let c = 0xFFFFFFFF; for (let i = 0; i < b.length; i++) c = crcT[(c ^ b[i]) & 255] ^ (c >>> 8);
  return ((c ^ 0xFFFFFFFF) >>> 0).toString(16).padStart(8, '0');
}
function strings(b) {
  const out = []; if (!b) return out;
  for (let s of latin1(b).split('\0')) { s = s.replace(/^[\x00-\x1f]+/, ''); if (s.length >= 3) out.push(s); }
  return out;
}

// ---------- level script (SOOL) reader ----------
function records(blob) {
  const cnt = u16(blob, 8), offs = [];
  for (let i = 0; i < cnt; i++) offs.push(u32(blob, 12 + 4 * i));
  offs.push(blob.length);
  const out = []; for (let i = 0; i < cnt; i++) out.push(blob.subarray(offs[i], offs[i + 1]));
  return out;
}
const sv = (s, i) => { const v = s.charCodeAt(i) | (s.charCodeAt(i + 1) << 8); return v & 0x8000 ? v - 0x10000 : v; };
const PUSH = '[\\x05\\x09]([\\s\\S]{2})';
const RX = {
  create: new RegExp(PUSH + PUSH + '\\x05\\x65\\x00\\x3e'),
  place: new RegExp(PUSH + '\\x07[\\s\\S]{2}\\x05\\x67\\x00\\x3e', 'g'),
  store: /\x05([\s\S]{2})\x09([\s\S]{2})\x28\x3b/g,
  placeLocal: /\x07([\s\S]{2})\x07[\s\S]{2}\x05\x67\x00\x3e/g,
  body: new RegExp(PUSH + '\\x07[\\s\\S]{2}\\x05\\x66\\x00\\x3e'),
  item: new RegExp(PUSH + '\\x07[\\s\\S]{2}\\x05\\x6b\\x00\\x3e'),
  adj: /(?:\x05([\s\S]{2})|\x09([\s\S])\x00)\x07[\s\S]{2}\x05([\s\S])\x00\x51([\s\S])\x07[\s\S]{2}\x05([\s\S])\x00\x3e/g,
  stack: /\x09([\s\S])\x00\x07[\s\S]{2}\x05\xcb\x00\x3e/g,
};
function describe(rec) {
  const h = u16(rec, 0), code = latin1(rec.subarray(h));
  const out = { size: rec.length };
  let m = RX.create.exec(code);
  if (m) { out.kind = sv(m[1], 0); out.cls = sv(m[2], 0); }
  const stores = {};
  for (const st of code.matchAll(RX.store)) { const loc = st[2].charCodeAt(0) | (st[2].charCodeAt(1) << 8); if (!(loc in stores)) stores[loc] = sv(st[1], 0); }
  const hits = [];
  for (const p of code.matchAll(RX.place)) hits.push([p.index, sv(p[1], 0)]);
  for (const p of code.matchAll(RX.placeLocal)) { const loc = p[1].charCodeAt(0) | (p[1].charCodeAt(1) << 8); if (loc in stores) hits.push([p.index, stores[loc]]); }
  hits.sort((a, b) => a[0] - b[0]);
  out.place = [...new Set(hits.map(x => x[1]))];
  out.spawn = null;
  if (hits.length) { let pos = hits[0][0]; out.spawn = hits[0][1]; for (const [p2, v] of hits.slice(1)) { if (p2 - pos > 16) break; pos = p2; out.spawn = v; } }
  if ((m = RX.body.exec(code))) out.body = sv(m[1], 0);
  if ((m = RX.item.exec(code))) out.item = sv(m[1], 0);
  return out;
}
function propOps(rec) {
  const h = u16(rec, 0), code = latin1(rec.subarray(h)), ops = [];
  for (const m of code.matchAll(RX.adj)) {
    const axis = m[3].charCodeAt(0), op = m[4].charCodeAt(0), nat = m[5].charCodeAt(0);
    const v = m[1] !== undefined ? sv(m[1], 0) : m[2].charCodeAt(0);
    if ([0x88, 0x89, 0x8A].includes(nat) && axis >= 3 && axis <= 5 && (op === 0x19 || op === 0x1A))
      ops.push([m.index, 'adj', 'xyz'[axis - 3], op === 0x1A ? v : -v]);
  }
  for (const m of code.matchAll(RX.stack)) ops.push([m.index, 'stack', m[1].charCodeAt(0)]);
  return ops.sort((a, b) => a[0] - b[0]).map(o => o.slice(1));
}

// ---------- level packs ----------
function placements(b) {
  const n = u32(b, 0), off = u32(b, 4);
  if (!(off >= 16 && off < b.length && off + n * 14 <= b.length)) return [];
  const res = [];
  for (let i = 0; i < n; i++) { const p = off + 14 * i; res.push({ i, x: s16(b, p + 2), y: s16(b, p + 4), z: s16(b, p + 6), rx: s16(b, p + 8), ry: s16(b, p + 10), rz: s16(b, p + 12), type: s16(b, p) }); }
  return res;
}
function boxes(b) {
  const n = u32(b, 8), res = [];
  for (let i = 0; i < n; i++) {
    const p = 0x14 + 16 * i; if (p + 16 > b.length) break;
    res.push([s16(b, p), s16(b, p + 2), s16(b, p + 4), s16(b, p + 6), s16(b, p + 8), s16(b, p + 10), Math.round(new DataView(b.buffer, b.byteOffset + p + 12, 4).getFloat32(0) * 1000) / 1000]);
  }
  return res;
}
function mapNames(m) {
  const mb = file(ARC.maps, m); if (!mb) return [];
  let st = u32(mb, 4) & 0xFFFFFF; const out = [];
  while (st + 44 <= mb.length) {
    const nm = latin1(mb.subarray(st, st + 20)).split('\0')[0];
    if (!/^[A-Za-z0-9_]+\.(DOF|dof)$/.test(nm)) break;
    const ryb = i32(mb, st + 36);
    out.push({ name: nm, x: i32(mb, st + 20), y: i32(mb, st + 24), z: i32(mb, st + 28), ry: ((Math.round(ryb ? f32bits(ryb) : 0) % 360) + 360) % 360 });
    st += 44;
  }
  return out;
}
let dofNames = null;
function modelNames() {
  if (dofNames) return dofNames;
  const A = archive(ARC.models); let p = 0;
  for (const e of A.ents) p = Math.max(p, A.off + e.o + e.ps);
  dofNames = {};
  for (let i = 0; i < A.n && rom[p] === 0x49; i++) {
    let j = p + 2; while (rom[j]) j++;
    const nm = latin1(rom.subarray(p + 2, j)); if (nm) dofNames[nm] = i; p = j + 1;
  }
  return dofNames;
}

const PROP = { 0: 'Crate', 10: 'Door', 11: 'Door' };
const RANK = { 'Waypoint': 6, 'Ethan start': 0, 'Guard': 1, 'Character': 2, 'Trigger zone': 3, 'Object': 4, 'Item': 5 };
function labelScripts(recs, pls) {
  const scripts = [];
  recs.forEach((r, k) => {
    let d; try { d = describe(r); } catch (e) { return; }
    const c = d.cls, kind = d.kind;
    let lab = null;
    if (c === 0 && kind === 0) lab = 'Ethan start';
    else if (c === 0) lab = d.size > 3000 ? 'Guard' : 'Character';
    else if (c === 1) lab = 'Object';
    else if (c === 2) lab = 'Item';
    else if (c === 4) lab = 'Trigger zone';
    let name = lab;
    if (c === 1) name = PROP[kind] || ('Object #' + kind);
    if (c === 2) name = 'Item #' + kind;
    scripts.push({ n: k, cls: c, kind, size: d.size, place: d.place, spawn: d.spawn, label: name });
    if (c === 0) { const f = effective(r), b = f[0x66], it = f[0x6B];   // the body this script really sets (shared guard code branches on the script's number)
      if (b && b.args[0] && b.args[0].v !== undefined) d.body = b.args[0].v;
      if (it && it.args[0] && it.args[0].v !== undefined) d.item = it.args[0].v; }
    if (c === 0 && d.spawn != null && d.spawn >= 0 && d.spawn < pls.length && d.body !== undefined && !pls[d.spawn].model)
      pls[d.spawn].model = { body: d.body, item: d.item === undefined ? null : d.item };
    if (lab == null) return;
    for (const i of d.place) {
      if (!(i >= 0 && i < pls.length)) continue;
      const P = pls[i]; (P.scripts = P.scripts || []).push(k);
      const role = i === d.spawn ? name : 'Waypoint';
      (P.roles = P.roles || []).push(role + ' (script ' + k + ')');
      const l2 = i === d.spawn ? lab : 'Waypoint';
      if (P.label === undefined || RANK[l2] < P._r) { P.label = role; P._r = RANK[l2]; }
    }
  });
  for (const P of pls) { delete P._r; if (P.label === undefined) P.label = 'Marker'; }
  return scripts;
}
function buildProps(recs, pls, mnames) {
  const names = modelNames(), info = {};
  recs.forEach((r, k) => {
    let d; try { d = describe(r); } catch (e) { return; }
    const c = d.cls, kind = d.kind;
    if (c === 1 && kind != null && kind >= 0 && kind < mnames.length) {
      const nm = mnames[kind], idx = names[nm.name];
      if (idx === undefined) return;
      info[k] = { model: 'dof_' + String(idx).padStart(3, '0'), name: nm.name.slice(0, -4), d, nm, ops: propOps(r) };
    } else if (c === 2 && kind != null && kind >= 0 && kind < 59) {
      const sp = d.spawn;
      if (sp != null && sp >= 0 && sp < pls.length && pls[sp].model) return;
      info[k] = { model: 'itm_' + String(kind).padStart(3, '0'), name: 'Item ' + kind, d, nm: null, ops: [] };
    }
  });
  const out = {};
  const resolve = (k, depth) => {
    if (k in out) return out[k];
    const I = info[k], sp = I.d.spawn; let base, by;
    if (sp != null && sp >= 0 && sp < pls.length) { base = { place: sp, dx: 0, dy: 0, dz: 0 }; by = pls[sp].y; }
    else if (I.nm) { base = { place: null, x: I.nm.x, y: I.nm.y, z: I.nm.z, ry: I.nm.ry, nk: I.d.kind }; by = I.nm.y; }
    else { out[k] = null; return null; }
    for (const op of I.ops) {
      if (op[0] === 'adj') { if (base.place != null) base['d' + op[1]] += op[2]; else base[op[1]] += op[2]; }
      else if (op[0] === 'stack' && info[op[1]] && depth < 20) {
        const under = resolve(op[1], depth + 1), bb = under ? modelBBox(info[op[1]].model) : null;
        if (under && bb) {
          const top = (under.wy || 0) + (bb[4] - bb[1]);
          if (base.place != null) base.dy = top - by; else base.y = top;
        }
      }
    }
    Object.assign(base, { script: k, model: I.model, label: I.name });
    base.wy = base.place != null ? by + base.dy : base.y;
    out[k] = base; return base;
  };
  const res = [];
  for (const k of Object.keys(info).map(Number).sort((a, b) => a - b)) {
    const p = resolve(k, 0);
    if (p) { const q = {}; for (const kk in p) if (kk !== 'wy' && p[kk] !== null && p[kk] !== undefined) q[kk] = p[kk]; res.push(q); }
  }
  return res;
}
function levels() {
  if (cache.has('levels')) return cache.get('levels');
  const out = [];
  for (const a of findArchives()) {
    const A = archive(a); if (A.n < 9) continue;
    const f1 = file(a, 1); if (!f1 || latin1(f1.subarray(0, 4)) !== 'SOOL') continue;
    const m = parseInt(latin1(file(a, 0) || new Uint8Array()).trim(), 10);
    if (!(m >= 0)) continue;
    const mf = file(ARC.maps, m); if (!mf || mf.length < 4096) continue;
    const b3 = file(a, 3), pls = placements(b3), recs = records(f1);
    const lvl = { pack: a.toString(16).toUpperCase().padStart(7, '0'), map: m, objectives: strings(file(a, 8)),
      placements: pls, p3: { size: b3.length, crc: crc32(b3), off: u32(b3, 4) }, boxes: boxes(file(a, 4)), mesh: null };
    lvl.scripts = labelScripts(recs, pls);
    lvl.n0 = pls.length; lvl.nScripts = recs.length;
    lvl.props = buildProps(recs, pls, mapNames(m));
    out.push(lvl);
  }
  cache.set('levels', out); return out;
}

// ---------- display lists, textures ----------
const OK_OPS = new Set([0x01, 0x04, 0x06, 0xB1, 0xB2, 0xB3, 0xB4, 0xB5, 0xB6, 0xB7, 0xB8, 0xB9, 0xBA, 0xBB, 0xBC, 0xBD, 0xBE, 0xBF,
  0xE4, 0xE5, 0xE6, 0xE7, 0xE8, 0xE9, 0xED, 0xEE, 0xEF, 0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFC, 0xFD, 0xFE, 0xFF, 0x00]);
function dlEntries(b) { const out = []; for (let i = 3; i * 4 + 12 <= b.length; i += 3) { const a = u32(b, i * 4); if ((a >>> 24) !== 4) break; out.push(a & 0xFFFFFF); } return out; }
function currentTex(b, st, textures, seg) {
  const t = st.tiles[0]; if (!t) return null;
  const ld = st.tmem[t.tmem]; if (!ld || (ld.addr >>> 24) !== seg) return null;
  let w = Math.floor(t.lrs - t.uls) + 1, h = Math.floor(t.lrt - t.ult) + 1;
  if (t.masks) w = 1 << t.masks;          // this game sets tile sizes in odd units; the wrap masks give the real size
  if (t.maskt) h = 1 << t.maskt;
  if (!(w >= 1 && w <= 512 && h >= 1 && h <= 512)) return null;
  const bpp = [0.5, 1, 2, 4][t.siz], stride = t.line ? t.line * 8 : Math.floor(w * bpp), addr = ld.addr & 0xFFFFFF;
  let pal = null;
  if (t.fmt === 2) {
    const base = t.siz === 0 ? 0x100 + t.pal * 16 : 0x100;
    const vals = Object.values(st.tlut), tl = st.tlut[base] || (vals.length ? vals[0] : null);
    if (tl && (tl[0] >>> 24) === seg) { const pa = tl[0] & 0xFFFFFF; pal = []; for (let i = 0; i < Math.min(tl[1], 256) && pa + 2 * i + 2 <= b.length; i++) pal.push(u16(b, pa + 2 * i)); }
  }
  const key = [addr, t.fmt, t.siz, w, h, stride, pal ? pal.join(',') : '', st.palIA ? 1 : 0, t.cms, t.cmt].join('|');
  if (!textures.has(key)) textures.set(key, { addr, fmt: t.fmt, siz: t.siz, w, h, stride, pal, palIA: st.palIA, cms: t.cms, cmt: t.cmt, uls: t.uls, ult: t.ult });
  return key;
}
function walk(b, starts, seg, autoExtra, skip) {
  const tris = [], textures = new Map(), seen = new Set(), visited = new Set();
  // skip: display lists [start, end] left in the file but no longer drawn (hidden scenery pieces)
  if (skip) for (const [a, z] of skip) { seen.add(a); for (let pc = a; pc <= z; pc += 8) visited.add(pc); }
  starts = starts ? starts.slice() : dlEntries(b);
  let extraDone = false;
  while (starts.length) {
    const start = starts.shift(); if (seen.has(start)) continue; seen.add(start);
    const st = { vbuf: new Array(32).fill(null), timg: null, tiles: {}, tmem: {}, tlut: {}, texOn: false, scale: [1, 1], palIA: false };
    const stack = [start]; let steps = 0;
    while (stack.length && steps < 200000) {
      let pc = stack.pop();
      while (pc + 8 <= b.length && steps < 200000) {
        steps++; visited.add(pc);
        const w0 = u32(b, pc), w1 = u32(b, pc + 4), op = w0 >>> 24; pc += 8;
        if (!OK_OPS.has(op)) break;
        if (op === 0xB8) break;
        if (op === 0x06) { if ((w1 >>> 24) === seg) { if (((w0 >>> 16) & 0xFF) === 0) stack.push(pc); stack.push(w1 & 0xFFFFFF); break; } continue; }
        if (op === 0x04) {
          const cnt = (w0 >>> 10) & 0x3F, v0 = ((w0 >>> 16) & 0xFF) >> 1, off = w1 & 0xFFFFFF;
          if ((w1 >>> 24) !== seg || !(cnt >= 1 && cnt <= 32 && v0 + cnt <= 32) || off + cnt * 16 > b.length) continue;
          for (let k = 0; k < cnt; k++) { const p = off + 16 * k; st.vbuf[v0 + k] = [s16(b, p), s16(b, p + 2), s16(b, p + 4), b[p + 12], b[p + 13], b[p + 14], s16(b, p + 8), s16(b, p + 10)]; }
          continue;
        }
        if (op === 0xBF || op === 0xB1) {
          const idx = op === 0xBF ? [[(w1 >>> 16) & 0xFF, (w1 >>> 8) & 0xFF, w1 & 0xFF]] : [[(w0 >>> 16) & 0xFF, (w0 >>> 8) & 0xFF, w0 & 0xFF], [(w1 >>> 16) & 0xFF, (w1 >>> 8) & 0xFF, w1 & 0xFF]];
          const key = st.texOn ? currentTex(b, st, textures, seg) : null;
          for (const t of idx) {
            const vs = t.map(i => (i >> 1) < 32 ? st.vbuf[i >> 1] : null);
            if (vs.includes(null)) continue;
            if (key !== null) { const info = textures.get(key), [ss, ts] = st.scale; tris.push([key, vs.map(v => [v[0], v[1], v[2], v[3], v[4], v[5], v[6] * ss / 32 - info.uls, v[7] * ts / 32 - info.ult])]); }
            else tris.push([null, vs.map(v => [v[0], v[1], v[2], v[3], v[4], v[5], 0, 0])]);
          }
          continue;
        }
        if (op === 0xBB) { st.texOn = (w0 & 0xFF) !== 0; const a = w1 >>> 16, c = w1 & 0xFFFF; st.scale = [(a || 0x10000) / 65536, (c || 0x10000) / 65536]; continue; }
        if (op === 0xBA) { const sft = (w0 >>> 8) & 0xFF, ln = w0 & 0xFF; if (sft <= 14 && 14 < sft + ln) st.palIA = ((w1 >>> 14) & 3) === 3; continue; }
        if (op === 0xFD) { st.timg = [w1, (w0 >>> 21) & 7, (w0 >>> 19) & 3, (w0 & 0xFFF) + 1]; continue; }
        if (op === 0xF5) {
          st.tiles[(w1 >>> 24) & 7] = { fmt: (w0 >>> 21) & 7, siz: (w0 >>> 19) & 3, line: (w0 >>> 9) & 0x1FF, tmem: w0 & 0x1FF, pal: (w1 >>> 20) & 15,
            cmt: (w1 >>> 18) & 3, maskt: (w1 >>> 14) & 15, cms: (w1 >>> 8) & 3, masks: (w1 >>> 4) & 15, uls: 0, ult: 0, lrs: 0, lrt: 0 };
          continue;
        }
        if (op === 0xF3 || op === 0xF4) { const t = st.tiles[(w1 >>> 24) & 7]; if (t && st.timg) st.tmem[t.tmem] = { addr: st.timg[0] }; continue; }
        if (op === 0xF0) { const t = st.tiles[(w1 >>> 24) & 7]; if (t && st.timg) st.tlut[t.tmem] = [st.timg[0], ((w1 >>> 14) & 0x3FF) + 1]; continue; }
        if (op === 0xF2) {
          const tile = (w1 >>> 24) & 7, t = st.tiles[tile] || (st.tiles[tile] = { fmt: 0, siz: 2, line: 0, tmem: 0, pal: 0, cmt: 0, maskt: 0, cms: 0, masks: 0 });
          t.uls = ((w0 >>> 12) & 0xFFF) / 4; t.ult = (w0 & 0xFFF) / 4; t.lrs = ((w1 >>> 12) & 0xFFF) / 4; t.lrt = (w1 & 0xFFF) / 4;
          continue;
        }
      }
    }
    if (!starts.length && !extraDone && autoExtra) {
      // display lists the table doesn't list: walk blocks whose vertex loads were never reached
      extraDone = true;
      for (let i = 0; i + 8 < b.length; i += 8) {
        if (visited.has(i)) continue;
        const w0 = u32(b, i), w1 = u32(b, i + 4);
        if ((w0 >>> 24) !== 0x04 || (w1 >>> 24) !== seg) continue;
        const cnt = (w0 >>> 10) & 0x3F; if (!(cnt >= 1 && cnt <= 32) || (w0 & 0x3FF) !== cnt * 16 - 1) continue;
        let j = i;
        while (j >= 8) { const p0 = b[j - 8]; if (!OK_OPS.has(p0) || p0 === 0xB8 || p0 === 0x00 || visited.has(j - 8)) break; j -= 8; }
        if (!seen.has(j)) starts.push(j);
      }
    }
  }
  return { tris, textures };
}
function rgba16(v, o, i) { o[i] = ((v >> 11) & 31) * 255 / 31 | 0; o[i + 1] = ((v >> 6) & 31) * 255 / 31 | 0; o[i + 2] = ((v >> 1) & 31) * 255 / 31 | 0; o[i + 3] = v & 1 ? 255 : 0; }
function ia16(v, o, i) { o[i] = o[i + 1] = o[i + 2] = v >> 8; o[i + 3] = v & 255; }
function decode(b, t) {
  const { addr, fmt, siz, w, h, stride, pal, palIA } = t, o = new Uint8Array(w * h * 4);
  const cv = (c, i) => (palIA ? ia16 : rgba16)(c, o, i);
  for (let y = 0; y < h; y++) {
    const row = addr + y * stride;
    for (let x = 0; x < w; x++) {
      const i = (y * w + x) * 4;
      if (siz === 0) {
        const byte = row + (x >> 1) < b.length ? b[row + (x >> 1)] : 0, n = x % 2 === 0 ? byte >> 4 : byte & 15;
        if (fmt === 2) cv(pal && n < pal.length ? pal[n] : 0, i);
        else if (fmt === 3) { const v = (n >> 1) * 255 / 7 | 0; o[i] = o[i + 1] = o[i + 2] = v; o[i + 3] = n & 1 ? 255 : 0; }
        else { o[i] = o[i + 1] = o[i + 2] = o[i + 3] = n * 17; }
      } else if (siz === 1) {
        const n = row + x < b.length ? b[row + x] : 0;
        if (fmt === 2) cv(pal && n < pal.length ? pal[n] : 0, i);
        else if (fmt === 3) { o[i] = o[i + 1] = o[i + 2] = (n >> 4) * 17; o[i + 3] = (n & 15) * 17; }
        else { o[i] = o[i + 1] = o[i + 2] = o[i + 3] = n; }
      } else if (siz === 2) {
        const p = row + 2 * x, v = p + 2 <= b.length ? u16(b, p) : 0;
        (fmt === 3 ? ia16 : rgba16)(v, o, i);
      } else {
        const p = row + 4 * x; if (p + 4 <= b.length) { o[i] = b[p]; o[i + 1] = b[p + 1]; o[i + 2] = b[p + 2]; o[i + 3] = b[p + 3]; }
      }
    }
  }
  return o;
}
/** Group walked triangles by texture into typed arrays (same layout the viewer uses). */
function pack(b, w, scale) {
  const keys = [...w.textures.keys()], kidx = new Map(keys.map((k, i) => [k, i]));
  const textures = keys.map(k => {
    const t = w.textures.get(k), rgba = decode(b, t);
    let alpha = false; for (let i = 3; i < rgba.length; i += 4) if (rgba[i] < 250) { alpha = true; break; }
    return { w: t.w, h: t.h, cms: t.cms, cmt: t.cmt, alpha, rgba };
  });
  const groups = new Map();
  for (const [key, vs] of w.tris) { const ti = key === null ? -1 : kidx.get(key); if (!groups.has(ti)) groups.set(ti, []); groups.get(ti).push(vs); }
  const out = []; let x0 = 1e9, y0 = 1e9, z0 = 1e9, x1 = -1e9, y1 = -1e9, z1 = -1e9;
  for (const ti of [...groups.keys()].sort((a, b) => a - b)) {
    const lst = groups.get(ti), n = lst.length, pos = new Float32Array(n * 9), col = new Uint8Array(n * 9), uv = ti >= 0 ? new Float32Array(n * 6) : null;
    const tw = ti >= 0 ? textures[ti].w : 1, th = ti >= 0 ? textures[ti].h : 1;
    let pi = 0, ui = 0;
    for (const vs of lst) for (const v of vs) {
      const X = v[0] * scale, Y = v[1] * scale, Z = v[2] * scale;
      pos[pi] = X; pos[pi + 1] = Y; pos[pi + 2] = Z; col[pi] = v[3]; col[pi + 1] = v[4]; col[pi + 2] = v[5]; pi += 3;
      if (uv) { uv[ui++] = v[6] / tw; uv[ui++] = v[7] / th; }
      if (X < x0) x0 = X; if (X > x1) x1 = X; if (Y < y0) y0 = Y; if (Y > y1) y1 = Y; if (Z < z0) z0 = Z; if (Z > z1) z1 = Z;
    }
    out.push({ tex: ti, n, pos, col, uv });
  }
  return { tris: w.tris.length, bbox: [x0, y0, z0, x1, y1, z1], textures, groups: out };
}
function mesh3d(m, E) {
  const edited = E && Object.keys(E).length, k = 'm3' + m + (edited ? ':' + JSON.stringify(E) : ''); if (cache.has(k)) return cache.get(k);
  const b = edited ? editedMap(m, E) : file(ARC.maps, m), r = b ? pack(b, walk(b, null, 4, true, b.hidden), 1) : null;
  if (edited) { for (const kk of [...cache.keys()]) if (kk.startsWith('m3' + m + ':')) cache.delete(kk); }
  cache.set(k, r); return r;
}
function map2d(m, E) {
  const edited = E && Object.keys(E).length, k = 'm2' + m + (edited ? ':' + JSON.stringify(E) : ''); if (cache.has(k)) return cache.get(k);
  const base = edited ? map2d(m) : null; if (edited && !base) return null;
  const b = edited ? editedMap(m, E) : file(ARC.maps, m); if (!b) return null;
  const tris = walk(b, null, 4, true, b.hidden).tris;
  if (tris.length < 20) { cache.set(k, null); return null; }
  let x0 = 1e9, x1 = -1e9, z0 = 1e9, z1 = -1e9, lo = 1e9, hi = -1e9;
  for (const [, vs] of tris) for (const v of vs) { x0 = Math.min(x0, v[0]); x1 = Math.max(x1, v[0]); z0 = Math.min(z0, v[2]); z1 = Math.max(z1, v[2]); lo = Math.min(lo, v[1]); hi = Math.max(hi, v[1]); }
  let W = 1400, S = W / Math.max(1, x1 - x0), H = Math.max(1, Math.floor((z1 - z0) * S));
  if (H > 2000) { S = 2000 / (z1 - z0); W = Math.floor((x1 - x0) * S); H = 2000; }
  if (base) { x0 = base.x0; x1 = base.x1; z0 = base.z0; z1 = base.z1; W = base.w; H = base.h; S = W / Math.max(1, x1 - x0); lo = base.lo; hi = base.hi;   // an edited map keeps the original framing
    for (const kk of [...cache.keys()]) if (kk.startsWith('m2' + m + ':')) cache.delete(kk); }
  const cv = document.createElement('canvas'); cv.width = W; cv.height = H; const g = cv.getContext('2d');
  const sorted = tris.map(t => t[1]).sort((a, b) => (a[0][1] + a[1][1] + a[2][1]) - (b[0][1] + b[1][1] + b[2][1]));
  for (const vs of sorted) {
    const kk = ((vs[0][1] + vs[1][1] + vs[2][1]) / 3 - lo) / (hi - lo + 1e-9);
    g.fillStyle = 'rgb(' + ((64 + 150 * kk) | 0) + ',' + ((84 + 140 * kk) | 0) + ',' + ((112 + 130 * kk) | 0) + ')';
    g.strokeStyle = g.fillStyle; g.lineWidth = 0.6;
    g.beginPath(); g.moveTo((vs[0][0] - x0) * S, (vs[0][2] - z0) * S); g.lineTo((vs[1][0] - x0) * S, (vs[1][2] - z0) * S); g.lineTo((vs[2][0] - x0) * S, (vs[2][2] - z0) * S); g.closePath(); g.fill(); g.stroke();
  }
  const r = { canvas: cv, x0, x1, z0, z1, w: W, h: H, tris: tris.length, lo, hi };
  cache.set(k, r); return r;
}

// ---------- models ----------
function posedCopy(b) {
  // Replace each vertex load's positions with the standard pose (x20 to keep precision in int16).
  const out = b.slice(), start = u32(b, 4) & 0xFFFFFF, stack = [], seen = new Set();
  let cur = null, pc = start;
  const put = (p, v) => { v = Math.max(-32768, Math.min(32767, Math.round(v * 20))); out[p] = (v >> 8) & 255; out[p + 1] = v & 255; };
  while (pc + 8 <= b.length && !seen.has(pc)) {
    seen.add(pc);
    const w0 = u32(b, pc), w1 = u32(b, pc + 4), op = w0 >>> 24; pc += 8;
    if (op === 0xB8) { if (stack.length) { pc = stack.pop(); continue; } break; }
    if (op === 0x06 && (w1 >>> 24) === 1) { if (((w0 >>> 16) & 0xFF) === 0) stack.push(pc); pc = w1 & 0xFFFFFF; continue; }
    if (op === 0x01 && (w1 >>> 24) === 0x0A) { const k = (w1 & 0xFFFFFF) >> 6; cur = k < POSE.length ? POSE[k] : null; continue; }
    if (op === 0xBD) { cur = null; continue; }
    if (op === 0x04 && (w1 >>> 24) === 1 && cur) {
      const cnt = (w0 >>> 10) & 0x3F, off = w1 & 0xFFFFFF, m = cur;
      for (let i = 0; i < cnt; i++) {
        const p = off + 16 * i; if (p + 6 > b.length) break;
        const x = s16(b, p), y = s16(b, p + 2), z = s16(b, p + 4);
        put(p, x * m[0] + y * m[4] + z * m[8] + m[12]); put(p + 2, x * m[1] + y * m[5] + z * m[9] + m[13]); put(p + 4, x * m[2] + y * m[6] + z * m[10] + m[14]);
      }
    }
  }
  return out;
}
function model(key) {
  const k = 'md' + key; if (cache.has(k)) return cache.get(k);
  const [kind, num] = key.split('_'), i = parseInt(num, 10);
  let r = null;
  try {
    if (kind === 'chr') { const b = file(ARC.chars, i); if (b) { const pb = posedCopy(b); r = pack(pb, walk(pb, [u32(b, 4) & 0xFFFFFF], 1, false), 0.05); } }
    else { const b = file(kind === 'dof' ? ARC.models : ARC.items, i); if (b) r = pack(b, walk(b, [u32(b, 0) & 0xFFFFFF], 1, true), 1); }
    if (r && !r.tris) r = null;
  } catch (e) { r = null; }
  cache.set(k, r); return r;
}
function modelBBox(key) { const m = model(key); return m ? m.bbox : null; }


// ---------- script code (SOOL bytecode) ----------
// Instruction lengths come from the game's interpreter (func_80061314) and decode all 2,693 scripts in the game cleanly.
const OPLEN = new Uint8Array(0x5F).fill(1);
[3, 4, 5, 6, 7, 9].forEach(k => OPLEN[k] = 3); [8, 10, 14].forEach(k => OPLEN[k] = 5);
const BINOP = { 0x15: '==', 0x16: '!=', 0x17: 'and', 0x18: 'or', 0x19: '-', 0x1A: '+', 0x1B: '/', 0x1C: '*', 0x1D: '%',
  0x1E: '>', 0x1F: '<', 0x20: '>=', 0x21: '<=', 0x23: '&', 0x24: '|', 0x25: '<<', 0x26: '>>' };
const NATIVE = { 3: 'get_x', 4: 'get_y', 5: 'get_z', 0x65: 'create', 0x66: 'set_body', 0x67: 'place_at', 0x6A: 'set_animation',
  0x6B: 'set_held_item', 0x72: 'show_line', 0x85: 'show_line_for', 0xA2: 'show_message', 0x88: 'set_x', 0x89: 'set_y', 0x8A: 'set_z', 0xCB: 'stack_on' };
const TEXTNAT = new Set([0x72, 0x85, 0xA2]);
const OPNAME = { 0: 'end', 1: 'halt', 2: 'return', 0x32: 'yield', 0x37: 'wait' };
function recFields(rec) {
  const h = rec.length >= 2 ? u16(rec, 0) : 0; if (h < 16 || h > rec.length) return null;
  const f = []; for (let i = 2; i + 2 <= h; i += 2) f.push(u16(rec, i));
  return { h, start: f[0], end: Math.min(f[5], rec.length), entries: f.slice(7, 7 + f[6]) };
}
function sweepRec(rec) {
  const H = recFields(rec); if (!H) return null;
  const out = []; let a = H.start;
  while (a < H.end) { const op = rec[a]; if (op >= 0x5F) return null; out.push({ a, op, n: OPLEN[op] }); a += OPLEN[op]; }
  return out;
}
const opnd = (rec, a, n) => n === 3 ? (((rec[a + 1] | rec[a + 2] << 8) << 16) >> 16) : ((rec[a + 1] | rec[a + 2] << 8 | rec[a + 3] << 16 | rec[a + 4] << 24) | 0);
/** Native calls with their arguments: { a, id, args: [{ imm, v, off, n } | { imm: false, varAddr? }] } */
function recCalls(rec) {
  const ins = sweepRec(rec); if (!ins) return [];
  const out = []; let st = [];
  const X = { imm: false };
  for (const I of ins) {
    const op = I.op;
    if (op === 5 || op === 6 || op === 9 || op === 8 || op === 10) st.push({ imm: true, v: opnd(rec, I.a, I.n), off: I.a + 1, n: I.n - 1 });
    else if (op === 7) st.push({ imm: false, varAddr: rec[I.a + 1] | rec[I.a + 2] << 8 });
    else if ((op >= 0x3C && op <= 0x4A) || (op >= 0x50 && op <= 0x5E)) {
      const n = op - (op < 0x50 ? 0x3C : 0x50), id = st.pop() || X, args = [];
      for (let i = 0; i < n; i++) args.unshift(st.pop() || X);
      if (id.imm) out.push({ a: I.a, id: id.v, args });
      if (op >= 0x50) st.push(X);
    } else if (op === 0x28) { const addr = st.pop() || X, val = st.pop() || X; out.push({ a: I.a, store: true, addr, val }); st.push(X); }
    else if (op === 0x14 || op === 0x22) { st.pop(); st.push(X); }
    else if (BINOP[op] || (op >= 0x29 && op <= 0x2F)) { st.pop(); st.pop(); st.push(X); }
    else if (op === 0x3B || op === 0x37 || op === 3) st.pop();
    else if ([0, 1, 2, 4, 0x32, 0x39, 0x3A].includes(op)) st = [];
  }
  return out;
}
/**
 * Follows a script from its start the way the game would, working out branches whose tests only use constants
 * and the script's own variables (many guard scripts share code and pick their body by their own number).
 * Returns the first call of each native on that path: { id: { args, a } }. Stops at the first test it can't work out.
 */
function effective(rec) {
  const ins = sweepRec(rec), H = recFields(rec); if (!ins) return {};
  const at = new Map(ins.map((I, i) => [I.a, i])), vars = new Map(), found = {}, U = { u: true };
  // the main entry, then each event entry in order (the main one usually just creates the object and ends;
  // the next entry sets it up), sharing variables
  const starts = [H.start, ...H.entries.filter(e => e !== H.start)];
  let i, st = [], steps = 0;
  for (const s0 of starts) { i = at.get(s0); st = [];
  const known = x => x && x.v !== undefined;
  const calc = (op, a, b) => { switch (op) {
    case 0x15: return +(a === b); case 0x16: return +(a !== b); case 0x17: return +(!!a && !!b); case 0x18: return +(!!a || !!b);
    case 0x19: return a - b; case 0x1A: return a + b; case 0x1C: return a * b; case 0x1E: return +(a > b); case 0x1F: return +(a < b);
    case 0x20: return +(a >= b); case 0x21: return +(a <= b); case 0x23: return a & b; case 0x24: return a | b; default: return undefined; } };
  while (i !== undefined && i < ins.length && steps++ < 6000) {
    const I = ins[i], op = I.op;
    if (op === 5 || op === 6 || op === 9 || op === 8 || op === 10) st.push({ v: opnd(rec, I.a, I.n), off: I.a + 1, n: I.n - 1 });
    else if (op === 7) { const ad = rec[I.a + 1] | rec[I.a + 2] << 8; st.push(vars.has(ad) ? { v: vars.get(ad) } : U); }
    else if (op === 0x28) { const ad = st.pop() || U, val = st.pop() || U; if (known(ad)) { if (known(val)) vars.set(ad.v, val.v); else vars.delete(ad.v); } st.push(val); }
    else if (BINOP[op]) { const b = st.pop() || U, a = st.pop() || U, r = known(a) && known(b) ? calc(op, a.v, b.v) : undefined; st.push(r === undefined ? U : { v: r }); }
    else if (op === 0x14 || op === 0x22) { const a = st.pop() || U; st.push(known(a) ? { v: op === 0x14 ? +!a.v : -a.v } : U); }
    else if (op === 3) { const c2 = st.pop() || U; if (!known(c2)) break; if (c2.v === 0) { i = at.get(rec[I.a + 1] | rec[I.a + 2] << 8); continue; } }
    else if (op === 4) { i = at.get(rec[I.a + 1] | rec[I.a + 2] << 8); continue; }
    else if ((op >= 0x3C && op <= 0x4A) || (op >= 0x50 && op <= 0x5E)) {
      const n = op - (op < 0x50 ? 0x3C : 0x50), id = st.pop() || U, args = [];
      for (let k = 0; k < n; k++) args.unshift(st.pop() || U);
      if (known(id) && !found[id.v]) found[id.v] = { args, a: I.a };
      if (op >= 0x50) st.push(U);
    }
    else if (op === 0x3B || op === 0x37) st.pop();
    else if ([0, 1, 2, 0x39, 0x3A].includes(op)) break;
    else if (op >= 0x29 && op <= 0x2F) { st.pop(); st.pop(); st.push(U); }
    i++;
  }
  }
  return found;
}
/** Readable listing: lines of tokens. Numbers are { t: 'n', v, off, n } so the editor can change them in place. */
function decompile(rec, lvl) {
  const ins = sweepRec(rec), H = recFields(rec);
  if (!ins) return null;
  const labels = new Set(H.entries);
  for (const I of ins) if (I.op === 3 || I.op === 4) labels.add(rec[I.a + 1] | rec[I.a + 2] << 8);
  const dlg = lvl ? dialogue(lvl) : null, lineAt = o => dlg && dlg.byOff.get(o);
  const lines = []; let st = [], lineStart = null;
  const S = s => ({ t: 's', s }), V = a => ({ t: 'v', s: 'v' + a });
  const emit = (a, toks, extra) => lines.push(Object.assign({ a, toks }, extra || {}));
  const flush = a => { for (const e of st) emit(a, e); st = []; };
  const join = (parts, sep) => { const o = []; parts.forEach((p, i) => { if (i) o.push(S(sep)); o.push(...p); }); return o; };
  for (const I of ins) {
    if (labels.has(I.a)) { flush(I.a); emit(I.a, [], { label: true }); }
    const op = I.op;
    if (op === 5 || op === 6 || op === 9 || op === 8 || op === 10) st.push([{ t: 'n', v: opnd(rec, I.a, I.n), off: I.a + 1, n: I.n - 1 }]);
    else if (op === 7) st.push([V(rec[I.a + 1] | rec[I.a + 2] << 8)]);
    else if ((op >= 0x3C && op <= 0x4A) || (op >= 0x50 && op <= 0x5E)) {
      const n = op - (op < 0x50 ? 0x3C : 0x50), id = st.pop() || [S('?')], args = [];
      for (let i = 0; i < n; i++) args.unshift(st.pop() || [S('?')]);
      const idn = id.length === 1 && id[0].t === 'n' ? id[0] : null;
      const name = idn && NATIVE[idn.v] ? NATIVE[idn.v] : null;
      const call = [name ? S(name) : S('native '), ...(name ? [] : id), S('('), ...join(args, ', '), S(')')];
      if (name) call.push({ t: 'id', tok: idn });
      if (idn && TEXTNAT.has(idn.v) && args.length) { const last = args[args.length - 1]; if (last.length === 1 && last[0].t === 'n') { const L = lineAt(last[0].v); if (L) call.push({ t: 'c', s: '"' + L.text + '"' }); } }
      if (op >= 0x50) st.push(call); else emit(I.a, call);
    } else if (op === 0x28) { const addr = st.pop() || [S('?')], val = st.pop() || [S('?')];
      const target = addr.length === 1 && addr[0].t === 'n' ? [V(addr[0].v)] : [S('['), ...addr, S(']')];
      st.push([...target, S(' = '), ...val]);
    } else if (op === 0x14 || op === 0x22) { const a = st.pop() || [S('?')]; st.push([S(op === 0x14 ? 'not ' : '-'), ...a]); }
    else if (BINOP[op]) { const b = st.pop() || [S('?')], a = st.pop() || [S('?')]; st.push([S('('), ...a, S(' ' + BINOP[op] + ' '), ...b, S(')')]); }
    else if (op >= 0x29 && op <= 0x2F) { const b = st.pop() || [S('?')], a = st.pop() || [S('?')]; st.push([S('op' + op.toString(16) + '('), ...a, S(', '), ...b, S(')')]); }
    else if (op === 0x3B) { const e = st.pop(); if (e) emit(I.a, e); }
    else if (op === 3) { const e = st.pop() || [S('?')]; flush(I.a); emit(I.a, [S('if not '), ...e, S(' goto '), { t: 'L', to: rec[I.a + 1] | rec[I.a + 2] << 8 }]); }
    else if (op === 4) { flush(I.a); emit(I.a, [S('goto '), { t: 'L', to: rec[I.a + 1] | rec[I.a + 2] << 8 }]); }
    else if (op === 0x37) { const e = st.pop() || [S('?')]; flush(I.a); emit(I.a, [S('wait('), ...e, S(')')]); }
    else { flush(I.a); emit(I.a, [S(OPNAME[op] || 'op ' + op.toString(16).padStart(2, '0'))]); }
  }
  flush(H.end);
  return { lines, start: H.start, end: H.end };
}
function recordOf(lvl, k) { const a = parseInt(lvl.pack, 16), f1 = file(a, 1), { offs } = recInfo(f1); return f1.subarray(offs[k], offs[k + 1]); }

// ---------- dialogue and objectives ----------
/** Dialogue (pack file 7): NUL-terminated lines, ended by 0xFF. Scripts point at a line by its byte offset. */
function dialogue(lvl) {
  const k = 'dlg' + lvl.pack; if (cache.has(k)) return cache.get(k);
  const a = parseInt(lvl.pack, 16), f7 = file(a, 7) || new Uint8Array(), f1 = file(a, 1);
  const lines = [], byOff = new Map();
  let o = 0;
  while (o < f7.length && f7[o] !== 0xFF) {
    let e = o; while (e < f7.length && f7[e] !== 0) e++;
    if (e > o) { const L = { off: o, len: e - o, text: latin1(f7.subarray(o, e)), refs: [] }; lines.push(L); byOff.set(o, L); }
    o = e + 1;
  }
  // where each line is used: constant arguments of the text natives, or constants stored in the variable passed to them
  let loose = 0;
  const { c, offs } = recInfo(f1);
  for (let r = 0; r < c; r++) {
    const rec = f1.subarray(offs[r], offs[r + 1]), calls = recCalls(rec);
    const stores = new Map();
    for (const x of calls) if (x.store && x.addr.imm) { const l = stores.get(x.addr.v) || []; l.push(x.val); stores.set(x.addr.v, l); }
    for (const x of calls) {
      if (x.store || !TEXTNAT.has(x.id) || !x.args.length) continue;
      const arg = x.args[x.args.length - 1];
      const srcs = arg.imm ? [arg] : (arg.varAddr != null ? (stores.get(arg.varAddr) || []) : []);
      if (!srcs.length || srcs.some(s => !s.imm)) { loose++; continue; }
      for (const s of srcs) { const L = byOff.get(s.v); if (L) L.refs.push({ k: r, off: s.off, n: s.n }); else loose++; }
    }
  }
  const out = { lines, byOff, loose, size: f7.length };
  cache.set(k, out); return out;
}
/** Objectives (pack file 8): [flag byte][text][NUL] ... 0xFF. The flag says which difficulties show it. */
function objectives(lvl) {
  const f8 = file(parseInt(lvl.pack, 16), 8) || new Uint8Array(), out = [];
  let i = 0;
  while (i < f8.length && f8[i] !== 0xFF) { let e = i + 1; while (e < f8.length && f8[e] !== 0) e++; out.push({ flag: f8[i], text: latin1(f8.subarray(i + 1, e)) }); i = e + 1; }
  return out;
}
const cleanText = t => String(t).replace(/[\r\n]+/g, '$').replace(/[^\x20-\x7E]/g, '?').slice(0, 255);

// ---------- guard and object settings ----------
/** Settings a script exposes: its first body, held item and animation, and (objects/items) what it creates. */
function settings(lvl, k) {
  const f = effective(recordOf(lvl, k)), out = [];
  const add = (key, id, cond) => { const x = f[id]; if (!x || !x.args[0] || x.args[0].off === undefined || (cond && !cond(x))) return;
    out.push({ key, v: x.args[0].v, off: x.args[0].off, n: x.args[0].n }); };
  add('body', 0x66); add('item', 0x6B);   // animations change all through a script, so they're left to the code view
  const cr = f[0x65];
  if (cr && cr.args[1] && (cr.args[1].v === 1 || cr.args[1].v === 2)) add(cr.args[1].v === 1 ? 'object' : 'pickup', 0x65);
  return out;
}
/** Every body, held item and animation number the game itself uses, with where it was first seen. */
function catalog() {
  if (cache.has('catalog')) return cache.get('catalog');
  const cat = { body: new Map(), item: new Map(), anim: new Map() };
  for (const lvl of levels()) {
    const a = parseInt(lvl.pack, 16), f1 = file(a, 1), { c, offs } = recInfo(f1);
    for (let r = 0; r < c; r++) for (const x of recCalls(f1.subarray(offs[r], offs[r + 1]))) {
      if (x.store || !x.args[0] || !x.args[0].imm) continue;
      const key = x.id === 0x66 ? 'body' : x.id === 0x6B ? 'item' : x.id === 0x6A ? 'anim' : null;
      if (!key) continue;
      const m = cat[key], v = x.args[0].v;
      if (!m.has(v)) { const sc = lvl.scripts.find(s => s.n === r); m.set(v, { v, count: 0, pack: lvl.pack, who: sc ? sc.label : 'script ' + r }); }
      m.get(v).count++;
    }
  }
  for (const key in cat) cat[key] = [...cat[key].values()].sort((x, y) => x.v - y.v);
  cache.set('catalog', cat); return cat;
}
/** Model key for an object or pickup of a given kind, as created by this level's scripts. */
function kindModel(lvl, cls, kind) {
  if (cls === 2) return kind >= 0 && kind < 59 ? 'itm_' + String(kind).padStart(3, '0') : null;
  const nm = mapNames(lvl.map)[kind]; if (!nm) return null;
  const idx = modelNames()[nm.name]; return idx === undefined ? null : 'dof_' + String(idx).padStart(3, '0');
}
const objectKinds = lvl => mapNames(lvl.map).map((n, i) => ({ v: i, name: n.name.replace(/\.dof$/i, '') }));

// ---------- edits file (MI64PATCH 2) ----------
const put16 = (b, o, v) => { b[o] = (v >> 8) & 255; b[o + 1] = v & 255; };
const put32 = (b, o, v) => { b[o] = (v >>> 24) & 255; b[o + 1] = (v >> 16) & 255; b[o + 2] = (v >> 8) & 255; b[o + 3] = v & 255; };
const clamp16 = v => Math.max(-32768, Math.min(32767, Math.round(+v || 0)));
const hex = (b, o, n) => { let s = ''; for (let i = o; i < o + n; i++) s += (b[i] < 16 ? '0' : '') + b[i].toString(16); return s; };
// A file that changes size is written as "grow <size> <crc> <new size>" and listed before any "file" block,
// so older versions of the game (which don't know "grow") skip it and its lines entirely.
const wholeFile = (out, orig, nb) => {
  out.push(nb.length !== orig.length ? 'grow ' + orig.length + ' ' + crc32(orig) + ' ' + nb.length : 'file ' + orig.length + ' ' + crc32(orig));
  for (let o = 0; o < nb.length; o += 1024) out.push('set ' + o.toString(16) + ' ' + hex(nb, o, Math.min(1024, nb.length - o)));
};
function recInfo(f1) {
  const c = u16(f1, 8), offs = [];
  for (let i = 0; i < c; i++) offs.push(u32(f1, 12 + 4 * i));
  offs.push(f1.length);
  return { c, offs };
}
/** Offsets (inside a script record) where the script can start running: its entry points. */
function entries(rec) {
  const h = u16(rec, 0), n = h >= 16 ? u16(rec, 14) : 0, out = [];
  if (h >= 4) out.push(u16(rec, 2));
  for (let i = 0; i < n && 16 + 2 * i + 2 <= h; i++) out.push(u16(rec, 16 + 2 * i));
  return [...new Set(out)].filter(o => o >= h && o < rec.length);
}
/** A script copied for a new object: its own number and its spawn placement are changed. */
function cloneScript(rec, from, idx, spawn, place) {
  const r = rec.slice(), h = u16(r, 0), code = latin1(r.subarray(h));
  const at = o => h + o;
  const self = /[\x05\x09]([\s\S]{2})\x09[\s\S]{2}\x28\x3b/g;
  for (const m of code.matchAll(self)) { if (sv(m[1], 0) === from) { r[at(m.index + 1)] = idx & 255; r[at(m.index + 2)] = (idx >> 8) & 255; break; } }
  // shared guard code compares the script's own number (in its "self" variable) with constants: keep those tests true for the copy
  const selfM = /[\x05\x09]([\s\S]{2})\x09([\s\S]{2})\x28\x3b/.exec(code);
  if (selfM && sv(selfM[1], 0) === from) {
    const selfVar = selfM[2].charCodeAt(0) | selfM[2].charCodeAt(1) << 8, ins = sweepRec(rec) || [], st = [];
    for (const I of ins) {
      if (I.op === 5 || I.op === 6 || I.op === 9) st.push({ v: opnd(rec, I.a, 3), off: I.a + 1 });
      else if (I.op === 7) st.push({ sv: rec[I.a + 1] | rec[I.a + 2] << 8 });
      else if (I.op === 0x15 || I.op === 0x16) {
        const b = st.pop() || {}, a = st.pop() || {};
        for (const [x, y] of [[a, b], [b, a]]) if (x.v === from && y.sv === selfVar) { r[x.off] = idx & 255; r[x.off + 1] = (idx >> 8) & 255; }
        st.push({});
      } else if ((I.op >= 0x3C && I.op <= 0x4A) || (I.op >= 0x50 && I.op <= 0x5E)) { const n = I.op - (I.op < 0x50 ? 0x3C : 0x50); st.splice(Math.max(0, st.length - n - 1)); if (I.op >= 0x50) st.push({}); }
      else if (BINOP[I.op] || (I.op >= 0x29 && I.op <= 0x2F) || I.op === 0x28) { st.pop(); st.pop(); st.push({}); }
      else if (I.op === 0x14 || I.op === 0x22) { st.pop(); st.push({}); }
      else if (I.op === 0x3B || I.op === 0x37 || I.op === 3) st.pop();
      else if ([0, 1, 2, 4, 0x32, 0x39, 0x3A].includes(I.op)) st.length = 0;
    }
  }
  if (spawn != null) {
    const ref = /[\x05\x09]([\s\S]{2})(?=\x07[\s\S]{2}\x05\x67\x00\x3e|\x09[\s\S]{2}\x28\x3b)/g;
    for (const m of code.matchAll(ref)) if (sv(m[1], 0) === spawn) { r[at(m.index + 1)] = place & 255; r[at(m.index + 2)] = (place >> 8) & 255; }
  }
  return r;
}
/** Same-size files become "file" blocks with only the changed bytes; resized files become "grow" blocks. */
function emitFile(grow, out, orig, nb) {
  if (!orig || !nb) return;
  if (nb.length !== orig.length) { wholeFile(grow, orig, nb); return; }
  const sets = [];
  for (let i = 0; i < nb.length;) {
    if (nb[i] === orig[i]) { i++; continue; }
    let last = i;
    for (let j = i; j < nb.length && j - last <= 8; j++) if (nb[j] !== orig[j]) last = j;
    for (let o = i; o <= last; o += 1024) sets.push('set ' + o.toString(16) + ' ' + hex(nb, o, Math.min(1024, last + 1 - o)));
    i = last + 1;
  }
  if (sets.length) { out.push('file ' + orig.length + ' ' + crc32(orig)); out.push(...sets); }
}
const ascii = t => Uint8Array.from(cleanText(t), ch => ch.charCodeAt(0));
/**
 * Edits for one level. st = { moved: [placements with i,x,y,z,rx,ry,rz], deleted: [script numbers],
 * added: [{ from, place, x, y, z, ry }], ops: { script: { operand offset: value } },
 * dlg: { line offset: text }, obj: [texts] or null }.
 * Returns { grow: [...lines], file: [...lines] } (MI64PATCH 2, without the header line).
 */
function levelPatch(lvl, st) {
  const a = parseInt(lvl.pack, 16), grow = [], out = [];
  const f1o = file(a, 1), f3o = file(a, 3), f7o = file(a, 7), f8o = file(a, 8);
  const moved = st.moved || [], deleted = st.deleted || [], added = st.added || [], ops = st.ops || {}, dlg = st.dlg || {}, obj = st.obj || null;
  const n0 = u32(f3o, 0), off = u32(f3o, 4);
  const enc = (b, o, p) => { put16(b, o + 2, clamp16(p.x)); put16(b, o + 4, clamp16(p.y)); put16(b, o + 6, clamp16(p.z));
    put16(b, o + 8, clamp16(p.rx || 0)); put16(b, o + 10, ((Math.round(p.ry || 0) % 360) + 360) % 360); put16(b, o + 12, clamp16(p.rz || 0)); };
  // placements (file 3)
  let nb3;
  if (added.length) {
    // The placement table moves to the end of the file with the new entries after it; nothing else in the file shifts.
    const start = (f3o.length + 7) & ~7, nn = n0 + added.length;
    nb3 = new Uint8Array(start + 14 * nn);
    nb3.set(f3o); nb3.set(f3o.subarray(off, off + 14 * n0), start);
    put32(nb3, 0, nn); put32(nb3, 4, start);
    for (const p of moved) if (p.i < n0) { enc(nb3, off + 14 * p.i, p); enc(nb3, start + 14 * p.i, p); }
    added.forEach((q, j) => {
      const o = start + 14 * (n0 + j), t = q.place != null && q.place < n0 ? off + 14 * q.place : -1;
      if (t >= 0) nb3.set(f3o.subarray(t, t + 14), o);
      enc(nb3, o, { x: q.x, y: q.y, z: q.z, rx: t >= 0 ? s16(f3o, t + 8) : 0, ry: q.ry, rz: t >= 0 ? s16(f3o, t + 12) : 0 });
    });
  } else {
    nb3 = f3o.slice();
    for (const p of moved) if (p.i < n0) enc(nb3, off + 14 * p.i, p);
  }
  // script numbers changed in the editor (settings and code view): same size, written in place
  const f1w = f1o.slice(), { c, offs } = recInfo(f1o);
  const putOp = (base, n, v) => { if (n === 2) { v = clamp16(v); f1w[base] = v & 255; f1w[base + 1] = (v >> 8) & 255; }
    else { v = Math.max(-2147483648, Math.min(2147483647, Math.round(+v || 0))); for (let b = 0; b < 4; b++) f1w[base + b] = (v >> (8 * b)) & 255; } };
  for (const k in ops) { const r = +k; if (!(r >= 0 && r < c)) continue;
    for (const o in ops[k]) { const e = ops[k][o], base = offs[r] + (+o); if (base + e.n <= offs[r + 1]) putOp(base, e.n, e.v); } }
  // dialogue (file 7): text that fits is written in place; longer text is added at the end and the scripts that
  // use that line are pointed at it (the old line stays, so anything the editor can't trace still works)
  let nb7 = f7o;
  if (f7o && Object.keys(dlg).length) {
    const D = dialogue(lvl), end = f7o[f7o.length - 1] === 0xFF ? f7o.length - 1 : f7o.length, extra = [];
    nb7 = f7o.slice(); let at = end;
    for (const o in dlg) {
      const L = D.byOff.get(+o); if (!L) continue;
      const b = ascii(dlg[o]);
      if (b.length <= L.len) { nb7.fill(0, L.off, L.off + L.len); nb7.set(b, L.off); continue; }
      if (!L.refs.length || at + b.length + 1 > 32767) { nb7.fill(0, L.off, L.off + L.len); nb7.set(b.subarray(0, L.len), L.off); continue; }
      extra.push(b, new Uint8Array([0]));
      for (const r of L.refs) putOp(offs[r.k] + r.off, r.n, at);
      at += b.length + 1;
    }
    if (extra.length) { const t = new Uint8Array(at + 1); t.set(nb7.subarray(0, end)); let q = end; for (const e of extra) { t.set(e, q); q += e.length; } t[at] = 0xFF; nb7 = t; }
  }
  // objectives (file 8): rebuilt with the same number of objectives and the same difficulty flags
  let nb8 = f8o;
  if (f8o && obj) {
    const O = objectives(lvl), parts = [];
    O.forEach((x, i) => { parts.push(new Uint8Array([x.flag]), ascii(obj[i] != null ? obj[i] : x.text), new Uint8Array([0])); });
    const len = parts.reduce((s2, p2) => s2 + p2.length, 0) + 1; nb8 = new Uint8Array(len); let q = 0;
    for (const p2 of parts) { nb8.set(p2, q); q += p2.length; } nb8[q] = 0xFF;
  }
  // scripts (file 1): copies and deletes
  let nb1 = f1w;
  if (added.length) {
    const C = c + added.length, shift = 8 * added.length, body0 = 12 + 8 * c;
    const news = added.map((q, j) => cloneScript(f1w.subarray(offs[q.from], offs[q.from + 1]), q.from, c + j, q.place, n0 + j));
    let size = f1w.length + shift; size += size & 1;
    const pos = []; for (const r of news) { pos.push(size); size += r.length + (r.length & 1); }
    nb1 = new Uint8Array(size);
    nb1.set(f1w.subarray(0, 12)); put32(nb1, 4, size); put16(nb1, 8, C);
    for (let k = 0; k < c; k++) put32(nb1, 12 + 4 * k, offs[k] + shift);
    news.forEach((r, j) => put32(nb1, 12 + 4 * (c + j), pos[j]));
    const t2 = 12 + 4 * C, t3 = 12 + 6 * C;
    const cp2 = (dst, src) => { nb1[dst] = f1w[src]; nb1[dst + 1] = f1w[src + 1]; };
    for (let k = 0; k < c; k++) { cp2(t2 + 2 * k, 12 + 4 * c + 2 * k); cp2(t3 + 2 * k, 12 + 6 * c + 2 * k); }
    added.forEach((q, j) => { cp2(t2 + 2 * (c + j), 12 + 4 * c + 2 * q.from); cp2(t3 + 2 * (c + j), 12 + 6 * c + 2 * q.from); });
    nb1.set(f1w.subarray(body0), body0 + shift);
    news.forEach((r, j) => nb1.set(r, pos[j]));
    for (const k of deleted) for (const e of entries(f1w.subarray(offs[k], offs[k + 1]))) nb1[offs[k] + shift + e] = 0x01;
  } else {
    for (const k of deleted) for (const e of entries(f1w.subarray(offs[k], offs[k + 1]))) nb1[offs[k] + e] = 0x01;   // opcode 01 stops a script where it stands
  }
  emitFile(grow, out, f3o, nb3);
  emitFile(grow, out, f1o, nb1);
  if (st.boxes) {
    const f4o = file(a, 4), nb4 = boxFile(lvl, st.boxes); if (f4o && nb4) { if (nb4.length !== f4o.length) growDiff(grow, f4o, nb4); else emitFile(grow, out, f4o, nb4); }
    const f9o = file(a, 9), nb9 = zoneFile(lvl, st.boxes); if (f9o && nb9) { if (nb9.length !== f9o.length) growDiff(grow, f9o, nb9); else emitFile(grow, out, f9o, nb9); }
  }
  emitFile(grow, out, f7o, nb7);
  emitFile(grow, out, f8o, nb8);
  return { grow, file: out };
}
/** Can a copy of this script be added? (guards, characters, objects and items that stand at a placement) */
function canCopy(lvl, k) {
  const sc = lvl.scripts.find(s => s.n === k);
  if (!sc || ![0, 1, 2].includes(sc.cls) || (sc.cls === 0 && sc.kind === 0)) return false;
  const a = parseInt(lvl.pack, 16), f1 = file(a, 1), { offs } = recInfo(f1);
  const d = describe(f1.subarray(offs[k], offs[k + 1]));
  return d.spawn != null && d.spawn >= 0 && d.spawn < lvl.placements.length;
}
function spawnOf(lvl, k) {
  const a = parseInt(lvl.pack, 16), f1 = file(a, 1), { offs } = recInfo(f1);
  return describe(f1.subarray(offs[k], offs[k + 1])).spawn;
}

// ---------- sound banks ----------
// Sounds are in the archive at 0x94440: file 1 is the effects bank (SOUND.WBK) with its samples in raw file 0,
// file 3 the music instrument bank (M5C1.WBK) with its samples in raw file 2. Bank layout ("N64 PtrTablesV2"):
// 0x20 count, 0x24 -> one tuning byte per sound (semitones + 48), 0x28 -> one word per sound (first byte: cents),
// 0x2C -> offsets of wave entries. Wave (24 bytes): sample offset in the raw file, byte length, type (0 = ADPCM),
// flags (the game sets 1 once it has fixed the entry up), loop offset, codebook offset, 0.
// Codebook: order, predictor count, order*count*8 s16. Loop: start, end, count, 16 s16 decoder state.
// The game plays a sound at 22047 Hz * 2^((note + tune + cents/100) / 12); effects use note 48.
// Effects are short scripts in the game code's data (170 pointers at 0x8008BC94): 81 sound, 84 envelope (7 bytes),
// 9C pan, A6 volume, then note + duration, 80 end. Durations count ticks: about 96 per second.
const SND = { arc: 0x94440, out: 22047, end: 0xC00000, fxTable: 0x8008BC94, fxCount: 170, tps: 96 };
const SBANK = [{ id: 'fx', k: 1, raw: 0, name: 'Sounds' }, { id: 'mus', k: 3, raw: 2, name: 'Music instruments' }];
const vram2rom = a => a - 0x80000400 + 0x1000;
function soundBank(id) {
  const key = 'sb' + id; if (cache.has(key)) return cache.get(key);
  const B = SBANK.find(b => b.id === id); if (!B) throw new Error('No sound bank ' + id);
  const ctl = file(SND.arc, B.k), A = archive(SND.arc);
  const tbl = SND.arc + A.ents[B.raw].o, tblLen = A.ents[B.raw].us;
  const n = u32(ctl, 0x20), oa = u32(ctl, 0x24), ob = u32(ctl, 0x28), oc = u32(ctl, 0x2C), sounds = [];
  for (let i = 0; i < n; i++) {
    const w = u32(ctl, oc + 4 * i), lp = u32(ctl, w + 12), bk = u32(ctl, w + 16), len = u32(ctl, w + 4);
    const order = u32(ctl, bk), npred = u32(ctl, bk + 4), book = new Int16Array(order * npred * 8);
    for (let j = 0; j < book.length; j++) book[j] = s16(ctl, bk + 8 + 2 * j);
    const sd = { i, bank: id, w, base: u32(ctl, w), len, order, npred, book, samples: Math.floor(len / 9) * 16,
      tune: ((ctl[oa + i] - 48) << 24) >> 24, cents: (ctl[ob + 4 * i] << 24) >> 24, loop: null };
    if (lp) { const st = new Int16Array(16); for (let j = 0; j < 16; j++) st[j] = s16(ctl, lp + 12 + 2 * j); sd.loop = { start: u32(ctl, lp), end: u32(ctl, lp + 4), count: u32(ctl, lp + 8), state: st }; }
    sounds.push(sd);
  }
  const r = { id, name: B.name, ctl, tbl, tblLen, n, oa, ob, oc, sounds }; cache.set(key, r); return r;
}
const soundRate = (tune, cents, note) => SND.out * Math.pow(2, ((note == null ? 48 : note) + tune + (cents || 0) / 100) / 12);
/** Tuning that plays a sample recorded at `rate` Hz at its own speed for note 48. */
function tuneFor(rate) {
  const t = 12 * Math.log2(rate / SND.out) - 48; let semis = Math.round(t), cents = Math.round((t - semis) * 100);
  if (cents > 50) { semis++; cents -= 100; } if (cents < -50) { semis--; cents += 100; }
  return { tune: Math.max(-128, Math.min(127, semis)), cents };
}
function soundBytes(sd) { const B = soundBank(sd.bank); return rom.subarray(B.tbl + sd.base, B.tbl + sd.base + sd.len); }
/** VADPCM to 16-bit samples, the same arithmetic as the game's decoder. */
function adpcmDecode(data, order, npred, book) {
  const frames = Math.floor(data.length / 9), out = new Int16Array(frames * 16), h = new Int32Array(8), ins = new Int32Array(8), o = new Int32Array(8);
  let p = 0;
  for (let f = 0; f < frames; f++) {
    const hdr = data[f * 9], sc = 1 << (hdr >> 4); let pi = hdr & 15; if (pi >= npred) pi = 0;
    const b0 = pi * order * 8, last = b0 + (order - 1) * 8;
    for (let half = 0; half < 2; half++) {
      for (let j = 0; j < 8; j++) { const by = data[f * 9 + 1 + half * 4 + (j >> 1)]; let v = (j & 1) ? by & 15 : by >> 4; if (v >= 8) v -= 16; ins[j] = v * sc; }
      for (let j = 0; j < 8; j++) {
        let acc = ins[j] * 2048;
        for (let q = 0; q < order; q++) acc += book[b0 + q * 8 + j] * h[8 - order + q];
        for (let k = 0; k < j; k++) acc += book[last + (j - k - 1)] * ins[k];
        const v = Math.floor(acc / 2048); o[j] = v < -32768 ? -32768 : v > 32767 ? 32767 : v;
      }
      for (let j = 0; j < 8; j++) { h[j] = o[j]; out[p++] = o[j]; }
    }
  }
  return out;
}
function decodeSound(sd) { return adpcmDecode(soundBytes(sd), sd.order, sd.npred, sd.book); }
// --- encoder: 4 order-2 predictors fitted by least squares, then each frame takes its best predictor and scale.
function solve2(S) {
  const lam = 1e-4 * (S[0] + S[2]) + 1, a = S[0] + lam, b = S[1], c = S[2] + lam, det = a * c - b * b;
  if (!(det > 0)) return [0, 0];
  let c1 = (S[3] * c - S[4] * b) / det, c2 = (S[4] * a - S[3] * b) / det;
  // keep the predictor stable (both poles inside the unit circle, with a little margin)
  if (c2 > 0.98) c2 = 0.98; if (c2 < -0.98) c2 = -0.98;
  const lim = 0.995 * (1 - c2); if (c1 > lim) c1 = lim; if (c1 < -lim) c1 = -lim;
  return [c1, c2];
}
function frameErr(F, c) { return F[5] - 2 * (c[0] * F[3] + c[1] * F[4]) + c[0] * c[0] * F[0] + 2 * c[0] * c[1] * F[1] + c[1] * c[1] * F[2]; }
function designBook(pcm, npred) {
  const nf = Math.ceil(pcm.length / 16), F = [], x = i => (i >= 0 && i < pcm.length ? pcm[i] : 0);
  for (let f = 0; f < nf; f++) {
    const S = new Float64Array(6);
    for (let n = f * 16; n < f * 16 + 16; n++) { const y = x(n), a = x(n - 1), b = x(n - 2); S[0] += a * a; S[1] += a * b; S[2] += b * b; S[3] += y * a; S[4] += y * b; S[5] += y * y; }
    if (S[5] > 0) F.push(S);
  }
  const sum = list => { const S = new Float64Array(6); for (const f of list) for (let k = 0; k < 6; k++) S[k] += f[k]; return S; };
  let preds = [solve2(sum(F))];
  if (!F.length) preds = [[0, 0]];
  while (preds.length < npred) {
    const nx = []; for (const c of preds) { nx.push(c); nx.push([c[0] * 0.9 + 0.05, c[1] * 0.9 - 0.05]); }
    preds = nx.slice(0, npred);
    for (let it = 0; it < 12 && F.length; it++) {
      const groups = preds.map(() => []);
      for (const f of F) { let bi = 0, be = Infinity; preds.forEach((c, k) => { const e = frameErr(f, c); if (e < be) { be = e; bi = k; } }); groups[bi].push(f); }
      preds = groups.map((g, k) => {
        if (g.length) return solve2(sum(g));
        // empty group: restart it from the frame the current predictors handle worst
        let wf = F[0], we = -1; for (const f of F) { const e = Math.min(...preds.map(c => frameErr(f, c))); if (e > we) { we = e; wf = f; } }
        return solve2(wf);
      });
    }
  }
  while (preds.length < npred) preds.push([0, 0]);
  const book = new Int16Array(npred * 16);
  preds.forEach(([c1, c2], p) => {
    for (const [o, y2, y1] of [[0, 1, 0], [1, 0, 1]]) {
      let a = y2, b = y1;
      for (let i = 0; i < 8; i++) { const y = c1 * b + c2 * a; book[p * 16 + o * 8 + i] = clamp16(y * 2048); a = b; b = y; }
    }
  });
  return book;
}
function adpcmEncode(pcm, npred) {
  npred = npred || 4;
  const book = designBook(pcm, npred), frames = Math.max(1, Math.ceil(pcm.length / 16));
  const data = new Uint8Array(frames * 9), h = new Int32Array(8);
  const xs = new Int32Array(16), nibs = new Int32Array(16), bestN = new Int32Array(16), outs = new Int32Array(16), bestO = new Int32Array(16), ins = new Int32Array(8);
  const sim = (p, s, keep) => {
    const b0 = p * 16, sc = 1 << s; let err = 0; let h6 = h[6], h7 = h[7];
    for (let half = 0; half < 2; half++) {
      for (let j = 0; j < 8; j++) {
        let acc = book[b0 + j] * h6 + book[b0 + 8 + j] * h7;
        for (let k = 0; k < j; k++) acc += book[b0 + 8 + (j - k - 1)] * ins[k];
        let nb = Math.round((xs[half * 8 + j] * 2048 - acc) / 2048 / sc); nb = nb < -8 ? -8 : nb > 7 ? 7 : nb;
        ins[j] = nb * sc;
        let v = Math.floor((acc + ins[j] * 2048) / 2048); v = v < -32768 ? -32768 : v > 32767 ? 32767 : v;
        nibs[half * 8 + j] = nb; outs[half * 8 + j] = v; const d = v - xs[half * 8 + j]; err += d * d;
      }
      h6 = outs[half * 8 + 6]; h7 = outs[half * 8 + 7];
    }
    return err;
  };
  for (let f = 0; f < frames; f++) {
    for (let j = 0; j < 16; j++) { const n = f * 16 + j; xs[j] = n < pcm.length ? pcm[n] : 0; }
    let best = Infinity, bp = 0, bs = 0;
    for (let p = 0; p < npred; p++) {
      // one-step prediction error with perfect history picks the scales worth trying
      let mx = 0, a = h[6], b = h[7];
      for (let j = 0; j < 16; j++) { const e = Math.abs(xs[j] - (book[p * 16 + 8] * b + book[p * 16] * a) / 2048); if (e > mx) mx = e; a = b; b = xs[j]; }
      let s0 = 0; while (s0 < 12 && mx > 7 * (1 << s0)) s0++;
      for (let s = Math.max(0, s0 - 2); s <= Math.min(12, s0 + 1); s++) {
        const e = sim(p, s);
        if (e < best) { best = e; bp = p; bs = s; bestN.set(nibs); bestO.set(outs); }
      }
    }
    data[f * 9] = (bs << 4) | bp;
    for (let j = 0; j < 8; j++) data[f * 9 + 1 + j] = ((bestN[2 * j] & 15) << 4) | (bestN[2 * j + 1] & 15);
    for (let j = 0; j < 8; j++) h[j] = bestO[8 + j];
  }
  return { data, book, order: 2, npred, samples: frames * 16 };
}
/** Decoder state the game needs for a loop that starts at sample `start`. */
function loopState(pcm, start) { const a = Math.floor(start / 16) * 16, st = new Int16Array(16); for (let j = 0; j < 16; j++) st[j] = a + j < pcm.length ? pcm[a + j] : 0; return st; }
// --- effects
function effects() {
  if (cache.has('fx')) return cache.get('fx');
  const tab = vram2rom(SND.fxTable), ptrs = [];
  for (let i = 0; i < SND.fxCount; i++) ptrs.push(u32(rom, tab + 4 * i));
  const sorted = [...new Set(ptrs)].sort((a, b) => a - b), out = [];
  ptrs.forEach((addr, i) => {
    const nxt = sorted.find(a => a > addr) || SND.fxTable, slot = nxt - addr, o = vram2rom(addr), b = rom.subarray(o, o + slot);
    const e = { i, addr, rom: o, slot, simple: false, sounds: [] };
    let j = 0; const num = () => { let v = b[j++]; if (v & 0x80) v = ((v & 0x7F) << 8) | b[j++]; return v; };
    if (b[0] === 0x81) {
      j = 1; const sound = num();
      if (b[j] === 0x84 && b[j + 8] === 0x9C && b[j + 10] === 0xA6 && b[j + 12] < 0x80) {
        const env = Array.from(b.subarray(j + 1, j + 8)); const pan = b[j + 9], vol = b[j + 11]; j += 12;
        const note = b[j++], dur = num();
        if (b[j] === 0x80 && j < slot) Object.assign(e, { simple: true, sound, env, pan, vol, note, dur, sounds: [sound] });
      }
    }
    if (!e.simple) {   // walk the commands just far enough to list the sounds used
      const LEN = { 0x84: 7, 0x9C: 1, 0xA6: 1, 0xA8: 1, 0xA9: 1 }; j = 0;
      while (j < slot) {
        const c = b[j++];
        if (c < 0x80) { num(); continue; }
        if (c === 0x80) break;
        if (c === 0x81) { const v = num(); if (v < 1024) e.sounds.push(v); continue; }
        if (c === 0xA7) { num(); continue; }
        if (LEN[c] == null) break; j += LEN[c];
      }
      e.sounds = [...new Set(e.sounds)];
    }
    out.push(e);
  });
  cache.set('fx', out); return out;
}
function effectBytes(e, ch) {
  const v = Object.assign({}, e, ch), n = x => (x < 128 ? [x] : [0x80 | (x >> 8), x & 255]);
  const b = [0x81, ...n(v.sound), 0x84, ...v.env, 0x9C, v.pan & 255, 0xA6, v.vol & 127, v.note & 127, ...n(Math.min(0x7FFF, v.dur)), 0x80];
  if (b.length > e.slot) throw new Error('Effect ' + e.i + " doesn't have room for that change.");
  const r = new Uint8Array(e.slot); r.set(b); return r;
}
/**
 * Edits for sounds. ed = { banks: { fx|mus: { index: { tune, cents, loop (null = none, {start,end}),
 *   rep: { data (VADPCM bytes), book, npred, samples } } } }, effects: { index: { sound, note, vol, pan, dur } } }.
 * Returns { sound: [...], rom: [...] } lines for MI64PATCH 3. New samples go after the end of the ROM image.
 */
function soundPatch(ed) {
  const sound = [], romL = []; let at = SND.end;
  const romOut = (off, b) => { for (let o = 0; o < b.length; o += 1024) romL.push('rom ' + (off + o).toString(16) + ' ' + hex(b, o, Math.min(1024, b.length - o))); };
  for (const SB of SBANK) {
    const E = (ed.banks || {})[SB.id]; if (!E || !Object.keys(E).length) continue;
    const B = soundBank(SB.id), parts = []; let size = (B.ctl.length + 15) & ~15;
    const nb = new Uint8Array(B.ctl.length); nb.set(B.ctl);
    const waves = [];
    for (const k of Object.keys(E).map(Number).sort((a, b) => a - b)) {
      const e = E[k], sd = B.sounds[k]; if (!sd) continue;
      // a new sample plays at its own rate unless the pitch was changed
      const tt = e.tune != null ? e.tune : e.rep ? tuneFor(e.rep.rate).tune : null, cc = e.cents != null ? e.cents : e.rep ? tuneFor(e.rep.rate).cents : null;
      if (tt != null) nb[B.oa + k] = (tt + 48) & 255;
      if (cc != null) nb[B.ob + 4 * k] = cc & 255;
      if (!e.rep && e.loop === undefined) continue;
      let data, book, npred, base, pcm;
      if (e.rep) {
        data = e.rep.data; book = e.rep.book; npred = e.rep.npred;
        base = at - B.tbl; const pad = new Uint8Array((data.length + 15) & ~15); pad.set(data); romOut(at, pad); at += pad.length;
        pcm = adpcmDecode(data, 2, npred, book);
      } else { data = soundBytes(sd); book = sd.book; npred = sd.npred; base = sd.base; }
      let loop = e.loop === undefined ? sd.loop : e.loop;
      if (loop && !loop.state) { if (!pcm) pcm = adpcmDecode(data, 2, npred, book); loop = { start: loop.start, end: loop.end, count: 0xFFFFFFFF, state: loopState(pcm, loop.start) }; }
      const w = size, bk = w + 0x20, lp = bk + 8 + book.length * 2, end = loop ? lp + 48 : lp;
      const blk = new Uint8Array(end - w);
      put32(blk, 0, base); put32(blk, 4, data.length); put32(blk, 12, loop ? lp : 0); put32(blk, 16, bk);
      put32(blk, bk - w, 2); put32(blk, bk - w + 4, npred); for (let j = 0; j < book.length; j++) put16(blk, bk - w + 8 + 2 * j, book[j]);
      if (loop) { put32(blk, lp - w, loop.start); put32(blk, lp - w + 4, loop.end); put32(blk, lp - w + 8, loop.count >>> 0); for (let j = 0; j < 16; j++) put16(blk, lp - w + 12 + 2 * j, loop.state[j]); }
      parts.push([w, blk]); waves.push([k, w]); size = (end + 15) & ~15;
    }
    const full = new Uint8Array(size); full.set(nb);
    for (const [w, blk] of parts) full.set(blk, w);
    for (const [k, w] of waves) put32(full, B.oc + 4 * k, w);
    const out = full.length === B.ctl.length && !parts.length ? nb : full;
    if (out.every((v, i) => v === B.ctl[i]) && out.length === B.ctl.length) continue;
    sound.push('sound ' + B.ctl.length + ' ' + crc32(B.ctl) + ' ' + out.length);
    for (let o = 0; o < out.length; o += 1024) sound.push('set ' + o.toString(16) + ' ' + hex(out, o, Math.min(1024, out.length - o)));
  }
  const FX = effects();
  for (const k of Object.keys(ed.effects || {})) {
    const e = FX[+k]; if (!e || !e.simple) continue;
    const b = effectBytes(e, ed.effects[k]), o = rom.subarray(e.rom, e.rom + e.slot);
    if (b.some((v, i) => v !== o[i])) romOut(e.rom, b);
  }
  return { sound, rom: romL };
}

// ---------- scenery: map pieces, the map's named objects, walkable-area boxes ----------
// A map is drawn from a two-level tree of 12-byte nodes {a, b, type, split}: types 0-2 split on x/y/z with children
// a and b, type 3 is a leaf. The top tree (root at the map info, word 0 of the file) ends in cells: a 20-byte record
// {bounding box (6 x s16), sub-tree root, cell number}. Each cell's sub-tree ends in pieces whose leaf points at a
// display list. Pieces never share vertices with other pieces. The game culls cells by their box, so a cell's box
// is redrawn around its pieces after an edit.
function treeLeaves(b, root) {
  const leaves = [], st = [root], seen = new Set();
  while (st.length) {
    const n = st.pop(); if (seen.has(n) || n + 12 > b.length) continue; seen.add(n);
    if (s16(b, n + 8) === 3) { leaves.push(n); continue; }
    for (const c of [u32(b, n), u32(b, n + 4)]) if ((c >>> 24) === 4) st.push(c & 0xFFFFFF);
  }
  return leaves.sort((x, y) => x - y);
}
function scenery(m) {
  const k = 'sc' + m; if (cache.has(k)) return cache.get(k);
  const b = file(ARC.maps, m); let r = null;
  if (b && b.length > 16) {
    const info = u32(b, 0) & 0xFFFFFF, pieces = [], cells = [], byDl = new Map();
    if (info + 4 <= b.length) for (const cl of treeLeaves(b, u32(b, info) & 0xFFFFFF)) {
      const rec = u32(b, cl) & 0xFFFFFF; if (rec + 20 > b.length) continue;
      const cell = { rec, pieces: [] }; cells.push(cell);
      for (const lf of treeLeaves(b, u32(b, rec + 12) & 0xFFFFFF)) {
        const dl = u32(b, lf) & 0xFFFFFF; if (dl + 8 > b.length) continue;
        const runs = []; let end = -1, lit = false;
        for (let pc = dl; pc + 8 <= b.length; pc += 8) {
          const w0 = u32(b, pc), w1 = u32(b, pc + 4), op = w0 >>> 24;
          if (op === 0xB8) { end = pc; break; }
          if (op === 0x04 && (w1 >>> 24) === 4) { const cnt = (w0 >>> 10) & 0x3F, off = w1 & 0xFFFFFF; if (cnt && off + cnt * 16 <= b.length) runs.push([off, cnt]); }
          if (op === 0xB7 && (w1 & 0x20000)) lit = true;
          if (!OK_OPS.has(op)) break;
        }
        if (end < 0) continue;
        const bb = [1e9, 1e9, 1e9, -1e9, -1e9, -1e9];
        for (const [off, cnt] of runs) for (let v = 0; v < cnt; v++) for (let a = 0; a < 3; a++) { const x = s16(b, off + 16 * v + 2 * a); bb[a] = Math.min(bb[a], x); bb[a + 3] = Math.max(bb[a + 3], x); }
        if (!runs.length) continue;
        const i = pieces.length, w = walk(b, [dl], 4, false);
        const p = { i, node: lf, dl, end, runs, lit, cell: cells.length - 1, bb, c: [(bb[0] + bb[3]) / 2, (bb[1] + bb[4]) / 2, (bb[2] + bb[5]) / 2],
          tris: w.tris.map(t => t[1].map(v => [v[0], v[1], v[2]])), dup: false };
        if (byDl.has(dl)) { p.dup = true; pieces[byDl.get(dl)].dup = true; } else byDl.set(dl, i);
        pieces.push(p); cell.pieces.push(i);
      }
    }
    const named = [];
    let st = u32(b, 4) & 0xFFFFFF;
    for (let kk = 0; st + 44 <= b.length; kk++, st += 44) {
      const nm = latin1(b.subarray(st, st + 20)).split('\0')[0];
      if (!/^[A-Za-z0-9_]+\.(DOF|dof)$/.test(nm)) break;
      const ryb = i32(b, st + 36);
      named.push({ k: kk, off: st, name: nm.slice(0, -4), x: i32(b, st + 20), y: i32(b, st + 24), z: i32(b, st + 28), ry: ((Math.round(ryb ? f32bits(ryb) : 0) % 360) + 360) % 360 });
    }
    r = { m, size: b.length, pieces, cells, named };
  }
  cache.set(k, r); return r;
}
// sine and cosine rounded to 12 decimals, so every build of the editors turns a piece to exactly the same numbers
const trig = deg => { const a = deg * Math.PI / 180, r = x => Math.round(x * 1e12) / 1e12; return [r(Math.cos(a)), r(Math.sin(a))]; };
/** Where a point of piece p ends up: turned by t.ry degrees around the piece's centre (as a marker's heading turns), then moved by t.dx/dy/dz. */
function pieceXf(p, t) {
  const ry = (t && t.ry) || 0, [cs, sn] = trig(ry), cx = p.c[0], cz = p.c[2], dx = (t && t.dx) || 0, dy = (t && t.dy) || 0, dz = (t && t.dz) || 0;
  return (x, y, z) => { const ox = x - cx, oz = z - cz; return [cx + ox * cs + oz * sn + dx, y + dy, cz - ox * sn + oz * cs + dz]; };
}
const clampB = v => Math.max(-128, Math.min(127, Math.round(v)));
// writes piece p's vertices from src into dst (at the same offsets, or at the new offsets in map), transformed by t
function xformVerts(src, dst, p, t, map) {
  const f = pieceXf(p, t), [cs, sn] = trig((t && t.ry) || 0);
  for (const [off, cnt] of p.runs) {
    const to = map ? map.get(off) : off;
    for (let v = 0; v < cnt; v++) {
      const o = off + 16 * v, q = to + 16 * v;
      if (map) dst.set(src.subarray(o, o + 16), q);
      const [x, y, z] = f(s16(src, o), s16(src, o + 2), s16(src, o + 4));
      put16(dst, q, clamp16(x)); put16(dst, q + 2, clamp16(y)); put16(dst, q + 4, clamp16(z));
      if (p.lit && t && t.ry) {   // lit pieces carry normals in bytes 12-14: turn them too
        const sb = i => { const v2 = src[o + i]; return v2 > 127 ? v2 - 256 : v2; };
        const nx = sb(12), nz = sb(14);
        dst[q + 12] = clampB(nx * cs + nz * sn) & 255; dst[q + 14] = clampB(-nx * sn + nz * cs) & 255;
      }
    }
  }
}
const isMoved = t => !!(t && (t.dx || t.dy || t.dz || t.ry));
/**
 * The map file with scenery edits applied. E = { p: { piece: {dx, dy, dz, ry, hide} }, c: [{ i: piece, dx, dy, dz, ry }],
 * n: { named object: {x, y, z, ry} } }. Copies and the display lists that draw them are added at the end of the file.
 */
function editedMap(m, E) {
  const key = 'me' + m + ':' + JSON.stringify(E || {}); if (cache.has(key)) return cache.get(key);
  for (const kk of [...cache.keys()]) if (kk.startsWith('me' + m + ':')) cache.delete(kk);   // keep only the latest edited copy of each map
  const S = scenery(m), b = file(ARC.maps, m);
  if (!S || !b) { cache.set(key, b); return b; }
  const P = S.pieces, pe = (E && E.p) || {}, ne = (E && E.n) || {}, cps = ((E && E.c) || []).filter(c => c && P[c.i]);
  const nb = b.slice(), extra = [];
  let at = (b.length + 15) & ~15;
  const alloc = n => { const o = at; at += (n + 15) & ~15; return o; };
  for (const i in pe) { const p = P[+i]; if (p && isMoved(pe[i])) xformVerts(b, nb, p, pe[i], null); }
  for (const k in ne) {
    const o = S.named[+k], e = ne[k]; if (!o || !e) continue;
    const c32 = v => Math.max(-2147483648, Math.min(2147483647, Math.round(+v || 0)));
    put32(nb, o.off + 20, c32(e.x)); put32(nb, o.off + 24, c32(e.y)); put32(nb, o.off + 28, c32(e.z));
    const ry = ((Math.round(+e.ry || 0) % 360) + 360) % 360;
    if (ry !== o.ry) { const dv = new DataView(new ArrayBuffer(4)); dv.setFloat32(0, ry); put32(nb, o.off + 36, dv.getUint32(0)); }
  }
  // copies: each gets its own vertices and a copy of the display list pointing at them; the piece's leaf then points
  // at a short list that draws the original (unless hidden) and its copies
  const byPiece = new Map(); for (const c of cps) { if (!byPiece.has(c.i)) byPiece.set(c.i, []); byPiece.get(c.i).push(c); }
  const leafTo = new Map();
  for (const i of [...byPiece.keys()].sort((x, y) => x - y)) {
    const p = P[i], calls = [];
    if (!(pe[i] && pe[i].hide)) calls.push(p.dl);
    for (const c of byPiece.get(i)) {
      const map = new Map(); let vbytes = 0; for (const [off, cnt] of p.runs) if (!map.has(off)) { map.set(off, vbytes); vbytes += cnt * 16; }
      const vo = alloc(vbytes); for (const [off] of map) map.set(off, vo + map.get(off));
      const dlLen = p.end + 8 - p.dl, d0 = alloc(dlLen);
      extra.push({ o: vo, verts: { p, c, map } }, { o: d0, dl: { p, map } });
      calls.push(d0);
    }
    const w0 = alloc(8 * calls.length + 8);
    extra.push({ o: w0, wrap: calls });
    leafTo.set(i, w0);
  }
  for (const i in pe) if (pe[i] && pe[i].hide && !leafTo.has(+i) && P[+i]) leafTo.set(+i, P[+i].end);
  const out = at > ((b.length + 15) & ~15) ? new Uint8Array(at) : nb;
  if (out !== nb) out.set(nb);
  for (const x of extra) {
    if (x.verts) xformVerts(b, out, x.verts.p, x.verts.c, x.verts.map);
    else if (x.dl) {
      const { p, map } = x.dl; out.set(b.subarray(p.dl, p.end + 8), x.o);
      for (let pc = p.dl; pc < p.end; pc += 8) if (b[pc] === 0x04 && b[pc + 4] === 4) { const off = u32(b, pc + 4) & 0xFFFFFF; if (map.has(off)) put32(out, x.o + (pc - p.dl) + 4, 0x04000000 + map.get(off)); }
    } else { let q = x.o; for (const d of x.wrap) { put32(out, q, 0x06000000); put32(out, q + 4, 0x04000000 + d); q += 8; } put32(out, q, 0xB8000000); put32(out, q + 4, 0); }
  }
  for (const [i, to] of leafTo) put32(out, P[i].node, 0x04000000 + to);
  const hid = Object.keys(pe).filter(i => pe[i] && pe[i].hide && P[+i]).map(i => [P[+i].dl, P[+i].end]);
  if (hid.length) out.hidden = hid;
  // cell boxes around the pieces as they are now (copies included)
  const touched = new Set();
  for (const i in pe) if (P[+i] && isMoved(pe[i])) touched.add(P[+i].cell);
  for (const c of cps) touched.add(P[c.i].cell);
  for (const ci of touched) {
    const cell = S.cells[ci], bb = [1e9, 1e9, 1e9, -1e9, -1e9, -1e9];
    const grow = (p, t) => { const f = pieceXf(p, t); for (const [off, cnt] of p.runs) for (let v = 0; v < cnt; v++) { const o = off + 16 * v, q = f(s16(b, o), s16(b, o + 2), s16(b, o + 4)).map(clamp16); for (let a = 0; a < 3; a++) { bb[a] = Math.min(bb[a], q[a]); bb[a + 3] = Math.max(bb[a + 3], q[a]); } } };
    for (const i of cell.pieces) { grow(P[i], pe[i]); for (const c of cps) if (c.i === i) grow(P[i], c); }
    for (let a = 0; a < 6; a++) put16(out, cell.rec + 2 * a, bb[a]);
  }
  cache.set(key, out); return out;
}
// a resized file: the game copies the old bytes into the new buffer, so only the differences and the new part are listed
function growDiff(grow, orig, nb) {
  grow.push('grow ' + orig.length + ' ' + crc32(orig) + ' ' + nb.length);
  for (let i = 0; i < nb.length;) {
    if (i < orig.length && nb[i] === orig[i]) { i++; continue; }
    let last = i;
    for (let j = i; j < nb.length && j - last <= 8; j++) if (j >= orig.length || nb[j] !== orig[j]) last = j;
    for (let o = i; o <= last; o += 1024) grow.push('set ' + o.toString(16) + ' ' + hex(nb, o, Math.min(1024, last + 1 - o)));
    i = last + 1;
  }
}
/** Patch lines for one map's scenery edits: { grow: [...], file: [...] } */
function mapPatch(m, E) {
  const b = file(ARC.maps, m), nb = editedMap(m, E), grow = [], out = [];
  if (!b || !nb) return { grow, file: out };
  if (nb.length !== b.length) growDiff(grow, b, nb); else emitFile(grow, out, b, nb);
  return { grow, file: out };
}
/** Triangles of piece i (or of a copy) where the edit puts them, for picking and highlighting. */
function pieceTris(m, i, t) {
  const S = scenery(m), p = S && S.pieces[i]; if (!p) return [];
  const f = pieceXf(p, t); return p.tris.map(tr => tr.map(v => f(v[0], v[1], v[2])));
}
// walkable-area boxes (pack file 4): {x0, floor y, z0, x1, z1, ramp direction << 8, ramp slope (float)}, then an
// n x n table (box to box, eight compass bits) guards use to see from one area into another.
// BE = { e: { box: [x0, y, z0, x1, z1] }, d: [boxes], a: [{ s: box copied, b: [x0, y, z0, x1, z1] }] }
const BOX_GONE = -32000;
function boxFile(lvl, BE) {
  const f4 = file(parseInt(lvl.pack, 16), 4); if (!f4) return null;
  const n0 = u32(f4, 8), mo = u32(f4, 0), e = (BE && BE.e) || {}, del = new Set((BE && BE.d) || []), adds = ((BE && BE.a) || []).filter(a => a && a.s >= 0 && a.s < n0);
  const n = n0 + adds.length, src = i => i < n0 ? i : adds[i - n0].s;
  let nb;
  if (!adds.length) nb = f4.slice();
  else {
    const m2 = 0x14 + 16 * n; nb = new Uint8Array(m2 + n * n);
    nb.set(f4.subarray(0, 0x14)); put32(nb, 0, m2); put32(nb, 4, m2); put32(nb, 8, n);
    for (let i = 0; i < n; i++) nb.set(f4.subarray(0x14 + 16 * src(i), 0x14 + 16 * src(i) + 16), 0x14 + 16 * i);
    for (let i = 0; i < n; i++) for (let j = 0; j < n; j++) nb[m2 + i * n + j] = f4[mo + src(i) * n0 + src(j)];
  }
  // v = [x0, floor y, z0, x1, z1, ramp direction (optional)]; boxes keep x0 <= x1 and z0 <= z1
  const put5 = (i, v) => { const o = 0x14 + 16 * i, w = [Math.min(v[0], v[3]), v[1], Math.min(v[2], v[4]), Math.max(v[0], v[3]), Math.max(v[2], v[4])];
    w.forEach((x, a) => put16(nb, o + 2 * a, clamp16(x))); if (v[5] != null) nb[o + 10] = v[5] & 3; };
  for (const i in e) if (+i >= 0 && +i < n0 && e[i]) put5(+i, e[i]);
  adds.forEach((a, j) => put5(n0 + j, a.b));
  for (const i of del) if (i >= 0 && i < n) { const o = 0x14 + 16 * i; for (const d of [0, 4, 6, 8]) put16(nb, o + d, BOX_GONE); }
  return nb;
}
// pack file 9: for each box, a list of the wall pieces the game checks while Ethan is in it. Header {count, number of
// walls, offset of the walls}, then one offset per box (from the start of the file), then the lists and the walls.
// A copied box gets the same list as the box it came from; the table grows by one entry, so every offset moves by 4.
function zoneFile(lvl, BE) {
  const f9 = file(parseInt(lvl.pack, 16), 9), adds = ((BE && BE.a) || []).filter(a => a && a.s >= 0 && a.s < lvl.boxes.length);
  if (!f9 || !adds.length || f9.length < 12) return null;
  const n9 = u32(f9, 0), n0 = lvl.boxes.length, N = n0 + adds.length, cnt = Math.max(n9, N), sh = 4 * (cnt - n9);
  if (12 + 4 * n9 > f9.length) return null;
  const nb = new Uint8Array(f9.length + sh);
  nb.set(f9.subarray(0, 12)); nb.set(f9.subarray(12 + 4 * n9), 12 + 4 * cnt);
  put32(nb, 0, cnt); put32(nb, 8, u32(f9, 8) + sh);
  for (let i = 0; i < cnt; i++) {
    const from = i >= n0 && i < N ? adds[i - n0].s : i;
    put32(nb, 12 + 4 * i, (from < n9 ? u32(f9, 12 + 4 * from) : u32(f9, 12)) + sh);
  }
  return nb;
}
/** The level's boxes with the edits applied, for drawing: [x0, y, z0, x1, z1, ramp, slope] plus {added, gone}. */
function boxesWith(lvl, BE) {
  const nb = boxFile(lvl, BE), del = new Set((BE && BE.d) || []); if (!nb) return [];
  const n = u32(nb, 8), n0 = lvl.boxes.length, out = [];
  for (let i = 0; i < n; i++) {
    const p = 0x14 + 16 * i, b = [s16(nb, p), s16(nb, p + 2), s16(nb, p + 4), s16(nb, p + 6), s16(nb, p + 8), nb[p + 10] & 3, Math.round(new DataView(nb.buffer, nb.byteOffset + p + 12, 4).getFloat32(0) * 1000) / 1000];
    b.i = i; b.added = i >= n0; b.gone = del.has(i); b.src = i < n0 ? i : BE.a[i - n0].s; out.push(b);
  }
  return out;
}
const sounds = { banks: SBANK, bank: soundBank, decode: decodeSound, adpcmDecode, adpcmEncode, loopState, effects, effectBytes, rate: soundRate, tuneFor, patch: soundPatch, SND };

G.MI64 = { load, levels, map2d, mesh3d, model, levelPatch, scenery, editedMap, mapPatch, pieceTris, pieceXf, boxesWith, BOX_GONE, canCopy, spawnOf, decompile, recordOf, settings, catalog, kindModel, objectKinds, dialogue, objectives, cleanText, sounds, water: m => WATER[m], get ready() { return !!rom; } };
})(window);
