// fit2.mjs <case> [--free rf,rb,rfr,rbr,ds,minor_h] [--set key=val,...] [--skip U,L] [--write]
//   In-process fit (lib.mjs asphaltMask, 0.15 s a case): pattern search with restarts over the free parameters, minimising the RMS distance from
//   the hand-read kerb traces (traces.json) to the render's asphalt outline. Radii and reach ratios move by factors, ds (m along the main axis)
//   and minor_h (deg) by additive steps. Prints the best parameters and per-trace statistics; --write stores them in spec.json.
import { readFileSync, writeFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { prepare, asphaltMask, cleanup, REF } from './lib.mjs';
import { decode } from './png.mjs';
import { traceStats } from './trace.mjs';
const here = dirname(fileURLToPath(import.meta.url));
const a = process.argv.slice(2), opt = (k, d) => { const i = a.indexOf(k); return i >= 0 ? a[i + 1] : d; };
const name = a[0], free = opt('--free', 'rf,rb,rfr,rbr').split(','), skip = opt('--skip', '').split(',').filter(Boolean);
const fixed = Object.fromEntries(opt('--set', '').split(',').filter(Boolean).map(s => s.split('=')).map(([k, v]) => [k, JSON.parse(v)]));
const T = JSON.parse(readFileSync(resolve(here, 'traces.json'), 'utf8'))[name], S = JSON.parse(readFileSync(resolve(here, 'spec.json'), 'utf8'))[name];
const w = 560, h = 560; let n = 0;
// Corner reach limit: the tangent length of a corner curve along the MAIN road's kerb (and along the minor's) moves the trim lines, and with them where
// the arms' markings stop; photos keep the main road's markings to within about 10 m of the node, so long reaches are penalised (0.2 m of cost per metre).
function penalty(p) {
  const rel = ((p.minor_h - (p.axis[2] + (p.dh || 0))) % 360 + 540) % 360 - 180, th = { rf: Math.abs(rel), rb: 180 - Math.abs(rel) };
  let pen = 0;
  for (const k of ['rf', 'rb']) { if (p[k] == null) continue; const L = p[k] / Math.tan(th[k] * Math.PI / 360), r = p[k + 'r'] ?? 1;
    pen += 0.2 * Math.max(0, L * Math.sqrt(r) - 22) + 0.1 * Math.max(0, L / Math.sqrt(r) - 36); }
  return pen;
}
const evalP = p => { const q = { ...fixed, ...p, tag: `"g${process.pid}_"` }; q.tag = 'g' + process.pid + '_';
  let pr; try { pr = prepare(name, q); } catch (e) { return { cost: 1e9, st: {} }; } const m = asphaltMask(pr, w, h); cleanup(pr); const st = traceStats(T, m, w, h);
  let s = 0, c = 0; for (const [k, v] of Object.entries(st)) { if (skip.includes(k)) continue; s += v.rms * v.rms * v.n; c += v.n; }
  return { cost: Math.sqrt(s / c) + penalty({ ...S, ...fixed, ...p }), st }; };
const lo = { rf: 2, rb: 2, rfr: 0.2, rbr: 0.2 }, hi = { rf: 60, rb: 60, rfr: 5, rbr: 5 }, mult = new Set(['rf', 'rb', 'rfr', 'rbr']);
const start = { rf: S.rf ?? 10, rb: S.rb ?? 10, rfr: S.rfr ?? 1, rbr: S.rbr ?? 1, rfl: S.rfl ?? 7, rbl: S.rbl ?? 7, ds: S.ds ?? 0, minor_h: S.minor_h, kap: S.kap ?? 0, kapm: S.kapm ?? 0 };
function search(init) {
  let cur = {}; for (const k of free) cur[k] = init[k]; let best = evalP(cur), f = 1.5, da = 1;
  for (let it = 0; it < 80; it++) {
    let moved = false;
    for (const k of free) for (const sg of [1, -1]) {
      const c = { ...cur }; c[k] = mult.has(k) ? +(cur[k] * (sg > 0 ? f : 1 / f)).toFixed(2) : +(cur[k] + sg * (k === 'ds' ? 1.0 : k === 'kap' ? 1.5 : k === 'kapm' ? 0.6 : 3.0) * da).toFixed(2);
      if (k === 'kap' && Math.abs(c[k]) > 9) continue;
      if (k === 'kapm' && Math.abs(c[k]) > 6) continue;
      if ((k === 'rfl' || k === 'rbl') && (c[k] < 3 || c[k] > 40)) continue;
      if (mult.has(k) && (c[k] < lo[k] || c[k] > hi[k])) continue;
      const r = evalP(c); if (r.cost < best.cost - 0.005) { best = r; cur = c; moved = true; }
    }
    if (!moved) { f = 1 + (f - 1) / 2; da /= 2; if (f < 1.03) break; }
  }
  return { cur, best };
}
const inits = [start]; if (free.includes('rf') || free.includes('rb')) for (const r of [6, 14, 30]) for (const q of [0.6, 1.6]) inits.push({ ...start, rf: r, rb: r, rfr: q, rbr: q });
let top = null; for (const i of inits) { const r = search(i); if (!top || r.best.cost < top.best.cost) top = r; }
console.log('FIT', name, JSON.stringify(top.cur), 'cost', top.best.cost.toFixed(2), JSON.stringify(top.best.st));
if (a.includes('--write')) { const all = JSON.parse(readFileSync(resolve(here, 'spec.json'), 'utf8')); Object.assign(all[name], top.cur); writeFileSync(resolve(here, 'spec.json'), JSON.stringify(all, null, 1)); }
