VERDICT: send back

Auditor: fresh agent (not the builder). Date 11 Oct 2026. Branch agent/tjunction tip 9f6f5a0. No code, test, data or builder document edited.

## Skipped, refused or failed (mine)
- Ghost-island photos aerial/82-85 (B3, not attempted by the builder, out of this round): NOT opened.
- Right-hand traffic cannot be rendered with the stock exporter (it refuses a layout whose driving_side differs from the region pack). I rendered it with a scratch copy of the data dir (region.json flipped to "right", in roadworld-scratch); the repo is untouched.
- Test sensitivity ("would the test fail if the line were half a lane short"): reasoned from the code only, NOT run (no scratch rebuild of the tests).
- No new photos downloaded. No photo exists for a 90-degree plain T at 12 cm: all five aerial B1 photos (77, 78, 79, 80, 81) are skews of roughly 45 to 70 degrees.
- `node build.mjs` regenerated the tracked prototypes/road-draw/index.html; I reverted it (git checkout). `scene.mjs --check` gives 20/21: FAIL `no_bare_steps` (749/2207 bad, worst 6.9 m at (1681,1848) road#0). Earthworks, not in the builder's diff; I did not check whether main has it too.
- The seven untracked items in the builder worktree: build-gcc.cfg.log, build-gcc.log, build-msvc.cfg.log, build-msvc.log, ctest-gcc.log, ctest-msvc.log (the builder's own build/test logs, junk) and docs/reference (a symlink to the main checkout's private reference folder; must never be committed). No uncommitted work.

## Reference files opened
aerial: 77_oxon_ortho_tjunction_rural_t15_12cm.png, 78_oxon_ortho_tjunction_triangle_t16_12cm.png, 79_oxon_ortho_tjunction_triangle_t36_12cm.png, 80_oxon_ortho_tjunction_rural_hatched_edge_t8_12cm.png, 81_oxon_ortho_tjunction_rural_t7_12cm.png, 15_stockiemuir_road_t_junction_residential.jpg.
street: 26_junction-t-minor-double-dash-give-way.jpg.
gsv: Screenshot 2026-10-10 180653.png, 180248.png, 180306.png.
Also: docs/reference/MATCHED.md, _compare/tjunction/B2c_vs_gsv180653.png.
Builder renders opened: after/B1_top_down, B1b_oblique_aerial15, B2_street26_at_the_line, B2c_gsv180653_back, B2d_gsv180248_back, L1_top_down, D_interchange_tee_aerial.
My renders (scratch, roadworld-scratch/audit-tjunction/r_*/top.png): skew60L, skew45L, skew60R, t90R.
Not opened: aerial/14 (regional view, builder's own note), aerial/82-85.

## Re-pairing table
| builder render | builder photo | valid pair? | better photo from MATCHED.md |
|---|---|---|---|
| B1_top_down (90 deg, a_road + b_road) | aerial/77 | type and size class yes; angle NO (77 is a ~45 deg skew) | none at 90 deg; 78, 79, 80, 81 are same class but all skews 45-70 deg: pair with a skew render |
| B1_top_down | aerial/81 | type yes, angle no (~60 deg skew) | as above |
| B1_top_down | aerial/80 (not paired by builder) | closest "plain rural T with broken edge" (~50 deg skew) | 80 |
| L1_top_down (lane minor) | aerial/77 | partly: 77's minor is narrow and kerbless; ours has a 29 m give-way line (fault 4) | 77, 79 |
| B1b_oblique | aerial/15 | NO (builder said so): grass triangle island, residential, 150 m oblique | no matching photo |
| B2_street26_at_the_line | street/26 | NO: street/26 is a bend, render camera sees the line, sky and a grass plane | no matching photo for a straight 90 deg T |
| B2c_gsv180653 | gsv 180653 | type yes, camera NO (photo shows kerbs, minor lane, triangle, main road beyond; render shows none) | 180653 with a proper camera |
| B2d_gsv180248 | gsv 180248 | type yes, camera NO (photo is a curved minor road; render is flat) | 180248 |
| D_interchange_tee_aerial | none | no photo | no matching photo (MATCHED.md: D has zero legible bay photos) |
Fully valid pairs (type, size class, angle and camera): 0 of 9. Valid for type and size class only: 6 of 9 (B1 x2, L1, B2c, B2d, and street/26 loosely). Not valid at all: aerial/15, D.

## My fault list (most serious first; layout and markings scored apart from look)
PLAIN T (B1_top_down.png, B1b_oblique_aerial15.png) and skews
1. SKEWS BREAK, and every photo is a skew. Images: my r_skew60L, r_skew60R, r_skew45L (top.png).
   - 60 deg, driving left: the give-way line is a 6 m diagonal stub in the bellmouth corner, perpendicular to the minor axis, not parallel to the main edge; one end sits inside the main carriageway on the broken edge line.
   - 60 deg, driving right: the line is a 17 m diagonal bar running across the main carriageway, over both main lanes and the centre line. A driver would call it a wrong marking.
   - 45 deg: placement is refused (an arm under 50 deg from another fails `arm_has_clear_corridor`) so the line falls back to the old position at the trim, about 25 m down the minor road; no triangle near the line, no centre stub.
   Cause: `major_edge_s` returns lat/sin(angle) along the minor axis and the line is laid perpendicular to the minor axis; it never follows the major road's edge. The builder wrote it as R3 "not tested"; it does not work.
2. The far-side (north) main-road edge line is missing across the whole mouth in every render (B1_top_down.png, x 515-1085 at y 541; same in r_t90R). The main road's markings do NOT carry on past the mouth: a stated finish line. The near side is a broken edge row, as the photos show.
3. Kerbless-road apron pokes beyond the carriageway (the known suspect, R1): a 2.4 m x 33 m rectangle north of the main road and square 2.4 m blocks at both south corners (B1_top_down.png y 480-521 and y 680-722). Photos 77-81 show the carriageway edge straight and the bellmouth springing from it. A ledge where the fillet meets the minor road: B1_top_down.png (718-748, 930) and (852-882, 930), 1.8 m a side: kerbs and edges do NOT join, a stated finish line. The builder listed R1 as unfixable; it is in scope (it is the "no gaps or overlaps" line).
4. L1 (single-track lane): the give-way line is 29 m long (apron width) across a 3.5 m lane (L1_top_down.png). Would never be built; same cause as 3 plus `span_to_kerb` treating the apron as the kerb.
5. Line extent at the minor mouth: aerial/77, 78, 79, 80 and gsv 180248 show the dotted line running the whole mouth corner to corner; the builder stops it at the centre line. Medium confidence, needs one decision from a clean photo.
6. The triangle is computed in the minor frame; in the 60 deg render it floats off the minor axis (r_skew60L, near (880,805)).
DRIVER'S EYE (B2, B2c, B2d)
7. The cameras do not show what the photo shows. B2c_gsv180653_back.png and B2d_gsv180248_back.png show tarmac, a line fragment and a flat olive plane to a straight horizon; no kerb, no minor lane, no triangle in B2c. The verdict "closest match" in COMPARE.md is not supported by any image (see _compare/tjunction/B2c_vs_gsv180653.png). B2c right edge shows a hard apron corner and grass notch (x 1700-1917, y 490-640).
URBAN T (D_interchange_tee_aerial.png)
8. Layout is plausible (line at the major driving edge, triangle two lane widths back) but there is no photo for it, so unscored.

## Tick marks as parking-bay dividers
docs/road-marking-rules.md has no section on bays ("Not yet extracted", line 7). MATCHED.md says case D has 3 top-down files with parked cars and NO legible painted bays, and none at street level. So "legit bay dividers" is the builder's judgement, not a photo or the rules. Plausible (UK marked bays are short lines across the bay) so keep them, but say in STATUS that nothing supports them. The new test only asserts no tick on the rural minor, so the bay ticks themselves are untested.

## Measuring tools
- views.json cameras do not match the photos. B2 pos (-4.2,-9.5,1.5) toward (3,3,0.1) fov 48 sees only the line. B2c pos (-1.7,-14,2.4) target (7,7,0.4): in the middle of the bellmouth, no kerb in frame, unlike gsv 180653. B1/B1b are fine for layout but B1 is 90 deg against skewed photos. No skew or right-hand render was ever made; regen.sh is hard-wired to the stock exporter and cannot do right-hand.
- tests/test_tjunction_mouth.cpp: four side/mirror combos but ONLY a 90 deg T; no skew, no apron containment, no far-side edge line. `gw.l1 - gw.l0 > 1.8*lane_w` is satisfied by the ~16 m flared line, so a line half a lane short on the lane side would still pass; the centre-line stop tolerance is 0.5 m, so an overrun under 0.5 m passes. The stated finish line ("full lane width") is not what is asserted: only a lower bound on the flared length. `major_half = 3.65` is hard-coded here while test_markings.cpp asserts 3.25 for the same placement (different road type): neither would catch the width read from the wrong lane. The "no tick marks" check only covers longitudinal categories on the arm and passes trivially on arms without bay dividers. Test names otherwise match what they check.

## Suite numbers (clean builds in build-audit-gcc and build-audit-msvc inside the worktree, git-ignored)
- gcc 16.1 Ninja Release: ctest run 3 times, 1/1 passed each (704 s, 690 s, 565 s). A fourth direct run of sim_core_tests.exe: 402 test cases, 402 passed, 1 skipped; 3,520,286 assertions, 2 failed (the known should_fail pier case) = expected. No flake in 4 runs: the builder's early failures in grading and structure-bridge tests did not reproduce (cause unknown; other agents were building at the same time).
- MSVC 19.51 (VS 18 2026) Release: ctest 1/1 passed (606 s).
- prototypes/road-draw: build.mjs ok; scene.mjs --check 20/21, FAIL no_bare_steps (not this branch's change; main not checked).

## Claims I could not reproduce
- "The marking pattern matches gsv 180653 item by item": no render shows it. At 90 deg top-down the double row, stub and triangle exist (B1_top_down.png) but the far edge line is missing and the apron is wrong.
- "Closest match" for B2c/B2d: see fault 7.
- Suite green: reproduced.

## Faults found that the builder did not
1 (as a break, not "not tested"), 2, 4, 5, 6, 7, the 17 m bar across live lanes in right-hand 60 deg, the test looseness. The builder did list the apron (R1) and skew (R3) as residual; both are fixable and both were on the finish line.

## For the next builder
1. Pair each case with a valid photo from MATCHED.md before any camera: render skewed T junctions (45, 60, 70 deg, both driving sides) against aerial/77, 78, 79, 80, 81 (top-down, 8 px per m, measure the line, dash and set-back in lane widths). Keep the 90 deg render as a layout case only.
2. Skew: lay the give-way line parallel to the major road's edge from the minor road's nearside corner to the centre line (or the whole mouth, per fault 5), set back from the main edge; never inside a major lane. Remove or handle the 50-degree corridor fallback. For right-hand, copy data/, set regions/uk/region.json driving_side to "right" and use `export_mesh --data <copy> --layout ...`.
3. Carry the main road's far-side edge line unbroken through the mouth; keep the near side broken.
4. Fix the apron: no fill beyond the carriageway on kerbless roads; the fillet must join the minor road width with no ledge. Add a test that the junction fill polygon stays within carriageway plus fillet area for a_road_rural/b_road_rural and country_lane.
5. Lane road (L1): the line is about one lane to one road-width long, not the apron width.
6. Tests: skew 45/60/70 x both sides (line parallel to the major edge, no point inside a major lane), an upper bound on the line length, far-side edge line unbroken, apron containment. Mutate once by hand (half-lane-short, 0.4 m overrun) and show the test fails.
7. Cameras from the photo: gsv 180653 and 180248 need the kerb, minor lane, triangle and the main road beyond in frame (left lane, 6 to 10 m before the line, horizon about 45 % down, fov 70+). Say "no matching photo" for street/26 and aerial/15.
8. Parking bay ticks: leave, but state in STATUS that no photo or rules page supports them.
9. Delete the six build/ctest logs at the worktree root. The audit build dirs (build-audit-gcc, build-audit-msvc) are git-ignored; remove if disk is needed.
