// hill.mjs <case> [--skip edge,edge] [--params rf,rb,rfr,rbr,ds,dl,dh,minor_h] [--rounds n] : coordinate descent of spec parameters on the per-edge
// photo-outline distance (outline.mjs numbers, same code). Objective: sum of squared per-edge mean distances (skipped edges: unmeasurable), IoU as tie-break.
// Radii stay within 4-25 m, reach ratios 0.2-4 (contract decision 3). Prints the best overrides; does not edit spec.json.
import { prepare, asphaltMask, cleanup, specs } from './lib.mjs';
import { outlineStats } from './outline.mjs';
const a = process.argv.slice(2), c = a[0], opt = (k, d) => { const i = a.indexOf(k); return i >= 0 ? a[i + 1] : d; };
const skip = (opt('--skip', '') || '').split(',').filter(Boolean), keys = opt('--params', 'rf,rb,rfr,rbr,ds,dl,dh').split(','), rounds = +opt('--rounds', 3);
const STYLE = { lw: 'lane_width_m', ml: 'margin_left_m', mr: 'margin_right_m' };
const STYLE1 = { ml1: ['style_main', 'margin_left_m'], ml2: ['style_main2', 'margin_left_m'], mr1: ['style_main', 'margin_right_m'], mr2: ['style_main2', 'margin_right_m'], lw1: ['style_main', 'lane_width_m'], lw2: ['style_main2', 'lane_width_m'] };
const STEP = { kapm2: 0.05, rfl: 1, rbl: 1, ml1: 0.2, ml2: 0.2, mr1: 0.2, mr2: 0.2, lw1: 0.1, lw2: 0.1, kapm: 0.05, lwm: 0.1, lw: 0.1, ml: 0.2, mr: 0.2, rf: 1, rb: 1, rfr: 0.1, rbr: 0.1, ds: 0.1, dl: 0.1, dh: 0.1, minor_h: 0.3 }, LIM = { rfl: [0, 40], rbl: [0, 40], ml1: [0, 5], ml2: [0, 5], mr1: [0, 5], mr2: [0, 5], lw1: [2, 5], lw2: [2, 5], lwm: [1.5, 5], lw: [2, 5], ml: [0, 4], mr: [0, 4], rf: [4, 80], rb: [4, 80], rfr: [0.2, 4], rbr: [0.2, 4] };
const base = specs()[c], cur = {};
const mapOv = t => { const o = {}; for (const [k, v] of Object.entries(t)) { if (k === 'lwm') { o.style_minor = { ...(base.style_minor || {}), lane_width_m: v }; continue; }
  if (STYLE1[k]) { const [sk, f] = STYLE1[k]; (o[sk] ??= { ...(base[sk] || {}) })[f] = v; continue; }
  if (!STYLE[k]) { o[k] = v; continue; }
  for (const sk of ['style_main', 'style_main2']) if (base[sk] || sk === 'style_main') (o[sk] ??= { ...(base[sk] || {}) })[STYLE[k]] = v; } return o; };
for (const k of keys) cur[k] = (STYLE1[k] ? base[STYLE1[k][0]]?.[STYLE1[k][1]] : null) ?? (k === 'lwm' ? base.style_minor?.lane_width_m : null) ?? (STYLE[k] ? base.style_main?.[STYLE[k]] : null) ?? base[k] ?? (base.fit && base.fit[k]) ?? (k === 'lwm' ? 2.75 : k === 'lw' ? 3.65 : k === 'ml' || k === 'mr' ? 0 : k === 'rf' || k === 'rb' ? 10 : k === 'rfr' || k === 'rbr' ? 1 : 0);
for (const k of keys) if (LIM[k]) cur[k] = Math.min(LIM[k][1], Math.max(LIM[k][0], cur[k]));
let n = 0;
function ev(ov) { const p = prepare(c, { ...mapOv(ov), tag: 'h' + process.pid }), m = asphaltMask(p), st = outlineStats(c, m, p.node); cleanup(p); n++;
  const means = Object.entries(st.edges).filter(([k]) => !skip.includes(k)); let J = 0; for (const [, e] of means) J += e.mean ** 2; return { J: J - 0.05 * st.iou, st, means }; }
let best = ev(cur);
const NR = +opt('--random', 0), seed0 = +opt('--seed', 1); let rs = seed0 * 2654435761 % 4294967296; const rnd = () => (rs = (rs * 1664525 + 1013904223) % 4294967296) / 4294967296;
for (let i = 0; i < NR; i++) { const t = { ...cur }; for (const k of keys) if (['rf', 'rb', 'rfr', 'rbr'].includes(k)) t[k] = +(LIM[k][0] + rnd() * (LIM[k][1] - LIM[k][0])).toFixed(2); const e = ev(t); if (e.J < best.J) { best = e; Object.assign(cur, t); console.log(' rnd', JSON.stringify(t), best.J.toFixed(3)); } }
console.log('start', JSON.stringify(cur), best.J.toFixed(3), best.means.map(([k, e]) => k + '=' + e.mean).join(' '));
for (let r = 0; r < rounds; r++) { let improved = false;
  for (const k of keys) for (const dir of [1, -1]) for (let mult of [1, 2, 4]) {
    const v = +(cur[k] + dir * mult * STEP[k]).toFixed(3); if (LIM[k] && (v < LIM[k][0] || v > LIM[k][1])) continue;
    const t = { ...cur, [k]: v }, e = ev(t); if (e.J < best.J - 1e-4) { best = e; cur[k] = v; improved = true; console.log(' ', k, v, best.J.toFixed(3), best.means.map(([k2, q]) => k2 + '=' + q.mean).join(' ')); break; } }
  if (!improved) break; }
console.log('best', JSON.stringify(cur), 'evals', n, 'iou', best.st.iou);
console.log(JSON.stringify(Object.fromEntries(best.means.map(([k, e]) => [k, e.mean]))));
