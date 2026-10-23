# Index (round 10, grade-r10)

Renders (mesh-view, from the C++ grading via `export_graded --auto-structures --dump`): regenerate with `regen.sh [scene ...]`.
- s4_retaining_wall_run_{aerial,alongA,alongB,end,street}.png (case 2, 0.85 hill)
- s4b_side_hill_realistic_{aerial,alongA,alongB,end,street}.png (case 1)
- s7_adjacent_levels_{aerial,alongA,alongB,between,end,end_west,street}.png (case 3)

Sheets (`sheets/`): `<scene>_sections.png` (dimensioned stations, plan polylines and raster), `_plan.png` (plan view of the disturbance with the plan's reach), `_profile.png` (crest, toe and wall heights along each side).

Hand-in: STATUS.md, FAULTS.md, COMPARE.md, LAYER_HANDOVER.md, gradelayer_comparer.patch, regen.sh, layouts/, views/.
Not rendered this round: s1, s2, s3, s5, s6, s8 (layouts and view files are kept; s6 and s3 are round 11).
Private composites: docs/reference/_compare/grade-r10/ (case1_*, case2_*, case3_*; 9 files).
Suite counts: gcc 16 and MSVC 19.51: 399 cases, 2 failed assertions (the known ones), see STATUS.md.
