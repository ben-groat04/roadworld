// trace.mjs <case> <render.png> [--out overlay.png] [--zoom 3]
//   Distance in metres from the hand-read kerb traces of the photo (traces.json) to the outline of the render's asphalt (same camera,
//   8 px = 1 m). Prints per trace: mean, RMS, max distance, and the signed mean (+ = the render has MORE asphalt than the photo there).
//   --out writes the photo crop with the trace in magenta and the render's asphalt outline in cyan.
//   Pure node (png.mjs). The numbers are reproducible: same traces.json, same render.
import { readFileSync } from 'node:fs';
import { decode, encode } from './png.mjs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
const here = dirname(fileURLToPath(import.meta.url));
const REF = process.env.REF || 'C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/';
export function renderMask(path, w, h) {
  const R = decode(path); const m = new Uint8Array(w * h);
  const sx = R.w / w, sy = R.h / h;
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const i = (Math.floor(y * sy) * R.w + Math.floor(x * sx)) * 4; m[y * w + x] = (R.data[i] - R.data[i + 2]) < 18 ? 1 : 0; }
  return m;
}
export function traceStats(spec, mask, w, h) {
  // boundary pixels of the mask
  const bnd = [];
  for (let y = 1; y < h - 1; y++) for (let x = 1; x < w - 1; x++) if (mask[y * w + x] && (!mask[y * w + x - 1] || !mask[y * w + x + 1] || !mask[(y - 1) * w + x] || !mask[(y + 1) * w + x])) bnd.push([x, y]);
  const [x0, y0, z] = spec.crop, out = {};
  for (const [name, pts] of Object.entries(spec.traces)) {
    const ds = [], sg = [];
    for (const [sx, sy] of pts) {
      const px = x0 + sx / z, py = y0 + sy / z; let best = 1e9;
      for (const [bx, by] of bnd) { const d = (bx - px) ** 2 + (by - py) ** 2; if (d < best) best = d; }
      const d = Math.sqrt(best) / 8, ix = Math.round(px), iy = Math.round(py);
      const inside = ix >= 0 && iy >= 0 && ix < w && iy < h && mask[iy * w + ix];
      ds.push(d); sg.push(inside ? d : -d); // trace point inside the render's asphalt: the render has more asphalt than the photo there
    }
    const mean = a => a.reduce((s, v) => s + v, 0) / a.length;
    out[name] = { mean: +mean(ds).toFixed(2), rms: +Math.sqrt(mean(ds.map(v => v * v))).toFixed(2), max: +Math.max(...ds).toFixed(2), signed: +mean(sg).toFixed(2), n: ds.length };
  }
  return out;
}
if (process.argv[1] && process.argv[1].endsWith('trace.mjs')) {
  const a = process.argv.slice(2), opt = (k, d) => { const i = a.indexOf(k); return i >= 0 ? a[i + 1] : d; };
  const T = JSON.parse(readFileSync(resolve(here, 'traces.json'), 'utf8')), spec = T[a[0]];
  const spc = JSON.parse(readFileSync(resolve(here, 'spec.json'), 'utf8'))[a[0]];
  const P = decode(REF + spc.photo), mask = renderMask(a[1], P.w, P.h), st = traceStats(spec, mask, P.w, P.h);
  console.log(a[0], JSON.stringify(st));
  if (opt('--out')) {
    const z = +opt('--zoom', 3), [x0, y0, cz] = spec.crop, cw = 900 / cz, W = Math.round(cw * z), img = { w: W, h: W, data: new Uint8Array(W * W * 4) };
    const set = (X, Y, c) => { if (X >= 0 && Y >= 0 && X < W && Y < W) img.data.set([...c, 255], (Y * W + X) * 4); };
    for (let Y = 0; Y < W; Y++) for (let X = 0; X < W; X++) { const px = Math.min(P.w - 1, Math.max(0, Math.round(x0 + X / z))), py = Math.min(P.h - 1, Math.max(0, Math.round(y0 + Y / z))); const i = (py * P.w + px) * 4; set(X, Y, [P.data[i], P.data[i + 1], P.data[i + 2]]); }
    for (let y = 1; y < P.h - 1; y++) for (let x = 1; x < P.w - 1; x++) if (mask[y * P.w + x] && (!mask[y * P.w + x - 1] || !mask[y * P.w + x + 1] || !mask[(y - 1) * P.w + x] || !mask[(y + 1) * P.w + x])) {
      const X = Math.round((x - x0) * z), Y = Math.round((y - y0) * z); for (let u = 0; u < 2; u++) for (let v = 0; v < 2; v++) set(X + u, Y + v, [0, 255, 255]); }
    for (const pts of Object.values(spec.traces)) for (let k = 0; k < pts.length; k++) { const X = Math.round(pts[k][0] / cz * z), Y = Math.round(pts[k][1] / cz * z); for (let u = -2; u <= 2; u++) for (let v = -2; v <= 2; v++) set(X + u, Y + v, [255, 0, 255]); }
    encode(opt('--out'), img);
  }
}
