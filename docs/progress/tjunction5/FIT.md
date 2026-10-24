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
| 90 | lane row (turn-in 21 / 21) | 1.61 (after re-registration; 1.22 before it, on a render whose lines lay up to 5 m from the photo lines) | 0.62 (free radii 9.3 / 48.7 m) |
| 91 | lane row | 0.56 | 0.18 |
| 94 | lane row | 0.61 | 0.45 |

89 override reason: its turn-in corner is tight (10.3 / 13.0), opposite to 90, 91, 94; default row gives 2.1 m error on the W corner, typed corners 0.14 m. Kept as a typed layout override (toggle), 1 of 3 lane photos disagrees.
78: default 1.3 m (signed +1.3, the render's corner is slightly larger than the photo's); fit wants 13.0 / 9.6 and 10.4 / 6.9, smaller than the shared 14.5 / 11.0. Left on the shared row (one photo, within 1.3 m).

## IoU (reproducible: `node go.mjs <case>`; whole-view threshold 6; photo-only area is mostly verge tracks and pale margins read as asphalt, so the mouth box is the useful number)
Whole view: 77 0.932, 78 0.599, 79 0.526, 80 0.790, 81 0.608, 89 0.761, 90 0.468, 91 0.499, 94 0.709.
81 lower corner box (140,230,260,380): 0.503 plain, 0.848 with `--gamma 0.45` (shadow lift). Render-only area 0 m2, photo-only 42.4 m2: the render has too little asphalt in that corner; the white diagonals there belong to the ghost island (other round).

## Registration (paint correlation, `autoreg.mjs`; dl along, dh across, metres)
80: dl 2.2, dh 0.35 (previous registration put the far edge about 3 m into the hedge). 78, 79, 81, 89, 90, 91, 94 applied in spec.json. Residual line offsets after registration about 0.4 m or less for 77, 79, 80, 81, 89; 91 about 0.3 m.

## Approach curvature (fit2 with kap free, clean mask: edge lines and kerb traces, not the hedge shadow; kap = degrees of heading change per 10 m, `node fit2.mjs <case> --free rf,rb,rfr,rbr,ds,minor_h,kap`)
| photo | fit2 best kap | trace RMS at the fit | trace RMS as built, kap 0 | trace RMS as built, spec kap | verdict |
|---|---|---|---|---|---|
| 78 | 0 | 0.79 | 1.31 | 1.31 (kap 0) | straight: the fit keeps 0 |
| 80 | +2.6 | 0.20 (0.20 at kap 0, same corners) | 0.45 | 0.45 (kap 0) | no gain from curvature (0.00 m): straight kept |
| 81 | -0.75 | 1.22 | 3.59 (trace doubtful, see below) | 3.59 (kap 0) | straight kept |
| 89 | -6.6 | 0.14 | 0.41 | 0.14 (kap -6.59) | curved: kept in spec.json |
| 91 | -3.2 | 0.18 | 0.85 | 0.56 (kap -3.19) | curved: kept in spec.json |
These are the clean-mask numbers asked for in prior audit item 11; reason (b) no longer applies, the answer is measured.

## 81 lower corner (prior audit item 7)
The traced lower kerb of 81 is doubtful (the photo's lower mouth is in shadow); fitting corners to the trace gives a tight 3 m corner (trace RMS 0.76 m) but the photo mask says otherwise. Box 140,230,260,380 at the default sweep (shared 14.5 / 11.0 row, no typed corner): IoU 0.501 plain, 0.849 with --gamma 0.45 (render-only 0.0 m2, photo-only 42.1 m2). With the traced tight corners the gamma IoU falls to 0.641. So the default sweep stays, per reason (b) with this number. The photo-only 42 m2 lies in the ghost-island hatching of the lower mouth (owned by the ghost-island round). Reproduce: `node go.mjs 81`, then `node iou.mjs <photo> <render_top.png> 308.05 237.69 --thr 6 --box 140,230,260,380 [--gamma 0.45]`.
The whole-view trace RMS of 81 (3.59 m, lower corner 5.7 m signed) is therefore a trace artefact, not a render fault.

## Registration of 90 (re-done, this is the number that changed)
The lateral paint profile of 90 (`node prof.mjs 90 <info.json>`) showed the render lines at -5.75, -3.45, 0.05, 3.45 m against photo lines at -2.85 and 0.85 m only (nearest-line offsets 2.9, 0.6, 0.8, -2.6 m): the camera was off. `autoreg.mjs 90` converged to dl 1.5 m, dh -5.1 degrees; the profile is now photo lines -3.45, -0.05, 3.75, 4.35 against render lines -5.75 (hard margin), -3.35, 0.05, 3.45: nearest offsets -0.1, -0.1, 0.3 m for the three painted lines. ds and minor_h refitted (ds -5.13 m, minor_h -11.63 degrees). 80 profile after its registration: photo -3.85, -0.95, 0.55, 3.65 against render -3.75, -0.95, 0.95, 3.75 (offsets -0.1, 0.0, -0.4, -0.1 m).
