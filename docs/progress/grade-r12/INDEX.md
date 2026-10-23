# Render and sheet index, grade-r12

Regenerate: `docs/progress/grade-r12/regen.sh [scene ...]` (needs a cmake build dir with export_mesh and libs, g++, node + Edge). Layouts in `layouts/`, cameras in `views/` (same cameras as round 9 to 11).

| file | what |
|---|---|
| s4b_side_hill_realistic_{aerial,end,street,alongA,alongB}.png | case 1: one road on a 0.4 side hill, 3 m walls with a 1:1.75 bank, free ends |
| s4_retaining_wall_run_{aerial,end,street,alongA,alongB}.png | case 2: 0.85 hill, road at grade on a cut shelf, rock face from the roadside |
| s7_adjacent_levels_{aerial,end,end_west,between,street,alongA,alongB}.png | case 3: two levels, shared wall with rail and foot channel, free ends |
| sheets/<scene>_sections.png | dimensioned sections (4 stations + both free ends), plan ribbon and raster, labels say plan or raster |
| sheets/<scene>_plan.png | plan-view sheet (cut/fill, reach, wall solids) |
| sheets/<scene>_profile.png | crest and toe height along each side, rock faces included |
| scene_cpp.txt | scene_cpp.mjs on the three dumps: plan_types_valid, wall_height_cap, wall_end_rate, ribbon_closed, ground_under_road, median_flat, ground_hidden_by_walls, no_bare_steps, crease_info |
| LAYER_HANDOVER.md | layer owner hand-over (struct sizes, removed members) |
Composites (private) are in C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\_compare\grade-r12\ (names in COMPARE.md).
