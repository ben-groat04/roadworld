// hardstrip.mjs <case...>: asphalt beyond the edge-line centre on straight main-road stretches (perpendicular pixel profiles, 8 px per m).
// Per profile: outermost white-line peak each side (brightness well above the local asphalt), then the first point further out where the
// pixel turns green/brown (not grey). Prints per-side median per case. Stretches start 22 m from the node, both directions.
import { decode } from './png.mjs'; import { specs, REF } from './lib.mjs';
const S = specs(); const out = [];
for (const name of process.argv.slice(2)) {
  const sp = S[name], im = decode(REF + sp.photo), W = im.w, H = im.h;
  const px = (x, y) => { const xi = Math.max(0, Math.min(W - 1, Math.round(x))), yi = Math.max(0, Math.min(H - 1, Math.round(y))), i = (yi * W + xi) * 4; return [im.data[i], im.data[i + 1], im.data[i + 2]]; };
  const [ax, ay, h0] = sp.axis, hr = (h0 + (sp.dh || 0)) * Math.PI / 180, d = [Math.cos(hr), -Math.sin(hr)], n = [-d[1], d[0]];
  const s0 = (sp.node[0] - ax) * d[0] + (sp.node[1] - ay) * d[1], res = { L: [], R: [] };
  for (let sgn of [-1, 1]) for (let sm = 22; sm < 60; sm += 1.5) {
    const s = s0 + sgn * sm * 8, cx = ax + d[0] * s, cy = ay + d[1] * s; if (cx < 20 || cx > W - 20 || cy < 20 || cy > H - 20) continue;
    const prof = []; for (let t = -90; t <= 90; t++) { const c = px(cx + n[0] * t * 0.1 * 8 / 1 * 1 + 0, cy + n[1] * t * 0.1 * 8); prof.push({ t: t * 0.1, v: (c[0] + c[1] + c[2]) / 3, g: c[1] - (c[0] + c[2]) / 2, rgb: c }); }
    // local background = median brightness
    const med = [...prof.map(p => p.v)].sort((a, b) => a - b)[prof.length >> 1];
    const peaks = prof.filter((p, i) => i > 2 && i < prof.length - 3 && p.v > med + 38 && p.v >= prof[i - 1].v && p.v >= prof[i + 1].v && p.v >= prof[i - 3].v && p.v >= prof[i + 3].v);
    if (peaks.length < 2) continue;
    for (const [side, pk] of [['L', peaks[0]], ['R', peaks[peaks.length - 1]]]) {
      const dir = side === 'L' ? -1 : 1; const i0 = prof.indexOf(pk); let end = null;
      for (let i = i0 + dir * 1; i >= 0 && i < prof.length; i += dir) { const p = prof[i]; const [r, g, b] = p.rgb; if (p.g > 6 || (r - b) > 22) { end = Math.abs(p.t - pk.t); break; } }
      if (end != null) res[side].push(end);
    }
  }
  const med = a => a.length ? a.sort((x, y) => x - y)[a.length >> 1] : null;
  console.log(name, 'L n', res.L.length, 'med', med(res.L)?.toFixed(2), 'R n', res.R.length, 'med', med(res.R)?.toFixed(2), 'all', JSON.stringify([...res.L, ...res.R].map(x => +x.toFixed(1))));
}
