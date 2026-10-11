# INDEX: roundabout round renders (docs/progress/roundabout)

Fixture `roundabout` (`sim_core/tools/scene_fixture.cpp`): four two-way b_road arms, ring radius 15 m. Regenerate: `regen.sh <export_mesh.exe> <folder>` (views in `views.json`).

| file | camera | note |
|---|---|---|
| after/R1_whole_topdown.png | nadir 75 m, whole ring | final |
| after/R2_south_arm_topdown.png | nadir 54 m, south arm, ring at top | final, matches aerial 63 |
| after/R3_south_arm_drivers_eye.png | 1.6 m eye, 60 m before the ring | final, matches street 30 |
| after/R4_oblique_whole.png | oblique 40 m | final |
| after/R5_south_arm_elevated.png | 7 m high, 52 m back | final, matches street 28 |
| after/R6_north_arm_topdown.png | nadir 54 m, north arm, ring at bottom | final, matches aerial 68/72 |
| before/R1 to R6 | same cameras | branch base e0c0d4b, same fixture |
| interchange/A_roundabout_aerial60.png, B_roundabout_south_arm_aerial.png | junction-markings round cameras A and B | item 7 investigation (bridge deck in the foreground of B, elevated terminal) |

Other files: `views.json` (cameras), `regen.sh`, `compose.mjs` (composite tool, writes only to the private `_compare` folder), STATUS.md, FAULTS.md, COMPARE.md.
