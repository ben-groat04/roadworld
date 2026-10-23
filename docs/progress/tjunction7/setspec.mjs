// setspec.mjs <case> key=json ...  : writes fields of spec.json for one case (then run makelayouts.mjs). e.g. node setspec.mjs 91 dl=-1.85 'style_main={"lane_width_m":2.2}'
import { readFileSync, writeFileSync } from 'node:fs';
import { resolve, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
const f = resolve(dirname(fileURLToPath(import.meta.url)), 'spec.json'), s = JSON.parse(readFileSync(f, 'utf8')), c = process.argv[2];
for (const kv of process.argv.slice(3)) { const i = kv.indexOf('='); s[c][kv.slice(0, i)] = JSON.parse(kv.slice(i + 1)); }
writeFileSync(f, JSON.stringify(s, null, 1));
