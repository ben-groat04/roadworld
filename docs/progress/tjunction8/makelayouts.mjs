// makelayouts.mjs : writes the nine photo-case layouts (data/layouts/photo_cases/aerial_<n>.layout.json) from spec.json with gen.mjs,
// the same arguments go.mjs uses. The tests in tests/test_tjunction6.cpp load them. Run after any spec.json change.
import { readFileSync, mkdirSync, unlinkSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
import { resolve, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
const here = dirname(fileURLToPath(import.meta.url)), ROOT = resolve(here, '..', '..', '..');
const specs = JSON.parse(readFileSync(resolve(here, 'spec.json'), 'utf8'));
const OUT = resolve(ROOT, 'data', 'layouts', 'photo_cases'); mkdirSync(OUT, { recursive: true });
for (const name of Object.keys(specs)) {
  if (!/^\d+$/.test(name)) continue;
  const spec = specs[name];
  const [px, py, h0] = spec.axis; const hr = h0 * Math.PI / 180, d = [Math.cos(hr), -Math.sin(hr)];
  const h = h0 + (spec.dh || 0);
  const args = ['--main_dir', h.toFixed(3), '--minor_rel', (spec.minor_h - h).toFixed(3), '--main', spec.main, ...(spec.main2 ? ['--main2', spec.main2] : []), '--minor', spec.minor, '--kap', String(spec.kap || 0), '--kapm', String(spec.kapm || 0), '--kapm2', String(spec.kapm2 ?? spec.kapm ?? 0)];
  for (const k of ['rf', 'rb', 'rfr', 'rbr', 'rfl', 'rbl']) if (spec[k] != null) args.push('--' + k, String(spec[k]));
  for (const k of ['style_main', 'style_main2', 'style_minor']) if (spec[k]) args.push('--' + k, JSON.stringify(spec[k]));
  if (spec.hand) args.push('--hand', spec.hand);
  const r = spawnSync('node', [resolve(here, 'gen.mjs'), 'aerial_' + name, '--out', OUT, ...args], { encoding: 'utf8' });
  if (r.status) { console.error(r.stdout, r.stderr); process.exit(1); }
  unlinkSync(resolve(OUT, 'aerial_' + name + '.views.json'));  // gen.mjs also writes a camera file; the tests do not use it
  console.log(r.stdout.trim());
}
