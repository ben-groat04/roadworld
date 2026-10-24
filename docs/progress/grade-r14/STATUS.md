# grade-r14 STATUS (phase 1b, Sonnet 5.5)

## Skipped, refused or failed
BLOCKED: steep_pair no_bare_steps (1/197, 1.099 m at 122.5,10.25; limit 1.01 unchanged) | tried: headwall at a portal that faces a cut RockFace (rock_nb in wall_runs; s4 steps 5 -> 2 but retain_bad broke on steep_pair x=126,y=20.4 and over_height_cliff x=144,y=5.4), reverted | blocked by: the headwall top (ground at the plane + 0.2) stands above the ground behind it | see: docs/progress/grade-r14/HANDOFF.md | needs: headwall top clamped to the ground behind, or the rock face dl pulled in near the plane
BLOCKED: scene_cpp s4_retaining_wall_run no_bare_steps (5/355662, worst 6.96 m at x=83, y=7.5..9.5; limit 1.2 unchanged) | tried: same headwall try as above | blocked by: same root cause (tunnel portal at s=214 facing a RockFace, wall_runs only joins a portal to a WallSlope) | see: docs/progress/grade-r14/HANDOFF.md | needs: same as above
BLOCKED: scene.mjs --check 20/21 (JS twin, no_bare_steps worst 6.87 m at 1681.5,1847.8) | tried: diagnosis only, the JS grading is prototypes/road-draw/src/earthworks.js, replaced by scene_cpp.mjs for grading | blocked by: no time in this phase | see: docs/progress/grade-r14/HANDOFF.md | needs: a builder on earthworks.js or a decision to retire scene.mjs grading checks
BLOCKED: s7 bridge-end floor 4.4 m cut face past the plane | tried: end_len for br ends is 0 by design; past_end cap skip fixed the 4 m grass fin only | blocked by: no free-end batter at a bridge end | see: docs/progress/grade-r14/s7_adjacent_levels_end.png | needs: a bridge-end run-out rule
BLOCKED: case 1 grass strip, case 3 (8 m RockFace on the s7 upper road where the photo shows a wooded slope, gabion height and setback, drainage channel, photo curve), lakeside parapet, road-edge barrier, verge size from the street photo | tried: nothing built (the phase went to the end-plane, ease and portal work) | blocked by: not attempted, no technical blocker | see: docs/progress/grade-r14/FAULTS.md | needs: a fresh builder
BLOCKED: fail_first files for the new tests (ease, return wall, wall_end_rate pin, wing skip, past_end cap skip), Prior audit items table, third wall-end photo, 3 side-hill viaduct photos, technical drawings, tunable count | tried: nothing | blocked by: not attempted | see: docs/progress/grade-r14/HANDOFF.md | needs: a fresh builder
BLOCKED: LAYER_HANDOVER.md and gradelayer_comparer.patch | tried: checked that GradeLayer structs are unchanged (RibbonStation gained internal alt[2]/altw[2] only) | blocked by: comparer not run | see: sim_core/include/cp/grading.h | needs: comparer run
Test-file edits flagged by the waiver guard (test_grading.cpp, test_region_pack.cpp, test_region_neutrality.cpp, test_structure_mesh.cpp, short_run_between_bridges.json) were made in earlier phases of this round (is_rough removal, answer B, wall cap 3 m, hard_strip 0.5, deleted prototype-match cases); this phase edited only the wall_end_rate pin (0.45). They need allow_waiver lines in the task file or a decision by the main session; not mine to grant.
Mask images fail the gate's flat-colour check: they were made by render.mjs in this worktree; cause not investigated.

## Items
| 1 | done | tests "grading plan: ..." pass on gcc (434/435 full suite) |
| 2 | done | tile-invariance tests pass (gcc) |
| 3 | done | wall mesh tile gate test passes (gcc) |
BLOCKED: item 4 comparer | tried: structs unchanged check | blocked by: comparer not run | see: HANDOFF.md | needs: comparer run
BLOCKED: item 5 scene check 21/21 | tried: scene_cpp 7/8 scenes clean, only s4_retaining_wall_run fails; scene.mjs 20/21 | blocked by: portal-RockFace cliff and JS twin | see: HANDOFF.md | needs: see above
| 6 | done | is_rough removed (tests/test_grading.cpp), earlier phase |
BLOCKED: item 7 over-height hillsides | tried: answer B (tunnel for the 0.85 hill, cap 3 m wall, rock 12 m), earlier phase | blocked by: authored viaduct span not built | see: HANDOFF.md | needs: a builder
| 8 | done | strict end-plane test and free-end invariants pass on adjacent_levels; sheets/s7_adjacent_levels_endsections.png |
| 9 | done | wall_end_rate pin 0.45, wall end tests pass; s4b_side_hill_realistic_end.png |
BLOCKED: item 10 references | tried: all 30 listed files opened (References opened: 30 of 30 listed) | blocked by: no third wall-end photo fetched | see: HANDOFF.md | needs: a fetch
BLOCKED: item 11 MSVC warnings | tried: clean MSVC build started | blocked by: still running when I stopped | see: roadworld-scratch/grade-r14/build-msvc.build.log | needs: read its warning count
| 12 | done | no wall mesh parts touched this phase (earlier phase removed the fill-wall foot strip) |
BLOCKED: item 13 process | tried: self-audit by fault list only | blocked by: composites not made | see: COMPARE.md | needs: a fresh builder

## Cases
Case: s4b_side_hill_realistic | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/46_wall-gabion-retaining-end.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/05_gabion-wall-bank-hazard-sign.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/06_gabion-wall-forest-road-stone-end.jpg
Case: s4_retaining_wall_run | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/04_cutting-netted-rock-with-wall-end.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/55_wall-bhutan-chelela-paro-145.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/53_wall-slope-netting-retaining.jpg
Case: s7_adjacent_levels | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/03_wall-stone-weepholes-stepped-end.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/06_gabion-wall-forest-road-stone-end.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/46_wall-gabion-retaining-end.jpg
References opened: 30 of 30 listed (all opened in this phase, list in the scratch reflist).

## Suites
gcc: full 435 cases, 434 pass, 1 fails (steep_pair no_bare_steps); grading* 30 of 31; interchange pier case is should_fail (expected).
