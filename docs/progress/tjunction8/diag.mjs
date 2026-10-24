// diag.mjs <case> [edge] : per-point signed distance (m, + = the render has more asphalt than the trace there) along each traced edge of a case; shows WHERE an edge fails.
import { prepare, asphaltMask, cleanup } from './lib.mjs';
import { readFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
const here = dirname(fileURLToPath(import.meta.url)), O = JSON.parse(readFileSync(resolve(here, 'traces_photo.json'), 'utf8'));
const c = process.argv[2], only = process.argv[3], W = 560, H = 560;
const p = prepare(c, { tag: 'd' + process.pid }), m = asphaltMask(p);
const bnd = []; for (let y = 1; y < H - 1; y++) for (let x = 1; x < W - 1; x++) if (m[y * W + x] && (!m[y * W + x - 1] || !m[y * W + x + 1] || !m[(y - 1) * W + x] || !m[(y + 1) * W + x])) bnd.push([x, y]);
for (const e of O[c].edges) { if (e.frame || (only && e.n !== only)) continue;
  const out = [];
  for (let k = 0; k + 1 < e.pts.length; k++) { const [x0, y0] = e.pts[k], [x1, y1] = e.pts[k + 1], n = Math.max(1, Math.round(Math.hypot(x1 - x0, y1 - y0) / 16));
    for (let t = 0; t < n; t++) { const px = x0 + (x1 - x0) * t / n, py = y0 + (y1 - y0) * t / n; if (Math.hypot(px - p.node[0], py - p.node[1]) > (O[c].win || 190)) continue;
      let b = 1e9; for (const [bx, by] of bnd) { const d = (bx - px) ** 2 + (by - py) ** 2; if (d < b) b = d; }
      const ix = Math.round(px), iy = Math.round(py), ins = ix >= 0 && iy >= 0 && ix < W && iy < H && m[iy * W + ix];
      out.push(`(${px | 0},${py | 0}):${(ins ? 1 : -1) * (Math.sqrt(b) / 8).toFixed(1)}`); } }
  console.log(e.n, out.join(' ')); }
cleanup(p);
