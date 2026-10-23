// runfit.mjs <case> <photo_run_m> [--free rf,rb,rfr,rbr,rfl,rbl] [--write]
//   Coordinate search on the corner parameters of one case with the objective  trace RMS (m) + 2 * max(0, |row run - photo run| - 1.0):
//   the trace RMS comes from lib.mjs (as fit2.mjs), the row run (m along the main edge, the give way row's extent) from the test executable's
//   probe (tests/test_tjunction6.cpp, env CP_PROBE_FILE / CP_PROBE_CASE) on the candidate layout. env: EXE (export_mesh.exe), TESTEXE, DATA.
import { readFileSync, writeFileSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { prepare, asphaltMask, cleanup } from './lib.mjs';
import { traceStats } from './trace.mjs';
const here = dirname(fileURLToPath(import.meta.url));
const a = process.argv.slice(2), opt = (k, d) => { const i = a.indexOf(k); return i >= 0 ? a[i + 1] : d; };
const name = a[0], target = +a[1], free = opt('--free', 'rfr,rbr,rfl,rbl').split(',');
const T = JSON.parse(readFileSync(resolve(here, 'traces.json'), 'utf8'))[name], S = JSON.parse(readFileSync(resolve(here, 'spec.json'), 'utf8'))[name];
const TESTEXE = process.env.TESTEXE;
function cost(p) {
  const pr = prepare(name, { ...p, tag: 'r' });
  const st = traceStats(T, asphaltMask(pr), 560, 560);
  let s = 0, c = 0; for (const v of Object.values(st)) { s += v.rms * v.rms * v.n; c += v.n; }
  const r = spawnSync(TESTEXE, ['-tc=tjunction6 probe: give*'], { encoding: 'utf8', env: { ...process.env, CP_PROBE_FILE: `${pr.OUT}/${pr.tag}.layout.json`, CP_PROBE_CASE: name } });
  const m = /PROBE \S+ run ([0-9.]+)/.exec(r.stdout + r.stderr); const run = m ? +m[1] : 99;
  cleanup(pr);
  const rms = Math.sqrt(s / c);
  return { rms, run, cost: rms + 2 * Math.max(0, Math.abs(run - target) - 1.0), st };
}
const lo = { rf: 2, rb: 2, rfr: 0.2, rbr: 0.2, rfl: 3, rbl: 3 }, hi = { rf: 60, rb: 60, rfr: 5, rbr: 5, rfl: 40, rbl: 40 };
let cur = Object.fromEntries(free.map(k => [k, S[k]])), best = cost(cur), f = 1.4;
console.log('start', JSON.stringify(cur), best.rms.toFixed(2), best.run.toFixed(1));
for (let it = 0; it < 40 && f > 1.03; it++) {
  let moved = false;
  for (const k of free) for (const sg of [1, -1]) {
    const c = { ...cur }; c[k] = +(cur[k] * (sg > 0 ? f : 1 / f)).toFixed(2);
    if (c[k] < lo[k] || c[k] > hi[k]) continue;
    const r = cost(c); if (r.cost < best.cost - 0.005) { best = r; cur = c; moved = true; }
  }
  if (!moved) f = 1 + (f - 1) / 2;
  console.log('it', it, JSON.stringify(cur), best.rms.toFixed(2), best.run.toFixed(1));
}
console.log('RUNFIT', name, JSON.stringify(cur), 'rms', best.rms.toFixed(2), 'run', best.run.toFixed(2), 'target', target, JSON.stringify(best.st));
if (a.includes('--write')) { const all = JSON.parse(readFileSync(resolve(here, 'spec.json'), 'utf8')); Object.assign(all[name], cur); writeFileSync(resolve(here, 'spec.json'), JSON.stringify(all, null, 2) + '\n'); }
