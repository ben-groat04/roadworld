// rowfit.mjs <rowindex> <case,case,...> [--free run_out_m,set_back_m,...] [--skip case:corner,...] : coordinate descent on one region.json corner row (its tangent lengths,
// turn-in pair and leave_m), cost = root-sum-square of the listed cases' corner trace RMS (traces.json). Writes nothing in the repo; prints best row values.
import { spawnSync } from 'node:child_process';
import { cpSync, readFileSync, writeFileSync, mkdirSync } from 'node:fs';
const A = process.argv.slice(2), opt = (k, d) => { const i = A.indexOf(k); return i >= 0 ? A[i + 1] : d; };
const row = +A[0], cases = A[1].split(','), free = opt('--free', 'run_out_m,set_back_m,leave_m').split(',');
const DATA0 = process.env.DATA, S = (process.env.SCRATCH || 'C:/Users/bgbg0/Documents/Programming/roadworld-scratch/rowfit') + process.pid;
mkdirSync(S, { recursive: true }); const D = S + '/data'; cpSync(DATA0, D, { recursive: true });
const rf = D + '/regions/uk/region.json', base = JSON.parse(readFileSync(rf, 'utf8'));
const run = vals => { const j = JSON.parse(JSON.stringify(base)); Object.assign(j.junction.corner_radius_by_class[row], vals); writeFileSync(rf, JSON.stringify(j));
  const r = spawnSync('node', ['evalcase.mjs', ...cases], { env: { ...process.env, DATA: D }, encoding: 'utf8', cwd: import.meta.dirname });
  let cost = 0, det = [];
  for (const l of r.stdout.split('\n')) { const m = l.match(/^(\d+) RMS [\d.]+ (\{.*\})/); if (!m) continue; const st = JSON.parse(m[2]);
    for (const [k, v] of Object.entries(st)) { if (opt('--skip', '').split(',').includes(m[1] + ':' + k)) continue; cost += v.rms * v.rms; det.push(`${m[1]}${k}=${v.rms}`); } }
  return { cost: Math.sqrt(cost), det }; };
const row0 = base.junction.corner_radius_by_class[row]; let cur = Object.fromEntries(free.map(k => [k, row0[k]])), best = run(cur), step = 1;
for (let it = 0; it < 40 && step > 0.05; it++) { let moved = false;
  for (const k of free) for (const sg of [1, -1]) { const c = { ...cur, [k]: +(cur[k] + sg * step).toFixed(2) }; if (c[k] <= 0) continue; const r = run(c); if (r.cost < best.cost - 0.005) { best = r; cur = c; moved = true; } }
  if (!moved) step /= 2; }
console.log('BEST', JSON.stringify(cur), best.cost.toFixed(2), best.det.join(' '));
