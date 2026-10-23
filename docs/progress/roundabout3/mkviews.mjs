// Writes views.json: cameras at the scale and orientation of each photo (sim metres, x east, y north).
// whole: nadir 139.4 m (vertical fov 50, 130 m square footprint = aerial 64/66/65, 8 px/m).
// arm_*: nadir 53.6 m, 50 m footprint (aerial 68/69/72/73), arm axis up (N) or left (W), ring at the far end.
// Ring outer kerb radius R_OUT = 18 + 3.25 + 0.15 = 21.4 m (fixture roundabout R 18); old fixture R 15 uses its own file.
import { writeFileSync } from 'node:fs';
const fov = 50, hFor = f => f / (2 * Math.tan(fov * Math.PI / 360));
const v = (name, pos, target, w, h, extra = {}) => ({ name, pos, target, fov, near: 1, shadow: 90, exposure: 0.9, width: w, height: h, ...extra });
function make(R) {
  const rOut = R + 3.4, island = R - 3.4;
  const cy = island + 38 - 25;           // frame centre: island kerb 38 m below the top edge (aerial 68)
  const eye = (name, dist, w, h) => ({ name, pos: [-1.6, -(rOut + dist), 1.2], target: [-1.2, -rOut + 4, -2.6], hfov: 70, near: 0.2, shadow: 80, exposure: 0.9, width: w, height: h });
  return [
    v('C1_whole_topdown', [0, 0, hFor(130)], [0, 0, 0], 1040, 1040),
    v('C2_arm_N_topdown', [0, cy, hFor(50)], [0, cy, 0], 800, 800),
    v('C2_arm_W_topdown', [-cy, 0, hFor(50)], [-cy, 0, 0], 800, 800),
    eye('C3_drivers_eye_37m', 37, 1600, 1200),
    eye('C3_drivers_eye_27m', 27, 1600, 1200),
  ];
}
writeFileSync('views.json', JSON.stringify(make(18), null, 1));
writeFileSync('views_old.json', JSON.stringify(make(15), null, 1));
