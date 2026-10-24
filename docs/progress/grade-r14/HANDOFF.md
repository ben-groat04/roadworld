# grade-r14 PHASE 1b HANDOFF (builder, Sonnet 5.5)

## Skipped, refused, failed or BLOCKED (first)
See STATUS.md (same list, authoritative) and FAULTS.md. Summary: steep_pair no_bare_steps 1/197 (1.099 m) fails in gcc; scene_cpp s4_retaining_wall_run no_bare_steps 5/355662 (6.96 m at x=83, y 7.5..9.5, tunnel portal facing a RockFace, no headwall); scene.mjs 20/21 (JS twin, 6.87 m); bridge-end 4.4 m face in s7; case 3 items, case 1 grass strip, lakeside parapet, road-edge barrier, verge size, fail_first files, prior audit table, reference fetches, LAYER_HANDOVER.md / comparer patch, tunable count all NOT done.

## Next builder: start here
1. Portal facing a rock face (fixes steep_pair 1.099 and s4 6.96 together): in grading.cpp wall_runs, a portal station only joins a neighbouring WallSlope (w_flag). Tried: join a neighbouring cut RockFace too (rock_nb) and end the run at the first rock station. Result: s4 steps 5 -> 2 but retain_bad broke on steep_pair (x=126,y=20.4: ground behind 29.45, top 39.4) and over_height_cliff (x=144,y=5.4): the headwall height (ground at the plane + 0.2, cap wall_cap) tops above the ground behind the wall. Needs the headwall top clamped to the ground behind, or the rock face's own dl pulled in near the plane. Reverted.
2. Case 3 (s7 upper road left side: 8 m RockFace, photo shows a wooded slope), gabion height/setback, drainage channel, case 1 grass strip, parapet/barrier, verge size: see the brief's NOT DONE list.
3. Return-wall and ease code are in place and tested; debug env vars in tests/test_grading.cpp (CP_DUMP_PLAN, CP_DUMP_RUNS, CP_DUMP_ROW, CP_DUMP_COL, CP_DUMP_STEPS, CP_DUMP_CREASE).

## Done (committed)
- Ease at slope/rock switches (3 creases gone, limit 0.3 unchanged); wall_end_rate 0.45.
- Return wall in the end plane (strict end-plane test passes on adjacent_levels), wing skip beside same-level road, bridge/portal-end cap skip. End section sheet: sheets/s7_adjacent_levels_endsections.png via prototypes/mesh-view/tools/endsheet.mjs.
- Renders: s4, s4b, s7 sim renders in this folder (regen.sh <scenario>, scratch helper roadworld-scratch/rg.sh).

## Suites
gcc: full 435 cases, 434 pass, 1 fails (steep_pair no_bare_steps); grading* 31 cases, 30 pass. Interchange pier case is should_fail (expected).
scene_cpp.mjs: only s4_retaining_wall_run fails (above). scene.mjs --check 20/21.
MSVC: clean build + run of the final state started 10:02, not finished when I stopped; results will be in roadworld-scratch/grade-r14/build-msvc.test.log (the existing file there before it finishes is the OLD 23 Oct run: 431 of 435 pass).
