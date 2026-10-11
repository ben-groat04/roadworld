# Compare (round 9): render | reference photo | before, same camera
Composites (private, they contain the photos) are under docs/reference/_compare/2026-10-11-structures-r9/. This file lists names and verdicts only. Before = round 8 render with the same camera (docs/progress/2026-10-11-structures-r8/).

| case | render | reference | composite | before-same-camera |
|---|---|---|---|---|
| s7 split level, road ends | s7_adjacent_levels_end.png | street/50_split-level-m5-gordano-valley.jpg | 2026-10-11-structures-r9/s7_adjacent_levels_end__vs__50.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r8/s7_adjacent_levels_end.png |
| s7 split level, aerial | s7_adjacent_levels_aerial.png | street/51_split-level-a40-hillside.jpg | 2026-10-11-structures-r9/s7_adjacent_levels_aerial__vs__51.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r8/s7_adjacent_levels_aerial.png |
| s4b wall on a side hill | s4b_side_hill_realistic_alongB.png | street/55_wall-bhutan-chelela-paro-145.jpg | 2026-10-11-structures-r9/s4b_side_hill_realistic_alongB__vs__55.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r8/s4b_side_hill_realistic_alongB.png |
| s4b wall end | s4b_side_hill_realistic_end.png | street/46_wall-gabion-retaining-end.jpg | 2026-10-11-structures-r9/s4b_side_hill_realistic_end__vs__46.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r8/s4b_side_hill_realistic_end.png |
| s6 embankment side | s6_embankment_side_close.png | street/42_embankment-motorway-grass-field.jpg | 2026-10-11-structures-r9/s6_embankment_side_close__vs__42.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r8/s6_embankment_side_close.png |
| s5 cutting | s5_cutting_along.png | street/38_cutting-chalk-benched-a27.jpg | 2026-10-11-structures-r9/s5_cutting_along__vs__38.png | C:/Users/bgbg0/Documents/Programming/roadworld-wt-grade-r9/docs/progress/2026-10-11-structures-r8/s5_cutting_along.png |

Verdicts from the composites (each judged against the one photo named; I opened the s7 end, s4b alongB composites myself, the other four were not individually inspected after generation):
- s7 end vs 50: the huge smooth bulge / bowl past the road ends is gone (bounded, see views_disturb/*_disturb_top.png); a small crescent pit and a short dark gully remain above the upper road's end. Photo 50 has no such feature (the wall just continues); layout and look both not matching yet.
- s4b alongB vs 55: nearly identical to before at this camera (the change is off-camera); wall top is a raked line like 55 but the render's wall is brick-textured and the bank behind has no vegetation, so look is far from the photo.
