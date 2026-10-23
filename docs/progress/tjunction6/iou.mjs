// iou.mjs <photo.png> <render.png> <nodeX> <nodeY> [--thr 3] [--win 200] [--out overlay.png] [--box x0,y0,x1,y1]
//   Asphalt-mask IoU between a reference photo and a top-down render (same camera: photo pixels, node pixel given).
//   Photo mask: green channel minus the larger of red and blue below --thr (and brightness above 40) after a 1 px Gaussian blur,
//   opened by 2 (3x3 cross), only the component touching the node. Render mask: red minus blue under 18, opened by 1, same component.
//   IoU is counted inside a window of radius --win px around the node (or --box). 8 px = 1 m (the 12 cm aerials). Pure node.
//   --gamma g (< 1 lifts shadows before the colour test; used on aerial 81)
//   --out writes the photo with the photo mask edge in red and the render mask edge in cyan, beside a difference panel.
import { decode, encode, resizeNearest } from './png.mjs';
function morph(m, w, h, erode) {
  const out = new Uint8Array(m.length);
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    let v = erode ? 1 : 0;
    for (const [dx, dy] of [[0, 0], [1, 0], [-1, 0], [0, 1], [0, -1]]) {
      const X = x + dx, Y = y + dy; const q = (X < 0 || Y < 0 || X >= w || Y >= h) ? (erode ? 1 : 0) : m[Y * w + X];
      if (erode) v &= q; else v |= q;
    }
    out[y * w + x] = v;
  }
  return out;
}
export function masks(photoPath, rendPath, nx, ny, thr = 3, gamma = 1) {
  const P = decode(photoPath);
  if (gamma !== 1) for (let i = 0; i < P.data.length; i++) if (i % 4 < 3) P.data[i] = Math.round(255 * Math.pow(P.data[i] / 255, gamma)); // lift shadows (gamma < 1) before the colour test
  let R = decode(rendPath); if (R.w !== P.w || R.h !== P.h) R = resizeNearest(R, P.w, P.h);
  const w = P.w, h = P.h, N = w * h, pm = new Uint8Array(N), rm = new Uint8Array(N);
  const ks = [0.0044, 0.054, 0.242, 0.399, 0.242, 0.054, 0.0044], ksum = ks.reduce((s, x) => s + x, 0), k = ks.map(v => v / ksum);
  const ch = [new Float32Array(N), new Float32Array(N), new Float32Array(N)];
  for (let c = 0; c < 3; c++) {
    const tmp = new Float32Array(N);
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { let s = 0; for (let t = -3; t <= 3; t++) s += k[t + 3] * P.data[(y * w + Math.min(w - 1, Math.max(0, x + t))) * 4 + c]; tmp[y * w + x] = s; }
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { let s = 0; for (let t = -3; t <= 3; t++) s += k[t + 3] * tmp[Math.min(h - 1, Math.max(0, y + t)) * w + x]; ch[c][y * w + x] = s; }
  }
  for (let i = 0; i < N; i++) {
    const r = ch[0][i], g = ch[1][i], b = ch[2][i];
    pm[i] = (g - Math.max(r, b) < thr && (r + g + b) / 3 > 40) ? 1 : 0;
    rm[i] = (R.data[i * 4] - R.data[i * 4 + 2]) < 18 ? 1 : 0;
  }
  const open = (m, it) => { let a = m; for (let n = 0; n < it; n++) a = morph(a, w, h, true); for (let n = 0; n < it; n++) a = morph(a, w, h, false); return a; };
  const near = m => {
    const lab = new Int32Array(N), keep = new Set(), stack = []; let id = 0;
    for (let i = 0; i < N; i++) {
      if (!m[i] || lab[i]) continue; id++; lab[i] = id; stack.push(i); let touch = false;
      while (stack.length) {
        const q = stack.pop(), x = q % w, y = (q / w) | 0; if ((x - nx) ** 2 + (y - ny) ** 2 < 196) touch = true;
        for (const [dx, dy] of [[1, 0], [-1, 0], [0, 1], [0, -1]]) { const X = x + dx, Y = y + dy; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; const j = Y * w + X; if (m[j] && !lab[j]) { lab[j] = id; stack.push(j); } }
      }
      if (touch) keep.add(id);
    }
    const out = new Uint8Array(N); for (let i = 0; i < N; i++) if (keep.has(lab[i])) out[i] = 1; return out;
  };
  return { w, h, P, R, pm: near(open(pm, 2)), rm: near(open(rm, 1)) };
}
export function score(M, nx, ny, win, box) {
  const { w, h, pm, rm } = M; let I = 0, U = 0, po = 0, ro = 0;
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const inw = box ? (x >= box[0] && x < box[2] && y >= box[1] && y < box[3]) : ((x - nx) ** 2 + (y - ny) ** 2 < win * win); if (!inw) continue;
    const a = pm[y * w + x], b = rm[y * w + x]; if (a && b) I++; if (a || b) U++; if (a && !b) po++; if (b && !a) ro++;
  }
  return { iou: I / Math.max(1, U), photoOnly_m2: po / 64, renderOnly_m2: ro / 64 };
}
export function overlay(M, outPath) {
  const { w, h, P, pm, rm } = M; const edge = m => { const e = morph(m, w, h, true); return i => m[i] && !e[i]; };
  const ep = edge(pm), er = edge(rm), W = w * 2 + 6, out = { w: W, h, data: new Uint8Array(W * h * 4).fill(20) };
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const i = y * w + x, o = (y * W + x) * 4, o2 = (y * W + w + 6 + x) * 4; let c = [P.data[i * 4], P.data[i * 4 + 1], P.data[i * 4 + 2]];
    let d = [0, 0, 0]; if (pm[i] && rm[i]) d = [90, 90, 90]; else if (pm[i]) d = [255, 60, 60]; else if (rm[i]) d = [60, 160, 255];
    if (ep(i)) c = [255, 0, 0]; if (er(i)) c = [0, 255, 255];
    out.data.set([...c, 255], o); out.data.set([...d, 255], o2);
  }
  encode(outPath, out);
}
if (process.argv[1] && process.argv[1].endsWith('iou.mjs')) {
  const a = process.argv.slice(2), opt = (k, d) => { const i = a.indexOf(k); return i >= 0 ? a[i + 1] : d; };
  const nx = +a[2], ny = +a[3];
  const M = masks(a[0], a[1], nx, ny, +opt('--thr', 3), +opt('--gamma', 1)), win = +opt('--win', 200), box = opt('--box') ? opt('--box').split(',').map(Number) : null;
  const s = score(M, nx, ny, win, box);
  console.log(`IoU ${s.iou.toFixed(3)} ${box ? 'box ' + box.join(',') : 'window r=' + win + ' px'}  photo-only ${s.photoOnly_m2.toFixed(1)} m2, render-only ${s.renderOnly_m2.toFixed(1)} m2`);
  if (opt('--out')) overlay(M, opt('--out'));
}
