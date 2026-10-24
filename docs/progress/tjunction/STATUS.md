## Skipped, refused or failed

References opened: 5 of 6 listed
- not opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\MATCHED.md (the file did not exist at any time during my run, checked at start and again mid-run; the reference agent had not written it). I used the T-junction photos it was fetching instead (aerial/77, 80, 81 were already in aerial/ and are true top-downs of plain T junctions), and never paired a near miss: aerial/15 is used for framing only, as the brief said.
- B3 (ghost-island right-turn lane on the major road): NOT attempted. The turn-pocket generator is off in the UK pack and has no command (docs/junctions.md section 9); the brief said only after B1 and B2 match, and they match for layout, not yet for look.
- Not verified: Unreal side (new region keys are not wired there, not touched, as briefed). Skewed T junctions (street/26 and aerial/77 are 40-60 degree skews) were not rendered or tested; only the perpendicular T and mirrored driving sides.
- Suite: all green on gcc and MSVC (see "Suite and checks"). An early gcc run (before the final code) showed failures in grading and structure-bridge tests plus mine; they did not recur in the final full run and I did not investigate them (not touched by my diff).
- Other agents' branches (roundabout, slip road) not merged or checked; I edited only the T-junction give-way/stub code paths, the `give_way` region keys, one-line guards in arrows() and wheel_overlap(), and added a new test file.

## Reference files opened

Case: B1 top-down plain T | Opened: aerial/77_oxon_ortho_tjunction_rural_t15_12cm.png, aerial/81_oxon_ortho_tjunction_rural_t7_12cm.png, aerial/80_oxon_ortho_tjunction_rural_hatched_edge_t8_12cm.png, aerial/15_stockiemuir_road_t_junction_residential.jpg, aerial/14_laceby_crossroads_village.jpg
Case: B2 driver's eye from the minor road | Opened: street/26_junction-t-minor-double-dash-give-way.jpg, gsv/Screenshot 2026-10-10 180653.png, gsv/Screenshot 2026-10-10 180248.png, gsv/Screenshot 2026-10-10 180306.png
Also opened (spec): docs/road-marking-rules.md, street/INDEX.md (T sections), gsv/INDEX.md, aerial/INDEX.md, and the previous round's AUDIT.md (C:\Users\bgbg0\Documents\Programming\roadworld-wt-junc\docs\progress\2026-10-11-junction-markings\AUDIT.md). aerial/14 is a regional view of a roundabout and crossroads from altitude: not usable, noted only. aerial/80 and gsv 180306 are plain-T-with-hatched-edge and ghost-island views: opened, used for the broken-edge facts only.

## Own fault list and residual

Full passes in FAULTS.md (3 passes). Residual: junction fill apron on kerbless rural roads (geometry, not markings), ground/look, skewed T not covered, B3 not attempted, Unreal wiring not done.

## Changes (file:function)

- sim_core/src/markings.cpp: `major_edge_s`, `arm_has_clear_corridor` (new free functions); `compute_arm_layout` (give-way line at the major road's edge); `JGen::give_way_and_stop` (span out to the bellmouth kerb, whole width when the arm has no centre line, surface following), `JGen::corner_kerb_lateral`, `JGen::approach_centre_stubs` (new); `JGen::arrows` (min_tip beyond the triangle); `wheel_overlap` (bellmouth beside the inbound lane counts as wheel path); `parse_junction` (six new `give_way` keys).
- sim_core/include/cp/markings.h: `GiveWayRule` six new fields (defaults keep the old behaviour; testland untouched).
- data/regions/uk/marking_rules.json: `give_way_low`/`give_way_high` two rows; `give_way` keys `at_major_edge`, `major_edge_clear_m`, `span_to_kerb`, `span_inset_m`, `centre_stub`, `centre_stub_end_m`; triangle `gap_from_line_m` 6.5.
- tests/test_tjunction_mouth.cpp (new, registered in tests/CMakeLists.txt): line at the major edge, two rows, spans past one lane to the kerb, stops at the centre line, whole width without a centre line, triangle 1.5-2.5 lane widths back, centre stub within 2.5 m of the apex, no tick marks, broken edge across the mouth with no solid edge line; four driving-side/mirror combinations. tests/test_markings.cpp: the old T test updated to the new properties (line at the driving edge 3.25 m, 0.6 m deep, flared; marks-inside-trim check excludes line, triangle, stub).
- data/layouts/ref/uk_priority_tjunction.json, uk_priority_tjunction_lane.json (new layouts); docs/progress/tjunction/ (views, regen.sh, composite.mjs, mk_compare.sh, renders).

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| Line at the major edge, double row, spans across the mouth, triangle back, stub, edge dashes, same pattern as gsv 180653 | docs/reference/_compare/tjunction/B2c_vs_gsv180653.png |
| Same on a top-down matched to a plain rural T photo | docs/reference/_compare/tjunction/B1_top_vs_aerial81.png, B1_top_vs_aerial77.png |
| Whole-width line on a lane without centre line (street/26, aerial/77) | docs/reference/_compare/tjunction/L1_top_lane_vs_aerial77.png, L2_vs_street26.png |
| Urban T keeps legit bay dividers, line at the kerb edge | docs/reference/_compare/tjunction/D_interchange_tee.png |
| Before (stub at the trim, triangle jammed) | docs/progress/tjunction/before/B1_top_down.png |

## Suite and checks

Clean build dirs (build-gcc: g++ 15 Ninja Release; build-msvc: Visual Studio 18 2026 Release), full ctest on the final code and data: gcc 1/1 passed (409 s, 400 test cases), MSVC 1/1 passed (390 s). The markings tests (47 cases incl. the 2 new ones, 647256 assertions) re-run on both after the last data edit: all pass. The full MSVC run started just before the last data edit (give_way_high 0.6/0.3), which was followed by the 47-case re-run above, not a second full run.

## Next step

Fix the junction fill apron on kerbless roads (junction_geometry.cpp), then B3 once turn pockets are enabled; wire the six `give_way` keys in Unreal.
