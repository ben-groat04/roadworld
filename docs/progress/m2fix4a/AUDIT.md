# AUDIT (m2fix4a) - fresh auditor, not the builder

Nothing was refused by a permission prompt. The `unreal-mcp` editor connection is not used by this audit (the builder's note stands); all pictures are playtest renders.
Environment note: during my runs two stray `find.exe / -name 64_oxon...` processes of another agent were using CPU (machine load about 74 %), so my wall-clock numbers are worse than a quiet machine; run 2 was the quieter one. Stated both ways below.

## First look (done before reading STATUS, FAULTS or COMPARE)

Opened whole: the four before|after composites (`_compare/m2fix4a/20_st_s31_relief_topdown_..., 20_st_s31b_relief_drivers_eye_..., 20_st_n3b_road_on_scarp_low_..., 20_st_n3_road_on_scarp_...`), then the render `renders/20_st_s31b_relief_drivers_eye.jpg` and `20_st_s31c_relief_oblique.jpg` at normal size.

Top 3, ranked by how fast a passer-by sees them:
1. **The road still ends in a dark scar** (s31b, far end: a dark smudge on the grass beyond the squared-off kerbs and footway, plus dark blotches on the carriageway). Left and right panels are the same: the round's headline reason ("the step where the imprint ends is the likely cause of the dark scar") did not change what the player sees.
2. **No cut, fill or batter reads anywhere** (n3, n3b: the road on a 38 to 40 % scarp looks like a ribbon laid on a smooth hillside with only a soft shadow band; no bank, no verge). The earthworks exist in the numbers only.
3. **Before and after are indistinguishable**, and the n3b pair is not even the same camera state (left: cursor z 30.2 free; right: z 31.0 "snap: guide" with a dashed guide). There is no picture in this hand-in that shows the round's work. (Real change is only in the HUD cursor height, e.g. n3: cursor z 19.96 before vs 20.29 after, i.e. picking now reads the graded ground. That one is true and good.)

Outline overlay: this round has no photo case; there is no kerb/edge outline to trace against a photo. The prototype screenshots (04, 12 to 22, 26, 28) are HUD references and carry no earthworks, so no outline overlay is possible. See fault 10.

## Fault list (every item gets fixed; "fixed" says what proves it)

1. **The dark scar at the road end is unchanged (picture, s31b, composites above).** The builder rules it "not the imprint" and hands it to m2fix4b. Accept the hand-off for the cause search, but the prior audit item 1 stays OPEN. Fixed = s31b same-camera after picture without the dark rectangle, and a drawn-mesh check (m2fix4b).
2. **Regrade cost grows with the whole connected network, not with the edit (measured).** `GradedGround::build_clusters` pairs every road box with every other road box on every edit (O(N^2)), and a cluster is re-prepared (`prepare_grading_roads`) as a whole whenever any member changes. My probe (`probe3.cpp`, scratch, 1024 m flat world, 20 m residential roads on a grid with overlapping grading boxes so they form one cluster, then ONE extra small road at the far corner): 17 roads: total 5.5 ms; 226 roads: 83.8 ms (prepare 63.7 ms); 901 roads: 955.7 ms (prepare 910 ms) for a road that touches 1 tile. A town of a few hundred roads breaks the 100 ms target by itself, and the game's goal is a 20 km city. This is exactly "re-sampling/re-hashing the whole graph per edit" moved from sampling to prepare/cluster. Fixed = same probe at 900 roads under 100 ms per edit (spatial index for cluster/box tests, prepare only the roads whose boxes reach the changed box, keep the rest), plus a doctest that pins the per-edit prepare count to the changed neighbourhood.
3. **The 100 ms target is not met and the guard is not a guard.** Brief and prior audit item 6: under 100 ms per edit, and "off the game thread". Mine: run 1 (loaded machine): 32 edits, 18 above 100 ms, max 590.3 ms, and the playtest FAILED 2 checks ("S drawn" 522.3 ms and "T drawn" 315.2 ms against the 250 ms guard). Run 2: 237 checks, 0 failed, 32 edits, 12 above 100 ms, max 219.6 ms, mean 88.5 ms. Builder's run 3: 12 of 32 above 100, max 140.7 ms. So the check passes or fails with machine load: it is a flaky wall-clock test with no stated source for 250 ms, and it tests a number the brief does not ask for. Grading still runs on the game thread (builder: "not tried"). Fixed = every edit of the playtest roads under 100 ms in two consecutive runs (or the work moved off the game thread with the player-visible edit under 100 ms and the check measuring that), the check limit = the brief's 100 ms, plus deterministic checks (tiles/roads counts, which already exist).
4. **Same-camera before/after must show real movement (CLAUDE.md gate 4); it shows none, and n3b is a different hover.** Rebuild the n3b pair with the same pointer state, and add a picture that shows the imprint boundary (a close view of the verge at a road edge, before vs after, or a graded-minus-natural height colour map) so the round's claim can be seen. Fixed = a composite where the difference is visible.
5. **HUD slope is read from the natural ground, height from the graded ground.** `FCPSimWorld::PickGround` sets `Out.SlopeRiseRun = Impl->Bundle.world->slope(...)` (natural), while `HeightM` now comes from the rendered ground. On the player's road or batter the HUD "slope x %" does not describe what is under the cursor, so prior item 12 ("the HUD's height readout follows the ground the player sees") is only half done. Fixed = slope from the same rendered surface (central difference of `RenderedHeight`) and a playtest check on the road (the pick's slope equals the surface slope).
6. **Two new playtest assertions test less than their names say.** `AssertPickOnRenderedGround` compares the pick height with `RenderedGroundHeightM` at the hit, which is the function the pick marched on, so it is true by construction; the only discriminating clause is "at least 1 mm from natural" (observed 6.3 m: pick 4.816 m, natural -1.480 m, so it does prove the pick left the natural ground). It does not check the ray against the drawn mesh. `AssertGroundNatural` compares two sim queries and the tile count; it does not check that the engine's mesh component was swapped back (the picture 10_m2_10_undo3 does show clean ground, but no assertion). Neither was shown to fail on pre-fix code (builder says so). Fixed = a line trace / mesh-vertex read against the drawn tile (the drawn-mesh assertion of m2fix4b can carry it) and each new assertion shown failing on the pre-fix build or by a deliberate sabotage run, named.
7. **A clean Unreal build was required by the scope note and not done** (builder: "Not a -Clean rebuild"). My incremental build was up to date in 4 s (0 errors, 0 warnings), so the claim "0 warnings" is only about changed files. Fixed = one `-Clean` build with the warning count, or a written reason that is not disk/time.
8. **No photo or earthworks reference was opened for the road-end and slope cases.** COMPARE.md names prototype 28 (a HUD screenshot) as the reference of all four cases, and "prototype 28 shows the banks the game still lacks" rests on one screenshot. Contract item 1 wants at least 3 photos per case. Fixed = open at least 3 photos of road ends and of cut/fill banks from `docs/reference/` (or fetch them) before judging the look, and name them (the look is m2fix4b's, but this round's COMPARE claims it).
9. **Imprint ramp: 6 to 7.7 cm per metre of added step, and the doctest limit was set from the measurement.** Measured by me: flat road 0.0606, cross slope 0.0767, slope 0.0606, T junction 0.0606 m per 1 m grid step; max imprint change 0.125 m. `check_rules` asserts `max_step_added < 0.08`: 3 mm above the worst measured value (STATUS says 0.061 to 0.077); the "8 cm = under 5 degrees" comment is the builder's own, with no photo or written rule. A 4.4 degree ramp beside a flat road is at the edge of "a few cm". Fixed = state the rule it comes from (e.g. a gradient limit from `docs/` or a photo measurement) or lower the imprint's slope (longer blend / smaller `max_ceiling_correction`) to a rule-based value, and make the test assert that value.
10. **Imprint doctests have two weak spots.** (a) The structure rule "surface further than `max_step` (1 m) keeps the graded ground" is tested only with a synthetic deck 8 m up, never at the transition where the surface is 0.9 m above the ground at one vertex and 1.1 m at the next: the imprint then lifts or drops the terrain by up to 1 m next to a vertex it leaves alone, a 1 m step in the terrain mesh at every bridge/tunnel end and every ramp. My ravine probes (depth 2 to 50 m) did not reach this branch (grading filled or kept the ground, max change 0.125 m), so it is untested, not proven bad. (b) `graded ground: regrade cost per edit` only prints, it asserts nothing. Fixed = a doctest at the 1 m threshold (no step above the rule) and either an assertion or deletion of the print-only case.
11. **Neighbour reach constants are unproven for walls.** `kInteractM` 100 m, `kNodeRadiusM` 80 m and `kReachMarginM` 16 m decide which tiles of neighbouring roads are regraded. The builder's doctests use roads without walls or structures. My probe (`probe.cpp`: a 4-edge 800 m chain, a parallel 780 m road 14 m away, a crossing road, a branch, a node move, two undos, on flat, 25 % and 50 % side slopes with tile-by-tile comparison against a from-scratch build) found 0 differing tiles every time, so the assumption held there. Fixed = add a doctest with a long retaining-wall run on a slope (and a wall run longer than 100 m beside a changed road) so the constants are pinned by a test, not an assumption.
12. **Picking ray step vs a 1 m ground mesh.** `pick_ground` marches in steps of up to half a heightfield cell (2 m for the 4 m cell) while the ground it now samples has 1 m detail (kerb steps, batter toes, the 12 to 15 cm road/ground steps). A grazing ray can step over a narrow feature before the bisect. Fixed = step the march at the surface's resolution when a surface function is given (min(cell/2, mesh_res/2)), plus a doctest with a thin ridge.
13. **The playtest prints no deterministic "edit took X of 100 ms" summary per run** (only a per-check metric for 4 edits; the 32-edit list lives in a log the builder copied by hand into `edit_regrade_times_run3.txt`). Fixed = the playtest writes all per-edit times into `results.json` metrics and fails on the brief's limit.
14. **Observation to verify (not scored): road A at the world centre is a 6.3 m embankment on paper.** At (0, 0) the natural mesh is -1.480 m and the pick on the new road is 4.816 m; the road's end heights are about 4.8 m. In `10_m2_07_t_done.png` (top-down) no embankment or batter is visible along A, only soft shadow at its west end. Either the road is meant to be on a 6 m fill (then batters must show: m2fix4b item 2) or the natural height at the ends is not what the click heights say. m2fix4b should check this first.

## Claims verified (and one that fails)

- **Imprint in sim_core, TriHeight removed:** true. `cp::imprint_road_surfaces`, `cp::triangulated_height` (3 overloads); no `TriHeight` / `kAsphaltReachM` in the Unreal sources (only stale binaries).
- **Beyond the blend the grid is exactly the graded ground:** true (doctest "far ... change 0.000000 m" on all four real-pipeline cases).
- **Terrain never above the carriageway:** true for ASPHALT (lattice of 28 points per asphalt triangle: max poke -0.0300 m flat, slope, cross slope; -0.0254 m T junction). Not measured under the footway/kerb (the rule there is the ceiling relative to the asphalt, not the surface).
- **Step per metre:** 0.0606 / 0.0767 / 0.0606 / 0.0606 m per 1 m (matches STATUS 0.061 to 0.077). The step is at the road start (x = 0, y = -8), 8 m from the centreline, i.e. at the edge of the blend where it meets the verge.
- **Incremental == from scratch:** true in the builder's doctests and in my own probe (see 11).
- **Undo restores natural ground:** true at sim level (graded tiles 0, max difference 0.000000 m at 8 probes, "4 restored") and visible: `10_m2_10_undo3.png` shows clean ground and HUD height -1.48 m. Run 2 passes it.
- **Graded pick:** true: HUD at the road centre "height 4.80 m", cursor z 4.8 m; pick 4.816 m vs natural -1.480 m. 
- **Incident (stray commit in the main checkout):** no trace on the builder's branch: `git log` over the whole history of `agent/m2fix4a` has 0 paths under `SourceArt/Free` or `SourceArt/Meshes/Free`, `git ls-files` has 0, `agent/m2fix3..HEAD` is 6 commits all in sim_core/unreal/tests/docs. Commit `59f4174` exists in the object store but no local branch contains it any more (`git branch --contains` empty), so it has already been reset or is dangling; I did not run git in the main checkout. The main session should still confirm `git status -sb` there.

## Suites I ran (own build dir `..\roadworld-scratch\m2fix4a-audit-build`, deleted afterwards)

| compiler | result |
|---|---|
| gcc (msys2 g++ 16.1, Ninja, Release) | 450 test cases, 4,303,845 assertions, 4,303,843 passed, **2 failed = the 2 known should_fail pier assertions** (`structures: the interchange bridge`); ctest 100 % (384 s). 3 warnings (grading.cpp x2, street_lights.cpp: files not touched this round). |
| MSVC (VS 18 cl, Ninja, Release) | build OK, ctest 100 % passed (356 s). 4 warning lines (grading.cpp C4189, street_lights.cpp C4100 and the same family): none in this round's files. I did not re-run the exe for the per-assertion counts on MSVC. |
| imprint + graded cases alone (gcc) | 16 test cases, 813,413 assertions, all passed. |

## Playtest and regrade timings I measured (`-CPPlaytestStates`, lane lock taken and released)

- Build: `Build-Editor.ps1 -MaxParallelActions 1`: up to date, 0 errors, 0 warnings (incremental).
- Run 1 (loaded): 237 checks, **2 failed** (the 250 ms guard: S 522.3 ms, T 315.2 ms). Edits: 32, 18 above 100 ms, max 590.3 ms, mean 138.8 ms.
- Run 2: 237 checks, 0 failed. Edits: 32, 12 above 100 ms, max 219.6 ms, mean 88.5 ms. Metrics: A 88.5 ms, S 120.3 ms, T 188.4 ms, undo of last road 0.7 ms.
- Builder's run 3: 237/0; 12 of 32 above 100 ms, max 140.7 ms.
- Verdict against the brief's 100 ms: not met in any run; the guard of 250 ms failed once on a loaded machine.

## Playtest checks that claim something: do they test it?

| check | does it test what it claims |
|---|---|
| Regrade after the edit (A, S, T, undo) | roads-resampled and tiles-graded caps are deterministic and meaningful; the ms limit is flaky and not the brief's target (fault 3) |
| Undo restores the natural ground | sim query only; no mesh/engine readback (fault 6) |
| Pick follows the rendered ground | true by construction except the "away from natural" clause (fault 6) |
| 3 undos exactly empty the stack (existing) | fine: undo depth checked |

## Test-truth table (new doctests)

| test (file) | where the expected value comes from | verdict |
|---|---|---|
| imprint: triangulated height (test_ground_imprint) | the terrain mesher's A B C / A C D split, hand-computed | rule, sound |
| imprint: synthetic strip, fade, beyond blend untouched | header rules (drop 3 cm, blend, untouched beyond); `< 0.06` rise per metre is arbitrary | mostly rule; arbitrary 0.06 |
| imprint: structure keeps graded ground | header rule (`max_step`) with an 8 m deck only | does not test the threshold (fault 10a) |
| imprint: tiles equal one big grid | header rule (per-vertex locality) | sound |
| imprint: flat / cross slope / slope / T junction (`check_rules`) | gap error 1e-4 and far change 0 and poke < 0 from the header; `max_step_added < 0.08` from the builder's own measurement | step limit has no photo/rule (fault 9); `under_asphalt > 200` is a trivial sanity count |
| imprint: display ground moves the cursor and pick | the written rule in road_tool.h | sound |
| graded: first update, incremental == from scratch, only changed tiles, footprint not bbox, undo natural | equality with a from-scratch build of the same code and the public grading pipeline over all roads; footprint counts (12, 16) from geometry | consistency tests, sound for what they claim; none has walls/structures (fault 11); "only changed tiles" bound `first.size() + 2` is loose |
| graded: regrade cost (print) | nothing | tests nothing (fault 10b) |
| world cache: mesh layer reports rebuilt edges | ObjectChanges documentation | sound |

No test found that pins a fault knowingly; the 0.08 threshold and the print-only case are the weak ones.

## Prior audit items (m2fix2 AUDIT.md, the 16 items) and my ruling

| # | Item | Builder says | My ruling |
|---|---|---|---|
| 1 | dark scar, road end, smudge | geometry fixed, scar open (m2fix4b) | **OPEN**: picture unchanged (fault 1); the cause is not the imprint step; geometry part verified fixed |
| 2 | visible earthworks | owned by 4b/c | accept hand-off; note fault 14 for 4b |
| 3 | s30b junction radii | owned by 4b/c | accept hand-off |
| 4 | AssertRoadsOnGround independent of the imprint | owned by 4b/c | accept hand-off (the new assertions do not close it: fault 6) |
| 5 | assertion value sources | owned by 4b/c | accept hand-off |
| 6 | regrade incremental, off the game thread, ms metric with a limit | structure fixed, target partly met | **NOT FIXED**: footprint tiles and dirty set verified true; but 100 ms not met in any run, still on the game thread, whole-cluster prepare and O(N^2) clustering per edit (faults 2, 3), guard flaky |
| 7 | blotches on the carriageway | owned by 4b/c | accept hand-off (they are still visible in `20_st_s31b_...`) |
| 8 | road end treatment, bay seam | owned by 4b/c | accept hand-off |
| 9 | bridge/tunnel ghost | owned by 4b/c | accept hand-off |
| 10 | kerb tangent warning | owned by 4b/c | accept hand-off |
| 11 | imprint to sim_core with doctests, shared triangulation | fixed | **FIXED**, verified (gcc 16 cases pass; faults 9 to 11 are test-strength follow-ups, not a reopening) |
| 12 | picking and tool session read the graded ground | fixed | **FIXED for height and snapping**, HUD slope still natural (fault 5), ray step (fault 12) |
| 13 | Run-Playtest ExtraArgs | owned by 4b/c | accept hand-off (my `-ExtraArgs -CPPlaytestStates` worked as a single string) |
| 14 | undo restores natural ground assertion | fixed | **FIXED** at sim level, passes in both my runs; engine-mesh readback missing (fault 6) |
| 15 | "-0 m" HUD text | owned by 4b/c | accept hand-off |
| 16 | coordinate block / cue bar | owned by 4b/c | accept hand-off |

Rulings on the builder's open items:
- Regrade target partly met: **rejected**. Neither contract reason (a) too pedantic nor (b) doubtful reading applies: the target is the brief's number, my measurement agrees with theirs (12 to 18 of 32 above), and the scaling probe shows it gets worse with network size.
- References 16 of 25: **accepted with a note**: the nine unopened documents are HUD/cue specs the scope note gave to m2fix4b/c. README was read, KNOWN_RISKS only its head. But the earthworks and road-end cases still need photos (fault 8).
- Clean Unreal build not done: **rejected** (fault 7).
- Builder's FAULTS items 7, 8, 9 (edits above 100 ms; tiles graded vs changed; interaction range assumption): same as my faults 3, 2, 11.

## Files I opened
The four composites in `docs/reference/_compare/m2fix4a/`; renders `20_st_s31b_relief_drivers_eye.jpg`, `20_st_s31c_relief_oblique.jpg`; my own playtest pictures `pt1/10_m2_07_t_done.png`, `pt2/10_m2_10_undo3.png`, `pt2/10_m2_00_empty.png`; then STATUS.md, FAULTS.md, COMPARE.md, INDEX.md, `edit_regrade_times_run3.txt`, `results_run3.json` of the hand-in; m2fix3 STATUS.md; m2fix2 AUDIT.md (the 16 items); the brief; sources `sim_core/include/cp/graded_ground.h`, `ground_imprint.h`, `ground_pick.h`, `src/graded_ground.cpp`, `ground_imprint.cpp`, `ground_pick.cpp`, the `road_tool` and `world_cache.cpp` diffs; `tests/test_ground_imprint.cpp`, `tests/test_graded_ground.cpp`; Unreal `CPGradedGround.cpp`, the `CPSimWorld.cpp` / `CPWorldSubsystem.cpp` diffs, `CPPlaytestRoadSteps.h` diff, `CPPlaytestRoads.cpp`, `unreal/tools/README.md`, `Run-Playtest.ps1`. No photo from `docs/reference/` and none of the prototype screenshots were opened by me (no photo case; see fault 8).
My probes were scratch programs outside the repo (flat/slope/chain incremental check, ravine check, 900-road scaling check); no repo code was edited.
