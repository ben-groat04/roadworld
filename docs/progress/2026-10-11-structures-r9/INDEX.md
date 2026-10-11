# Structures round 9 (11 Oct 2026): hard bound on earthworks (uphill, downhill, past road ends)
All nine C++ scenes re-rendered with the r8 cameras (regen.sh; gcc Release). Disturbance tools: disturb_all.sh <tag> -> views_disturb/. Before = round 8 code (branch agent/grading-r6 at 2aff581 plus the dump option), tag `before`; after = tag `after`.

## Disturbed width, C++ scenes (ground changed by more than 0.1 m against the original terrain; max / mean over all stations and both sides of all roads, beyond the formation edge; free-end run-out = furthest changed ground from the end centre minus half width, nearest-to-this-end texels)
Note: the measure walks along the section normal and stops at another road's corridor; in s7 the roads face each other so their inner sides are the other road's earthworks, not chasing.

| scene | before: max / mean (m) | after: max / mean (m) |
|---|---|---|
| s1_bridge_over_road | 17.0 / 6.1; free ends max 1.7 | 17.0 / 6.0; free ends max 1.6 |
| s2_bridge_short_gap | 1.5 / 1.4; free ends max 1.6 | 1.5 / 1.4; free ends max 1.6 |
| s3_tunnel_portal | 18.5 / 9.9; free ends max 33.8 | 17.0 / 8.3; free ends max 14.2 |
| s4_retaining_wall_run | 48.0 / 35.5; free ends max 52.4 | 20.5 / 19.8; free ends max 14.4 |
| s4b_side_hill_realistic | 48.5 / 8.8; free ends max 49.7 | 21.0 / 4.5; free ends max 17.7 |
| s5_cutting | 22.5 / 5.5; free ends max 1.7 | 16.0 / 4.7; free ends max 1.6 |
| s6_embankment | 12.0 / 8.7; free ends max 1.7 | 12.0 / 8.7; free ends max 1.6 |
| s7_adjacent_levels | 48.0 / 1.7; free ends max 48.0 | 16.5 / 1.3; free ends max 14.7 |
| s8_interchange | 19.0 / 6.5; free ends max 1.7 | 15.5 / 5.7; free ends max 1.6 |

Bound stated and tested (C++ test "grading invariants: hard bound ..." on all 18 golden cases, no waiver): changed ground at most 22.5 m from the nearest road / wall solid (B = verge 1.5 + slope_max_run 15 + roll-over 2 + hinge 0.5 + ditch 1.5 = 20.5 m, +1.5 m cut-back, +0.5 tolerance) and at most end_run_out + 4 = 16 m beyond a free road end. Measured in that test: furthest from a solid 11.5-20.5 m, past a free end 5.5-11 m.

## JS prototype (grade_golden.mjs --disturbed; ground changed > 0.3 m; max / mean width beyond the formation edge over all sides of all roads)
| case (JS prototype, ground changed > 0.3 m) | before: max / mean width beyond the formation edge, all sides (m) | after: max / mean |
|---|---|---|
| straight_crossfall | 9.5 / 8.0 | 9.5 / 7.9 |
| cutting | 19.5 / 8.4 | 15 / 7.4 |
| embankment | 16.5 / 7.2 | 16 / 7.1 |
| tight_curve_high_fill | 16.5 / 9.9 | 16 / 9.8 |
| wall_steep_side | 11.5 / 4.2 | 11.5 / 3.9 |
| bridge_valley | 15.5 / 3.4 | 11 / 2.9 |
| tunnel_curved_grade | 17.5 / 7.8 | 13 / 7.3 |
| dual_pair | 36.5 / 17.5 | 28.5 / 15.0 |
| steep_pair | 35.5 / 14.9 | 34 / 14.1 |
| crossing_and_ends | 60 / 12.1 | 60 / 12.0 |
| bench_side_hill | 12.5 / 4.2 | 10.5 / 4.0 |
| over_height_cliff | 60 / 35.5 | 19 / 13.8 |
| side_hill_realistic | 6 / 0.6 | 6 / 0.6 |
| stress_gradient_085 | 19.5 / 9.8 | 19 / 9.8 |
| adjacent_levels | 32 / 15.8 | 31.5 / 15.8 |
| embankment_end | 12.5 / 7.2 | 12.5 / 7.1 |
| cutting_toe | 15.5 / 7.0 | 15 / 7.0 |
| short_run_between_bridges | 12.5 / 3.6 | 10.5 / 3.3 |
| s4b_side_hill_realistic | 41 / 2.1 | 18.5 / 1.9 |

## Images
- Renders (after, r8 cameras): s1_bridge_over_road_aerial.png, s1_bridge_over_road_street.png, s2_bridge_short_gap_aerial.png, s2_bridge_short_gap_street.png, s3_tunnel_portal_aerial.png, s3_tunnel_portal_street.png, s4b_side_hill_realistic_aerial.png, s4b_side_hill_realistic_alongA.png, s4b_side_hill_realistic_alongB.png, s4b_side_hill_realistic_end.png, s4b_side_hill_realistic_street.png, s4_retaining_wall_run_aerial.png, s4_retaining_wall_run_alongA.png, s4_retaining_wall_run_alongB.png, s4_retaining_wall_run_end.png, s4_retaining_wall_run_street.png, s5_cutting_aerial.png, s5_cutting_along.png, s5_cutting_crest_profile.png, s5_cutting_end.png, s5_cutting_street.png, s5_cutting_toe.png, s5_cutting_toe_section.png, s6_embankment_aerial.png, s6_embankment_along.png, s6_embankment_end.png, s6_embankment_runout_close.png, s6_embankment_side_close.png, s6_embankment_street.png, s6_embankment_toe_profile.png, s7_adjacent_levels_aerial.png, s7_adjacent_levels_alongA.png, s7_adjacent_levels_alongB.png, s7_adjacent_levels_between.png, s7_adjacent_levels_end.png, s7_adjacent_levels_end_west.png, s7_adjacent_levels_street.png, s8_interchange_aerial.png, s8_interchange_street.png
- Disturbance views and sections: views_disturb/<scene>_<before|after>_disturb_top.png, _disturb_end.png, _sections.png, _metrics.json (plus intermediate tags t1..t9 from this round's iterations; t-tags are working files)
- Composites (private): docs/reference/_compare/2026-10-11-structures-r9/ (see COMPARE.md)
