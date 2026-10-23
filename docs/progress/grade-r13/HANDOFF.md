# grade-r13 HANDOFF (phase 1, fix and build)

## Skipped, refused or failed (read first)
- BLOCKED decision 2 (s7 shared wall stops at end plane): a wall end needs a wing or taper or a bare cliff stands there. The strict end-plane test is restored and fails only for adjacent_levels (about 14 m past the plane). Not goalpost-moved.
- BLOCKED decision 1 (wall height follows ground, 0 at each end): tried wall rake and headwall removal; feasible side-hill sections then need a wall at the end station or become Refuse. Reverted. Needs a roll-over design in the solid boundary.
- BLOCKED 3 real creases at wall-solid and bench-plateau ends (hard boundary between solid texels and blended displacement). The tightened crease test (mask = g.fp, ditch, steps over 1.2 m, 1-texel ring) now reports them: 3 extra failing assertions.
- BLOCKED decision 4 (rock face max 12 m, delete short_tall and 12.5 m allowance): a 12 m cap turns the 0.85 stress hill into a full tunnel and exposes steep_pair wing-wall faults beside portals. Reverted; short_tall still present.
- NOT DONE: case 1 grass strip at foot and removal of detached downhill gabion strip; case 3 items (tall rock wall outside upper road, gabion height/setback in along view, drainage channel, photo curve); lakeside parapet; road-edge barrier; verge size from street photo; tile-size gate extension; COMPARE.md; wall height-follows-ground.
- Pre-existing: scene.mjs --check is 20/21 (JS no_bare_steps).
- Last render faults for next round: wall in alongA very tall and plain, courses barely visible; end view has a rounded hood-like wall end and a thin detached strip at the downhill foot.
- MSVC suite result: see bottom (filled in if finished).

## Done
- Decision 3: overburden bench comment/region.json now state photo evidence (04, 98, 38 show none; only TDOT drawing 05). Measurement note belongs in STATUS (phase 2).
- Decision 9: 5 tunables deleted from GradingParams (slope_run_slack, structure_gap, structure_min_run, plane_over, plane_margin), now constants in grading.cpp (kSlopeRunSlack, kPlaneMargin, kPlaneOver, kStructureGap, kStructureMinRun). GradeLayer struct sizes unchanged, no LAYER_HANDOVER change.
- Decision 5 (partial): gabion drawn with courses. structure_mesh.cpp emit_stepped_wall emits course ledges (wall_course_height 0.5 m in data/regions/uk/region.json; structure_mesh.h, region_pack.h/.cpp parse it; WallSpec.course_h; ledge proud 0.08, height 0.08; shared walls get 0).
- Decision 7: crease test masks footprint only with stale comment rewritten (tests/test_grading.cpp); median_flat removed from prototypes/road-draw/tools/scene_cpp.mjs; sheets.mjs side-ribbon loop skips c.ext; composite.mjs label no longer doubled.
- Decision 8: use street/47_wall-gabion-a66-north-side.jpg (and aerial/31_a66_gabion_retaining_wall_uk.jpg) instead of street/55 (Bhutan) for case1_alongA and case3_end; pairing happens at composite time (phase 2).
- Decision 10: fail_first evidence in fail_first/ (end_plane_strict, crease_footprint_mask_only, gabion_courses, all *.r12code.txt). New test: gabion courses in tests/test_structure_mesh.cpp.

## Driving each case with real input
- Case 1 (photo 46 gabion wall) and case 3 (end): `bash docs/progress/grade-r13/regen.sh s4_retaining_wall_run` (writes 5 PNGs: aerial, alongA, alongB, street, end; layouts/ and views/ here are the inputs). Only the end render is committed.
- Case 2 (stress hill / lakeside): `bash docs/progress/grade-r13/regen.sh <scenario>` with the scenario name from layouts/.
- Tests: `bt.sh "<doctest filter>" <tail lines>` in C:\Users\bgbg0\Documents\Programming\roadworld-scratch (shared scratch; build+filtered test run). Full suite: `timeout 900 ctest --test-dir build`.
- Text check: `node prototypes/road-draw/tools/scene.mjs --check`.

## Files changed
sim_core/src/grading.cpp, sim_core/include/cp/grading.h, sim_core/src/structure_mesh.cpp, sim_core/include/cp/structure_mesh.h, sim_core/include/cp/region_pack.h, sim_core/src/region_pack.cpp, data/regions/uk/region.json, tests/test_grading.cpp, tests/test_structure_mesh.cpp, prototypes/road-draw/tools/scene_cpp.mjs, prototypes/mesh-view/tools/sheets.mjs, prototypes/mesh-view/tools/composite.mjs.

## Suites (final)
gcc and MSVC both: 435 cases, 433 pass, 2 fail, 6 assertions fail = 2 known pier assertions + 1 strict end-plane (adjacent_levels) + 3 real creases (BLOCKED above).
