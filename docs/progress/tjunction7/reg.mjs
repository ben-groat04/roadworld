// reg.mjs <case> [render.png] [--win 150]   Registration of the render's main road on the photo, from the PAINT (not the hedge-polluted mask).
//   White paint = top-hat of the brightness (pixel minus the 21x21 box mean, clipped at 0..40), blurred 1 px, in both images; the photo's map is
//   moved across the render's by a lateral shift dl (m, perpendicular to the main axis) and a rotation dh (deg, about the node) and the normalised
//   correlation is scored inside the band of the main road (|lateral| < 8 m) outside a disc of --win px around the node (the mouth: its paint differs).
//   Prints the shift that best matches: apply the OPPOSITE to the render camera (spec.json dl / dh). Pure node.
import { readFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { decode, resizeNearest } from './png.mjs';
const here = dirname(fileURLToPath(import.meta.url));
const REF = process.env.REF || 'C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/';
export function tophat(img) {
  const { w, h, data } = img, g = new Float32Array(w * h), out = new Float32Array(w * h);
  for (let i = 0; i < w * h; i++) g[i] = (data[i * 4] + data[i * 4 + 1] + data[i * 4 + 2]) / 3;
  const r = 10, integ = new Float64Array((w + 1) * (h + 1));
  for (let y = 0; y < h; y++) { let row = 0; for (let x = 0; x < w; x++) { row += g[y * w + x]; integ[(y + 1) * (w + 1) + x + 1] = integ[y * (w + 1) + x + 1] + row; } }
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const x0 = Math.max(0, x - r), x1 = Math.min(w, x + r + 1), y0 = Math.max(0, y - r), y1 = Math.min(h, y + r + 1);
    const s = integ[y1 * (w + 1) + x1] - integ[y0 * (w + 1) + x1] - integ[y1 * (w + 1) + x0] + integ[y0 * (w + 1) + x0], m = s / ((x1 - x0) * (y1 - y0));
    out[y * w + x] = Math.min(40, Math.max(0, g[y * w + x] - m - 4));
  }
  // blur 1 px (3x3 binomial)
  const o2 = new Float32Array(w * h);
  for (let y = 1; y < h - 1; y++) for (let x = 1; x < w - 1; x++) o2[y * w + x] = (4 * out[y * w + x] + 2 * (out[y * w + x - 1] + out[y * w + x + 1] + out[(y - 1) * w + x] + out[(y + 1) * w + x]) + out[(y - 1) * w + x - 1] + out[(y - 1) * w + x + 1] + out[(y + 1) * w + x - 1] + out[(y + 1) * w + x + 1]) / 16;
  return o2;
}
export function register(spec, node, photoPath, rendPath, win = 150) {
  const P = decode(photoPath); let R = decode(rendPath); if (R.w !== P.w) R = resizeNearest(R, P.w, P.h);
  const w = P.w, h = P.h, A = tophat(P), B = tophat(R), hr = spec.axis[2] * Math.PI / 180, d = [Math.cos(hr), -Math.sin(hr)], n = [-d[1], d[0]];
  const pts = [];
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const dx = x - node[0], dy = y - node[1], lat = (dx * n[0] + dy * n[1]) / 8;
    const along = (dx * d[0] + dy * d[1]) / 8;
    if (Math.abs(lat) < 8 && Math.abs(along) < 38 && dx * dx + dy * dy > win * win) pts.push([x, y, dx, dy]); }
  const samp = (M, x, y) => { const x0 = Math.floor(x), y0 = Math.floor(y); if (x0 < 0 || y0 < 0 || x0 + 1 >= w || y0 + 1 >= h) return 0; const fx = x - x0, fy = y - y0;
    return M[y0 * w + x0] * (1 - fx) * (1 - fy) + M[y0 * w + x0 + 1] * fx * (1 - fy) + M[(y0 + 1) * w + x0] * (1 - fx) * fy + M[(y0 + 1) * w + x0 + 1] * fx * fy; };
  let sbb = 0; for (const [x, y] of pts) sbb += B[y * w + x] ** 2;
  const score = (dl, dh) => { // photo point that lands on render pixel p: rotate p about the node by -dh, move by -dl along n
    const c = Math.cos(-dh * Math.PI / 180), s = Math.sin(-dh * Math.PI / 180); let sab = 0, saa = 0;
    for (const [x, y, dx, dy] of pts) { const rx = dx * c - dy * s, ry = dx * s + dy * c, qx = node[0] + rx - n[0] * dl * 8, qy = node[1] + ry - n[1] * dl * 8, a = samp(A, qx, qy); sab += a * B[y * w + x]; saa += a * a; }
    return sab / Math.sqrt(Math.max(saa, 1e-9) * Math.max(sbb, 1e-9)); };
  let best = { s: -1 }; const base = score(0, 0);
  for (let dl = -4; dl <= 4.001; dl += 0.25) for (let dh = -4; dh <= 4.001; dh += 0.5) { const s = score(dl, dh); if (s > best.s) best = { s, dl, dh }; }
  for (let dl = best.dl - 0.25; dl <= best.dl + 0.251; dl += 0.05) for (let dh = best.dh - 0.5; dh <= best.dh + 0.501; dh += 0.1) { const s = score(dl, dh); if (s > best.s) best = { s, dl, dh }; }
  return { base: +base.toFixed(3), best: +best.s.toFixed(3), dl_m: +best.dl.toFixed(2), dh_deg: +best.dh.toFixed(1), pixels: pts.length };
}
if (process.argv[1] && /(^|[/\\])reg\.mjs$/.test(process.argv[1])) {
  const a = process.argv.slice(2), spec = JSON.parse(readFileSync(resolve(here, 'spec.json'), 'utf8'))[a[0]];
  const info = JSON.parse(readFileSync(a[1], 'utf8')); // go.mjs output line saved as json: {png,node}
  console.log(a[0], JSON.stringify(register(spec, info.node, REF + spec.photo, info.png)));
}
