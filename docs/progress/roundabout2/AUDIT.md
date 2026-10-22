VERDICT: send back
Audited commit: 0d9d020 (agent/roundabout2). Auditor: a fresh agent, not the builder. I wrote my fault list from the photos and renders before opening STATUS.md, FAULTS.md or COMPARE.md.

## Skipped, refused or failed (mine)

- Photo measurements are by eye on 4x crops with a 10 m grid (+/- 10 %), not surveyed. The main finding (entry width) is a factor of 2, far outside that error.
- Round-1-geometry check was done with an overlay: round 1 (7945524) `sim_core/src` + `data` with this branch's `tests` and `sim_core/tools`. Tests that need the new road type (`roundabout_ring_2lane`) fail there only for that reason, so the 1 m / 3 m two-lane dash test is NOT proven to fail on round 1 (by its arithmetic it would: C/4 vs C/6 dashes, 33 % apart).
- No Unreal run (none needed). `index.html` was rewritten by `build.mjs` only in my scratch copy; the worktree is untouched except this file.
- Not opened: street 93 and gsv 175143 (I had 3 matching street photos for case 3).

## References opened (all by me, as images, before reading the builder's files)

aerial/64, 65, 66, 68, 69, 70, 71, 72, 73 (all 9 aerials of the task file); street/90, 91, 92 (case 3, unsignalised Banbury arms); docs/reference/MATCHED.md (case A and street rows), docs/road-marking-rules.md (grep: no roundabout section, "Not yet extracted"), round-1 AUDIT.md (full). References opened: 12 photos of 12 for my cases (plus the three specs); street 93 and gsv 175143 not opened (not needed).
Builder renders opened: after/C1, C2_N, C2_W, C3 37 m, C3 27 m; before/C1; var_roundabout_small, var_roundabout_2lane, var_roundabout3. My own renders (scratch `roadworld-scratch/roundabout2-audit/out`; composites in `docs/reference/_compare/roundabout2-audit/`): X1 photo 64 north arm vs render at the same 8 px/m with a 10 m grid; X2 3-arm inner kerb; X3 two-lane ring; X4 island nadir at 36 px/m; X5 oblique; X6 R 30 ring.

## Pairing

| render | photo | valid? |
|---|---|---|
| C1 whole, nadir 139 m, fov 50 = 130 m footprint, 8 px/m | aerial 64, 66, 65 | yes: 4-arm single-lane, same class (ring outer 42 m vs 45 m, island 28 m vs 33 m) |
| C2 arms N and W, 50 m frames | 68, 69, 72, 73, 70, 71 | yes |
| C3 eye 1.2 m, 70 deg, 37 m and 27 m | street 90, 91, 92 | yes (unsignalised Banbury arms) |

## My fault list (layout scored apart from look)

Layout and markings

1. ENTRY AND EXIT ARE ONE LANE WIDE AT THE RING; THE PHOTOS ARE ABOUT TWO. Same-scale crop X1 (aerial 64 north arm | render, 8 px/m, grid 10 m): photo entry between the island and the outer kerb at the island base is about 215 px = 6.7 m (a lane dash runs down the middle of it, so two lanes, 2.1 lane widths); render 100 px = 3.1 m (X4 at 36 px/m: 3.2 m). Photo 68 by eye 8-9 m; photos 69, 70, 71, 72 show two-lane flared entries as well. Exit side: photo at least 6 m (island base to the left kerb, which runs off the crop), render 3 m. The island itself matches (base 7.2 m vs 8 m). So the give-way line is about 8 m (render) against about 11 m in 64 and 68. The task's Fault 1 asked to "measure entry width, flare length and entry and exit kerb radii on 64, 66, 68, 69 and make them region data per size class": not done (STATUS: "measured, not changed", "by eye +-30 %"; no entry-width number, no data key, no test). The give-way test only demands 1.5 lane widths (`mx - mn >= 1.5 * (hi - lo)`), which the one-lane entry passes. Largest layout gap; visible in C1 against aerial 64 (mouths read pinched).
2. Entry and exit kerb radii still have no source. Class 2 entry was 8 m in round 1, the inherited WIP changed it to 10 m and the builder kept it "within +-30 % by eye". Round 1 audit item 7 asked for a measured source. On crop X1 the outer kerb arc leaving the arm is about 25 m radius on the exit side and 12-15 m on the entry side; data has 10 / 12.
3. No entry deflection: arms are straight and radial in every render; street 90, 91, 92 and aerial 64/66 show the approach swinging left into the ring with a kerbed bank (round 1 audit item 5; STATUS does not mention it).
4. Mesh artefact: the 3-arm ring (roundabout3) still has jagged teeth along the central-island kerb at the lower right of the inner edge (X2, 35 px/m). Round 1 audit item 10 ("black speckles on the inner kerb") is NOT fixed. FAULTS.md item 10 says "no speckle in V_whole", judged at 900 px where it is a few dots.
5. Two-lane ring (`roundabout_ring_2lane`, scene roundabout_2lane): the central island is surrounded by a 2.5 m wide grey paved apron (X3, var_roundabout_2lane/V_whole.png). Round 1 / task Fault 6: "wide grey apron has no photo behind it: remove or justify". Photos 66, 65 show a narrow kerb, no apron. Not removed, not justified, not in STATUS.
6. The reference layouts `data/layouts/ref/brynich_roundabout.json` (ring R 44) and `watton_thetford_road_roundabout.json` (R 16) use `roundabout_ring`, which this branch changed to a one-lane 6.5 m type. Brynich (A40, GSV photo) is a large multi-lane ring; it now loads as a one-lane ring. The tool default (`default_ring_road_type`) is always the one-lane type even for R 40-100 m (max_tool_radius 100). No test, no note.
7. Hatching in the nose taper: photo 64 north (X1) has two short pale bars within about 3 m past the island tip; the render draws a wedge of about 17 m with 4-5 rungs (X1, C2). Street 90/91 show none. FAULTS.md items 7 and 8 name it and leave it ("kept", "needle"). Not pedantic: five times the photo.
8. Island length 14 m in the render vs 9.2 m (kerb) in photo 64 north (11 m with the two bars) and about 10 m in 68. Inside the band the test uses (3-4.5 lane widths), but the test's cited source ("aerial 64 north island 7.7 x 14 m") does not match my crop (8 x 9.2 m). Base width matches.
9. Photo 64 north has a white line along the island's ring-side base edge and along its right edge; the render has none on the base (pedantic alone).
10. The render draws a white line on the central island kerb (X4 bottom); photo 64 shows none there. Small.

Look

11. Driver's eye (C3_37m, C3_27m vs street 90/91/92): no chevron boards, bollards, keep-left sign, lamp columns, grass bank with kerb; the render has paved footway slabs beside the arm where all three photos have grass. The straight arm and two rungs of hatching make it read as a different junction. A stray white triangle sits at the bottom right of C3_drivers_eye_37m.png (x 1590, y 1105): an arrow or hatching fragment in the exit lane, not examined by the builder.
12. Wide pale footway bands (about 2.5 m) on both sides of every arm where aerial 68 and 64 have a footway on one side and grass beyond; builder: "NOT FIXED (look/data, shared)".
13. Kerb face: nadir views show the island by its pale paving only. Oblique X5 shows the kerb face is in the mesh. STATUS lists brief item 6 "NOT MET" because the nadir shading was not changed (photo kerbs read top-down as a pale line, ours as a thin white edge).

Variants: 3 arms: fault 4. 5 arms and R 30 (X6): fine. R 8: island 7 m, no longer longer than the ring is wide (fixed). R 18 default: fine.

## Prior audit items (round 1 AUDIT.md "For the next builder", items 1-9)

| # | item | check | verdict |
|---|---|---|---|
| 1 | island a stub, 1.8-2.6 lane widths base, 10-14 m, tip 0.5 m | X1/X4: base 7.2 m (2.2 lane widths), 14 m, tip r 0.5, straight sides; test fails on round 1 | fixed (length: see fault 8) |
| 2 | no ladder beside the island; test that fails if one is there | X4, C2: none beside; hatching test fails on round 1 (overlay run) | fixed |
| 3 | paved island with kerb face | X5: paving and kerb face in 3D; nadir kerb not distinct | fixed (fault 13) |
| 4 | re-pair views | C1 is 130 m footprint; C3 uses 1.2 m, 70 deg and street 90/91/92 | fixed |
| 5 | ring dash 1/3 and test vs 2/4; edge line curves into the mouth with a test | one-lane ring has no dashes (test fails on round 1); two-lane 1/3 test cannot be run on round 1; edge-line test fails on round 1 (12 pieces) | fixed |
| 6 | strip rule on every long marking + test sampling every marking triangle | test fails on round 1 (confirmed). Tolerance is 3 cm, not the audit's 5 mm; at 5 mm it fails on this branch with 248 interchange triangles (8 centre_line, 46 chevron, 194 edge_line) up to 2.6 cm below the asphalt, worst near (161.5, 17.7) and (0, 216). Roundabout fixtures pass at 5 mm. | partly fixed |
| 7 | check corner radii against a source; tell the T-junction and slip lanes | no source (fault 2); merge conflict with tjunction2 below | NOT fixed |
| 8 | speckles on the 3-arm inner kerb; 12 m island on an 8 m ring | island fixed; speckles remain (fault 4) | NOT fixed |
| 9 | no docs/reference content committed | `git ls-files docs/reference` is empty | fixed |

STATUS.md has no "Prior audit items" table (contract item 17 requires one).

## Tests and where their expected values come from

- Island 1.8-2.6 lane widths wide, 3-4.5 long: photo measurement (aerial 64 north, 68). The cited 14 m length does not match my crop (9.2 m kerb); the band is loose enough to hold both. Does not pin a fault.
- Hatching only past the nose, none beside, `past >= 2` bars: written rule (task) and photo 64/68; the lower bound of 2 and the `total >= 8` have no photo source.
- Give-way line spans the whole entry on one circle, `>= 1.5 x lane`: photo 64/68 (about 10-11 m). The 1.5 bound pins the one-lane entry (3.25 m -> 4.9 m) and would not catch fault 1: it pins a fault.
- Dash mark >= gap: photo (equal). One-lane ring has no dashes, inner edge line all round: photo 64. Two-lane 1 m / 3 m dashes at C/4: MATCHED.md note on 66/72, not measured by the builder or by me.
- Outer edge line one connected line per quadrant, tangent at the ring: photos 64, 68, 72 (qualitative); fails on round 1.
- Entry/exit lane lines beside the island, centre line a warning line, kerb-side line up the approach: cite street 30 and aerial 68; street 30 is the signalised arm the round-1 audit rejected as a pair, and three tests still cite it.
- test_marking_surface.cpp: written rule (marks lie on the surface). 3 cm tolerance justified only by a comment on the mesh chord, no measurement. Contains leftover `CP_SINK_DEBUG` / `CP_SINK_DEBUG2` print branches. Excludes marks within 70 m of the interchange centre (raised ring, task-excluded); correct but it also hides any sink there.
- test_junction_roundabout island radius 15.6, test_street_lights 25+4.4-0.3, test_region_pack counts: derived from the new data (ring lane 6.5 m; aerial 64 ring about 6.4 m, fine), not photos.
- No test measures entry width, flare length or kerb radii (faults 1, 2).

## Suite, scene check, wrappers

- gcc 16 (MinGW, Release, Ninja, clean dir in scratch): 413 test cases, 413 passed, 1 skipped, 3,773,283 assertions, 2 failed (the known pier case). SUCCESS. 3 compiler warnings: street_lights.cpp:124 unused parameter `P`; grading.cpp:1593 conversion; grading.cpp:1776 unused variable `g`. None in files this branch changed (street_lights.cpp and grading.cpp untouched): from main.
- MSVC 19.51 (Visual Studio 18 generator, Release, clean dir): 413 test cases, 413 passed, 1 skipped, 3,773,283 assertions, 2 failed (same). 5 warnings: grading.cpp(1776) C4189; junction_roundabout.cpp(879) C4456 `pa`, `pb` hide earlier locals (file owned by this round, the line unchanged from round 1); render_mesh.cpp(1205) C4456 `l` (file untouched by this branch); street_lights.cpp(124) C4100.
- `node build.mjs` ok; `node tools/scene.mjs --check`: 20/21, FAIL `no_bare_steps` (749/2207, worst 6.87 m at road#0) = baseline. Gate scene >= 20/21 met; failed_assertions == 2 met; no new waiver/skip/should_fail found in the diff.
- Wrappers: every `sim_core/src/*.cpp` has `unreal/CityPainter/Plugins/CityPainterCore/Source/CityPainterSim/Private/SimCore/Wrap_<name>.cpp`: none missing.
- STATUS.md says "MSVC not run" and "scene.mjs --check not run": I ran both.

## Shared data edits and merge

- `region.json` roundabout block (class lengths 7/12/16/24, radii, flank 0, wedge 5, paving), `road_types.json` (roundabout_ring becomes one-lane 6.5 m with an outside footway; new roundabout_ring_2lane), `marking_rules.json` (give_way_ring 0.8/0.6, ring_lane, splitter ring_lane_style). Readers: roundabout code, markings, street lights, the two ref layouts (fault 6), test_region_pack. No plain road or T-junction reads these keys. The region.json comments are stale and contradict the values: `_size_classes` still says "asphalt for the small and mid classes" and lists lengths 14/20/26/30; `_splitter_flank_wedge` still describes a 1 m flank strip and a 9 m wedge while the values are 0 and 5.
- `git merge-tree` against agent/tjunction2: conflicts in `sim_core/src/markings.cpp` and `data/regions/uk/marking_rules.json` (auto-merge in markings.h, region.json, test_markings.cpp, test_junction_round3.cpp, tests/CMakeLists.txt). This branch changes 306 lines of markings.cpp, tjunction2 250. junction_geometry.cpp is not touched by this branch.

## Verdict reasoning

The headline faults of round 1 (needle island, ladder, short give-way stub, dashed one-lane ring, edge-line gaps, sinking strokes) are fixed and the new tests fail on round 1. But Fault 1 of the brief (entry width and kerb radii from the photos, as data) was only eyeballed and not changed, and a same-scale crop shows mouths half as wide as the photos; audit items 7 and 8, the apron, the stale data comments and the missing "Prior audit items" table are open with reasons the owner's rule does not accept ("shared data", "look", "not run").

## For the next builder (EVERY item; exclusions only (a) too pedantic or (b) measurement doubtful, said per item)

1. Entry and exit width at the ring: widen the flare so the entry is about 6-7 m at the give-way line (2 lanes; photos 64 N 6.7 m, 68 8-9 m, 69/70/71/72 two-lane flares) and the exit about 6 m, per size class as region data (e.g. `entry_width_m`, `exit_width_m`); keep the flare length per photo 68. Add a test with the photo numbers that fails on the current 3.1-3.2 m entry; replace the `>= 1.5 x lane` bound. Proof: a same-scale crop like X1.
2. Entry and exit kerb radii from photos 64, 66, 68, 69 (measure on 4x crops; write numbers and file names in region.json), per class; test the band.
3. Entry deflection / curved approach (street 90, 91, 92, aerial 64): at least a lateral offset or curved kerb so the approach is not a straight radial path; show it in C3.
4. Fix the jagged teeth on the central-island kerb of the 3-arm ring (X2; reproduce with `roundabout3`, nadir 22 m up at (-18, 0)); add a test (sliver/coincident faces along the island kerb, or a render probe) that fails on it.
5. Remove or justify the 2.5 m grey apron around the island of `roundabout_ring_2lane` (X3); check the central island kerb width in all classes against photos 65, 66.
6. `test_marking_surface.cpp`: 5 mm as audited, or fix the 248 interchange triangles (8 centre_line, 46 chevron, 194 edge_line, worst 2.6 cm) so the stricter tolerance passes; remove the `CP_SINK_DEBUG` branches. A 3 cm tolerance chosen to pass needs a measured chord bound or goes.
7. Hatching in the nose taper: shorten to the photo (64 N two short bars within about 3 m past the tip; 72 tip only), or name the photo crops that show a longer wedge with 5 rungs (the builder cites 70/71). Same for the needle of converging lines past the tip. Test the length and bar count against the photo.
8. Island length: 14 m vs 9.2-11 m (64 N), 10 m (68); re-measure, set class 2 from the crops, correct the test comment that cites "7.7 x 14 m".
9. Reference layouts and tool default: `brynich_roundabout.json` to the two-lane type (or document why not); make `default_ring_road_type` choose the two-lane type above a radius derived from the photos (65: 1.5-lane ring at R 16; 66: two lanes at R 21; 64: one lane at R 22); test it.
10. Update the stale region.json comments (`_size_classes`, `_splitter_flank_wedge`) to the values and their photo sources.
11. STATUS.md: add the "Prior audit items" table; run MSVC and the scene check; fix the `pa`/`pb` shadowing at junction_roundabout.cpp:879 (the other warnings are main's: say so).
12. Driver's eye: grass bank and kerb instead of paved footway slabs beside the approach (street 90/91/92); find and fix the stray white triangle at the bottom right of C3_drivers_eye_37m.png; chevron boards, bollards, signs and lamp columns are visible in all three photos: do them (street furniture) or ask the owner in the report; do not drop them as "later".
13. Island base: white line along the ring-side base (photo 64 N); check the white line on the central island kerb against photo 64 and remove it if the photos show none; give the kerb a pale top colour so it reads top-down (exclusion (a) only if the owner would not notice).
14. Footway bands: 2.5 m pale bands on both sides of every arm vs photos with one footway and grass beyond; make the roundabout arms' footway data match, or name photos with both sides paved.
15. Merge preparation: merge agent/tjunction2 into this branch (or the reverse) and resolve the conflicts in `sim_core/src/markings.cpp` and `data/regions/uk/marking_rules.json`; both suites must pass after the merge.
