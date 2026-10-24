// outline.mjs <case>... [--set key=val,...] [--out dir] [--grid]
//   Hand-traced PHOTO outline of the asphalt of each case (outlines.json: edges in photo pixels, 8 px = 1 m, read off the 12.5 cm orthophoto
//   with the gridded enhanced crop, see gridcrop.py / enh.py) against the asphalt the sim builds for the case (same camera as the photo).
//   Prints per edge: mean, RMS, max distance (m) from the traced points to the outline of the render's asphalt, signed mean (+ = the render has more
//   asphalt), and the whole-view overlap (IoU of the traced polygon with the render's asphalt inside a disc of radius `win` px around the node).
//   Edges with "frame": true are cuts of the polygon at the disc edge: closed with them, not scored.
//   --out dir writes <case>_outline.png: the enhanced photo, traced polygon magenta, render outline cyan.
import { prepare, asphaltMask, cleanup, REF } from './lib.mjs';
import { decode, encode } from './png.mjs';
import { readFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
const here = dirname(fileURLToPath(import.meta.url)), O = JSON.parse(readFileSync(resolve(here, 'traces_photo.json'), 'utf8'));
const a = process.argv.slice(2), opt = k => { const i = a.indexOf(k); return i >= 0 ? a[i + 1] : null; };
const si = a.indexOf('--set');
const cases = a.filter((x, i) => !x.startsWith('--') && !x.startsWith('-') && !(i > 0 && a[i - 1].startsWith('--')));
const ov = si >= 0 ? Object.fromEntries(a[si + 1].split(',').map(p => p.split('=')).map(([k, v]) => [k, JSON.parse(v)])) : {};
const W = 560, H = 560;
function inside(poly, x, y) { let c = false; for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) { const [xi, yi] = poly[i], [xj, yj] = poly[j]; if ((yi > y) !== (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi) c = !c; } return c; }
export function outlineStats(c, mask, node) {
  const o = O[c], poly = [], win = o.win || 190;
  for (const e of o.edges) for (const p of e.pts) poly.push(p);
  const bnd = [];
  for (let y = 1; y < H - 1; y++) for (let x = 1; x < W - 1; x++) if (mask[y * W + x] && (!mask[y * W + x - 1] || !mask[y * W + x + 1] || !mask[(y - 1) * W + x] || !mask[(y + 1) * W + x])) bnd.push([x, y]);
  const edges = {};
  for (const e of o.edges) {
    if (e.frame || e.hidden) continue;
    const ds = [], sg = [];
    for (let k = 0; k + 1 < e.pts.length; k++) {
      const [x0, y0] = e.pts[k], [x1, y1] = e.pts[k + 1], n = Math.max(1, Math.round(Math.hypot(x1 - x0, y1 - y0) / 2));
      for (let t = 0; t <= n; t++) { if (k + 1 < e.pts.length - 1 && t === n) continue;
        const px = x0 + (x1 - x0) * t / n, py = y0 + (y1 - y0) * t / n;
        if (Math.hypot(px - node[0], py - node[1]) > win) continue;
        let best = 1e9; for (const [bx, by] of bnd) { const d = (bx - px) ** 2 + (by - py) ** 2; if (d < best) best = d; }
        const d = Math.sqrt(best) / 8, ix = Math.round(px), iy = Math.round(py), ins = ix >= 0 && iy >= 0 && ix < W && iy < H && mask[iy * W + ix];
        ds.push(d); sg.push(ins ? d : -d); } }
    if (!ds.length) continue;
    const mean = v => v.reduce((s, q) => s + q, 0) / v.length;
    edges[e.n] = { mean: +mean(ds).toFixed(2), rms: +Math.sqrt(mean(ds.map(v => v * v))).toFixed(2), max: +Math.max(...ds).toFixed(2), signed: +mean(sg).toFixed(2), n: ds.length };
  }
  // "halfplane" edges (a cut along a painted centre line where the far edge of the road is hidden by shadow): only pixels on the polygon's side of the line count
  let cx = 0, cy = 0; for (const [x, y] of poly) cx += x / poly.length, cy += y / poly.length;
  const hp = o.edges.filter(e => e.halfplane).map(e => { const [a, b] = [e.pts[0], e.pts[e.pts.length - 1]], s0 = Math.sign((b[0] - a[0]) * (cy - a[1]) - (b[1] - a[1]) * (cx - a[0])); return (x, y) => Math.sign((b[0] - a[0]) * (y - a[1]) - (b[1] - a[1]) * (x - a[0])) === s0; });
  let I = 0, U = 0;
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) { if ((x - node[0]) ** 2 + (y - node[1]) ** 2 > win * win) continue;
    if (hp.some(f => !f(x + 0.5, y + 0.5))) continue;
    const p = inside(poly, x + 0.5, y + 0.5), r = mask[y * W + x]; if (p && r) I++; if (p || r) U++; }
  return { iou: +(I / Math.max(1, U)).toFixed(3), edges };
}
if (process.argv[1] && process.argv[1].endsWith('outline.mjs')) for (const c of cases) {
  const p = prepare(c, { ...ov, tag: 'o' }), m = asphaltMask(p);
  if (opt('--out')) { const im = { w: W, h: H, data: new Uint8Array(W * H * 4) }; for (let i = 0; i < W * H; i++) im.data.set([m[i] * 255, m[i] * 255, m[i] * 255, 255], i * 4); encode(`${opt('--out')}/${c}_mask.png`, im); }
  if (!O[c]) { console.log(c, 'no outline; mask written'); cleanup(p); continue; }
  const st = outlineStats(c, m, p.node);
  console.log(c, 'IoU', st.iou, 'worst edge max', Math.max(...Object.values(st.edges).map(e => e.max)), JSON.stringify(st.edges));
  if (opt('--out')) {
    const P = decode(REF + p.spec.photo), bx = opt('--box') ? opt('--box').split(',').map(Number) : null, z = +(opt('--z') || 2), win = O[c].win || 190, x0 = bx ? bx[0] : Math.max(0, Math.round(p.node[0] - win - 20)), y0 = bx ? bx[1] : Math.max(0, Math.round(p.node[1] - win - 20));
    const w = bx ? bx[2] - bx[0] : Math.min(W, Math.round(p.node[0] + win + 20)) - x0, h = bx ? bx[3] - bx[1] : Math.min(H, Math.round(p.node[1] + win + 20)) - y0, img = { w: w * z, h: h * z, data: new Uint8Array(w * z * h * z * 4) };
    for (let Y = 0; Y < h * z; Y++) for (let X = 0; X < w * z; X++) { const i = (Math.min(P.h - 1, y0 + (Y / z | 0)) * P.w + Math.min(P.w - 1, x0 + (X / z | 0))) * 4; const o = (Y * w * z + X) * 4;
      for (let k = 0; k < 3; k++) img.data[o + k] = Math.min(255, Math.round(255 * Math.pow(P.data[i + k] / 255, 0.7) * 1.15)); img.data[o + 3] = 255; }
    const set = (X, Y, col) => { if (X >= 0 && Y >= 0 && X < w * z && Y < h * z) img.data.set([...col, 255], (Y * w * z + X) * 4); };
    for (let y = 1; y < H - 1; y++) for (let x = 1; x < W - 1; x++) if (m[y * W + x] && (!m[y * W + x - 1] || !m[y * W + x + 1] || !m[(y - 1) * W + x] || !m[(y + 1) * W + x])) set(Math.round((x - x0) * z), Math.round((y - y0) * z), [0, 255, 255]);
    for (const e of O[c].edges) for (let k = 0; k + 1 < e.pts.length; k++) { const [ax, ay] = e.pts[k], [bx, by] = e.pts[k + 1], n = Math.ceil(Math.hypot(bx - ax, by - ay) * z);
      for (let t = 0; t <= n; t++) set(Math.round((ax + (bx - ax) * t / n - x0) * z), Math.round((ay + (by - ay) * t / n - y0) * z), e.frame ? [255, 255, 0] : [255, 40, 255]); }
    encode(`${opt('--out')}/${c}_outline.png`, img);
  }
  cleanup(p);
}
