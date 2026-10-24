// Dimensioned sections ALONG and ACROSS a free road end from the grading dump (export_graded --dump): natural (grey dashed) and graded (black) height
//   node endsheet.mjs --dump <dir> --name <scene> --out <png dir> --x <end plane x> --y0 <y from> --y1 <y to> [--yw <y of a line along the road to cut>]
// Panel A: height against y on the end plane (x = plane + 0.25 m, and x = plane - 0.25 m), with the step per 0.5 m texel marked where it exceeds 0.5 m.
// Panel B: height against x along the line y = yw from 20 m inside the plane to 20 m past it.
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
import { resolve, join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
import { createRequire } from 'node:module';
const here = dirname(fileURLToPath(import.meta.url)), require = createRequire(import.meta.url);
let chromium;
try { ({ chromium } = require('playwright-core')); } catch { ({ chromium } = require(resolve(here, '..', '..', 'road-draw', 'node_modules', 'playwright-core'))); }
const args = process.argv.slice(2);
const opt = (k, d) => { const i = args.indexOf(k); return i >= 0 ? args[i + 1] : d; };
const dumpDir = resolve(opt('--dump')), name = opt('--name'), outDir = resolve(opt('--out', '.'));
const px = +opt('--x'), ya = +opt('--y0'), yb = +opt('--y1'), yw = +opt('--yw', (ya + yb) / 2);
mkdirSync(outDir, { recursive: true });
const J = JSON.parse(readFileSync(join(dumpDir, 'ground.json'), 'utf8')), bin = readFileSync(join(dumpDir, 'ground.bin'));
const NT = J.nx * J.ny, ab = bin.buffer.slice(bin.byteOffset, bin.byteOffset + bin.length);
const nat = new Float32Array(ab, 0, NT), grd = new Float32Array(ab, NT * 4, NT);
const at = (a, x, y) => { const i = Math.round((x - J.x0) / J.res), j = Math.round((y - J.y0) / J.res); return a[j * J.nx + i]; };
const lineY = x => { const o = []; for (let y = ya; y <= yb + 1e-9; y += 0.5) o.push([y, at(nat, x, y), at(grd, x, y)]); return o; };
const lineX = y => { const o = []; for (let x = px - 20; x <= px + 20 + 1e-9; x += 0.5) o.push([x - px, at(nat, x, y), at(grd, x, y)]); return o; };
const panels = [
  { t: `A  along the end plane: x = ${px + 0.25} (past) and x = ${px - 0.25} (inside)`, xl: 'y (m)', a: ya, b: yb, ln: [[lineY(px + 0.25), '#000'], [lineY(px - 0.25), '#c33']] },
  { t: `B  along the road at y = ${yw}: x relative to the end plane (negative = inside)`, xl: 'x - plane (m)', a: -20, b: 20, ln: [[lineX(yw), '#000']] } ];
const W = 1500, PH = 420, H = panels.length * PH + 30;
const svg = [`<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" font-family="sans-serif"><rect width="${W}" height="${H}" fill="#fff"/><text x="8" y="20" font-size="15" font-weight="bold">${name}: dimensioned sections at the end plane (metres)</text>`];
panels.forEach((p, n) => {
  const oy = 30 + n * PH, pl = 50, pr = 12, pt = 40, pb = 50, pw = W - pl - pr, ph = PH - pt - pb;
  let zmin = 1e9, zmax = -1e9;
  for (const [l] of p.ln) for (const r of l) for (const v of [r[1], r[2]]) if (!Number.isNaN(v)) { zmin = Math.min(zmin, v); zmax = Math.max(zmax, v); }
  zmin = Math.floor(zmin) - 1; zmax = Math.ceil(zmax) + 1;
  const X = v => pl + (v - p.a) / (p.b - p.a) * pw, Y = z => oy + pt + (zmax - z) / (zmax - zmin) * ph;
  svg.push(`<text x="${pl}" y="${oy + 18}" font-size="13" font-weight="bold">${p.t}</text><rect x="${pl}" y="${oy + pt}" width="${pw}" height="${ph}" fill="none" stroke="#bbb"/>`);
  for (let z = Math.ceil(zmin); z <= zmax; z += 1) svg.push(`<line x1="${pl}" y1="${Y(z)}" x2="${pl + pw}" y2="${Y(z)}" stroke="#eee"/><text x="${pl - 6}" y="${Y(z) + 4}" font-size="10" text-anchor="end">${z}</text>`);
  const step = Math.max(1, Math.round((p.b - p.a) / 20));
  for (let v = Math.ceil(p.a); v <= p.b; v += step) svg.push(`<line x1="${X(v)}" y1="${oy + pt}" x2="${X(v)}" y2="${oy + pt + ph}" stroke="#eee"/><text x="${X(v)}" y="${oy + pt + ph + 14}" font-size="10" text-anchor="middle">${v}</text>`);
  svg.push(`<text x="${pl + pw / 2}" y="${oy + pt + ph + 32}" font-size="11" text-anchor="middle">${p.xl}</text>`);
  for (const [l, col] of p.ln) {
    let dn = '', dg = '';
    l.forEach((r, i) => { dn += (i ? 'L' : 'M') + X(r[0]).toFixed(1) + ' ' + Y(r[1]).toFixed(1); dg += (i ? 'L' : 'M') + X(r[0]).toFixed(1) + ' ' + Y(r[2]).toFixed(1); });
    svg.push(`<path d="${dn}" fill="none" stroke="#888" stroke-width="1.4" stroke-dasharray="5 4"/><path d="${dg}" fill="none" stroke="${col}" stroke-width="2.2"/>`);
    for (let i = 1; i < l.length; i++) { const st = Math.abs(l[i][2] - l[i - 1][2]); if (st > 0.5) svg.push(`<text x="${X(l[i][0]) + 3}" y="${Y(Math.max(l[i][2], l[i - 1][2])) - 4}" font-size="10" fill="${col}">step ${st.toFixed(2)} at ${l[i][0].toFixed(1)}</text>`); }
  }
});
svg.push('</svg>');
const browser = await (async () => { for (const o of [{ channel: 'msedge' }, { channel: 'chrome' }, {}]) { try { return await chromium.launch(o); } catch {} } })();
const page = await browser.newPage({ viewport: { width: W, height: H } });
await page.setContent('<body style="margin:0">' + svg.join('') + '</body>');
writeFileSync(join(outDir, `${name}_endsections.png`), await page.screenshot({ type: 'png', clip: { x: 0, y: 0, width: W, height: H } }));
await browser.close();
console.log('wrote ' + join(outDir, `${name}_endsections.png`));
