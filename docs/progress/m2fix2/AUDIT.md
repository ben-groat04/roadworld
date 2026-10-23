# AUDIT (m2fix2) - fresh auditor, 23 Oct 2026

Written before reading STATUS, FAULTS, COMPARE or FIRST_LOOK (FIRST_LOOK read afterwards: it agrees with items 1-3 and adds items 7-9, which I re-checked in my own run1 render).

## Skipped, refused or failed
- NOT DONE: the three extra cases I was asked to draw through the harness (road over the steepest scarp, junction on a slope, undo of a graded road) were not drawn as new scenarios: the harness has no free-draw hook outside the scripted scenarios and I may not edit tracked files. Substituted by reading the existing runs: n3 (road down the scarp) and s30 / A-S-T (junctions) are in the 231; undo is read from game.log. Not a measurement of a scarp steeper than n3, nor of a junction on a slope.
- The build was an up-to-date incremental build (4 s, 0 errors, 0 warnings), not a clean build.
- My first nograde attempt (array `-ExtraArgs '-CPPlaytestStates','-CPNoGrade'`) silently ran the plain base playtest (120 checks, 0 failed, wrong script) with no warning: fault 13.

## First look (whole view, normal size; composites s27b, s27c, s30b, s31, s31b, s14, n1b, n2b, n3b and my own run1 renders s31b, s31c). Top 3 by how fast a passer-by notices
1. A dark rectangular scar on the grass at the far end of the s31b road, wider than the road (also a dark smudge at the left end in s31 top-down and a dark patch in s30b). Reproduced in my own render run1/20_st_s31b_relief_drivers_eye.png. Most obvious.
2. No earthworks are visible anywhere: the road is a thin slab on the grass (hard pale vertical edge, no batter, no cut or fill, no verge), on a 20 degree scarp (n3b) as on flat ground. The ground was graded but the player cannot see it.
3. The s30b shallow-angle junction is a fused asphalt "Y" wedge with V kerb noses and no radii (sim_core mesh, the builder says untouched).

## Verdict
The headline is met as a number and in the pictures: with -CPNoGrade the road is torn into slivers, with grading it is one continuous road (s27b, s31, s30b composites). The new assertion fails without the fix (16 failures) and passes with it (231/0 twice). NOT accepted as finished: the assertion is largely true by construction (fault 4), the dark artefacts at road ends and on the carriageway are not addressed (faults 1, 7), and no earthworks read on slopes (fault 2).

## Fault list with evidence
1. Dark rectangular scar at the far end of the road in the s31b driver's-eye view (run1/20_st_s31b_relief_drivers_eye.png, near (505,272) of 1000x600), dark smudge at the road end in s31 top-down, dark patch in s30b. Suspect: ground tile normals or the step where the imprint plateau (2 m reach) ends against natural ground; not measured. The assertion cannot see it (it only compares heights under the road).
2. No visible cut, fill or batter: n3b (20.6 degree scarp), s31c, s27c. Roads read as laid on top. The brief's finished road "on graded ground" is true in numbers only; the player sees no grading.
3. s30b junction (shallow 20 degrees): one fused wedge, V kerb noses, no radii or island, bays stop dead at the wedge, a squared stub pokes into it. A road engineer would not build it. The builder left it ("sim_core's mesh"): not a reason.
4. AssertRoadsOnGround is nearly tautological. The terrain mesh is imprinted FROM the asphalt triangles (CPGradedGround.cpp ImprintRoadSurfaces: a vertex within 2 m of asphalt takes the asphalt plane height minus kFormationDropM = 0.03). The assertion then checks asphalt minus ground within 0..5 cm: every run reads 2.1..4.6 cm, i.e. the constant 3 cm plus 1 m interpolation (FAULTS residual: "terrain is 3 cm below the asphalt by design"). It can only fail if the imprint is skipped, which is why -CPNoGrade fails. Also the "rendered terrain" is a CPU model (FCPSimWorld::RenderedGroundHeightM, a reconstruction of the tile mesh), not the engine's drawn mesh (no line trace against the ground component, no pixel check). It would not catch the dark scars, a hidden tile, or a tile whose component failed to swap (the component-name bug of FAULTS pass 1 made tiles invisible while the numbers were fine). Needed: an engine-side check (line trace or read back the ground component's section vertices) plus a check that no ground tile is missing or hidden.
5. Expected values: "0 to 5 cm" comes from the task text, but 3 cm is the builder's own constant, so the band is derived from what it tests. AssertGhostVsGround: margin 3 m and "10 percent of vertices" are the builder's choices with no photo or written rule; it can fail (n1 needs above, n2 below) but pins nothing about the look.
6. Regrade cost: each commit regrades synchronously; Edit lines in my run1: 305, 324, 342, 415, 423, 493, 642, 771, 813, 927 ms for 100 to 500 m roads in a 2 km world with 1 to 3 roads. 300 ms is a visible hitch at 30 fps, 900 ms a freeze: a fault for M2, not acceptable. The cost scales with the whole graph, not the edit: Update() re-samples ALL roads (sample_graph_for_grading, classify_road, prepare_grading_roads) and hashes every sample for every wanted tile on every edit, and "wanted" tiles are every 256 m tile in each road's bounding box (a diagonal road grades tiles it does not touch; 6 tiles for one 100 m road in the log).
7. Dark oval blotches on the carriageway (run1 s31b near the camera, near (510,350) and (515,423) of 1000x600): oil-stain or z-fight look; nothing explains them; no assertion covers them.
8. Footways and kerbs are wide plain grey bands with a hard pale vertical face at the squared road end and along the edge (s27c, s31b); road ends are flat cuts with no end treatment; kerb and asphalt ends not flush (s27b composite). Mid-road in s27b the bay marking jumps out of step near x=485 of the composite: the builder called a gap "the parking-bay rule" from one crop; a phase jump at a chunk boundary is a fault if the grid restarts there. Check on a plan.
9. n1/n2: "becomes a bridge / tunnel" is HUD text only; the ghost is a flat grey bar (n1b, n2b); n2b shows no warning line although it is the tunnel case; the test valley and hill read as hard dark stripes (raking-sun review pictures only, but every n picture looks like a rendering defect).
10. Every road edit logs "surface 'kerb': mixed tangent handedness in one section; using the majority" (24 times in run1 game.log). A mesh-quality warning left in every run; the hand-in's "0 warning lines" covers the build only. Fix the kerb mesh or record it in KNOWN_RISKS.
11. Architecture: FCPGradedGround is in CityPainterSim (right module: no UObject, no render types) and uses the public sim_core grading API only (checked includes and calls). But the imprint (TriangleHit, ImprintRoadSurfaces, the 3 cm drop, the 2 m reach, the 1 m "structure" threshold) is engine-agnostic geometry policy living in the Unreal plugin, untested by doctest, and TriHeight duplicates the terrain mesher's triangle split. Engine-agnostic logic belongs in sim_core with a golden test (flat, slope, junction).
12. Ground picking and the tool session read the NATURAL heightfield (the builder's own limit 1): a click next to a built road reads natural height while the ground is drawn graded, so the HUD cursor z disagrees with the picture.
13. Run-Playtest.ps1: `-ExtraArgs '-A','-B'` drops the flag and runs a different script (120 checks, "all passed"), which can read as a pass of an assertion that never ran. Fail loudly or support the array.
14. No assertion that undo restores the natural ground. game.log shows tiles going back ("6 back to natural; 0 graded now", worlds v7, v11, v13) and "no road meshes after the last undo" passes, but nothing compares RenderedGroundHeightM to the natural heightfield after undo, nor that the engine component was swapped back.
15. HUD font: DejaVu Sans licence is logged (SourceArt/Fonts/LICENSE-DejaVu.txt and README with URL; free, redistributable) and used at size 13/14 (prototype 13 px system-ui); the face is wider than the prototype's (builder's note). Face difference: reason (a), allowed to stay. "cursor z -1.9 m (-0 m)" with a "-0" glyph in the s30 ghost HUD (FIRST_LOOK; I did not re-check it): check and fix.
16. Previous audit item 10 (extra bottom-left coordinate block and bottom cue bar): the prototype is the UI spec, so the prototype decides; it is not an owner question. The prototype's HUD (screens 04, 14) has neither as built: remove or match.

## Prior audit items check (builder's table in STATUS.md)
| Item | Builder claim | My check |
|---|---|---|
| 1 torn road | fixed | Real in numbers and pictures (231/0 twice here; nograde 16 failures, gaps -4.6 m to +8.0 m). Fixed as geometry; the proof is partly by construction (4); dark scars remain (1) |
| 2 slivers | fixed | Gone in s27, s27b, s27c |
| 3 warning glyph | fixed | Real sign visible in s14 |
| 4 shallow crossing | fixed | Refused/joined scenarios pass; junction look is poor (3) |
| 5 n1/n2/n3 relief | fixed | Numbers exist; pictures read as stripes and no structure or earthworks (9, 2): re-opened visually |
| 6 dual ghost gap | doubtful, checked | Accept |
| 7 vertex-count asserts | relabelled | Accept |
| 8 lost mouse | fixed | Hooks not re-run; two playtests here with no loss |
| 9 README | fixed | Present |
| 10 HUD extras | owner decision | Re-opened: fault 16 |
| 11 Ctrl+Y | fixed | Assertion present and passes |

## For the next builder (every item; none excluded except where said)
1. Find and fix the dark scar at the road end, the s31 left-end smudge and the s30b patch; add an engine-side check (readback or component vertex check), not only the CPU model.
2. Make earthworks visible: cut and fill batter and a verge on the scarp and a visible road-edge blend; pictures n3b and s31c.
3. Junction s30b: radii, no V noses, no stub (sim_core work with a test).
4. Make AssertRoadsOnGround independent of the imprint (drawn ground component); add a missing/hidden tile check.
5. Write each assertion's expected-value source in a comment (0-5 cm band, 3 m margin, 10 percent); say where none exists.
6. Regrade incrementally (changed edges, real tile footprint) and off the game thread; log ms per edit as a metric with a limit.
7. Explain or remove the dark blotches on the carriageway.
8. Road end treatment (kerb flush, end cap) and the mid-road bay-marking seam in s27b.
9. Bridge/tunnel ghost: show something beyond HUD text; add the warning line to n2b.
10. Kerb "mixed tangent handedness" warning: fix or document.
11. Move the imprint geometry to sim_core with doctests; share the triangulation helper.
12. Ground picking and the tool session read the graded ground.
13. Run-Playtest.ps1: array ExtraArgs must work or fail loudly.
14. Add an undo-restores-natural-ground assertion.
15. Check the "-0 m" HUD text (the font face difference may stay, reason a).
16. Drop or match the coordinate block and cue bar per the prototype.

## Playtest runs (this audit; commit 578e8dd binary, incremental build)
- run1 -CPPlaytestStates: 231 checks, 0 failed, exit 0. Road gap 0.021 to 0.046 m in every case.
- run2 -CPPlaytestStates: 231 checks, 0 failed, exit 0.
- -CPPlaytestStates -CPNoGrade (single-string ExtraArgs): 231 checks, 16 failed (exactly the 16 roads-on-ground checks).
- Regrade per edit: 305 to 927 ms. Undo: graded tiles return to natural in the log.
- Lane lock taken and released; no Unreal process of mine left; scratch removed.

## Test sources
- AssertRoadsOnGround (centreline every 2 m and all asphalt vertices, 0..5 cm): the band comes from the task text; the 3 cm is the builder's own constant (fault 4); fails only without the imprint; pins no look.
- AssertGhostVsGround: the builder's own margin; can fail; no photo.
- Glyph assertions (U+26A0, U+2715): from the prototype's ui.js text; can fail.
- Crossing angles (15 and 28 refused, 20 joined): hand-computed metres from the contract rules; can fail; the 20 degree test pins "5 nodes 4 edges", which lightly pins the ugly wedge.
- Mouse-loss hooks: self-made, proof is the message line.

## References opened
This is a game-vs-before and game-vs-prototype round with no photo cases. Opened: composites s27b, s27c, s30b, s31, s31b, s14, n1b, n2b, n3b; my own run1 renders 20_st_s31b_relief_drivers_eye.png and 20_st_s31c_relief_oblique.png; FIRST_LOOK.md (after my own list); STATUS.md and FAULTS.md (after). NOT opened: the other ~22 composites in _compare/m2fix2, the task file m2fix.md, and the prior m2fix AUDIT.md (known through the builder's table only). Opened 13 of those named; the rest are a gap in this audit.
