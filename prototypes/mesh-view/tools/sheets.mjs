// Dimensioned cross-section sheet and plan-view disturbance sheet for one grading scene, from the C++ dump (export_graded --dump).
//   node sheets.mjs --dump <dir with ground.json/ground.bin> --name <scene> --out <png dir> [--tag t]
// Reads BOTH the plan ribbons (ground.json "samples": one section polyline per station and side, red) and the raster the render reads
// (ground.bin: natural = grey dashed, graded = black), so a sheet shows the plan and its result. Numbers per station: formation width, verge,
// wall height and setback, batter ratio, rock ledges, daylight distance daylight_e, roll-over band (e_end - daylight_e), ground against road level.
// Writes <out>/<name>_sections.png, _plan.png and _profile.png (crest/toe heights along each road side).
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
import { resolve, join, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
import { createRequire } from 'node:module';
const here = dirname(fileURLToPath(import.meta.url));
const require = createRequire(import.meta.url);
let chromium;
try { ({ chromium } = require('playwright-core')); } catch { ({ chromium } = require(resolve(here, '..', '..', 'road-draw', 'node_modules', 'playwright-core'))); }
const args = process.argv.slice(2);
const opt = (k, d) => { const i = args.indexOf(k); return i >= 0 ? args[i + 1] : d; };
const dumpDir = resolve(opt('--dump')), name = opt('--name'), outDir = resolve(opt('--out', '.')), tag = opt('--tag', '');
mkdirSync(outDir, { recursive: true });
const J = JSON.parse(readFileSync(join(dumpDir, 'ground.json'), 'utf8'));
const bin = readFileSync(join(dumpDir, 'ground.bin'));
const NT = J.nx * J.ny, ab = bin.buffer.slice(bin.byteOffset, bin.byteOffset + bin.length);
const nat = new Float32Array(ab, 0, NT), grd = new Float32Array(ab, NT * 4, NT), fp = new Uint8Array(ab, NT * 8, NT);
const samp = (a, x, y) => { const fx = (x - J.x0) / J.res, fy = (y - J.y0) / J.res; if (fx < 0 || fy < 0 || fx > J.nx - 1.001 || fy > J.ny - 1.001) return NaN; const i = Math.floor(fx), j = Math.floor(fy), tx = fx - i, ty = fy - j, k = j * J.nx + i; return (a[k] * (1 - tx) + a[k + 1] * tx) * (1 - ty) + (a[k + J.nx] * (1 - tx) + a[k + J.nx + 1] * tx) * ty; };
const TYPES = ['none', 'slope', 'wall+slope', 'rock face', 'structure', 'supported', 'median', 'REFUSED'];
const roads = J.roads.map((r, ri) => ({ ...r, ri, S: r.samples.map(s => ({ s: s[0], x: s[1], y: s[2], z: s[3], h: s[4], br: s[5], tu: s[6], ext: s[7], hw: s[8], pl: [s[9], s[10]] })) }));

function pickStations(r) {
  const real = r.S.map((s, i) => ({ s, i })).filter(q => !q.s.ext);
  const pick = [];
  const add = (q, lab) => { if (q && !pick.some(p => p.q.i === q.i)) pick.push({ q, lab }); };
  add(real[Math.floor(real.length / 2)], 'mid-run');
  add(real[Math.min(3, real.length - 1)], 'run start');
  let lastWall = null; for (const q of real) if (q.s.pl.some(p => p.wall_h >= 0.35)) lastWall = q;
  const wallEnd = lastWall && lastWall.i < real[real.length - 1].i - 2 ? real.find(q => q.i > lastWall.i + 3) : null;
  add(lastWall ? real[Math.min(real.indexOf(lastWall) + 1, real.length - 1)] : null, 'wall end');
  let worst = real[0], wv = -1; for (const q of real) { const v = Math.max(q.s.pl[0].height || 0, q.s.pl[1].height || 0); if (v > wv) { wv = v; worst = q; } }
  add(worst, 'worst slope');
  void wallEnd;
  return pick;
}
const cells = [];
for (const r of roads) {
  for (const { q, lab } of pickStations(r)) cells.push({ r, st: q.s, lab: `road ${r.ri} ${lab}, station ${q.i}` });
  // a free end: the end station's section carries on past the end plane under the decay window (grading.cpp grade_tile_into): sample it half way down the window
  const A = r.end_len_start, B = r.end_len_end;
  if (A > 0) { const b = r.S[0], a = 0.5 * (A + 1); const u = Math.max(0, a - 1) / (A - 1), w = 1 - u * u * (3 - 2 * u); cells.push({ r, st: { ...b, x: b.x - Math.cos(b.h) * a, y: b.y - Math.sin(b.h) * a, ext: 1 }, lab: `road ${r.ri} free end (start), ${a.toFixed(0)} m past the plane, window ${w.toFixed(2)}` }); }
  if (B > 0) { const b = r.S[r.S.length - 1], a = 0.5 * (B + 1); const u = Math.max(0, a - 1) / (B - 1), w = 1 - u * u * (3 - 2 * u); cells.push({ r, st: { ...b, x: b.x + Math.cos(b.h) * a, y: b.y + Math.sin(b.h) * a, ext: 1 }, lab: `road ${r.ri} free end (end), ${a.toFixed(0)} m past the plane, window ${w.toFixed(2)}` }); }
}
const stationData = cells.map(c => {
  const s = c.st, nx = -Math.sin(s.h), ny = Math.cos(s.h), pts = [];
  for (let t = -30; t <= 30.001; t += 0.5) { const x = s.x + nx * t, y = s.y + ny * t; pts.push([t, samp(nat, x, y), samp(grd, x, y)]); }
  const sides = [0, 1].map(sd => { const p = s.pl[sd]; const sg = sd === 0 ? 1 : -1;
    // what the RASTER shows: largest vertical step of the graded ground over 2 m (beyond the natural slope) in the first 8 m outside the footprint edge
    let rstep = 0; for (let e = 0; e <= 8; e += 0.5) { const t0 = sg * (s.hw + e), t1 = sg * (s.hw + e + 2); const g0 = samp(grd, s.x + nx * t0, s.y + ny * t0), g1 = samp(grd, s.x + nx * t1, s.y + ny * t1), n0 = samp(nat, s.x + nx * t0, s.y + ny * t0), n1 = samp(nat, s.x + nx * t1, s.y + ny * t1); const v = Math.abs(g1 - g0) - Math.abs(n1 - n0); if (v > rstep) rstep = v; }
    return { ...p, rstep, poly: p.pts.map(([e, z, cls]) => [sg * (s.hw + e), z, cls]) }; });
  return { lab: c.lab, z: s.z, hw: s.hw, ext: !!s.ext, br: s.br, tu: s.tu, pts, sides, batter: J.batter, verge: J.verge, wt: J.wall_thickness,
    zc_nat: samp(nat, s.x, s.y), zc_grd: samp(grd, s.x, s.y) };
});

const sheetCode = `(${function (D) {
  const { cells, label } = D, cols = 3, cw = 560, ch = 430, rows = Math.ceil(cells.length / cols), W = cols * cw, H = rows * ch + 34;
  const svg = [`<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" font-family="sans-serif"><rect width="${W}" height="${H}" fill="#fff"/><text x="8" y="22" font-size="15" font-weight="bold">${label}</text>`];
  const SEC = 30, f1 = v => (Math.round(v * 10) / 10).toFixed(1);
  const types = ['none', 'slope', 'wall+slope', 'rock face', 'structure', 'supported', 'median', 'REFUSED'];
  cells.forEach((c, n) => {
    const ox = (n % cols) * cw, oy = 34 + Math.floor(n / cols) * ch, pl = 34, pr = 8, pt = 44, pb = 122, pw = cw - pl - pr, ph = ch - pt - pb;
    const sc = pw / (2 * SEC), zmin = c.z - ph / sc * 0.6, zmax = c.z + ph / sc * 0.4;
    const X = t => ox + pl + (t + SEC) * sc, Y = z => oy + pt + (zmax - z) * sc;
    svg.push(`<rect x="${ox + 2}" y="${oy + 2}" width="${cw - 4}" height="${ch - 4}" fill="none" stroke="#bbb"/>`);
    svg.push(`<clipPath id="c${n}"><rect x="${ox + pl}" y="${oy + pt}" width="${pw}" height="${ph}"/></clipPath><g clip-path="url(#c${n})">`);
    for (let t = -SEC; t <= SEC; t += 10) svg.push(`<line x1="${X(t)}" y1="${oy + pt}" x2="${X(t)}" y2="${oy + pt + ph}" stroke="#e6e6e6"/>`);
    for (let z = Math.ceil(zmin / 5) * 5; z <= zmax; z += 5) svg.push(`<line x1="${X(-SEC)}" y1="${Y(z)}" x2="${X(SEC)}" y2="${Y(z)}" stroke="#e6e6e6"/>`);
    const path = (k, col, w, dash) => { let d = '', on = false; c.pts.forEach(p => { if (Number.isNaN(p[k])) { on = false; return; } d += (on ? 'L' : 'M') + X(p[0]).toFixed(1) + ' ' + Y(p[k]).toFixed(1); on = true; }); svg.push(`<path d="${d}" fill="none" stroke="${col}" stroke-width="${w}" ${dash ? 'stroke-dasharray="5 3"' : ''}/>`); };
    path(1, '#888', 1.6, true); path(2, '#000', 2.2, false);
    for (const s of c.sides) { if (s.poly.length < 2 || c.ext) continue; /* round 13: nothing is drawn past a free end plane (the model builds the 1:2 end batter there, no ribbon) */ let d = ''; s.poly.forEach((p, k) => { d += (k ? 'L' : 'M') + X(p[0]).toFixed(1) + ' ' + Y(p[1]).toFixed(1); }); svg.push(`<path d="${d}" fill="none" stroke="#e02020" stroke-width="1.4" stroke-dasharray="1 2.5"/>`);
      s.poly.forEach((p, k) => { if (k) { const a = s.poly[k - 1]; if (p[2] === 1) svg.push(`<line x1="${X(a[0])}" y1="${Y(a[1])}" x2="${X(p[0])}" y2="${Y(p[1])}" stroke="#ff00ff" stroke-width="3"/>`); if (p[2] === 2) svg.push(`<line x1="${X(a[0])}" y1="${Y(a[1])}" x2="${X(p[0])}" y2="${Y(p[1])}" stroke="#7a5a30" stroke-width="3"/>`); } }); }
    svg.push(c.ext ? `<rect x="${X(-c.hw)}" y="${Y(c.z)}" width="${2 * c.hw * sc}" height="2" fill="none" stroke="#2060d0" stroke-dasharray="2 3"/>` : `<rect x="${X(-c.hw)}" y="${Y(c.z)}" width="${2 * c.hw * sc}" height="${Math.max(2, 0.3 * sc)}" fill="#2060d0"/>`);
    svg.push('</g>');
    for (let t = -SEC; t <= SEC; t += 10) svg.push(`<text x="${X(t) - 8}" y="${oy + pt + ph + 12}" font-size="10" fill="#444">${t}</text>`);
    for (let z = Math.ceil(zmin / 5) * 5; z <= zmax; z += 5) svg.push(`<text x="${ox + 4}" y="${Y(z) + 3}" font-size="10" fill="#444">${z}</text>`);
    svg.push(`<text x="${ox + 8}" y="${oy + 18}" font-size="12.5" font-weight="bold">${c.lab}${c.br ? ' (bridge)' : ''}</text>`);
    svg.push(`<text x="${ox + 8}" y="${oy + 33}" font-size="10.5" fill="#333">road level ${f1(c.z)} m; ground at centre: natural ${f1(c.zc_nat)}, graded ${f1(c.zc_grd)} m; formation ${f1(2 * c.hw)} m wide, verge ${f1(c.verge)} m, batter 1:${f1(c.batter)}</text>`);
    c.sides.forEach((s, k) => {
      const fi = s.poly.findIndex((p, i) => i && p[2] === 2), catchW = fi > 0 ? Math.abs(s.poly[fi - 1][0]) - c.hw - c.verge : 0;  // lateral position of the toe of the face beyond the verge: ditch + catchment
      const l1 = `${k ? 'R' : 'L'}: ${types[s.type]}${s.wall_h > 0.05 ? `, wall ${f1(s.wall_h)} m high, setback 0 (face on the footprint edge), ${f1(c.wt)} m solid${s.nat ? ', reaches the ground' : ''}${s.shared ? ', SHARED wall' : ''}` : ''}${s.type === 3 ? `, one plain face 1:0.5 springing ${f1(catchW)} m beyond the verge, face height ${f1(s.height)} m` : ''}`;
      const l2 = `    daylight_e ${f1(s.daylight_e)} m, roll-over band ${f1(Math.max(0, s.e_end - s.daylight_e))} m, section height ${f1(s.height)} m${s.wall_h > 0.05 || s.type === 3 ? `; raster step ${f1(s.rstep)} m${s.wall_h > 0.05 && Math.abs(s.wall_h - s.rstep) > 0.7 ? ' (differs from the plan label)' : ''}` : ''}`;
      svg.push(`<text x="${ox + 8}" y="${oy + ch - 76 + k * 30}" font-size="10.5" fill="#111">${l1}</text><text x="${ox + 8}" y="${oy + ch - 63 + k * 30}" font-size="10.5" fill="#111">${l2}</text>`);
    });
    svg.push(`<text x="${ox + 8}" y="${oy + ch - 20}" font-size="10" fill="#666">grey dashed natural, black graded (raster); red dotted = plan ribbon polyline; magenta wall solid; brown rock face; blue road</text>`);
  });
  svg.push('</svg>');
  document.body.innerHTML = svg.join('');
  return { W, H };
}})`;

const planCode = `(${function (D) {
  const { J, nat, grd, fp, roads, label } = D, pad = 60, W = 1500;
  const xs = [J.x0, J.x0 + (J.nx - 1) * J.res], ys = [J.y0, J.y0 + (J.ny - 1) * J.res];
  const sc = (W - 2 * pad) / (xs[1] - xs[0]), H = Math.round((ys[1] - ys[0]) * sc) + 2 * pad + 30;
  const cv = document.createElement('canvas'); cv.width = W; cv.height = H; document.body.innerHTML = ''; document.body.appendChild(cv);
  const g = cv.getContext('2d'); g.fillStyle = '#fff'; g.fillRect(0, 0, W, H);
  const iw = Math.ceil((xs[1] - xs[0]) * sc), ih = Math.ceil((ys[1] - ys[0]) * sc), img = g.createImageData(iw, ih);
  const col = d => { const a = Math.abs(d); if (a <= 0.1) return null; const t = Math.min(1, Math.log(1 + a / 0.1) / Math.log(1 + 8 / 0.1)); return d < 0 ? [255, Math.round(230 - 200 * t), Math.round(60 - 50 * t)] : [Math.round(120 - 110 * t), Math.round(220 - 140 * t), 255]; };
  for (let py = 0; py < ih; py++) for (let px = 0; px < iw; px++) { const x = xs[0] + px / sc, y = ys[1] - py / sc, i = Math.min(J.nx - 1, Math.max(0, Math.round((x - J.x0) / J.res))), j = Math.min(J.ny - 1, Math.max(0, Math.round((y - J.y0) / J.res))), k = j * J.nx + i, c = col(grd[k] - nat[k]), o = (py * iw + px) * 4;
    let r = 200, gg = 200, b = 200; if (c) { r = c[0]; gg = c[1]; b = c[2]; } if (fp[k] === 1) { r = 70; gg = 70; b = 80; } if (fp[k] === 2) { r = 120; gg = 100; b = 90; } img.data[o] = r; img.data[o + 1] = gg; img.data[o + 2] = b; img.data[o + 3] = 255; }
  g.putImageData(img, pad, pad);
  const P = (x, y) => [pad + (x - xs[0]) * sc, pad + (ys[1] - y) * sc];
  g.font = '11px sans-serif'; g.fillStyle = '#000'; g.strokeStyle = 'rgba(0,0,0,.15)';
  for (let x = Math.ceil(xs[0] / 20) * 20; x <= xs[1]; x += 20) { const [px] = P(x, 0); g.beginPath(); g.moveTo(px, pad); g.lineTo(px, pad + ih); g.stroke(); g.fillText(String(x), px - 8, pad + ih + 14); }
  for (let y = Math.ceil(ys[0] / 20) * 20; y <= ys[1]; y += 20) { const [, py] = P(0, y); g.beginPath(); g.moveTo(pad, py); g.lineTo(pad + iw, py); g.stroke(); g.fillText(String(y), 22, py + 4); }
  for (const r of roads) { g.strokeStyle = '#fff'; g.lineWidth = 1.5; g.beginPath(); r.S.forEach((s, k) => { const [px, py] = P(s.x, s.y); k ? g.lineTo(px, py) : g.moveTo(px, py); }); g.stroke();
    // plan reach per side: the polyline end (e_end) as a green line, the daylight (daylight_e) as dashed blue: what the PLAN says
    for (const [sd, sg] of [[0, 1], [1, -1]]) for (const [key, c, dash] of [['e_end', '#00a000', []], ['daylight_e', '#1040d0', [4, 3]]]) { g.strokeStyle = c; g.setLineDash(dash); g.lineWidth = 1.5; g.beginPath(); let on = false;
      r.S.forEach(s => { const p = s.pl[sd]; if (!p || p.type === 0 || p.type === 4 || p.type === 5) { on = false; return; } const e = s.hw + p[key]; const [px, py] = P(s.x - Math.sin(s.h) * sg * e, s.y + Math.cos(s.h) * sg * e); on ? g.lineTo(px, py) : g.moveTo(px, py); on = true; }); g.stroke(); g.setLineDash([]); }
    for (const sg of [1, -1]) { g.strokeStyle = '#000'; g.lineWidth = 2; g.beginPath(); r.S.forEach((s, k) => { const [px, py] = P(s.x - Math.sin(s.h) * sg * s.hw, s.y + Math.cos(s.h) * sg * s.hw); k ? g.lineTo(px, py) : g.moveTo(px, py); }); g.stroke(); }
    // wall stretches (magenta) and rock (brown) from the plan types
    for (const [sd, sg] of [[0, 1], [1, -1]]) { let prev = null; r.S.forEach(s => { const p = s.pl[sd]; const wall = p && p.type === 2 && p.wall_h >= 0.35, rock = p && p.type === 3; const q = P(s.x - Math.sin(s.h) * sg * s.hw, s.y + Math.cos(s.h) * sg * s.hw);
      if ((wall || rock) && prev && prev.k === (wall ? 'w' : 'r')) { g.strokeStyle = wall ? '#ff00ff' : '#7a5a30'; g.lineWidth = 4; g.beginPath(); g.moveTo(prev.q[0], prev.q[1]); g.lineTo(q[0], q[1]); g.stroke(); } prev = wall || rock ? { q, k: wall ? 'w' : 'r' } : null; }); } }
  g.fillStyle = 'rgba(255,255,255,.9)'; g.fillRect(8, 6, W - 16, 22); g.fillStyle = '#000'; g.font = 'bold 14px sans-serif'; g.fillText(label, 14, 22);
  g.font = '12px sans-serif'; const lg = [['rgb(255,230,60)', 'cut (ground lowered by more than 0.1 m)'], ['rgb(120,220,255)', 'fill (raised)'], ['rgb(70,70,80)', 'road / wall solid (footprint)'], ['rgb(120,100,90)', 'rock face'], ['#00a000', 'plan reach e_end (last point of the ribbon)'], ['#1040d0', 'plan daylight_e'], ['#ff00ff', 'wall (plan)'], ['#7a5a30', 'rock face (plan)']];
  g.fillStyle = 'rgba(255,255,255,.9)'; g.fillRect(W - 340, H - 150, 330, 144); lg.forEach(([c, t], k) => { g.fillStyle = c; g.fillRect(W - 332, H - 138 + k * 16, 22, 10); g.fillStyle = '#000'; g.fillText(t, W - 304, H - 129 + k * 16); });
  return { W, H };
}})`;

const browser = await (async () => { for (const o of [{ channel: 'msedge' }, { channel: 'chrome' }, {}]) { try { return await chromium.launch({ ...o, args: process.platform === 'win32' ? ['--use-angle=d3d11'] : [] }); } catch {} } })();
if (!browser) { console.error('no browser'); process.exit(4); }
const page = await browser.newPage({ viewport: { width: 1700, height: 1000 } });
await page.setContent('<body style="margin:0"></body>');
const L = tag ? `${name} [${tag}]` : name;
const suf = tag ? '_' + tag : '';
let dim = await page.evaluate(([c, d]) => eval(c)(d), [sheetCode, { cells: stationData, label: `${L}: dimensioned cross-sections (metres; lateral left +, height)` }]);
await page.setViewportSize({ width: dim.W, height: dim.H });
writeFileSync(join(outDir, `${name}${suf}_sections.png`), await page.screenshot({ type: 'png', clip: { x: 0, y: 0, width: dim.W, height: dim.H } }));
const b64 = a => Buffer.from(a.buffer, a.byteOffset, a.byteLength).toString('base64');
await page.evaluate(([n, g, f]) => { const d = s => { const b = atob(s), u = new Uint8Array(b.length); for (let i = 0; i < b.length; i++) u[i] = b.charCodeAt(i); return u; }; window.__nat = new Float32Array(d(n).buffer); window.__grd = new Float32Array(d(g).buffer); window.__fp = d(f); }, [b64(nat), b64(grd), b64(fp)]);
dim = await page.evaluate(([c, d]) => { d.nat = window.__nat; d.grd = window.__grd; d.fp = window.__fp; return eval(c)(d); }, [planCode, { J: { x0: J.x0, y0: J.y0, res: J.res, nx: J.nx, ny: J.ny }, roads: roads.map(r => ({ ri: r.ri, S: r.S })), label: `${L}: plan view of the disturbance (top-down, north up) with the plan's reach` }]);
await page.setViewportSize({ width: dim.W, height: dim.H });
writeFileSync(join(outDir, `${name}${suf}_plan.png`), await page.screenshot({ type: 'png', clip: { x: 0, y: 0, width: dim.W, height: dim.H } }));
// ---- crest / toe height profile along each road (plan values: wall_top = crest, wall_foot = toe), natural ground at the footprint edge, road level
{
  const f1 = v => (Math.round(v * 10) / 10).toFixed(1);
  const rows = [];
  for (const r of roads) for (const sd of [0, 1]) rows.push({ r, sd });
  const cw = 1500, rh = 300, W = cw, H = rows.length * rh + 34;
  const svg = [`<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" font-family="sans-serif"><rect width="${W}" height="${H}" fill="#fff"/><text x="8" y="22" font-size="15" font-weight="bold">${L}: crest and toe height profile along the road (metres; chainage s along the road, from the plan ribbons)</text>`];
  rows.forEach(({ r, sd }, n) => {
    const S = r.S.filter(s => !s.br && !s.tu), oy = 34 + n * rh, pl = 50, pr = 20, pt = 40, pb = 60, pw = W - pl - pr, ph = rh - pt - pb;
    if (!S.length) return;
    const sg = sd === 0 ? 1 : -1;
    const s0 = S[0].s, s1 = S[S.length - 1].s;
    const vals = [];
    const rec = S.map(s => { const p = s.pl[sd], e = s.hw + 0.5, nxv = -Math.sin(s.h) * sg, nyv = Math.cos(s.h) * sg;
      const nz = samp(nat, s.x + nxv * e, s.y + nyv * e);
      const wall = p.wall_h >= 0.05 && p.type === 2, rock = p.type === 3;
      const o = { s: s.s, road: s.z - 0.15, nat: nz, top: wall ? p.wall_top : rock ? s.z - 0.15 + (p.height || 0) : NaN, foot: wall ? p.wall_foot : rock ? s.z - 0.15 : NaN, h: wall ? p.wall_h : rock ? (p.height || 0) : 0, type: p.type, ext: s.ext };
      for (const v of [o.road, o.nat, o.top, o.foot]) if (!Number.isNaN(v)) vals.push(v); return o; });
    const zmin = Math.min(...vals) - 1, zmax = Math.max(...vals) + 1;
    const X = s => pl + (s - s0) / (s1 - s0) * pw, Y = z => oy + pt + (zmax - z) / (zmax - zmin) * ph;
    svg.push(`<rect x="2" y="${oy + 2}" width="${W - 4}" height="${rh - 4}" fill="none" stroke="#bbb"/>`);
    for (let z = Math.ceil(zmin / 2) * 2; z <= zmax; z += 2) svg.push(`<line x1="${pl}" y1="${Y(z)}" x2="${pl + pw}" y2="${Y(z)}" stroke="#eee"/><text x="4" y="${Y(z) + 3}" font-size="10" fill="#444">${z}</text>`);
    const line = (key, col, w, dash) => { let d = '', on = false; rec.forEach(o => { const v = o[key]; if (Number.isNaN(v)) { on = false; return; } d += (on ? 'L' : 'M') + X(o.s).toFixed(1) + ' ' + Y(v).toFixed(1); on = true; }); svg.push(`<path d="${d}" fill="none" stroke="${col}" stroke-width="${w}"${dash ? ' stroke-dasharray="5 4"' : ''}/>`); };
    line('nat', '#888', 1.6, true); line('road', '#2060d0', 2, false); line('foot', '#b05010', 2.2, false); line('top', '#d010d0', 2.2, false);
    const walls = rec.filter(o => o.h >= 0.05);
    const hmax = walls.reduce((a, o) => Math.max(a, o.h), 0), hmin = walls.length ? walls.reduce((a, o) => Math.min(a, o.h), 99) : 0;
    const first = walls[0], last = walls[walls.length - 1];
    svg.push(`<text x="${pl}" y="${oy + 18}" font-size="12.5" font-weight="bold">road ${r.ri}, ${sd === 0 ? 'left' : 'right'} side: s ${f1(s0)} to ${f1(s1)} m</text>`);
    svg.push(`<text x="${pl}" y="${oy + 33}" font-size="10.5" fill="#333">${walls.length ? `${walls.some(o => o.type === 3) ? 'ROCK FACE' : 'wall'} stations ${walls.length} (every 2 m): height min ${f1(hmin)} / max ${f1(hmax)} m; first wall station s ${f1(first.s)} (h ${f1(first.h)}), last s ${f1(last.s)} (h ${f1(last.h)}); crest max ${f1(Math.max(...walls.map(o => o.top)))} m, toe min ${f1(Math.min(...walls.map(o => o.foot)))} m` : 'no wall or rock face on this side (slope, supported or structure)'}</text>`);
    svg.push(`<text x="${pl}" y="${oy + rh - 12}" font-size="10" fill="#666">blue road formation level (surface - 0.15), grey dashed natural ground 0.5 m outside the footprint edge, magenta wall crest (wall_top), brown wall toe (wall_foot); x axis s (m)</text>`);
    for (let s = Math.ceil(s0 / 20) * 20; s <= s1; s += 20) svg.push(`<text x="${X(s) - 8}" y="${oy + pt + ph + 14}" font-size="10" fill="#444">${s}</text>`);
  });
  svg.push('</svg>');
  await page.setContent('<body style="margin:0">' + svg.join('') + '</body>');
  await page.setViewportSize({ width: W, height: H });
  writeFileSync(join(outDir, `${name}${suf}_profile.png`), await page.screenshot({ type: 'png', clip: { x: 0, y: 0, width: W, height: H } }));
}
await browser.close();
console.log('wrote', join(outDir, `${name}${suf}_sections.png`), 'and _plan.png');
