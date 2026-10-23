# tjunction6 fit record (numbers only; no photos here)

All numbers below come from ONE script run at the final code and data (MSVC Release build, `build/sim_core/tools/export_mesh.exe`):
`node docs/progress/tjunction6/evalcase.mjs 77 78 79 80 81 89 90 91 94` (trace RMS of the built junction against the hand-traced kerb in `traces.json`, metres),
`node docs/progress/tjunction6/go.mjs <case> tag='"x"'` (render and whole-view IoU, threshold 6), and the doctest probe
`sim_core_tests -tc="tjunction6 probe*"` (give way row run along the main edge). Env: `EXE=<wt>/build/sim_core/tools/export_mesh.exe`, `DATA=<wt>/data`.
Photos are 12.5 cm orthophotos, 560 px, 8 px per metre, north up. Per-case inputs are in `spec.json` (the same values are written into `data/layouts/photo_cases/aerial_<n>.layout.json` by `makelayouts.mjs`).

## Model
A bellmouth corner is a conic from tangent point P to Q with control point V (the kerb-line vertex): `run_out_m` along the main road's kerb, `set_back_m` up the minor road's, radius = sqrt(run_out * set_back) * tan(theta / 2), so the acute corner is tight and the obtuse one sweeping. The drawn kerb and every painted mark start where the kerb LEAVES the main edge, `leave` m from the vertex (region `junction.corner_leave_m`, class rows `leave_m`), not at the conic's virtual tangent points. Typed per-node `corner_radii {node, arm_a, arm_b, radius, taper, leave}` carry a photo's own corner where the class row cannot (listed per case below); a case with `rf` null uses the region rows only.

## Trace RMS per corner (m) at the final HEAD
| photo | corner 1 | corner 2 | combined | corners: how built |
|---|---|---|---|---|
| 77 | U 0.44 | L 0.56 | 0.50 | region rows only (no typed corner) |
| 78 | U 0.68 | L 1.00 | 0.84 | typed (rf 9, rb 9.28, taper 0.71 / 1.71, leave 4.67) |
| 79 | U 0.87 | L 0.70 | 0.80 | region rows only |
| 80 | W 0.49 | E 0.44 | 0.47 | typed (rf 13.92, rb 13.5, taper 1.5 / 0.53) |
| 81 | U 1.38 | L 1.42 | 1.39 | typed (rf 30.38, rb 4.0, taper 0.21 / 0.71, leave 3.25): residual, see below |
| 89 | W 0.15 | E 0.14 | 0.15 | typed (rf 8.73, rb 12.71, taper 1.35 / 0.85, leave 13) |
| 90 | U 0.34 | L 0.30 | 0.32 | typed (rf 8.06, rb 56.17, taper 1.49 / 0.64, leave 19.19 / 22) |
| 91 | U 0.21 | L 0.78 | 0.52 | typed (rf 8.81, rb 24, taper 0.79 / 0.84, leave 7.5 / 10.8) |
| 94 | U 0.60 | L 0.13 | 0.47 | typed (rf 23.63, rb 11.06, taper 0.2 / 1.56, leave 4.57 / 11.13) |

Every corner is at or below 1.0 m except both 81 corners (1.38, 1.42). 78 L is 1.00 (rounds to the limit).

## Give way / broken edge row run along the main edge (m): render (doctest probe) against the photo (hand-read, 8 px per metre)
| photo | render | photo | difference | pinned in `tests/test_tjunction6.cpp` |
|---|---|---|---|---|
| 77 | 22.77 | 22.9 | 0.13 | yes, within 1.5 m |
| 78 | 21.67 | 20.8 | 0.87 | yes |
| 79 | 21.31 | 21.8 | 0.49 | yes |
| 80 | 24.00 | 23.2 | 0.80 | yes |
| 81 | 16.77 | 18.0 | 1.23 | yes |
| 89 | 5.29 | 5.0 | 0.29 | yes (also: one row, 4.0 to 6.5 m wide) |
| 90 | 40.38 | not readable | n/a | no: the dashed edge line runs past the frame (BLOCKED in STATUS) |
| 91 | 22.84 | 22.0 | 0.84 | yes |
| 94 | 28.42 | not readable | n/a | no: same reason |

Round 5 had 77 at 34.6 m (11.7 m too long): `fail_first_extents.txt`.

## Whole-view IoU (threshold 6; the photo-only area is mostly verge tracks, field gates and pale margins read as asphalt, and tree shadow)
77 0.933, 78 0.558, 79 0.497, 80 0.782, 81 0.590, 89 0.764, 90 0.485, 91 0.480, 94 0.749.
Photo-only / render-only area (m2): 77 13.4 / 21.6, 78 397.6 / 24.7, 79 575.4 / 1.9, 80 137.4 / 20.6, 81 71.1 / 231.3, 89 155.1 / 0.3, 90 714.6 / 23.3, 91 434.4 / 25.0, 94 189.2 / 34.0.
Round 5 audit reproduced IoU for 77 0.932, 78 0.599, 79 0.526, 80 0.790, 81 0.608, 89 0.761, 90 0.448, 91 0.499, 94 0.709. IoU on 78, 79, 91 is lower than round 5 (photo-only areas there include footways, parked cars and verge the model does not build; I did not separate them by mask, so this is a reading, not a measurement); the kerb traces above are the measure of the corner shape.
81 render-only 231 m2: the render's main road continues under tree shadow where the photo mask loses the road (explained in the round 5 audit, not a fault).

## Registration (render camera against the photo, from `spec.json`)
| photo | dh (deg) | ds (m) | dl (m) | minor heading | main curvature | minor curvature |
|---|---|---|---|---|---|---|
| 78 | 0.7 | -1.31 | -0.25 | 143 | 0 | 0 |
| 79 | -0.4 | -1.94 | 0.15 | 143.75 | 0 | 0 |
| 80 | 0.35 | 2.31 | 2.2 | -132.13 (refit on the lane line this round, was -133.63) | 0 | 0 |
| 81 | -0.5 | 0 | 0.05 | 172 | 0 | 0 |
| 89 | 0.2 | -1 | 0 | 79 (re-traced on the lane line) | 0 | 0 (round 5: -6.59 deg / 10 m, lane then 3-5 m off) |
| 90 | -5.1 | -5.13 | 1.5 | -11.63 | 0 (measured straight on a clean mask; the 5 degree heading change is the registration) | 0 |
| 91 | -0.2 | -0.88 | -1.75 | 171 | 0 | -3.19 |
| 94 | 0.2 | 1.88 | -0.45 | 176.5 (re-measured this round) | 0 | 0 |

## Notes per case (what the fit says, in metres from the photo)
- 81: both corners 1.4 m. The upper corner is real kerb (tight, tangent run 30 m along the main edge with a 4 m set back); the lower trace sits in tree shadow and next to the ghost island hatching, so the trace itself is doubtful by about 1 m. Typed values reach 1.38 / 1.42 and no further without a degenerate radius (a free fit gave extreme radii). Open as reason (b) in STATUS.
- 90: rb 56 m is large but is what the photo's long straight apron kerb needs (free fit in round 5 asked for 9.3 / 48.7).
- 94: pale hard margin 1.3 m both sides (measured on the clean left side, 1.2 to 1.5), carrying the dashed edge line.
