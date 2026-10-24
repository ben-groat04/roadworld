// Generates a T-junction layout + a top-down view at a photo's framing.
//   node gen.mjs <name> --main a_road_rural --minor b_road_rural --main_dir -50 --minor_rel 101 [--hand left|right] [--rf m --rb m | --radius m] [--mpp 8] [--px 560] [--out dir]
//   --node_px x,y  pixel of the junction node in the photo (camera shifted to match)
// main_dir: heading of the main road (deg, sim frame: x east, y north, CCW). minor_rel: outward heading of the minor road
// relative to main_dir (90 = square T, minor on the main road's left side). The camera looks straight down at the node,
// north up, at `mpp` pixels per metre and `px` x `px` pixels (the 12.5 cm aerials are 560 px at 8 px per metre).
import { writeFileSync, mkdirSync } from 'node:fs';
import { resolve } from 'node:path';
const a = process.argv.slice(2); const name = a[0];
const o = (k, d) => { const i = a.indexOf('--' + k); return i >= 0 ? a[i + 1] : d; };
const mainT = o('main', 'a_road_rural'), minorT = o('minor', 'b_road_rural'), main2T = o('main2', '');
const md = +o('main_dir', 0), rel = +o('minor_rel', 90), hand = o('hand', 'left');
const rad_o = o('radius', ''), rf_o = o('rf', ''), rb_o = o('rb', ''), mpp = +o('mpp', 8), px = +o('px', 560), out = resolve(o('out', '.'));
const rad = Math.PI / 180, L = 250;
const kap = +o('kap', 0); // minor road heading change in degrees per 10 m going out from the node (CCW +)
const kapm = +o('kapm', 0), kapm2 = +o('kapm2', kapm); // kapm2: the +main side's curvature when it differs from the -main side's // main road heading change in degrees per 10 m along +main (CCW +): a constant-curvature arc through the node, heading md there
function mainPts(sign) { // from the node outwards (sign +1 along +main, -1 along -main), 10 m steps to L
  const pts = [[0, 0, 0]]; let x = 0, y = 0;
  for (let s = 0; s < L; s += 10) { const h = (md + (sign > 0 ? kapm2 : kapm) * (sign * (s + 5)) / 10) * rad; x += sign * Math.cos(h) * 10; y += sign * Math.sin(h) * 10; pts.push([x, y, 0]); }
  return pts;
}
const dirv = d => [Math.cos(d * rad), Math.sin(d * rad)];
const [mx, my] = dirv(md), [nx, ny] = dirv(md + rel);
function minorPts() {
  // from the node outwards along heading md+rel, turning kap degrees per 10 m; returned far end first, node last
  const pts = [[0, 0, 0]]; let h = (md + rel) * rad, x = 0, y = 0; const step = 5;
  for (let s = 0; s < 150; s += step) { x += Math.cos(h) * step; y += Math.sin(h) * step; h += kap * rad * step / 10; pts.push([x, y, 0]); }
  return pts.reverse();
}
const sty = k => { const s = o(k, ''); return s ? { style: JSON.parse(s) } : {}; }; // --style_main / --style_main2 / --style_minor: the road's "style" (deviations from its road type), JSON
const lay = {
  format: 'cp-test-layout', version: 1, name, region: 'uk', driving_side: hand,
  roads: [
    ...(main2T ? [{ type: mainT, ...sty('style_main'), points: mainPts(-1).reverse(), notes: 'major road, -main half' }, { type: main2T, ...sty('style_main2'), points: mainPts(1), notes: 'major road, +main half' }]
      : [{ type: mainT, ...sty('style_main'), points: [...mainPts(-1).reverse(), ...mainPts(1).slice(1)], notes: 'major road' }]),
    { type: minorT, ...sty('style_minor'), points: minorPts(), notes: 'minor road' },
  ],
  junctions: {}, cameras: [],
};
mkdirSync(out, { recursive: true });
// per-corner radii: --rf = corner between the minor road and the +main direction (interior angle = minor_rel), --rb = the -main corner (180 - minor_rel); --radius sets both
const rf = rf_o || rad_o, rb = rb_o || rad_o;
const cr = [];
const rfr = +o('rfr', 1), rbr = +o('rbr', 1); // reach ratios: tangent length along the main road's edge / along the minor road's edge
const rfl = +o('rfl', 0), rbl = +o('rbl', 0); // leave distances (m from the kerb-line vertex): where the kerb leaves the main edge and the marks start
const ent = (r, rr, l, arm_b) => ({ node: [0, 0], arm_a: [nx * 30, ny * 30], arm_b, ...(r ? { radius: +r } : {}), ...(r && rr !== 1 ? { taper: 1 / rr } : {}), ...(l ? { leave: l } : {}) });
if (rf || rfl) cr.push(ent(rf, rfr, rfl, mainPts(1)[4].slice(0, 2)));
if (rb || rbl) cr.push(ent(rb, rbr, rbl, mainPts(-1)[4].slice(0, 2)));
if (cr.length) lay.junctions.corner_radii = cr;
writeFileSync(`${out}/${name}.layout.json`, JSON.stringify(lay, null, 1));
const foot = px / mpp, fov = 40, h = (foot / 2) / Math.tan(fov / 2 * rad);
const np = o('node_px', '').split(',').map(Number); // pixel of the junction node in the photo: the camera is shifted so the node lands there
const ox = np.length === 2 ? (px / 2 - np[0]) / mpp : 0, oy = np.length === 2 ? (np[1] - px / 2) / mpp : 0;
const view = [{ name: name + '_top', pos: [ox, oy - 0.4, h], target: [ox, oy, 0], fov, near: 1, shadow: 80, exposure: 0.9, width: px, height: px }];
writeFileSync(`${out}/${name}.views.json`, JSON.stringify(view, null, 1));
console.log(name, 'footprint', foot, 'm, h', h.toFixed(1));
