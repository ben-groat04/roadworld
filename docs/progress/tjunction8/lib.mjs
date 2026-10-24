// lib.mjs: the case pipeline as functions. prepare(name, overrides) = layout (gen.mjs) + mesh export; asphaltMask() rasterises the exported
// asphalt triangles straight into the photo's pixel frame (no browser: 0.3 s), so fits can run hundreds of cases; render() adds the three.js view.
import { readFileSync, writeFileSync, mkdirSync, cpSync, rmSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
import { resolve, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
const here = dirname(fileURLToPath(import.meta.url));
export const ROOT = resolve(here, '..', '..', '..');
export const SCR = process.env.SCR || resolve(ROOT, '..', '..', 'roadworld-scratch', 'tjunction8');
const EXE = process.env.EXE || resolve(ROOT, 'build', 'sim_core', 'tools', 'export_mesh.exe');
const DATA0 = process.env.DATA || resolve(ROOT, 'data');
export const REF = process.env.REF || 'C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/';
export const specs = () => JSON.parse(readFileSync(resolve(here, 'spec.json'), 'utf8'));
export function applyOverrides(spec, kv) { for (const [k, v] of Object.entries(kv)) spec[k] = v; return spec; }
export function prepare(name, overrides = {}, o = {}) {
  const spec = applyOverrides(specs()[name], overrides);
  const [px, py, h0] = spec.axis; const hr = h0 * Math.PI / 180, d = [Math.cos(hr), -Math.sin(hr)];
  const [nx, ny] = spec.node; let s = (nx - px) * d[0] + (ny - py) * d[1]; s += (spec.ds || 0) * 8;
  const dl = (spec.dl || 0) * 8;
  const node = [px + d[0] * s + (-d[1]) * dl, py + d[1] * s + d[0] * dl];
  const h = h0 + (spec.dh || 0);
  const args = ['--main_dir', h.toFixed(3), '--minor_rel', (spec.minor_h - h).toFixed(3), '--node_px', `${node[0].toFixed(1)},${node[1].toFixed(1)}`,
    '--main', spec.main, ...(spec.main2 ? ['--main2', spec.main2] : []), '--minor', spec.minor, '--kap', String(spec.kap || 0), '--kapm', String(spec.kapm || 0), '--kapm2', String(spec.kapm2 ?? spec.kapm ?? 0)];
  for (const k of ['rf', 'rb', 'rfr', 'rbr', 'rfl', 'rbl']) if (spec[k] != null) args.push('--' + k, String(spec[k]));
  for (const k of ['style_main', 'style_main2', 'style_minor']) if (spec[k]) args.push('--' + k, JSON.stringify(spec[k]));
  if (spec.hand) args.push('--hand', spec.hand);
  const tag = (spec.tag || 'x') + name, OUT = resolve(o.out || process.env.OUT || resolve(SCR, 'r')); mkdirSync(OUT, { recursive: true });
  let r = spawnSync('node', [resolve(here, 'gen.mjs'), tag, '--out', OUT, ...args], { encoding: 'utf8' });
  if (r.status) throw new Error('gen: ' + r.stdout + r.stderr);
  let DATA = o.data || DATA0;
  if (spec.hand === 'right') { DATA = resolve(OUT, 'data_right'); rmSync(DATA, { recursive: true, force: true }); cpSync(DATA0, DATA, { recursive: true });
    const f = resolve(DATA, 'regions/uk/region.json'); writeFileSync(f, readFileSync(f, 'utf8').replace('"driving_side": "left"', '"driving_side": "right"')); }
  r = spawnSync(o.exe || EXE, ['--data', DATA, '--out', `${OUT}/${tag}.mesh`, '--layout', `${OUT}/${tag}.layout.json`], { encoding: 'utf8' });
  writeFileSync(`${OUT}/${tag}.export.log`, r.stdout + r.stderr); if (r.status) throw new Error('export: ' + r.stdout + r.stderr);
  return { name, tag, OUT, node, spec, mesh: `${OUT}/${tag}.mesh`, views: `${OUT}/${tag}.views.json` };
}
// Asphalt triangles of the export as a 0/1 mask in the photo frame (8 px per metre, node at spec node px, north up).
export function asphaltMask(p, w = 560, h = 560) {
  const view = JSON.parse(readFileSync(p.views, 'utf8'))[0], ox = view.target[0], oy = view.target[1];
  const off = JSON.parse(readFileSync(`${p.mesh}/export.json`, 'utf8')).origin_offset || [0, 0, 0]; // the obj files have this offset subtracted from the sim coordinates
  const txt = readFileSync(`${p.mesh}/${p.tag}_asphalt.obj`, 'utf8'), V = [], F = [];
  for (const ln of txt.split('\n')) { if (ln[0] === 'v' && ln[1] === ' ') { const t = ln.split(' '); V.push([w / 2 + (+t[1] + off[0] - ox) * 8, h / 2 - (+t[2] + off[1] - oy) * 8]); } else if (ln[0] === 'f') { const t = ln.split(' '); F.push([+t[1].split('/')[0] - 1, +t[2].split('/')[0] - 1, +t[3].split('/')[0] - 1]); } }
  const m = new Uint8Array(w * h);
  for (const [a, b, c] of F) { const A = V[a], B = V[b], C = V[c];
    const x0 = Math.max(0, Math.floor(Math.min(A[0], B[0], C[0]))), x1 = Math.min(w - 1, Math.ceil(Math.max(A[0], B[0], C[0]))), y0 = Math.max(0, Math.floor(Math.min(A[1], B[1], C[1]))), y1 = Math.min(h - 1, Math.ceil(Math.max(A[1], B[1], C[1])));
    const den = (B[1] - C[1]) * (A[0] - C[0]) + (C[0] - B[0]) * (A[1] - C[1]); if (Math.abs(den) < 1e-12) continue;
    for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) { const X = x + 0.5, Y = y + 0.5;
      const l1 = ((B[1] - C[1]) * (X - C[0]) + (C[0] - B[0]) * (Y - C[1])) / den, l2 = ((C[1] - A[1]) * (X - C[0]) + (A[0] - C[0]) * (Y - C[1])) / den, l3 = 1 - l1 - l2;
      if (l1 >= -1e-9 && l2 >= -1e-9 && l3 >= -1e-9) m[y * w + x] = 1; } }
  return m;
}
export function render(p) {
  const r = spawnSync('node', [resolve(ROOT, 'prototypes/mesh-view/render.mjs'), '--in', p.mesh, '--out', `${p.OUT}/${p.tag}`, '--views', p.views], { encoding: 'utf8', cwd: resolve(ROOT, 'prototypes/mesh-view') });
  writeFileSync(`${p.OUT}/${p.tag}.render.log`, r.stdout + r.stderr); if (r.status) throw new Error('render: ' + r.stdout + r.stderr);
  return `${p.OUT}/${p.tag}/${p.tag}_top.png`;
}
export function cleanup(p) { for (const f of [`${p.OUT}/${p.tag}.mesh`, `${p.OUT}/${p.tag}.layout.json`, `${p.OUT}/${p.tag}.views.json`, `${p.OUT}/${p.tag}.export.log`]) rmSync(f, { recursive: true, force: true }); }
