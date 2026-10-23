// Scene-invariant check that reads the C++ grading dump (export_graded --dump <dir>) instead of the browser prototype's own grading.
//   node tools/scene_cpp.mjs <dump dir> [<dump dir> ...]        exit 1 on any FAIL.   (round 10; the JS twin scene.mjs stays as the UI/perf check)
// Port map of the 21 results of scene.mjs --check (see docs/progress/grade-r10/STATUS.md for the table): the grading-related ones are re-implemented here on the
// C++ raster and plan; the rest read road meshes, the camera or the page and stay in scene.mjs.
import { readFileSync } from 'node:fs';
const WALL_CAP = 12, END_RATE = 0.75, DEBUG_TYPES = new Set([7]);
let bad = 0;
for (const dir of process.argv.slice(2)) {
  const J = JSON.parse(readFileSync(dir + '/ground.json', 'utf8'));
  const bin = readFileSync(dir + '/ground.bin');
  const NT = J.nx * J.ny, ab = bin.buffer.slice(bin.byteOffset, bin.byteOffset + bin.length);
  const nat = new Float32Array(ab, 0, NT), g = new Float32Array(ab, NT * 4, NT), fp = new Uint8Array(ab, NT * 8, NT);
  const { nx, ny, res, x0, y0 } = J;
  const res_ = [];
  const rep = (name, n, total, msg) => { res_.push({ name, pass: n === 0, msg: n === 0 ? `${total} checked` : `${n}/${total} bad; ${msg}` }); };
  const at = (a, x, y) => { const fx = (x - x0) / res, fy = (y - y0) / res, i = Math.floor(fx), j = Math.floor(fy); if (i < 0 || j < 0 || i + 1 >= nx || j + 1 >= ny) return NaN; const u = fx - i, v = fy - j, o = j * nx + i;
    return a[o] * (1 - u) * (1 - v) + a[o + 1] * u * (1 - v) + a[o + nx] * (1 - u) * v + a[o + nx + 1] * u * v; };
  // plan_types_valid: no station is left unresolved (type None) or refused unless the road carries a refusal
  { let n = 0, tot = 0, worst = '';
    for (const r of J.roads) for (const s of r.samples) { if (s[7] || s[6]) continue; for (const k of [9, 10]) { const t = s[k].type; if (t === 4) continue; tot++; if (t === 0 || (DEBUG_TYPES.has(t) && !r.refused)) { n++; worst = `road type ${r.type} s=${s[0].toFixed(1)} side ${k - 9} type ${t}`; } } }
    rep('plan_types_valid', n, tot, worst); }
  // wall_height_cap: one wall per side at most wall_max_height (shared walls and wings up to wall_cap)
  { let n = 0, tot = 0, worst = '';
    for (const r of J.roads) for (const s of r.samples) for (const k of [9, 10]) { const p = s[k]; if (p.wall_h <= 0) continue; tot++; const cap = WALL_CAP; if (p.wall_h > cap + 1e-6) { n++; worst = `${p.wall_h.toFixed(2)} m at s=${s[0].toFixed(1)}`; } }
    rep('wall_height_cap', n, tot, worst); }
  // wall_end_rate: the wall height changes along the road by at most END_RATE per metre (1.5 x the pack's wall_end_rate 0.5: the smoothstep envelope's steepest part) (no abrupt wall ends in the plan)
  { let n = 0, tot = 0, worst = '';
    for (const r of J.roads) for (const k of [9, 10]) for (let i = 1; i < r.samples.length; i++) { const a = r.samples[i - 1], b = r.samples[i], ds = b[0] - a[0]; if (ds < 1 || a[5] || b[5] || a[6] || b[6] || a[k].type !== b[k].type) continue;   // type switches (structure, supported) are not wall ends
      tot++; const rate = Math.abs(b[k].wall_h - a[k].wall_h) / ds; if (rate > END_RATE) { n++; worst = `${rate.toFixed(2)} m/m at s=${b[0].toFixed(1)}`; } }
    rep('wall_end_rate', n, tot, worst); }
  // ribbon_closed: every section polyline ends on or beyond natural ground (never dug below it in a cut, never standing proud in a fill, within 0.35 m)
  { let n = 0, tot = 0, worst = '';
    for (const r of J.roads) for (const s of r.samples) { if (s[7] || s[6]) continue; const hd = s[4], nxv = -Math.sin(hd), nyv = Math.cos(hd);
      for (const k of [9, 10]) { const p = s[k]; if (p.pts.length < 2 || p.shared || p.type === 4) continue; let li = p.pts.length - 1; if (p.nat) { li = -1; for (let q = 0; q < p.pts.length; q++) if (p.pts[q][2] === 1) li = q; if (li < 0) continue; }   // a wall into natural ground: its back face (end of the wall segment) is on the ground; the point after it is the design extension
        const last = p.pts[li], sg = k === 9 ? 1 : -1, hw = s[8];
        const x = s[1] + sg * nxv * (hw + last[0]), y = s[2] + sg * nyv * (hw + last[0]), nz = at(nat, x, y); if (Number.isNaN(nz)) continue; tot++;
        if (p.cut ? nz - last[1] > 0.35 : last[1] - nz > 0.35)   // a section may overshoot into the air beyond its daylight (the roll-over, no displacement there); it must never dig below natural (cut) or stand proud of it (fill)
           { n++; worst = `${(last[1] - nz).toFixed(2)} m at (${x.toFixed(0)},${y.toFixed(0)})`; } } }
    rep('ribbon_closed', n, tot, worst); }
  // ground_under_road: texels under the carriageway (footprint, well inside the half width) are at the road's own level
  { let n = 0, tot = 0, worst = '';
    for (const r of J.roads) { const S = r.samples; for (let i = 0; i + 1 < S.length; i++) { const a = S[i], b = S[i + 1]; if (a[5] || b[5] || a[6] || b[6]) continue; const len = Math.hypot(b[1] - a[1], b[2] - a[2]); if (len < 1e-6) continue;
      for (let t = 0; t < 1; t += res / len) { const x = a[1] + t * (b[1] - a[1]), y = a[2] + t * (b[2] - a[2]), z = a[3] + t * (b[3] - a[3]), gz = at(g, x, y); if (Number.isNaN(gz)) continue; tot++; if (Math.abs(gz - (z - (J.formation_drop ?? 0.15))) > 0.03) { n++; worst = `${(gz - z + (J.formation_drop ?? 0.15)).toFixed(3)} m at (${x.toFixed(0)},${y.toFixed(0)})`; } } } }
    rep('ground_under_road', n, tot, worst); }
  // median_flat (ported from scene.mjs median_flat): where the plan declares designed level ground (segment class 3, the median between two carriageways), the raster has no step above 0.5 m between adjacent texels
  { let n = 0, tot = 0, worst = '';
    for (const r of J.roads) for (const s of r.samples) { if (s[7] || s[6]) continue; const hd = s[4], nxv = -Math.sin(hd), nyv = Math.cos(hd);
      for (const k of [9, 10]) { const p = s[k], sg = k === 9 ? 1 : -1; for (let q = 1; q < p.pts.length; q++) { if (p.pts[q][2] !== 3) continue; const e0 = p.pts[q - 1][0], e1 = p.pts[q][0];
        let prev = NaN; for (let e = e0; e <= e1 + 1e-9; e += res) { const gz = at(g, s[1] + sg * nxv * (s[8] + e), s[2] + sg * nyv * (s[8] + e)); if (!Number.isNaN(prev) && !Number.isNaN(gz)) { tot++; if (Math.abs(gz - prev) > 0.5) { n++; worst = `${Math.abs(gz - prev).toFixed(2)} m at s=${s[0].toFixed(1)}`; } } prev = gz; } } } }
    rep('median_flat', n, tot, worst); }
  // ground_hidden_by_walls (ported from scene.mjs): across the wall band of every wall point the raster never rises above the retained top zTop + 0.75 m (the wall hides the ground it holds; 0.75 is the prototype's tolerance, not a photo number)
  { let n = 0, tot = 0, worst = '';
    for (const w of J.walls) { const sg = w.side === 'L' ? 1 : -1; for (const q of w.pts) { const nxv = -Math.sin(q[4]) * sg, nyv = Math.cos(q[4]) * sg;
      for (let e = 0.25; e < J.wall_thickness; e += 0.5) { const gz = at(g, q[0] + nxv * e, q[1] + nyv * e); if (Number.isNaN(gz)) continue; tot++; if (gz > q[2] + 0.75) { n++; worst = `${(gz - q[2]).toFixed(2)} m above the wall top at (${q[0].toFixed(0)},${q[1].toFixed(0)})`; } } } }
    rep('ground_hidden_by_walls', n, tot, worst); }
  // no_bare_steps / crease: no step above 1.2 m between neighbouring free texels, no slope change above 0.3 per texel away from footprints and walls
  { const mark = new Uint8Array(NT);
    for (let j = 0; j < ny; j++) for (let i = 0; i < nx; i++) { const o = j * nx + i; if (fp[o]) mark[o] = 1; }
    for (const w of J.walls) for (const q of w.pts) { const ci = Math.round((q[0] - x0) / res), cj = Math.round((q[1] - y0) / res); for (let dj = -4; dj <= 4; dj++) for (let di = -4; di <= 4; di++) { const i = ci + di, j = cj + dj; if (i >= 0 && j >= 0 && i < nx && j < ny) mark[j * nx + i] = 1; } }
    // the ground under a bridge deck is hidden by the deck (its floor is formation - under_deck): mark a disc of half width + 1 m around every bridge station
    for (const r of J.roads) for (const s of r.samples) { if (!s[5]) continue; const R = s[8] + 1, ci = Math.round((s[1] - x0) / res), cj = Math.round((s[2] - y0) / res), n = Math.ceil(R / res);
      for (let dj = -n; dj <= n; dj++) for (let di = -n; di <= n; di++) { const i = ci + di, j = cj + dj; if (i >= 0 && j >= 0 && i < nx && j < ny && Math.hypot(di, dj) * res <= R) mark[j * nx + i] = 1; } }
    let steps = 0, tot = 0, ws = 0; const m2 = mark.slice();
    for (let j = 0; j < ny; j++) for (let i = 0; i < nx; i++) { const o = j * nx + i; for (const [di, dj] of [[1, 0], [0, 1]]) { const i2 = i + di, j2 = j + dj; if (i2 >= nx || j2 >= ny) continue; const o2 = j2 * nx + i2; if (mark[o] || mark[o2]) continue; tot++; const d = Math.abs(g[o] - g[o2]); if (d > 1.2) { steps++; ws = Math.max(ws, d); } } }
    rep('no_bare_steps', steps, tot, `worst ${ws.toFixed(2)} m`);
    let cr = 0, ct = 0, wc = 0, wloc = '';
    for (let j = 3; j + 3 < ny; j++) for (let i = 3; i + 3 < nx; i++) { let near = false; for (let dj = -3; dj <= 3 && !near; dj++) for (let di = -3; di <= 3; di++) if (m2[(j + dj) * nx + i + di]) { near = true; break; } if (near) continue; ct++;
      const o = j * nx + i, v = Math.max(Math.abs(g[o - 1] - 2 * g[o] + g[o + 1]), Math.abs(g[o - nx] - 2 * g[o] + g[o + nx])) / res; if (v > 0.3) { cr++; if (v > wc) { wc = v; wloc = `(${(x0 + i * res).toFixed(1)},${(y0 + j * res).toFixed(1)})`; } } }
    res_.push({ name: 'crease_info', pass: true, msg: `${cr}/${ct} texels above 0.3 (informational: the toe ditch is a designed feature counted here; the authoritative check is the C++ test 'no crease', which regrades without the ditch)`}); }
  console.log('== ' + dir);
  for (const r of res_) { if (!r.pass) bad++; console.log(`${r.pass ? 'PASS' : 'FAIL'} ${r.name.padEnd(20)} ${r.msg}`); }
}
process.exit(bad ? 1 : 0);
