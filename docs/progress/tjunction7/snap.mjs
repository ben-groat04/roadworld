// snap.mjs [--in outlines_rough.json] [--out outlines.json] [case...]
//   Refines the hand-read rough outline of each case (outlines_rough.json: edges in photo px) onto the photo itself: every 3 px along an edge the
//   point moves along the outward normal (+-8 px) to the strongest asphalt-to-vegetation step of the gamma-lifted photo (green excess G - max(R, B),
//   smoothed 1.2 px), the offsets are median-filtered along the edge, and an edge marked "line": true is replaced by a trimmed least-squares line
//   through its snapped points. Edges marked "frame": true (cuts of the polygon) and "keep": true (no snapping) are copied. The snap shift (mean and
//   max, px) is printed per edge so a wrong rough reading shows. Reproducible: same rough file and photo, same outline.
import { decode } from './png.mjs';
import { readFileSync, writeFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
const here = dirname(fileURLToPath(import.meta.url)), REF = process.env.REF || 'C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/';
const a = process.argv.slice(2), opt = (k, d) => { const i = a.indexOf(k); return i >= 0 ? a[i + 1] : d; };
const rough = JSON.parse(readFileSync(resolve(here, opt('--in', 'outlines_rough.json')), 'utf8')), spec = JSON.parse(readFileSync(resolve(here, 'spec.json'), 'utf8'));
let outp = {}; try { outp = JSON.parse(readFileSync(resolve(here, opt('--out', 'outlines.json')), 'utf8')); } catch {}
const only = a.filter((x, i) => !x.startsWith('--') && a[i - 1] !== '--in' && a[i - 1] !== '--out');
function inside(poly, x, y) { let c = false; for (let i = 0, j = poly.length - 1; i < poly.length; j = i++) { const [xi, yi] = poly[i], [xj, yj] = poly[j]; if ((yi > y) !== (yj > y) && x < (xj - xi) * (y - yi) / (yj - yi) + xi) c = !c; } return c; }
function field(P) {
  const w = P.w, h = P.h, g = new Float32Array(w * h);
  for (let i = 0; i < w * h; i++) { const f = c => 255 * Math.pow(P.data[i * 4 + c] / 255, 0.6); g[i] = f(1) - Math.max(f(0), f(2)); }
  const k = [0.1, 0.2, 0.4, 0.2, 0.1], t = new Float32Array(w * h), o = new Float32Array(w * h);
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { let s = 0; for (let u = -2; u <= 2; u++) s += k[u + 2] * g[y * w + Math.min(w - 1, Math.max(0, x + u))]; t[y * w + x] = s; }
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { let s = 0; for (let u = -2; u <= 2; u++) s += k[u + 2] * t[Math.min(h - 1, Math.max(0, y + u)) * w + x]; o[y * w + x] = s; }
  return { w, h, v: o, at(x, y) { x = Math.min(w - 1.001, Math.max(0, x)); y = Math.min(h - 1.001, Math.max(0, y)); const ix = x | 0, iy = y | 0, fx = x - ix, fy = y - iy;
    return o[iy * w + ix] * (1 - fx) * (1 - fy) + o[iy * w + ix + 1] * fx * (1 - fy) + o[(iy + 1) * w + ix] * (1 - fx) * fy + o[(iy + 1) * w + ix + 1] * fx * fy; } };
}
const median = v => { const s = [...v].sort((p, q) => p - q); return s[s.length >> 1]; };
for (const c of Object.keys(rough)) {
  if (c[0] === '_' || (only.length && !only.includes(c))) continue;
  const F = field(decode(REF + spec[c].photo)), edges = rough[c].edges, poly = edges.flatMap(e => e.pts), res = [];
  for (const e of edges) {
    if (e.frame || e.keep) { res.push(e); continue; }
    const R = e.r || 8, S = [];  // resample every 3 px; search radius R px (per edge "r")
    for (let k = 0; k + 1 < e.pts.length; k++) { const [x0, y0] = e.pts[k], [x1, y1] = e.pts[k + 1], n = Math.max(1, Math.round(Math.hypot(x1 - x0, y1 - y0) / 3));
      for (let t = 0; t < n; t++) S.push([x0 + (x1 - x0) * t / n, y0 + (y1 - y0) * t / n]); }
    S.push(e.pts[e.pts.length - 1]);
    const off = S.map((p, i) => {
      const q = S[Math.min(S.length - 1, i + 1)], r = S[Math.max(0, i - 1)]; let tx = q[0] - r[0], ty = q[1] - r[1]; const L = Math.hypot(tx, ty) || 1; tx /= L; ty /= L;
      let nx = -ty, ny = tx; if (inside(poly, p[0] + nx * 3, p[1] + ny * 3)) nx = -nx, ny = -ny;  // outward
      let best = -1e9, bt = 0;
      for (let t = -R; t <= R; t += 0.5) { let hi = 0, lo = 0; for (let u = 0.5; u <= 3; u += 0.5) hi += F.at(p[0] + nx * (t + u), p[1] + ny * (t + u)), lo += F.at(p[0] + nx * (t - u), p[1] + ny * (t - u));
        const d = (hi - lo) / 6 - 0.02 * Math.abs(t); if (d > best) best = d, bt = t; }
      return { t: bt, nx, ny }; });
    const sm = off.map((o, i) => { const win = off.slice(Math.max(0, i - 3), Math.min(off.length, i + 4)).map(q => q.t); return median(win); });
    let P = S.map((p, i) => [p[0] + off[i].nx * sm[i], p[1] + off[i].ny * sm[i]]);
    if (e.line) {  // trimmed least-squares line (total least squares), then project the end points
      let keep = P; let m, u;
      for (let it = 0; it < 3; it++) { m = [0, 1].map(d => keep.reduce((s, p) => s + p[d], 0) / keep.length);
        let sxx = 0, sxy = 0, syy = 0; for (const p of keep) { const dx = p[0] - m[0], dy = p[1] - m[1]; sxx += dx * dx; sxy += dx * dy; syy += dy * dy; }
        const th = 0.5 * Math.atan2(2 * sxy, sxx - syy); u = [Math.cos(th), Math.sin(th)];
        const dist = P.map(p => Math.abs((p[0] - m[0]) * -u[1] + (p[1] - m[1]) * u[0])), md = median(dist) || 0.3; keep = P.filter((p, i) => dist[i] <= Math.max(1.0, 2.5 * md)); if (keep.length < 4) break; }
      const proj = p => { const t = (p[0] - m[0]) * u[0] + (p[1] - m[1]) * u[1]; return [m[0] + u[0] * t, m[1] + u[1] * t]; };
      P = [proj(P[0]), proj(P[P.length - 1])];
    }
    const sh = off.map((o, i) => Math.abs(sm[i]));
    console.log(c, e.n, 'snap shift mean', (sh.reduce((s, v) => s + v, 0) / sh.length).toFixed(1), 'max', Math.max(...sh).toFixed(1), 'px', e.line ? '(line)' : '');
    res.push({ ...e, pts: P.map(p => [+p[0].toFixed(1), +p[1].toFixed(1)]) });
  }
  outp[c] = { win: rough[c].win || 190, edges: res };
}
writeFileSync(resolve(here, opt('--out', 'outlines.json')), JSON.stringify(outp));
