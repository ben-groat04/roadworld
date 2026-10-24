// Dimensioned sections ACROSS a tunnel portal from the grading dump (export_graded --dump): the headwall wing's top against the natural ground behind it.
//   node portalsheet.mjs --dump <dir> --name <scene> --out <png dir> --x <portal plane x> --y0 <y from> --y1 <y to> [--dir 1|-1]   (dir 1: the bore lies at x < plane)
// Panel A: height against y: natural (grey dashed), graded just in front of the plane (black), graded under the hill behind it (red), and the wall wings of the dump
//          (blue bars: top and zBot of every wall point on the plane; the top is the retained ground behind it plus wall_parapet).
// Panel B: height along the road (x relative to the plane) at the y of the tallest wing point: natural, graded, wing.
// Panel C: a table of every wing point: y, top, bottom, retained height, natural ground behind (one wall thickness back), top less natural, graded ground in front.
// It reads the wall points of the plan (ground.json "walls"), and the raster the render reads (ground.bin).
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
const px = +opt('--x'), ya = +opt('--y0'), yb = +opt('--y1'), dir = +opt('--dir', 1);
mkdirSync(outDir, { recursive: true });
const J = JSON.parse(readFileSync(join(dumpDir, 'ground.json'), 'utf8')), bin = readFileSync(join(dumpDir, 'ground.bin'));
const NT = J.nx * J.ny, ab = bin.buffer.slice(bin.byteOffset, bin.byteOffset + bin.length);
const nat = new Float32Array(ab, 0, NT), grd = new Float32Array(ab, NT * 4, NT);
const at = (a, x, y) => { const i = Math.round((x - J.x0) / J.res), j = Math.round((y - J.y0) / J.res); return a[j * J.nx + i]; };
const T = J.wall_thickness;
const wing = [];
for (const w of J.walls) for (const q of w.pts) if (Math.abs(q[0] - px) < 0.3 && q[1] >= ya - 0.01 && q[1] <= yb + 0.01) wing.push({ y: q[1], ret: q[2], bot: q[3], top: q[5] });
wing.sort((a, b) => a.y - b.y);
const front = px + dir * 1.0, behind = px - dir * 1.5;
const lineY = x => { const o = []; for (let y = ya; y <= yb + 1e-9; y += 0.5) o.push([y, at(nat, x, y), at(grd, x, y)]); return o; };
const tall = wing.reduce((m, w) => (w.ret - w.bot > (m ? m.ret - m.bot : -1) ? w : m), null);
const yw = tall ? tall.y : (ya + yb) / 2;
const lineX = y => { const o = []; for (let x = px - 20; x <= px + 20 + 1e-9; x += 0.5) o.push([x - px, at(nat, x, y), at(grd, x, y)]); return o; };
const W = 1500, PH = 400, rows = wing.length, TH = 60 + rows * 15, H = 2 * PH + TH + 40;
const svg = [`<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" font-family="sans-serif"><rect width="${W}" height="${H}" fill="#fff"/><text x="8" y="20" font-size="15" font-weight="bold">${name}: dimensioned sections across the tunnel portal at x = ${px} (metres; the bore lies at ${dir > 0 ? 'x below the plane' : 'x above the plane'})</text>`];
const panel = (n, title, xl, a, b, lines, extra) => {
  const oy = 30 + n * PH, pl = 50, pr = 12, pt = 40, pb = 50, pw = W - pl - pr, ph = PH - pt - pb;
  let zmin = 1e9, zmax = -1e9;
  for (const [l] of lines) for (const r of l) for (const v of [r[1], r[2]]) if (!Number.isNaN(v)) { zmin = Math.min(zmin, v); zmax = Math.max(zmax, v); }
  for (const e of extra) for (const v of [e.top, e.bot]) { zmin = Math.min(zmin, v); zmax = Math.max(zmax, v); }
  zmin = Math.floor(zmin) - 1; zmax = Math.ceil(zmax) + 1;
  const X = v => pl + (v - a) / (b - a) * pw, Y = z => oy + pt + (zmax - z) / (zmax - zmin) * ph;
  svg.push(`<text x="${pl}" y="${oy + 18}" font-size="13" font-weight="bold">${title}</text><rect x="${pl}" y="${oy + pt}" width="${pw}" height="${ph}" fill="none" stroke="#bbb"/>`);
  for (let z = Math.ceil(zmin); z <= zmax; z += 1) svg.push(`<line x1="${pl}" y1="${Y(z)}" x2="${pl + pw}" y2="${Y(z)}" stroke="#eee"/><text x="${pl - 6}" y="${Y(z) + 4}" font-size="10" text-anchor="end">${z}</text>`);
  const step = Math.max(1, Math.round((b - a) / 20));
  for (let v = Math.ceil(a); v <= b; v += step) svg.push(`<line x1="${X(v)}" y1="${oy + pt}" x2="${X(v)}" y2="${oy + pt + ph}" stroke="#eee"/><text x="${X(v)}" y="${oy + pt + ph + 14}" font-size="10" text-anchor="middle">${v}</text>`);
  svg.push(`<text x="${pl + pw / 2}" y="${oy + pt + ph + 32}" font-size="11" text-anchor="middle">${xl}</text>`);
  lines.forEach(([l, col, lab], k) => {
    let dn = '', dg = '';
    l.forEach((r, i) => { dn += (i ? 'L' : 'M') + X(r[0]).toFixed(1) + ' ' + Y(r[1]).toFixed(1); dg += (i ? 'L' : 'M') + X(r[0]).toFixed(1) + ' ' + Y(r[2]).toFixed(1); });
    if (k === 0) svg.push(`<path d="${dn}" fill="none" stroke="#888" stroke-width="1.4" stroke-dasharray="5 4"/>`);
    svg.push(`<path d="${dg}" fill="none" stroke="${col}" stroke-width="2.2"/><text x="${pl + 6 + k * 420}" y="${oy + pt + 14}" font-size="11" fill="${col}">${lab}</text>`);
  });
  extra.forEach(e => svg.push(`<line x1="${X(e.x)}" y1="${Y(e.top)}" x2="${X(e.x)}" y2="${Y(e.bot)}" stroke="#06c" stroke-width="3"/><circle cx="${X(e.x)}" cy="${Y(e.top)}" r="2.5" fill="#06c"/><circle cx="${X(e.x)}" cy="${Y(e.ret)}" r="2.5" fill="#e80"/>`));
};
panel(0, 'A  across the portal plane (height against y): wall top (blue dot = retained ground behind plus the parapet) and bottom against the natural ground (grey dashed); orange dot = retained ground', 'y (m)', ya, yb,
  [[lineY(front), '#000', `graded, x = ${front.toFixed(1)} (open cutting side)`], [lineY(behind), '#c33', `graded, x = ${behind.toFixed(1)} (under the hill: natural)`]], wing.map(w => ({ x: w.y, top: w.top, bot: w.bot, ret: w.ret })));
panel(1, `B  along the road at y = ${yw.toFixed(1)} (the tallest wing point): x relative to the portal plane`, 'x - plane (m)', -20, 20,
  [[lineX(yw), '#000', 'graded; natural dashed']], tall ? [{ x: 0, top: tall.top, bot: tall.bot, ret: tall.ret }] : []);
const ty = 30 + 2 * PH + 14;
svg.push(`<text x="50" y="${ty}" font-size="13" font-weight="bold">C  wing points on the plane (top = retained ground behind + parapet; read from the dump, not from the raster)</text>`);
svg.push(`<text x="50" y="${ty + 16}" font-size="11" font-family="monospace" style="white-space:pre">     y  retained   bottom   height   natural behind (${T} m back, nearest texel)      top   top - retained   graded in front</text>`);
wing.forEach((w, i) => {
  const nb = at(nat, px - dir * T, w.y), gf = at(grd, front, w.y);
  svg.push(`<text x="50" y="${ty + 32 + i * 15}" font-size="11" font-family="monospace" style="white-space:pre">${w.y.toFixed(1).padStart(6)} ${w.ret.toFixed(2).padStart(9)} ${w.bot.toFixed(2).padStart(8)} ${(w.ret - w.bot).toFixed(2).padStart(8)} ${nb.toFixed(2).padStart(24)} ${w.top.toFixed(2).padStart(8)} ${(w.top - w.ret).toFixed(2).padStart(15)} ${gf.toFixed(2).padStart(15)}</text>`);
});
svg.push('</svg>');
const browser = await (async () => { for (const o of [{ channel: 'msedge' }, { channel: 'chrome' }, {}]) { try { return await chromium.launch(o); } catch {} } })();
const page = await browser.newPage({ viewport: { width: W, height: H } });
await page.setContent('<body style="margin:0">' + svg.join('') + '</body>');
writeFileSync(join(outDir, `${name}_portalsections.png`), await page.screenshot({ type: 'png', clip: { x: 0, y: 0, width: W, height: H } }));
await browser.close();
console.log('wrote ' + join(outDir, `${name}_portalsections.png`) + `, ${wing.length} wing points`);
