// Disturbance views + cross-section contact sheets + disturbed-width metrics for the C++ grading scenes (s1-s8, s4b).
//   node disturb_views.mjs --dump <dir with ground.json/ground.bin> --name <scene> --out <png dir> [--views <views.json>] [--tag after|before]
// Writes <out>/<name>_disturb_top.png, <name>_disturb_end.png, <name>_sections.png and <name>_metrics.json.
// Colours: ground changed by more than THRESH (0.1 m) against the ORIGINAL terrain: cut (ground lowered) yellow -> red, fill (ground raised)
// cyan -> blue, untouched grey. Lines: road centreline (white), formation edge (black), verge edge (white dashed), walls (magenta), the
// disturbed-width limit actually reached (green) and the bound that the rule allows (dashed yellow).
// Disturbed width of a station = furthest distance from the formation edge along the section normal (0.5 m steps, stops where the walk meets
// another road's corridor) at which |graded - natural| > THRESH.  Past a free road end: furthest distance from the end centre, minus the half width,
// of a changed texel beyond the end plane that is nearer to this end than to anything else.
import { readFileSync, writeFileSync, mkdirSync, existsSync } from 'node:fs';
import { resolve, join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
import { createRequire } from 'node:module';
const here = dirname(fileURLToPath(import.meta.url));
const require = createRequire(import.meta.url);
let chromium;
try { ({ chromium } = require('playwright-core')); } catch { ({ chromium } = require(resolve(here, '..', '..', 'road-draw', 'node_modules', 'playwright-core'))); }

const args = process.argv.slice(2);
const opt = (k, d) => { const i = args.indexOf(k); return i >= 0 ? args[i + 1] : d; };
const dumpDir = resolve(opt('--dump')), name = opt('--name'), outDir = resolve(opt('--out', '.')), viewsFile = opt('--views'), tag = opt('--tag', '');
if (!dumpDir || !name) { console.error('usage: --dump <dir> --name <scene> --out <dir> [--views file] [--tag t]'); process.exit(2); }
mkdirSync(outDir, { recursive: true });
const THRESH = 0.1, SEC_HALF = 45, WALK_MAX = 60, BOUND_SIDE = 15, BOUND_END = 10;
const J = JSON.parse(readFileSync(join(dumpDir, 'ground.json'), 'utf8'));
const bin = readFileSync(join(dumpDir, 'ground.bin'));
const NT = J.nx * J.ny;
const ab = bin.buffer.slice(bin.byteOffset, bin.byteOffset + bin.length);
const nat = new Float32Array(ab, 0, NT), grd = new Float32Array(ab, NT * 4, NT), fp = new Uint8Array(ab, NT * 8, NT);
const samp = (a, x, y) => {
  const fx = (x - J.x0) / J.res, fy = (y - J.y0) / J.res;
  if (fx < 0 || fy < 0 || fx > J.nx - 1.001 || fy > J.ny - 1.001) return NaN;
  const i = Math.floor(fx), j = Math.floor(fy), tx = fx - i, ty = fy - j, k = j * J.nx + i;
  return (a[k] * (1 - tx) + a[k + 1] * tx) * (1 - ty) + (a[k + J.nx] * (1 - tx) + a[k + J.nx + 1] * tx) * ty;
};
const delta = (x, y) => { const a = samp(grd, x, y), b = samp(nat, x, y); return a - b; };
// ---- road geometry helpers
const roads = J.roads.map((r, ri) => ({ ...r, ri, S: r.samples.map(s => ({ s: s[0], x: s[1], y: s[2], z: s[3], h: s[4], br: s[5], tu: s[6] })) }));
function distToRoad(r, x, y) { let d = 1e9; for (const s of r.S) { const e = Math.hypot(s.x - x, s.y - y); if (e < d) d = e; } return d; }
// nearest road (by distance minus half width) for ownership
function owner(x, y) { let best = -1, bd = 1e9; for (const r of roads) { const d = distToRoad(r, x, y) - r.half_width; if (d < bd) { bd = d; best = r.ri; } } return best; }
const ptAt = (r, s) => { // interpolate centre point at arc length s (extrapolates straight beyond the ends)
  const S = r.S; if (s <= S[0].s) { const a = S[0]; return { x: a.x + (s - a.s) * Math.cos(a.h), y: a.y + (s - a.s) * Math.sin(a.h), z: a.z, h: a.h }; }
  const z = S[S.length - 1]; if (s >= z.s) return { x: z.x + (s - z.s) * Math.cos(z.h), y: z.y + (s - z.s) * Math.sin(z.h), z: z.z, h: z.h };
  let k = 0; while (k + 2 < S.length && S[k + 1].s < s) k++;
  const a = S[k], b = S[k + 1], t = (s - a.s) / (b.s - a.s || 1);
  return { x: a.x + (b.x - a.x) * t, y: a.y + (b.y - a.y) * t, z: a.z + (b.z - a.z) * t, h: Math.atan2(Math.sin(a.h) * (1 - t) + Math.sin(b.h) * t, Math.cos(a.h) * (1 - t) + Math.cos(b.h) * t) };
};
function sideWidth(r, p, sgn) { // furthest changed offset beyond the formation edge along the normal at centre point p
  const nx = -Math.sin(p.h) * sgn, ny = Math.cos(p.h) * sgn; let far = 0, touched = false, solid = 0;
  for (let e = 0; e <= WALK_MAX; e += 0.5) {
    const x = p.x + nx * (r.half_width + e), y = p.y + ny * (r.half_width + e);
    if (!(e === 0)) { const o = owner(x, y); if (o !== r.ri) { touched = true; break; } }
    const d = delta(x, y); if (Number.isNaN(d)) break;
    const ti = Math.round((x - J.x0) / J.res), tj = Math.round((y - J.y0) / J.res);
    if (fp[tj * J.nx + ti] === 1) solid = e;
    if (Math.abs(d) > THRESH) far = e;
  }
  return { far, solid, beyond: Math.max(0, far - solid), touched, x: p.x + nx * (r.half_width + far), y: p.y + ny * (r.half_width + far) };
}
const metrics = { scene: name, tag, thresh: THRESH, bound_side_m: BOUND_SIDE, bound_end_m: BOUND_END, roads: [] };
const limitPts = []; // [{x,y}] polylines of the reached limit per road side
const stationList = [];
for (const r of roads) {
  const m = { road: r.ri, type: r.type, half_width: r.half_width, length: r.S[r.S.length - 1].s, sides: {}, ends: [] };
  for (const [side, sgn] of [['L', 1], ['R', -1]]) {
    const ws = [], bs = [], pl = [];
    for (const st of r.S) { const w = sideWidth(r, st, sgn); ws.push(w.far); bs.push(w.beyond); pl.push({ x: w.x, y: w.y }); }
    m.sides[side] = { max: Math.max(...ws), mean: ws.reduce((a, b) => a + b, 0) / ws.length, argmax_s: r.S[ws.indexOf(Math.max(...ws))].s, beyond_solid_max: Math.max(...bs), beyond_solid_mean: bs.reduce((a, b) => a + b, 0) / bs.length, over_bound: bs.filter(w => w > BOUND_SIDE + 5.5).length, n: ws.length, width_by_station: ws.map(w => +w.toFixed(1)) };
    limitPts.push(pl);
  }
  for (const [which, free] of [['start', r.free_start], ['end', r.free_end]]) {
    if (!free) { m.ends.push({ which, free: false }); continue; }
    const ep = which === 'end' ? r.S[r.S.length - 1] : r.S[0], dir = which === 'end' ? ep.h : ep.h + Math.PI;
    let far = 0, fx = ep.x, fy = ep.y;
    const rad = r.half_width + 40;
    for (let y = ep.y - rad; y <= ep.y + rad; y += 0.5) for (let x = ep.x - rad; x <= ep.x + rad; x += 0.5) {
      const dx = x - ep.x, dy = y - ep.y, along = dx * Math.cos(dir) + dy * Math.sin(dir);
      if (along <= 0) continue;
      const d = delta(x, y); if (Number.isNaN(d) || Math.abs(d) <= THRESH) continue;
      if (owner(x, y) !== r.ri) continue;
      const dist = Math.hypot(dx, dy) - r.half_width;
      if (dist > far) { far = dist; fx = x; fy = y; }
    }
    m.ends.push({ which, free: true, run_out: +far.toFixed(1), x: fx, y: fy, over_bound: far > BOUND_END });
  }
  metrics.roads.push(m);
}
{ // what the bound clipped: the same grading with --nobound (dump_nb) against the bounded one
  const refDir = opt('--ref');
  if (refDir && existsSync(join(refDir, 'ground.bin'))) {
    const rb = readFileSync(join(refDir, 'ground.bin')), rab = rb.buffer.slice(rb.byteOffset, rb.byteOffset + rb.length), rg = new Float32Array(rab, NT * 4, NT);
    let cnt = 0, mx = 0, tot = 0, area = 0;
    for (let k = 0; k < NT; k++) { const d = Math.abs(rg[k] - grd[k]); if (Math.abs(rg[k] - nat[k]) > THRESH) tot++; if (d > 0.3) { cnt++; area++; if (d > mx) mx = d; } }
    metrics.clipped_by_bound = { texels_over_0_3m: cnt, max_m: +mx.toFixed(2), area_m2: area * J.res * J.res, of_changed_unbounded_texels: tot };
    console.log(`  bound clipped ${cnt} texels (${(area * J.res * J.res).toFixed(0)} m2) by more than 0.3 m, max ${mx.toFixed(2)} m (of ${tot} texels changed without the bound)`);
  }
}
writeFileSync(join(outDir, `${name}${tag ? '_' + tag : ''}_metrics.json`), JSON.stringify(metrics, null, 1));
const maxSide = Math.max(...metrics.roads.flatMap(m => ['L', 'R'].map(s => m.sides[s].max)));
console.log(`${name}${tag ? ' ' + tag : ''}: ` + metrics.roads.map(m => `road${m.road} L max ${m.sides.L.max.toFixed(1)} mean ${m.sides.L.mean.toFixed(1)} (beyond wall ${m.sides.L.beyond_solid_max.toFixed(1)}) | R max ${m.sides.R.max.toFixed(1)} mean ${m.sides.R.mean.toFixed(1)} (beyond wall ${m.sides.R.beyond_solid_max.toFixed(1)})` + m.ends.filter(e => e.free).map(e => ` | ${e.which} run-out ${e.run_out}`).join('')).join(' ;; ') + `  (max side ${maxSide.toFixed(1)})`);
if (args.includes('--metrics-only')) process.exit(0);

// ---- sections
const sections = [];
for (const r of roads) {
  const L = r.S[r.S.length - 1].s;
  const list = [];
  for (let s = 0; s < L - 1e-6; s += 20) list.push({ s, lab: `road ${r.ri} s=${s}` });
  list.push({ s: L, lab: `road ${r.ri} s=${L.toFixed(0)} (end)` });
  if (r.free_start) for (const d of [5, 15, 30]) list.push({ s: -d, lab: `road ${r.ri} ${d} m beyond start`, freeEnd: true });
  if (r.free_end) for (const d of [5, 15, 30]) list.push({ s: L + d, lab: `road ${r.ri} ${d} m beyond end`, freeEnd: true });
  for (const q of list) {
    const p = ptAt(r, q.s), nx = -Math.sin(p.h), ny = Math.cos(p.h), pts = [];
    for (let t = -SEC_HALF; t <= SEC_HALF + 1e-9; t += 0.5) { const x = p.x + nx * t, y = p.y + ny * t; pts.push([t, samp(nat, x, y), samp(grd, x, y)]); }
    // walls: nearest wall points (within 2.5 m of the station) per side and tier
    const walls = [];
    for (const w of J.walls) { let bd = 1e9, bp = null; for (const wp of w.pts) { const d = Math.hypot(wp[0] - p.x, wp[1] - p.y); if (d < bd) { bd = d; bp = wp; } } if (bp && bd < 12) { const t = (bp[0] - p.x) * nx + (bp[1] - p.y) * ny; walls.push({ t, top: bp[2], bot: bp[3], side: w.side, tier: w.tier, cut: w.cut, d: bd }); } }
    sections.push({ lab: q.lab, road: r.ri, s: q.s, z: p.z, hw: r.half_width, pts, walls, freeEnd: !!q.freeEnd });
  }
}

// ---- pages
const pageCode = `(${function render(D) {
  const { J, nat, grd, fp, roads, limits, sections, view, THRESH, bounds, mode, W, H, label } = D;
  const cv = document.createElement('canvas'); cv.width = W; cv.height = H; document.body.appendChild(cv);
  const g = cv.getContext('2d'); g.fillStyle = '#fff'; g.fillRect(0, 0, W, H);
  const colour = d => { // d = graded - natural
    const a = Math.abs(d); if (a <= THRESH) return null;
    const t = Math.min(1, Math.log(1 + a / THRESH) / Math.log(1 + 8 / THRESH));
    if (d < 0) return [255, Math.round(230 - 200 * t), Math.round(60 - 50 * t)];     // cut: yellow -> red
    return [Math.round(120 - 110 * t), Math.round(220 - 140 * t), 255];              // fill: cyan -> blue
  };
  const idx = (i, j) => j * J.nx + i;
  const shade = (i, j) => { const i0 = Math.max(0, i - 1), i1 = Math.min(J.nx - 1, i + 1), j0 = Math.max(0, j - 1), j1 = Math.min(J.ny - 1, j + 1);
    const dx = (nat[idx(i1, j)] - nat[idx(i0, j)]) / ((i1 - i0) * J.res), dy = (nat[idx(i, j1)] - nat[idx(i, j0)]) / ((j1 - j0) * J.res);
    return Math.max(0.55, Math.min(1.1, 0.85 - 0.35 * (dx * 0.6 + dy * 0.8) / Math.hypot(1, dx, dy) * 3)); };
  const dash = (pts, col, w, d) => { g.save(); g.strokeStyle = col; g.lineWidth = w; g.setLineDash(d || []); g.beginPath(); pts.forEach((p, k) => k ? g.lineTo(p[0], p[1]) : g.moveTo(p[0], p[1])); g.stroke(); g.restore(); };
  const edgePts = (r, off) => r.S.map(s => [s.x - Math.sin(s.h) * off, s.y + Math.cos(s.h) * off]);
  let proj;
  if (mode === 'top') {
    const xs = [J.x0, J.x0 + (J.nx - 1) * J.res], ys = [J.y0, J.y0 + (J.ny - 1) * J.res];
    const pad = 70, sc = Math.min((W - 2 * pad) / (xs[1] - xs[0]), (H - 2 * pad - 30) / (ys[1] - ys[0]));
    proj = (x, y) => [pad + (x - xs[0]) * sc, H - pad - (y - ys[0]) * sc];
    const img = g.createImageData(Math.ceil((xs[1] - xs[0]) * sc) + 1, Math.ceil((ys[1] - ys[0]) * sc) + 1);
    for (let py = 0; py < img.height; py++) for (let px = 0; px < img.width; px++) {
      const x = xs[0] + px / sc, y = ys[1] - py / sc; // image row 0 = north
      const i = Math.min(J.nx - 1, Math.max(0, Math.round((x - J.x0) / J.res))), j = Math.min(J.ny - 1, Math.max(0, Math.round((y - J.y0) / J.res)));
      const k = idx(i, j), d = grd[k] - nat[k], c = colour(d), o = (py * img.width + px) * 4;
      if (c) { img.data[o] = c[0]; img.data[o + 1] = c[1]; img.data[o + 2] = c[2]; } else { const sh = 205 * shade(i, j); img.data[o] = img.data[o + 1] = img.data[o + 2] = sh; }
      img.data[o + 3] = 255;
    }
    g.putImageData(img, pad, H - pad - (ys[1] - ys[0]) * sc);
    // metre grid ticks
    g.fillStyle = '#000'; g.font = '13px sans-serif'; g.strokeStyle = 'rgba(0,0,0,0.15)'; g.lineWidth = 1;
    for (let x = Math.ceil(xs[0] / 20) * 20; x <= xs[1]; x += 20) { const [px, py] = proj(x, ys[0]); g.beginPath(); g.moveTo(px, py); g.lineTo(px, py - (ys[1] - ys[0]) * sc); g.stroke(); g.fillText(String(x), px - 10, py + 16); }
    for (let y = Math.ceil(ys[0] / 20) * 20; y <= ys[1]; y += 20) { const [px, py] = proj(xs[0], y); g.beginPath(); g.moveTo(px, py); g.lineTo(px + (xs[1] - xs[0]) * sc, py); g.stroke(); g.fillText(String(y), 22, py + 4); }
  } else {
    // oblique perspective from view camera; painter's algorithm over a 1 m grid
    const { pos, target, fov } = view; const f = [target[0] - pos[0], target[1] - pos[1], target[2] - pos[2]]; const fl = Math.hypot(...f); f.forEach((v, k) => f[k] = v / fl);
    let rx = f[1] * 1 - f[2] * 0, ry = f[2] * 0 - f[0] * 1, rz = 0; // right = f x up(0,0,1)
    rx = f[1]; ry = -f[0]; rz = 0; const rl = Math.hypot(rx, ry); rx /= rl; ry /= rl;
    const u = [ry * f[2] - rz * f[1], rz * f[0] - rx * f[2], rx * f[1] - ry * f[0]]; // up = r x f
    const tanH = Math.tan(fov * Math.PI / 360), asp = W / H;
    const cam = (x, y, z) => { const dx = x - pos[0], dy = y - pos[1], dz = z - pos[2]; const zc = dx * f[0] + dy * f[1] + dz * f[2]; if (zc < 0.5) return null;
      return [W / 2 + (dx * rx + dy * ry + dz * rz) / (zc * tanH * asp) * (W / 2), H / 2 - (dx * u[0] + dy * u[1] + dz * u[2]) / (zc * tanH) * (H / 2), zc]; };
    proj = (x, y, z) => { if (z === undefined) { const i = (x - J.x0) / J.res, j = (y - J.y0) / J.res, ii = Math.max(0, Math.min(J.nx - 1, Math.round(i))), jj = Math.max(0, Math.min(J.ny - 1, Math.round(j))); z = grd[idx(ii, jj)]; } const c = cam(x, y, z); return c ? [c[0], c[1]] : null; };
    const stride = 2, quads = [];
    for (let j = 0; j + stride < J.ny; j += stride) for (let i = 0; i + stride < J.nx; i += stride) {
      const x = J.x0 + i * J.res, y = J.y0 + j * J.res, k = idx(i, j);
      const cx = x + stride * J.res / 2, cy = y + stride * J.res / 2; const dd = Math.hypot(cx - pos[0], cy - pos[1]);
      if (Math.hypot(cx - target[0], cy - target[1]) > 120) continue;
      quads.push([dd, i, j]);
    }
    quads.sort((a, b) => b[0] - a[0]);
    for (const [, i, j] of quads) {
      const x = J.x0 + i * J.res, y = J.y0 + j * J.res, s = stride * J.res;
      const zs = [grd[idx(i, j)], grd[idx(i + stride, j)], grd[idx(i + stride, j + stride)], grd[idx(i, j + stride)]];
      const c4 = [cam(x, y, zs[0]), cam(x + s, y, zs[1]), cam(x + s, y + s, zs[2]), cam(x, y + s, zs[3])]; if (c4.some(c => !c)) continue;
      const d = grd[idx(i, j)] - nat[idx(i, j)], c = colour(d);
      const dzx = (zs[1] - zs[0] + zs[2] - zs[3]) / (2 * s), dzy = (zs[3] - zs[0] + zs[2] - zs[1]) / (2 * s), nl = Math.hypot(dzx, dzy, 1);
      const lit = Math.max(0.35, Math.min(1.1, (-(-0.5) * dzx * 0 + (0.55 * -dzx * -1 + 0.4 * -dzy + 0.7) / nl) * 0.9)); // simple fixed sun
      const col = c ? c.map(v => Math.min(255, v * (0.55 + 0.45 * lit))) : [170 * lit, 170 * lit, 170 * lit];
      g.fillStyle = `rgb(${col[0] | 0},${col[1] | 0},${col[2] | 0})`; g.strokeStyle = g.fillStyle; g.lineWidth = 0.6;
      g.beginPath(); g.moveTo(c4[0][0], c4[0][1]); for (let q = 1; q < 4; q++) g.lineTo(c4[q][0], c4[q][1]); g.closePath(); g.fill(); g.stroke();
    }
  }
  // lines (both modes)
  const pj = (x, y) => proj(x, y);
  const line = (pts, col, w, d) => { const q = pts.map(p => pj(p[0], p[1])).filter(Boolean); if (q.length > 1) dash(q, col, w, d); };
  for (const r of roads) {
    line(r.S.map(s => [s.x, s.y]), '#fff', 2);
    for (const sg of [1, -1]) { line(edgePts(r, sg * r.half_width), '#000', 2); line(edgePts(r, sg * (r.half_width + J.verge)), '#fff', 1.5, [5, 4]); line(edgePts(r, sg * (r.half_width + bounds.side)), '#ffd400', 2, [10, 6]); }
  }
  for (const pl of limits) line(pl.map(p => [p.x, p.y]), '#00c000', 2.5);
  for (const w of J.walls) line(w.pts.map(p => [p[0], p[1]]), w.tier ? '#a000a0' : '#ff00ff', 3.5);
  for (const r of roads) for (const e of (r.ends || [])) if (e.free && e.run_out !== undefined) { const p = pj(e.x, e.y); if (p) { g.fillStyle = '#00c000'; g.beginPath(); g.arc(p[0], p[1], 5, 0, 7); g.fill(); } }
  // legend
  g.fillStyle = 'rgba(255,255,255,0.88)'; g.fillRect(8, 6, W - 16, 22); g.fillStyle = '#000'; g.font = 'bold 14px sans-serif'; g.fillText(label, 14, 22);
  const lx = W - 330, ly = H - 120; g.fillStyle = 'rgba(255,255,255,0.88)'; g.fillRect(lx - 6, ly - 16, 330, 118); g.font = '12px sans-serif';
  const sw = (c, t, k) => { g.fillStyle = c; g.fillRect(lx, ly + k * 16 - 10, 22, 11); g.fillStyle = '#000'; g.fillText(t, lx + 30, ly + k * 16); };
  sw('rgb(255,230,60)', 'cut (ground lowered) 0.1 m ... red 8 m+', 0); sw('rgb(120,220,255)', 'fill (ground raised) 0.1 m ... blue 8 m+', 1); sw('#bbb', 'untouched (< 0.1 m change)', 2);
  sw('#000', 'formation edge', 3); sw('#ff00ff', 'wall (dark magenta = upper tier)', 4); sw('#00c000', 'disturbed-width limit reached', 5); sw('#ffd400', 'bound allowed (verge+' + bounds.side + ' m side, ' + bounds.end + ' m at free ends)', 6);
  return cv.toDataURL('image/png');
}})`;
const sectionCode = `(${function sheet(D) {
  const { sections, THRESH, label, SEC_HALF } = D; const cols = 4, cw = 420, ch = 270, rows = Math.ceil(sections.length / cols), W = cols * cw, H = rows * ch + 34;
  const cv = document.createElement('canvas'); cv.width = W; cv.height = H; document.body.appendChild(cv);
  const g = cv.getContext('2d'); g.fillStyle = '#fff'; g.fillRect(0, 0, W, H); g.fillStyle = '#000'; g.font = 'bold 16px sans-serif'; g.fillText(label, 8, 22);
  sections.forEach((S, n) => {
    const ox = (n % cols) * cw, oy = 34 + Math.floor(n / cols) * ch, pl = 34, pr = 8, pt = 26, pb = 24, pw = cw - pl - pr, ph = ch - pt - pb;
    const sc = pw / (2 * SEC_HALF); // equal aspect 1:1
    const zc = S.z; const zmin = zc - ph / sc * 0.55, zmax = zc + ph / sc * 0.45;
    const X = t => ox + pl + (t + SEC_HALF) * sc, Y = z => oy + pt + (zmax - z) * sc;
    g.strokeStyle = '#bbb'; g.strokeRect(ox + 2, oy + 2, cw - 4, ch - 4);
    g.save(); g.beginPath(); g.rect(ox + pl, oy + pt, pw, ph); g.clip();
    g.strokeStyle = '#e3e3e3'; g.lineWidth = 1; g.fillStyle = '#555'; g.font = '10px sans-serif';
    for (let t = -SEC_HALF; t <= SEC_HALF; t += 10) { g.beginPath(); g.moveTo(X(t), oy + pt); g.lineTo(X(t), oy + pt + ph); g.stroke(); }
    for (let z = Math.ceil(zmin / 5) * 5; z <= zmax; z += 5) { g.beginPath(); g.moveTo(ox + pl, Y(z)); g.lineTo(ox + pl + pw, Y(z)); g.stroke(); }
    // disturbed band
    let a = null; const bands = []; S.pts.forEach(([t, zn, zg], k) => { const dis = Math.abs(zg - zn) > THRESH; if (dis && a === null) a = t; if ((!dis || k === S.pts.length - 1) && a !== null) { bands.push([a, t]); a = null; } });
    g.fillStyle = 'rgba(255,170,0,0.25)'; bands.forEach(([t0, t1]) => g.fillRect(X(t0), oy + pt, (t1 - t0) * sc, ph));
    // natural + graded
    const path = k => { g.beginPath(); let st = false; S.pts.forEach(p => { if (Number.isNaN(p[k])) { st = false; return; } st ? g.lineTo(X(p[0]), Y(p[k])) : g.moveTo(X(p[0]), Y(p[k])); st = true; }); g.stroke(); };
    g.strokeStyle = '#888'; g.lineWidth = 1.5; g.setLineDash([4, 3]); path(1); g.setLineDash([]); g.strokeStyle = '#000'; g.lineWidth = 2; path(2);
    // road (formation) and walls
    if (!S.freeEnd) { g.fillStyle = '#2060d0'; g.fillRect(X(-S.hw), Y(S.z), 2 * S.hw * sc, Math.max(2, 0.3 * sc)); }
    else { g.strokeStyle = '#2060d0'; g.lineWidth = 1; g.setLineDash([2, 3]); g.strokeRect(X(-S.hw), Y(S.z), 2 * S.hw * sc, 2); g.setLineDash([]); }
    g.fillStyle = '#ff00ff'; S.walls.forEach(w => { if (w.d > 3 && !S.freeEnd) return; const t0 = w.side === 'L' ? w.t : w.t - 1.5; const x0 = X(Math.min(w.t, w.t + (w.side === 'L' ? 1.5 : -1.5))); g.fillRect(x0, Y(w.top), 1.5 * sc, Math.max(1, (w.top - w.bot) * sc)); });
    g.restore();
    // axes labels
    g.fillStyle = '#333'; g.font = '10px sans-serif';
    for (let t = -SEC_HALF; t <= SEC_HALF; t += 10) g.fillText(String(t), X(t) - 6, oy + ch - 12);
    for (let z = Math.ceil(zmin / 5) * 5; z <= zmax; z += 5) g.fillText(String(z), ox + 4, Y(z) + 3);
    g.font = 'bold 12px sans-serif'; g.fillStyle = '#000'; g.fillText(S.lab, ox + 8, oy + 16);
    g.font = '10px sans-serif'; g.fillStyle = '#666'; g.fillText('lateral m (left +) | height m', ox + pl + pw - 150, oy + ch - 3);
    // widths
    const hw = S.hw; let wl = 0, wr = 0; S.pts.forEach(([t, zn, zg]) => { if (Math.abs(zg - zn) > THRESH) { if (t > hw) wl = Math.max(wl, t - hw); if (t < -hw) wr = Math.max(wr, -t - hw); } });
    g.fillStyle = '#a05000'; g.fillText(`changed: L ${wl.toFixed(1)} m  R ${wr.toFixed(1)} m beyond edge`, ox + pl + 4, oy + pt + 12);
  });
  return cv.toDataURL('image/png');
}})`;

const launchArgs = process.platform === 'win32' ? ['--use-angle=d3d11'] : [];
let browser = null;
for (const o of [{ channel: 'msedge' }, { channel: 'chrome' }, {}]) { try { browser = await chromium.launch({ ...o, args: launchArgs }); break; } catch {} }
if (!browser) { console.error('no browser'); process.exit(4); }
const page = await browser.newPage({ viewport: { width: 1700, height: 1000 } });
await page.setContent('<body style="margin:0"></body>');
const b64 = a => Buffer.from(a.buffer, a.byteOffset, a.byteLength).toString('base64');
await page.evaluate(([n, g, f]) => { const d = s => { const b = atob(s), u = new Uint8Array(b.length); for (let i = 0; i < b.length; i++) u[i] = b.charCodeAt(i); return u; };
  window.__nat = new Float32Array(d(n).buffer); window.__grd = new Float32Array(d(g).buffer); window.__fp = d(f); }, [b64(nat), b64(grd), b64(fp)]);
const roadsOut = roads.map(r => ({ ri: r.ri, half_width: r.half_width, S: r.S, ends: metrics.roads[r.ri].ends }));
const save = (b, f) => writeFileSync(join(outDir, f), Buffer.from(b.split(',')[1], 'base64'));
const L = tag ? `${name} [${tag}]` : name;
const base = { J: { x0: J.x0, y0: J.y0, res: J.res, nx: J.nx, ny: J.ny, verge: J.verge, walls: J.walls }, roads: roadsOut, limits: limitPts, THRESH, bounds: { side: BOUND_SIDE, end: BOUND_END } };
const run = (code, extra) => page.evaluate(([c, d]) => { d.nat = window.__nat; d.grd = window.__grd; d.fp = window.__fp; document.body.innerHTML = ''; return eval(c)(d); }, [code, { ...base, ...extra }]);
const suf = tag ? '_' + tag : '';
save(await run(pageCode, { mode: 'top', W: 1700, H: 1000, label: `${L}: ground changed against original terrain (top-down, north up, metres)` }), `${name}${suf}_disturb_top.png`);
let view = null;
if (viewsFile && existsSync(viewsFile)) { const vs = JSON.parse(readFileSync(viewsFile, 'utf8')); const v = vs.find(v => /_end$/.test(v.name)) || vs.find(v => /_aerial$/.test(v.name)) || vs[0]; if (v) view = { pos: v.pos, target: v.target, fov: v.fov }; }
if (view) save(await run(pageCode, { mode: 'cam', view, W: 1600, H: 900, label: `${L}: disturbance seen from the scene's end camera` }), `${name}${suf}_disturb_end.png`);
save(await run(sectionCode, { sections, label: `${L}: cross-sections (grey dashed = original ground, black = graded, blue = road, magenta = wall, orange band = changed > 0.1 m)`, SEC_HALF }), `${name}${suf}_sections.png`);
await browser.close();
