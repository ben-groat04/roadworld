// prof.mjs <case> <info.json>   Lateral paint profile of the main road, photo against render (registration AND width in metres).
//   Same white-paint map as reg.mjs (top-hat of the brightness); every pixel within 8 m of the main axis and within 38 m along it (outside a disc
//   of 150 px around the node) adds its paint value to a 0.1 m lateral bin; peaks above 35 % of the strongest peak are the paint lines
//   (edge lines, centre line / dashes). For each render line the nearest photo line is listed with the offset (m, + = the photo's line lies
//   toward the +normal side, the left of the main direction). Pure node.
import { readFileSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
import { decode, resizeNearest } from './png.mjs';
import { tophat } from './reg.mjs';
const here = dirname(fileURLToPath(import.meta.url));
const REF = process.env.REF || 'C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/';
export function profile(spec, node, photoPath, rendPath, win = 150) {
  const P = decode(photoPath); let R = decode(rendPath); if (R.w !== P.w) R = resizeNearest(R, P.w, P.h);
  const w = P.w, h = P.h, A = tophat(P), B = tophat(R), hr = (spec.axis[2] + (spec.dh || 0)) * Math.PI / 180, d = [Math.cos(hr), -Math.sin(hr)], n = [-d[1], d[0]];
  const bins = 160, pa = new Float64Array(bins), pb = new Float64Array(bins);
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const dx = x - node[0], dy = y - node[1], lat = (dx * n[0] + dy * n[1]) / 8, along = (dx * d[0] + dy * d[1]) / 8;
    if (Math.abs(lat) >= 8 || Math.abs(along) >= 38 || dx * dx + dy * dy <= win * win) continue;
    const b = Math.floor((lat + 8) * 10); pa[b] += A[y * w + x]; pb[b] += B[y * w + x];
  }
  const smooth = a => a.map((_, i) => { let s = 0, c = 0; for (let k = -2; k <= 2; k++) if (a[i + k] !== undefined) { s += a[i + k] * (3 - Math.abs(k)); c += 3 - Math.abs(k); } return s / c; });
  const peaks = a => { const s = smooth(Array.from(a)), m = Math.max(...s), out = []; for (let i = 3; i < s.length - 3; i++) if (s[i] > 0.35 * m && s[i] >= s[i - 1] && s[i] > s[i + 1] && s[i] >= Math.max(...s.slice(i - 4, i + 5))) out.push(+((i + 0.5) / 10 - 8).toFixed(2)); return out; };
  const ph = peaks(pa), rn = peaks(pb);
  return { photo_lines_m: ph, render_lines_m: rn, nearest_photo_offset_m: rn.map(r => { const q = ph.reduce((b, v) => Math.abs(v - r) < Math.abs(b - r) ? v : b, ph[0]); return +(q - r).toFixed(2); }) };
}
if (process.argv[1] && /(^|[/\\])prof\.mjs$/.test(process.argv[1])) {
  const a = process.argv.slice(2), spec = JSON.parse(readFileSync(resolve(here, 'spec.json'), 'utf8'))[a[0]], info = JSON.parse(readFileSync(a[1], 'utf8'));
  console.log(a[0], JSON.stringify(profile(spec, info.node, REF + spec.photo, info.png)));
}
