# INDEX: roundabout round 4 renders

| file | camera / scene |
|---|---|
| after/P64_whole.png | scene `photo_bloxham_a361` (arms drawn along the traced centrelines of aerial 64), nadir 139 m, 8 px/m, origin = island centre |
| after/P64_arm_N/E/S/W.png | same scene, nadir 54 m, 50 m footprint, centred (2,29), (37,4), (14,-38), (-30,-15) |
| after/R14_whole.png, R14_arm_N/E.png | scene `roundabout_r14` (R 14.5, two-lane ring, class 2) |
| after/R20_whole.png | scene `roundabout_r20` (radial, class 3) |
| after/K3_eye_27m.png, K3_eye_37m.png | `roundabout_verge`, 1.2 m eye, 70 deg hfov (R3 camera) |
| views_arm.json, views_eye.json, views_r14.json, rr.sh, ov.sh, g.sh, gridcrop.mjs, compose.mjs | cameras and tools (gridcrop: gridded photo crops in ring-centred metres, with trace overlay) |
Trace data: data/regions/uk/roundabout_traces/bloxham_a361.json. Tests: tests/test_roundabout_traces.cpp (+ trace report cases, which only print).
