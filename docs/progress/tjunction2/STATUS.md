## Skipped, refused or failed

References opened: 24 of 24 listed (aerial 77, 78, 79, 80, 81, 89, 90, 91; MATCHED.md; road-marking-rules.md; round 1 AUDIT.md, STATUS.md, FAULTS.md, after/B1_top_down.png; the auditor's r_skew60L, r_skew60R, r_skew45L top.png; plus the rectified copies rot77c..rot81c made by the earlier builder).
- Restart: the earlier builder's 13-file diff was unverified. I built it clean and ran the suite: 4 test cases failed (camber follow, arrow/triangle overlap, mouth length cap, old T test). Kept the design (chord give-way line, paved edge / verge fix, tests), fixed or rewrote the four (below), reverted nothing wholesale.
- Case 2 has two matching photos (78, 79) plus aerial/81 (skewed mouth with a triangle) as the third; I did not fetch a fourth. 78 turned out to be an ordinary 22.5 m mouth like 77; only 79 (35 m mouth, 7.9 m minor, corners about 16 m and 11 m) is a true wide mouth.
- Case 3: 89, 90, 91 were fetched by the earlier builder (logged in aerial/INDEX.md). The photos disagree: 89 and 91 show an unmarked lane mouth, 90 (a wider minor road) shows the double dotted line and a worn triangle. I followed the majority (data key `give_way.skip_unmarked: true`; false paints the lane too); both behaviours are tested.
- Not done / not verified: scene_check (prototype) not run (no prototype change; `data/` changed in a few keys). Unreal not touched. Aerial 80's ladder-hatched edge markings (white bars along the main edge) not built (not in the fault list, needs a new marking). One compiler only (gcc 16.1 Ninja Release); MSVC not run. One radius per T, so 79's two different corner radii (16 / 11 m) are rendered as 13 m both sides.
- Minor-road edge lines: the minor roads in aerial 77 and 80 have none; our b_road_rural has them (road-type palette, not the junction). Main road: edge line to edge line renders at about 6.9 m, matching 77, but a_road_rural adds 2 m of hard strip asphalt the photos do not show.
- "Single row beyond the minor centre line" measured on 77 and 80 only (two photos).

## Reference files opened

Case: 1 plain rural T | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/77_oxon_ortho_tjunction_rural_t15_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/81_oxon_ortho_tjunction_rural_t7_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/80_oxon_ortho_tjunction_rural_hatched_edge_t8_12cm.png
Case: 2 triangle / wider mouth | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/78_oxon_ortho_tjunction_triangle_t16_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/79_oxon_ortho_tjunction_triangle_t36_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/81_oxon_ortho_tjunction_rural_t7_12cm.png
Case: 3 single-track lane | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/89_oxon_ortho_lane_tjunction_single_track_c3_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/90_oxon_ortho_lane_tjunction_single_track_c11_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/91_oxon_ortho_lane_tjunction_single_track_c9_12cm.png
Also opened: docs/reference/MATCHED.md, docs/road-marking-rules.md, roadworld-wt-tjunction/docs/progress/tjunction/AUDIT.md, STATUS.md, FAULTS.md, after/B1_top_down.png, roadworld-scratch/audit-tjunction/r_skew60L/top.png, r_skew60R/top.png, r_skew45L/top.png.

## Own fault list and residual

Full passes in FAULTS.md (3 passes). Residual: road-type palette (minor edge lines, main strip width), per-corner radii, 80's hatched edge, MSVC and scene_check not run.

## Changes (file:function)

Measurements (24 px per metre rectified 12.5 cm photos; the earlier builder's for 77 and 80, mine for 78, 79, 81, 89): 77 mouth 22.9 m, corners 7.7 / 8.3 m, edge to edge 6.96 m, line on the edge line, two rows over the inbound half; 80 mouth 23.5 m, corners 7.5 / 9 m; 78 mouth 22.5 m (corners about 8.5 m, minor 5.4 m), triangle 2.4 m behind the line, 3.5 m high; 79 mouth 35 m, minor 7.9 m, corners about 16 / 11 m; 81 mouth about 18 m at a 60 degree skew, corners about 3 m; 89 mouth 18.7 m for a 4.4 m lane (corners about 7 m). All by eye, +-15 %.
- sim_core/src/markings.cpp: `MouthChord`, `JGen::find_mouth_chord`, `compute_chords`, `chord_line` (give-way line along the major edge line, tangent point to tangent point, any angle, both sides), `chord_z` (junction-surface blend: the edge-profile callback is not valid between the trim lines; this is why the line was buried except beside the minor axis), `approach_centre_stubs`, `mouth_edges` (far edge line unbroken; near edge replaced by the line), arrows `min_tip` clears a triangle placed behind a zebra, `compute_arm_layout` and `parse_junction` (`skip_unmarked`), `dashed_polyline` lift.
- sim_core/include/cp/markings.h: `GiveWayRule::at_major_edge, single_row_outbound, skip_unmarked, centre_stub_end_m`.
- Edits OUTSIDE T-junction paths (roundabout work may collide): sim_core/src/junction_geometry.cpp (`compute_trims`, corner generation and outline use `paved_left()/paved_right()` instead of `kerb_*`: no asphalt on a verge, affects every kerbless arm incl. roundabout arms), sim_core/src/junction.cpp `make_arm` (verge_left/right), sim_core/include/cp/junction.h (`verge_*`, `paved_*()`), `arrows()` in markings.cpp (all junction kinds).
- data/regions/uk: marking_rules.json (`give_way` keys, `give_way_high` row offset 0.21 m, triangle gap 3.2 / base 1.4 / height 3.5 m, `skip_unmarked`), region.json (`corner_radius_by_class`: rural B minor onto rural A 14 -> 8 m, lane onto A/dual 10 -> 7 m).
- tests/test_tjunction_mouth.cpp: 8 cases over angles 90/60/45 and mirrors and both driving sides (surface = carriageway + minor + fillets with no far-side slab and no step at the minor trim; line on the edge line within 0.46 m and within 0.6 m of each tangent point; two rows then one; far edge unbroken; no near-edge dash in the mouth; stub 0.3 m short; triangle 2 to 5 m behind; lane unmarked; lane line = mouth length when switched on). Changed existing tests: test_markings.cpp "T junction give-way line" (expects 3.25 - 0.3: b_road has no edge line facing the side street, so the line centres on the lane edge), camber test (give-way line, triangle, centre stub lie between the trim lines where the edge-profile callback does not apply: skipped there, they follow the junction surface), test_junction_round3.cpp lane/dual row 10 -> 7 (aerial/89), the old `< 18` lane-length cap (no photo behind it; 89 gives 18.7 m at a square T, 90 about 31 m at a skew) now 19.5 / 31 m.
- Mutation check: shortening the inbound line by 1.6 m (half a lane) makes 2 test cases fail (16 assertions); reverted.
- Tools: docs/progress/tjunction2/gen.mjs (layout + camera at the photo's metres per pixel, orientation, node pixel), run.sh (export + render; right-hand via a scratch data copy), comp.py.

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| Mouth, line on the edge, far side clean, triangle: case 1 | docs/reference/_compare/tjunction2/b77_render_photo_before.png, b80_render_photo_before.png, b81_render_photo_before.png |
| 24 px/m comparison with the rectified 77 | docs/reference/_compare/tjunction2/z77_24pxm_vs_rectified.png |
| 90/60/45 degrees, both driving sides | docs/reference/_compare/tjunction2/skews_90_60_45_both_hands.png |
| Case 2 | b78_render_photo_before.png, b79_render_photo_before.png (same folder) |
| Case 3 lane unmarked, mouth | c89_render_photo_before.png, c91_render_photo_before.png, c90_render_photo_before.png |

## Suite and checks

gcc 16.1 Ninja Release, clean build, full `sim_core_tests.exe`: 407 test cases, 407 passed, 1 skipped; 3,538,734 assertions, 2 failed (the known pier case in test_structure_mesh.cpp, baseline). MSVC and scene_check not run.

## Next step

Fresh auditor. Then: per-corner radius overrides on the T (79), ladder hatching on the main edge (80), a 5.5 m rural minor road type without edge lines.
