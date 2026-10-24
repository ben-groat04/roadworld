// skews.mjs : 90/60/45 degree T, both driving sides, default region rows (no typed corners), node centred. Writes $SCR/sk/s<ang><L|R>_top.png
import { prepare, render, SCR } from './lib.mjs';
const out = [];
for (const ang of [90, 60, 45]) for (const hand of ['left', 'right']) {
  const p = prepare('77', { axis: [280, 280, 0], node: [280, 280], minor_h: ang, kap: 0, rf: null, rb: null, rfl: null, rbl: null, rfr: null, rbr: null, style_minor: null, style_main: null, ds: 0, dl: 0, dh: 0, hand, main: 'b_road_rural_main', minor: 'rural_minor_5m5', tag: 's' + ang + hand[0].toUpperCase() + '_' }, { out: SCR + '/sk' });
  out.push(render(p));
}
console.log(out.join('\n'));
