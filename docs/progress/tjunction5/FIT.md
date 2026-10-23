# tjunction5 fit record (no photos here; numbers only)

Reproduce: `node evalcase.mjs <case>` (trace RMS of the built junction against the kerb trace in `traces.json`, metres), `node go.mjs <case>` (render, box and whole-view IoU), `node fit2.mjs <case>` (pattern search). All need `export_mesh.exe` from the build (env `EXE`, `DATA`).

## Model
A bellmouth corner is a conic from tangent point P to Q with control point V (the kerb-line vertex). Two tangent lengths define it: `run_out_m` along the major road's kerb, `set_back_m` up the minor road's. Radius = sqrt(run_out * set_back) * tan(theta/2), so acute corners come out tight and obtuse ones sweeping with the same lengths. Rows in `region.json` `junction.corner_radius_by_class`; the turn-in corner (the one a vehicle turning off the major road passes: left turn where driving is on the left) may carry its own `turn_in_*` pair.

## Per-corner fits (tangent lengths, major / minor, metres; T = turn-in corner)
| photo | corner A | corner B | fit trace RMS (m) |
|---|---|---|---|
| 77 | 12.6 / 11.9 (T) | 17.6 / 7.8 | 0.29 |
| 78 | 13.0 / 9.6 (T) | 10.4 / 6.9 | 0.65 / 0.93 |
| 79 | 10.5 / 11.8 (T) | 18.2 / 12.1 | 0.58 |
| 80 | 19.9 / 13.3 (T) | 13.5 / 14.6 | 0.20 |
| 89 | 10.3 / 13.0 (T) | 12.5 / 8.8 | 0.14 |
| 90 | 20.8 / 23.3 (T) | 12.2 / 22.6 | 0.95 |
| 91 | 20.5 / 20.1 (T) | 8.4 / 9.8 | 0.18 |
| 94 | 21.9 / 22.8 (T) | 12.3 / 8.6 | 0.45 |

Rural minors and aprons (77-80): no turn-in difference, mean run-out 14.5 m, set-back 11.0 m (8 corners, run-out 10.4-19.9, set-back 6.9-14.6). Single-track lanes (90, 91, 94): turn-in corner about 21 / 21, the other about 11 / 12. 89 contradicts (turn-in tight) and keeps typed corners (reason below).

## Region rows used (default build, no typed corner values) and trace RMS
| photo | row | RMS default | RMS fit |
|---|---|---|---|
| 77 | rural minor 14.5 / 11.0 | 0.41 | 0.29 |
| 78 | class 44 apron row 14.5 / 11.0 | 1.31 | 0.79 |
| 79 | class 44 apron row | 0.71 | 0.58 |
| 80 | rural minor row | 0.45 | 0.20 |
| 81 | wide minor row | 3.59 (lower corner, shadow, see below) | not fitted |
| 89 | lane row, typed override kept | 1.64 default, 0.14 typed | 0.14 |
| 90 | lane row (turn-in 21 / 21) | 1.22 | 0.95 |
| 91 | lane row | 0.56 | 0.18 |
| 94 | lane row | 0.61 | 0.45 |

89 override reason: its turn-in corner is tight (10.3 / 13.0), opposite to 90, 91, 94; default row gives 2.1 m error on the W corner, typed corners 0.14 m. Kept as a typed layout override (toggle), 1 of 3 lane photos disagrees.
78: default 1.3 m (signed +1.3, the render's corner is slightly larger than the photo's); fit wants 13.0 / 9.6 and 10.4 / 6.9, smaller than the shared 14.5 / 11.0. Left on the shared row (one photo, within 1.3 m).

## IoU (reproducible: `node go.mjs <case>`; whole-view threshold 6; photo-only area is mostly verge tracks and pale margins read as asphalt, so the mouth box is the useful number)
Whole view: 77 0.932, 78 0.599, 79 0.526, 80 0.790, 81 0.608, 89 0.761, 90 0.468, 91 0.499, 94 0.709.
81 lower corner box (140,230,260,380): 0.503 plain, 0.848 with `--gamma 0.45` (shadow lift). Render-only area 0 m2, photo-only 42.4 m2: the render has too little asphalt in that corner; the white diagonals there belong to the ghost island (other round).

## Registration (paint correlation, `autoreg.mjs`; dl along, dh across, metres)
80: dl 2.2, dh 0.35 (previous registration put the far edge about 3 m into the hedge). 78, 79, 81, 89, 90, 91, 94 applied in spec.json. Residual line offsets after registration about 0.4 m or less for 77, 79, 80, 81, 89; 91 about 0.3 m.
