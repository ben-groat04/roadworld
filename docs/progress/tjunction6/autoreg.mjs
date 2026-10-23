// autoreg.mjs <case> ...   iterate go.mjs + reg.mjs and write the corrected dl (m) and dh (deg) into spec.json until the paint correlation peaks at 0, 0.
import { spawnSync } from 'node:child_process';
import { readFileSync, writeFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { register } from './reg.mjs';
const here = dirname(fileURLToPath(import.meta.url));
const REF = process.env.REF || 'C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/';
const SCR = process.env.SCR || resolve(here, '..', '..', '..', '..', '..', 'roadworld-scratch', 'tjunction6');
for (const name of process.argv.slice(2)) {
  for (let it = 0; it < 4; it++) {
    const specs = JSON.parse(readFileSync(resolve(here, 'spec.json'), 'utf8')), spec = specs[name];
    const r = spawnSync('node', [resolve(here, 'go.mjs'), name, 'tag="r"'], { encoding: 'utf8', env: { ...process.env, NOIOU: '1' } });
    const info = JSON.parse(readFileSync(`${SCR}/r/r${name}.info.json`, 'utf8'));
    const g = register(spec, info.node, REF + spec.photo, info.png);
    console.log(name, 'iter', it, 'dl', spec.dl || 0, 'dh', spec.dh || 0, '->', JSON.stringify(g));
    if (Math.abs(g.dl_m) < 0.1 && Math.abs(g.dh_deg) < 0.15) break;
    spec.dl = +((spec.dl || 0) - g.dl_m).toFixed(2); spec.dh = +((spec.dh || 0) + g.dh_deg).toFixed(2);
    writeFileSync(resolve(here, 'spec.json'), JSON.stringify(specs, null, 1));
  }
}
