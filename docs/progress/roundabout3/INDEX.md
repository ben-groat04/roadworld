# INDEX: roundabout round 3 renders

Fixture `roundabout_r20` (4 b_road arms, one lane per direction, ring node radius 20 m: outer kerb 22.25 m, 44.5 m across like aerial 64; single-lane ring 6.5 m). Variants in `after/variants.png`: `roundabout` (R 18), `roundabout3`, `roundabout5`, `roundabout_small` (R 8), `roundabout_large` (R 30, two-lane type by default), `roundabout_2lane`. Regenerate: `regen.sh <export_mesh.exe> <scene> <folder> <views json>` (views.json from `node mkviews.mjs`); composites `mkcomp.sh`.

| file | camera |
|---|---|
| after/C1_whole_topdown.png | nadir 139 m, 130 m footprint, 8 px/m (aerial 64/66/65) |
| after/C2_arm_N_topdown.png, C2_arm_W_topdown.png | nadir 54 m, 50 m footprint (aerial 68/69/72/73) |
| after/C3_drivers_eye_37m.png, C3_drivers_eye_27m.png | 1.2 m eye, 70 deg hfov, horizon 40 % (street 90/91; no photo readable) |
| after/variants.png, var_*/V_whole.png | whole ring, 139 m up, six scenes |
| verge/C3_drivers_eye_37m.png, C3_drivers_eye_27m.png (+ C1, C2) | scene roundabout_verge: edge-of-town arms (kerb, grass bank, no footway) at the street-photo cameras; paired with street 90-93 in K3 |
| before/* | the same cameras, round 2 geometry (commit 18f9289) on the same fixture |
| views.json, views_r18.json, views_var.json, mkviews.mjs, regen.sh, compose.mjs, mkcomp.sh | camera and tooling files |
