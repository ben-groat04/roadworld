# INDEX: roundabout round 2 renders

Fixture `roundabout` (4 b_road arms, one lane per direction, ring node radius 18 m, single-lane ring). Variants: roundabout3, roundabout5, roundabout_small (R 8), roundabout_large (R 30), roundabout_2lane. Regenerate: `regen.sh <export_mesh.exe> <scene> <folder> <views json>`; cameras from `mkviews.mjs`; composites `mkcomp.sh`.

| file | camera |
|---|---|
| after/C1_whole_topdown.png | nadir 139 m, 130 m footprint, 8 px/m (aerial 64/66) |
| after/C2_arm_N_topdown.png, C2_arm_W_topdown.png | nadir 54 m, 50 m footprint (aerial 68/69/72/73) |
| after/C3_drivers_eye_37m.png, C3_drivers_eye_27m.png | 1.2 m eye, 70 deg hfov, horizon 40 % (street 90/91) |
| before/* | same cameras, round 1 geometry, fixture R 15 |
| var_roundabout3, var_roundabout5, var_roundabout_small, var_roundabout_2lane/V_whole.png | whole ring, 100 m up |
