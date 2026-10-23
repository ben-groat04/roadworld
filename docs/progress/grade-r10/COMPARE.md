# Compare (round 10): render | reference photo | round 9 before, same camera

Composites are private (they contain the photos): `C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\_compare\grade-r10\`. This file lists names and verdicts only. "Before" = the round 9 render with the same camera (`roadworld-wt-grade-r9\docs\progress\2026-10-11-structures-r9\`). All composites and sheets were opened by me.

Sheets (`sheets/<scene>_sections.png`, `_plan.png`, `_profile.png`) read BOTH the plan ribbons (`ground.json` samples: one section polyline per station and side, drawn red; plan reach `e_end` and `daylight_e` in the plan view; crest `wall_top` and toe `wall_foot` in the profile) AND the raster the render reads (`ground.bin`: natural dashed grey, graded black, cut and fill colours and footprint in the plan view).

| case | render | reference | composite | before-same-camera |
|---|---|---|---|---|
| 1 side hill, wall along | s4b_side_hill_realistic_aerial.png | street/46_wall-gabion-retaining-end.jpg | grade-r10/case1_aerial_vs46.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r9/s4b_side_hill_realistic_aerial.png |
| 1 wall seen along | s4b_side_hill_realistic_street.png | street/55_wall-bhutan-chelela-paro-145.jpg | grade-r10/case1_street_vs55.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r9/s4b_side_hill_realistic_street.png |
| 1 wall end / bridge | s4b_side_hill_realistic_end.png | street/95_axenstrasse-old-road-on-cliff-oblique.jpg | grade-r10/case1_end_vs95.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r9/s4b_side_hill_realistic_end.png |
| 2 hillside 0.85, aerial | s4_retaining_wall_run_aerial.png | street/94_axenstrasse-parapet-wall-netted-overhang.jpg | grade-r10/case2_aerial_vs94.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r9/s4_retaining_wall_run_aerial.png |
| 2 street | s4_retaining_wall_run_street.png | street/98_a82-pulpit-rock-steep-rock-cut-soil-nails.jpg | grade-r10/case2_street_vs98.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r9/s4_retaining_wall_run_street.png |
| 2 end | s4_retaining_wall_run_end.png | street/100_a82-pulpit-rock-netted-rock-face.jpg | grade-r10/case2_end_vs100.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r9/s4_retaining_wall_run_end.png |
| 3 split level, end | s7_adjacent_levels_end.png | street/50_split-level-m5-gordano-valley.jpg | grade-r10/case3_end_vs50.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r9/s7_adjacent_levels_end.png |
| 3 aerial | s7_adjacent_levels_aerial.png | street/99_split-level-m5-naish-hill.jpg | grade-r10/case3_aerial_vs99.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r9/s7_adjacent_levels_aerial.png |
| 3 between the roads | s7_adjacent_levels_between.png | street/50_split-level-m5-gordano-valley.jpg | grade-r10/case3_between_vs50.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r9/s7_adjacent_levels_end.png |

Verdicts (each against the named photo; layout scored apart from look):
- case 1 vs 46 and 55: layout matches (wall along the cut side, top raking with the hill, bank above untouched, wall ends buried; fill side a low parapet wall). Look does not: pink brick-like panel against dark stone or gabion. Before had a floating second ribbon and a pale slab at the end; both gone.
- case 1 end vs 95: deck on a wall into the hillside, wings at the abutments: plausible layout; photo 95 is a cliff, so it is a structure-type reference only.
- case 2 vs 94, 98, 100: structure on the downhill side (deck with edge beams) and a textured, ledged rock face uphill: matches the idea of 94 and 98 (road on a shelf, rock above). The face is smoother and more regular than the real rock, the ledges are faint and the cut end is saw-toothed. Before: beige slab and orange slab, both gone.
- case 3 vs 50 and 99: two roads at two levels with one wall between (the lower road owns it), ends taper into the bank, no pit or gully. Photo 50's wall is taller (6-8 m) and has a barrier and a drain; ours is 1.5-2.6 m here and has neither. Look differs.

Sections against technical drawings (sense check, `docs/reference/technical/NUMBERS.md`, never a test):
- Agrees: side slopes 1 in 2 (SD/7/2 cut and fill 2:1; SD/7/1A "a typical maximum"; A83 embankment 1V:2H); verge or formation strip about 1.0-1.5 m; toe ditch about 0.4-0.5 m deep.
- Differs: A83 cutting widening 1V:3H (ours 1:2); ditch 0.9 m minimum with field drains (ours 0.4 m); our rock face 0.5H:1V is steeper than N16 rock 1H:1V (its steepened 0.5H:1V matches) and flatter than TDOT presplit 0.25H:1V; our ledge 9 m with 3 m berm against TDOT catchment 6.4 m for a cut up to 12 m and A83 bench 0.5 m (a slope-benching detail, not a rock catch bench); no UK retaining-wall drawing was found.
