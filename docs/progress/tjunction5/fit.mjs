// fit.mjs <case> [--par rf=10,rb=10,rfr=1,rbr=1] [--keys key=val,...] [--skip U,L]
//   Coordinate descent on the per-corner overrides (radius and reach ratio) that minimise the RMS distance between the hand-read kerb traces
//   (traces.json) and the render's asphalt outline. Four renders at a time. Prints every accepted step and FINAL.
import { spawn } from 'node:child_process';
import { readFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { decode } from './png.mjs';
import { renderMask, traceStats } from './trace.mjs';
const here = dirname(fileURLToPath(import.meta.url));
const a = process.argv.slice(2), opt = (k, d) => { const i = a.indexOf(k); return i >= 0 ? a[i + 1] : d; };
const name = a[0];
const par = Object.fromEntries(opt('--par', 'rf=10,rb=10,rfr=1,rbr=1').split(',').map(s => s.split('=')).map(([k, v]) => [k, +v]));
const extra = opt('--keys', '').split(',').filter(Boolean);
const skip = opt('--skip', '').split(',').filter(Boolean);
const T = JSON.parse(readFileSync(resolve(here, 'traces.json'), 'utf8'))[name], S = JSON.parse(readFileSync(resolve(here, 'spec.json'), 'utf8'))[name];
const REF = 'C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/'; const P = decode(REF + S.photo);
let counter = 0;
const evalOne = p => new Promise(res => {
  const tag = `"f${process.pid}_${counter++}_"`;
  const args = [resolve(here, 'go.mjs'), name, ...Object.entries(p).map(([k, v]) => `${k}=${v}`), ...extra, `tag=${tag}`];
  const ch = spawn('node', args, { env: { ...process.env, NOIOU: '1' } }); let out = '';
  ch.stdout.on('data', d => out += d); ch.stderr.on('data', d => out += d);
  ch.on('close', () => { try { const j = JSON.parse(out.trim().split('\n').pop()); const st = traceStats(T, renderMask(j.png, P.w, P.h), P.w, P.h);
    let s = 0, n = 0; for (const [k, v] of Object.entries(st)) { if (skip.includes(k)) continue; s += v.rms * v.rms * v.n; n += v.n; } res({ cost: Math.sqrt(s / n), st }); } catch (e) { res({ cost: 1e9, st: {} }); } });
});
const pool = async jobs => { const out = new Array(jobs.length); let i = 0; const w = async () => { while (i < jobs.length) { const k = i++; out[k] = await evalOne(jobs[k]); } }; await Promise.all([w(), w(), w(), w()]); return out; };
let cur = { ...par }, best = (await pool([cur]))[0]; console.log('start', best.cost.toFixed(2), JSON.stringify(cur), JSON.stringify(best.st));
let f = 1.3;
for (let round = 0; round < 12; round++) {
  const cands = []; for (const k of Object.keys(cur)) { const isR = k.startsWith('r') && !k.endsWith('r'); for (const m of [f, 1 / f]) { const c = { ...cur, [k]: +(cur[k] * m).toFixed(2) }; if (c[k] < (isR ? 2 : 0.25) || c[k] > (isR ? 60 : 4)) continue; cands.push(c); } }
  const res = await pool(cands); let bi = -1; res.forEach((r, i) => { if (r.cost < best.cost - 0.02 && (bi < 0 || r.cost < res[bi].cost)) bi = i; });
  if (bi < 0) { if (f < 1.1) break; f = 1 + (f - 1) / 2; continue; }
  cur = cands[bi]; best = res[bi]; console.log('step', best.cost.toFixed(2), JSON.stringify(cur), JSON.stringify(best.st));
}
console.log('FINAL', name, best.cost.toFixed(2), JSON.stringify(cur), JSON.stringify(best.st));
