// go.mjs <case> [key=value ...]  : one T-junction case at the photo's framing (node port of round 4's go.py + run.sh).
//   projects the node onto the photo's main-road axis (spec.json), writes the layout (gen.mjs), exports the mesh
//   (build/sim_core/tools/export_mesh.exe) and renders the top-down view (prototypes/mesh-view/render.mjs).
//   keys override spec.json fields (json values), e.g.  node go.mjs 90 rf=6 rb=30 tag='"t"'   ;  hand=right mirrors the data.
//   spec.wear (or wear=4 on the command line) = MarkingParams::wear_scale: paint weight (1 = region default, ~4 = old minor road); the render fades the paint by its wear.
//   env: SCR (scratch dir), EXE (export_mesh.exe), DATA (data dir)
import { readFileSync, writeFileSync, mkdirSync, cpSync, rmSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
import { resolve, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
const here = dirname(fileURLToPath(import.meta.url));
const ROOT = resolve(here, '..', '..', '..');
const SCR = process.env.SCR || resolve(ROOT, '..', '..', 'roadworld-scratch', 'tjunction8');
const EXE = process.env.EXE || resolve(ROOT, 'build', 'sim_core', 'tools', 'export_mesh.exe');
const DATA0 = process.env.DATA || resolve(ROOT, 'data');
const name = process.argv[2];
const spec = JSON.parse(readFileSync(resolve(here, 'spec.json'), 'utf8'))[name];
if (!spec) { console.error('no case', name); process.exit(2); }
for (const kv of process.argv.slice(3)) { const i = kv.indexOf('='); const k = kv.slice(0, i), v = kv.slice(i + 1); try { spec[k] = JSON.parse(v); } catch { spec[k] = v; } }
const [px, py, h0] = spec.axis; const hr = h0 * Math.PI / 180, d = [Math.cos(hr), -Math.sin(hr)];
const [nx, ny] = spec.node; let s = (nx - px) * d[0] + (ny - py) * d[1]; s += (spec.ds || 0) * 8;
const dl = (spec.dl || 0) * 8;
const node = [px + d[0] * s + (-d[1]) * dl, py + d[1] * s + d[0] * dl];
const h = h0 + (spec.dh || 0);
const args = ['--main_dir', (h).toFixed(3), '--minor_rel', (spec.minor_h - h).toFixed(3), '--node_px', `${node[0].toFixed(1)},${node[1].toFixed(1)}`,
  '--main', spec.main, ...(spec.main2 ? ['--main2', spec.main2] : []), '--minor', spec.minor, '--kap', String(spec.kap || 0), '--kapm', String(spec.kapm || 0), '--kapm2', String(spec.kapm2 ?? spec.kapm ?? 0)];
if (spec.rf != null) args.push('--rf', String(spec.rf));
if (spec.rb != null) args.push('--rb', String(spec.rb));
if (spec.rfr != null) args.push('--rfr', String(spec.rfr));
if (spec.rbr != null) args.push('--rbr', String(spec.rbr));
if (spec.rfl != null) args.push('--rfl', String(spec.rfl));
if (spec.rbl != null) args.push('--rbl', String(spec.rbl));
for (const k of ['style_main', 'style_main2', 'style_minor']) if (spec[k]) args.push('--' + k, JSON.stringify(spec[k]));
if (spec.hand) args.push('--hand', spec.hand);
const tag = (spec.tag || 'x') + name;
const OUT = resolve(process.env.OUT || resolve(SCR, 'r')); mkdirSync(OUT, { recursive: true });
let r = spawnSync('node', [resolve(here, 'gen.mjs'), tag, '--out', OUT, ...args], { encoding: 'utf8' });
if (r.status) { console.error(r.stdout, r.stderr); process.exit(1); }
let DATA = DATA0;
if (spec.hand === 'right') { DATA = resolve(OUT, 'data_right'); rmSync(DATA, { recursive: true, force: true }); cpSync(DATA0, DATA, { recursive: true });
  const f = resolve(DATA, 'regions/uk/region.json'); writeFileSync(f, readFileSync(f, 'utf8').replace('"driving_side": "left"', '"driving_side": "right"')); }
r = spawnSync(EXE, [...(spec.wear != null ? ['--wear_scale', String(spec.wear)] : []), '--data', DATA, '--out', `${OUT}/${tag}.mesh`, '--layout', `${OUT}/${tag}.layout.json`], { encoding: 'utf8' });
writeFileSync(`${OUT}/${tag}.export.log`, r.stdout + r.stderr); if (r.status) { console.error(r.stdout, r.stderr); process.exit(1); }
r = spawnSync('node', [resolve(ROOT, 'prototypes/mesh-view/render.mjs'), '--in', `${OUT}/${tag}.mesh`, '--out', `${OUT}/${tag}`, '--views', `${OUT}/${tag}.views.json`], { encoding: 'utf8', cwd: resolve(ROOT, 'prototypes/mesh-view') });
writeFileSync(`${OUT}/${tag}.render.log`, r.stdout + r.stderr); if (r.status) { console.error(r.stdout, r.stderr); process.exit(1); }
const REF = process.env.REF || 'C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/';
const png = `${OUT}/${tag}/${tag}_top.png`, res = { png, node, name };
if (!process.env.NOSCORE) {  // the one scoring tool: outline.mjs against the independent photo trace (traces_photo.json)
  const { asphaltMask } = await import('./lib.mjs'), { outlineStats } = await import('./outline.mjs');
  const m = asphaltMask({ views: `${OUT}/${tag}.views.json`, mesh: `${OUT}/${tag}.mesh`, tag }), st = outlineStats(name, m, node); res.overlap = st.iou; res.edges = st.edges;
}
writeFileSync(`${OUT}/${tag}.info.json`, JSON.stringify(res)); console.log(JSON.stringify(res));
