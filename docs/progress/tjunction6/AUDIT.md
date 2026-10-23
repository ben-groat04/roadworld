Auditor agent: a39429aaccc086681
Verdict: send back
References opened: 15 of 21 listed lines (the brief lists duplicates: MATCHED.md, junction_geometry.cpp and region.json each twice). Not opened as files: sim_core/src/junction_geometry.cpp, markings.cpp, data/regions/uk/region.json, junction_roundabout.cpp (I read junction.cpp make_arm and tests/test_tjunction6.cpp instead; the four named files only by diff stat). Opened: aerial 77, 78, 79, 80, 81, MATCHED.md, round 1 AUDIT/STATUS/FAULTS, after/B1_top_down.png, r_skew60L/60R/45L top.png, road-marking-rules.md, the builder's FAULTS.md. Also opened (not in brief): aerial 89, 90, 91, 94, 95, 96 (case 2 third photo: 94 as the builder, 95 and 96 also checked; case 3: 89, 90, 91 from the aerial INDEX), builder composites c77 c78 c79 c80 c81 c89 c90 c91 c94 and skews_sheet.

## Skipped or not done (mine)
- No scratch renders of my own and no per-edge overlay with numbers: the first look is on the builder's composites in docs/reference/_compare/tjunction6/. Outlines compared by eye only.
- No hand mutation test of the new tests.
- MSVC not run (brief says gcc). scene.mjs not run (not this round).

## My own fault list (written before STATUS.md / FAULTS.md; worst first)
1. Bulge/nub at the minor-road corners: every render with a kerbless minor shows a rounded convex lump where the kerb return meets the minor arm (c79 both sides, c81 both corners, c78, and the acute corner on skews_sheet at 60 and 45 degrees, both sides, shows a big round blob beside the minor, 6 to 8 m across). Photos 77-81 have a clean smooth bellmouth into the lane edge. A passer-by sees this first.
2. The brief's finish line is the junction right at 90, 60 and 45 degrees and on both driving sides: the 60/45 skews still show that blob, so they do not match the photo's acute corners (77, 80, 81).
3. 78/79/94 mouths: photo mouths are much wider than the render's (c78, c79: large splayed corner on the minor's far side; render has a narrow straight minor with a small fillet; c94: large hard-standing; render narrow). IoU 0.50-0.56 on 78/79.
4. 81: corner shapes still off (builder admits 1.4 m RMS); the render's minor mouth has a step/nub at the lower corner (c81).
5. 89 (single-track): row drawn at normal give-way weight, the photo shows a faint worn row; photo has a gravel splay on the south side, render a plain arc.
6. Look items (not send-back reasons): flat olive ground, no verges.

## Faults in the builder's claims and tools (worst first)
1. The nub (builder's own R1) is a known open fault on the headline images and the cause is a small change in junction.cpp make_arm: `verge_left/right` is computed and never used for the corner kerb line. "Moves every corner fit and the roundabout code" is neither reason (a) nor (b) of contract item 17, and item 22 forbids carrying it. Must be fixed.
2. Open items in the STATUS prior-audit table that are not reason a/b: item 2 weight of the 89 row ("not attempted"), item 11 79 double-dash weight ("not re-compared"), item 4 90 east main edge ("not shown within 0.5 m"), items 5, 6, 8 (no per-edge overlay numbers), item 3 (81 corners 1.38/1.42; builder writes "I stopped fitting at 1.4 m"). All must be fixed.
3. Tests: the skew test in tests/test_tjunction6.cpp takes its expected value from sqrt(14.5*11.0)*tan(theta/2), the same formula the code implements (builder calls it a regression pin); no photo measurement of an acute skew corner at 60/45 stands behind it. No test of: marks inside a major lane at skew, right-hand driving at all in the new file, apron/nub containment (asked for in round 1 audit item 4 and never added), give-way row length upper bound at skew. `CHECK(pinned == 7)` and hand-read runs within 1.5 m are loose (81 is 1.23 m out and passes).
4. Cases 90 and 94 give-way run unpinned (BLOCKED, reason reasonable: no end readable), but 94 is the wide-mouth case, so its mouth extent is measured against nothing but a corner trace.
5. `doctest::may_fail` on the roundabout strip test in tests/test_kerb_edge.cpp hides 2 failing assertions in the suite. BLOCKED reasoning accepted; hand it to the roundabout round with a named owner.
6. Case 3 row is measured on 89 only; 91's row is a hand-read 22.0 m with 0.84 m error.

## What I checked and reproduced
- check_handin passes. gcc (MinGW g++, Ninja, Release, clean build in my own dir roadworld-scratch/tjunction6-audit/build): 469 test cases, 469 passed, 1 skipped; 3,441,155 assertions, 4 failed (2 pier should-fail, 2 may_fail roundabout strip): identical to STATUS. Whole sim_core_tests.exe in one run, 7 min 11 s, under the limit; no group split needed.
- Confirmed in code: junction.cpp make_arm leaves verge_* unused for the corner kerb line.
- Confirmed by image: the nub in c78, c79, c81 and the acute blob in skews_sheet at 60 and 45 degrees, both driving sides. The give-way row no longer crosses a major lane in the sheet (round 1 fault fixed), and rows at 90/60/45 are parallel to the main edge.
- Real improvement: row extents at 77 (22.8 vs 22.9 m), 80 (24.0 vs 23.2) look right in c77/c80 against the photos.

## For the next builder
1. Fix R1 first: use the paved half width as the kerb line on a kerbless side in junction.cpp make_arm, refit the nine cases, and add a test that the corner kerb never lies outside the arm's asphalt edge (kerbless arms, 60 and 45 degrees, both driving sides).
2. Re-render the skew sheet at 90/60/45 both sides; the acute corner must be a tight smooth fillet into the minor edge with no blob, compared with the acute corners of 77, 80, 81.
3. 78/79/94 wider mouths: re-measure the mouth in metres from the photo (reach along main, reach up minor) per corner and make the render match; list numbers.
4. 81 corners to 0.7 m or less.
5. A worn/faint weight (or stated rule) for the 89 row; re-compare 79 double dashes stroke by stroke; place the 90 east main edge within 0.5 m with an overlay number.
6. Per-edge overlay numbers for 89, 80, 94.
7. Tests: right-hand skew case; no mark inside a major lane at 60/45; give-way row length upper bound; do not derive the expected radius from the implementation's own formula (measure an acute skew corner in 77/80/81 and pin that); mutate once by hand and show the test fails.
8. Give the may_fail roundabout test an explicit owner in QUEUE.md.
