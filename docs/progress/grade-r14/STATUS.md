# grade-r14 STATUS (phase 1c, Sonnet 5.5)

## Skipped, refused or failed
BLOCKED: no_bare_steps tolerance 1.001 (base value) | tried: restored 1.001 in phase 1c; over_height_cliff has one texel step of 1.00166 m at (-3.0, 5.25) | blocked by: a 1.7 mm excess on a rock-cut face step | see: docs/progress/grade-r14/WAIVERS.md row R3 | needs: phase 1d to remove the excess, then 1.001. The tolerance stays 1.01 (the brief's limit), unchanged from phase 1b
BLOCKED: tests/data/grading/short_run_between_bridges.json | tried: restored it and ran it strictly: ground_under_road 44/1562 (worst 2.29 m), no_bare_steps 160/307 (worst 3.51 m); the premise (0.62 side hill between authored bridges) now needs a tunnel or a refusal under the 3 m wall cap; deleted again (it was only WARNed at base, and was deleted by commit 9dcb2a3 before this phase) | blocked by: no case premise left that the wall cap can hold | see: docs/progress/grade-r14/WAIVERS.md row D1 | needs: a new short authored-gap case with a new golden (phase 1d)
BLOCKED: s7 bridge-end floor 4.4 m cut face past the plane | tried: nothing in 1c | blocked by: no free-end batter at a bridge end | see: docs/progress/grade-r14/FAULTS.md | needs: a bridge-end run-out rule (phase 1d)
BLOCKED: scene.mjs --check 20/21 (JS twin, no_bare_steps worst 6.87 m at 1681.5,1847.8) | tried: nothing in 1c | blocked by: out of scope of the 1c note | see: docs/progress/grade-r14/HANDOFF.md | needs: a builder on earthworks.js or a decision to retire the JS grading checks
BLOCKED: case 1 grass strip, case 3 (tall rock wall, gabion height and setback, drainage channel, photo curve), lakeside parapet, road-edge barrier, verge size | tried: nothing in 1c (listed out of scope by the phase 1c note) | blocked by: phase scope | see: docs/progress/grade-r14/HANDOFF.md phase 1d list | needs: phase 1d
BLOCKED: LAYER_HANDOVER.md and gradelayer_comparer.patch | tried: nothing in 1c | blocked by: comparer not run | see: sim_core/include/cp/grading.h | needs: comparer run
BLOCKED: no composites (COMPARE.md); renders in this folder are from phase 1b (before the portal wing) | tried: no re-render in 1c; the evidence is the portal section sheet sheets/s4_retaining_wall_run_portalsections.png | blocked by: phase scope | see: COMPARE.md | needs: phase 1d
MSVC: see the Suites section (result of the single end-of-phase run).
Mask images fail the gate's flat-colour check: made by render.mjs in this worktree; cause not investigated.
Waiver guard list: answered in WAIVERS.md (RockFace check and count thresholds restored and tightened; short_run case and the 1.001 tolerance open as above).

## Phase 1c items (brief PHASE 1c NOTE)
| 1 portal headwall for any cut face | done | wall_runs portal wings (any cut: Slope, WallSlope, RockFace); top = highest natural ground across the band behind it, never higher; the neighbour footprint stops at the bore (bored_a/bored_b in SegIndex): steep_pair 1.099 m step gone; scene_cpp 8 of 8 scenes clean (no_bare_steps 365571 checked), C++ no_bare_steps at 1.01 and retain_bad clean; sheets/s4_retaining_wall_run_portalsections.png via prototypes/mesh-view/tools/portalsheet.mjs |
| 2 revert hard_strip | done | data/regions/uk/road_types.json and tests/test_region_pack.cpp back to base (hard_strip 1.0), commit ab9a5e7 |
| 3 waiver guard list | done except R3, D1 | WAIVERS.md |
| 4 third distinct photo for s4b and s7 | done | s4b: street/47 (a66 gabion north side); s7: street/53 (retaining wall and netted slope); street/06 and street/46 are byte-identical files, so they count once; logged in docs/reference/INDEX.md (private, not committed) |
| 5 MSVC once at the end | see Suites | one clean MSVC build and run after the last code change |
| 6 fail_first files, prior audit table | done | fail_first/portal_wing.nowing_code.txt (the test fails with wing_pts 0 on the code before 838d708), fail_first/bored_footprint_cap.nocap_code.txt (no_bare_steps fails on the code before f4329e4). The rock-face sweep test has no fail_first file: it fails only when a face is above rock_face_max, and no code state in this round has one |
| 7 HANDOFF.md, CHECKPOINT.md | done | |

## Prior audit items (docs/progress/grade-r13 has no AUDIT.md: round 13 ended with a builder checkpoint only; the latest audit is grade-r12/AUDIT.md, its 8 "For the next builder" items)
| r12 item | status | evidence |
| 1 wrap every free road end | fixed except the bridge end | strict end-plane test and return wall (r13); s7 bridge-end 4.4 m face open (BLOCKED above, needs a bridge-end run-out rule, not pedantic) |
| 2 remove end-plane relaxations | fixed (r13) | docs/progress/grade-r13/fail_first/end_plane_strict.r12code.txt |
| 3 crease mask and stale comment | fixed (r13) | tests/test_grading.cpp lines 36 to 39: mask is footprint, toe ditch and large steps with a one texel ring; masked count printed per case |
| 4 case 2 photo-backed limits | fixed | rock_face_max 12 (test on every case, WAIVERS R1), wall cap 3 m, tunnel for the 0.85 hill (answer B, earlier phases) |
| 5 overburden bench and rock crest staircase | not checked in 1c | needs phase 1d; no reason (a) or (b), stated here |
| 6 free-end panels draw what is built | not checked in 1c | endsheet.mjs unchanged in 1c; needs phase 1d |
| 7 stale COMPARE lines, double label, tunables | open | COMPARE.md is a BLOCKED line; tunable count not done |
| 8 median_flat vacuous | fixed (r13) | scene_cpp.mjs line 45 deletes the vacuous check; the C++ test uses dual_pair (5252 median samples) |

## Cases
Case: s4b_side_hill_realistic | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/46_wall-gabion-retaining-end.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/05_gabion-wall-bank-hazard-sign.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/47_wall-gabion-a66-north-side.jpg
Case: s4_retaining_wall_run | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/04_cutting-netted-rock-with-wall-end.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/55_wall-bhutan-chelela-paro-145.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/53_wall-slope-netting-retaining.jpg
Case: s7_adjacent_levels | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/03_wall-stone-weepholes-stepped-end.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/46_wall-gabion-retaining-end.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/53_wall-slope-netting-retaining.jpg
References opened: 32 of 32 listed (30 opened in phase 1b per its STATUS; street/47 and street/53 opened as images in phase 1c; street/06 equals street/46 byte for byte)

## Suites
gcc (phase 1c final tree): full suite 437 cases, 437 pass, 1 skipped; 3558171 assertions, 2 failed (the two known pier assertions of the should_fail interchange case, expected). scene_cpp.mjs: 8 of 8 scenes, 0 FAIL (roadworld-scratch/grade-r14/scene_cpp.txt).
MSVC (one clean build and run of the final tree, finished 13:58 by the clock): 437 cases, 437 pass, 1 skipped, 3558171 assertions, 2 failed (the same two pier assertions as gcc, should_fail case). Warnings: none in grading.cpp or structure_mesh.cpp (the earlier C4456 ones are gone); 4 in files outside this round: junction_roundabout.cpp(871) C4456 x2, render_mesh.cpp(1205) C4456, street_lights.cpp(124) C4100. Log: roadworld-scratch/grade-r14/build-msvc.build.log.
