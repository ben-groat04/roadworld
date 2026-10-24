// evalcase.mjs <case>... [--set key=val,...]  corner trace distances (m) of the case as spec.json builds it (no typed corner radii when rf / rb are null:
// the region's class rows decide), plus the corner radii and tangent lengths the junction used (from the layout export).
import { prepare, asphaltMask, cleanup } from './lib.mjs';
import { traceStats } from './trace.mjs';
import { readFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
const here = dirname(fileURLToPath(import.meta.url)), T = JSON.parse(readFileSync(resolve(here, 'traces.json'), 'utf8'));
const a = process.argv.slice(2), si = a.indexOf('--set'), cases = a.filter((x, i) => si < 0 || (i !== si && i !== si + 1));
const ov = si >= 0 ? Object.fromEntries(a[si + 1].split(',').map(p => p.split('=')).map(([k, v]) => [k, JSON.parse(v)])) : {};
for (const c of cases) { const p = prepare(c, { ...ov, tag: 'e' }); const m = asphaltMask(p); const st = traceStats(T[c], m, 560, 560); cleanup(p);
  let rms = 0, n = 0; for (const v of Object.values(st)) { rms += v.rms * v.rms * v.n; n += v.n; }
  console.log(c, 'RMS', Math.sqrt(rms / n).toFixed(2), JSON.stringify(st)); }
