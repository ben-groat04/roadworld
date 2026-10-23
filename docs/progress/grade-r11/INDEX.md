# Render and sheet index, grade-r11

Regenerate: `docs/progress/grade-r11/regen.sh [scene ...]` (needs a cmake build dir with export_mesh and libs, g++, node + Edge). Layouts in `layouts/`, cameras in `views/` (same cameras as round 9 and 10).

| file | what |
|---|---|
| s4b_side_hill_realistic_{aerial,end,street,alongA,alongB}.png | case 1: one road on a 0.4 side hill, walls, free ends |
| s4_retaining_wall_run_{aerial,end,street,alongA,alongB}.png | case 2: 0.85 hill, rock face, viaduct on columns, landings |
| s7_adjacent_levels_{aerial,end,end_west,between,street,alongA,alongB}.png | case 3: two levels, shared wall, free ends |
| sheets/<scene>_sections.png | dimensioned sections: 4 stations (mid-run, run start, wall end = last station, worst slope) + both free ends half way down the decay window, both sides, plan ribbon polyline over the raster |
| sheets/<scene>_plan.png | plan-view disturbance sheet (cut/fill colours, plan reach e_end and daylight_e) |
| sheets/<scene>_profile.png | crest and toe height along each side from the plan ribbons |
| gradelayer_comparer.patch, LAYER_HANDOVER.md | layer owner hand-over |
| scene_cpp.txt | scene_cpp.mjs output on the three dumps |
Composites (private) are in C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\_compare\grade-r11\ (names in COMPARE.md).
