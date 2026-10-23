## Skipped, refused or failed

- DARK SCAR AND MISSING BANKS NOT FIXED HERE: prior item 1 (dark scar at the s31b road end) and fault 14 are owned by m2fix4b; the look of cut and fill banks is 4b's. The new same-camera pictures (COMPARE.md) show no visible bank in either state: the graded ground carries the cut and fill (diff maps: deep blue cut and red fill beside the scarp road) but the picture still reads as a ribbon on a smooth hill.
- WORLD_COVER COSTS 100 TO 250 MS PER EDIT ON THE GAME THREAD (out of scope, a follow-up): per-layer timing (f32d26c) shows the vegetation world_cover layer (trees, hedges, ground patches) costs 100 to 250 ms per edit whatever the ground does. The ground limit is applied to the edit call minus world_cover; world_cover_ms is a reported metric. Total edit incl. world_cover: 100 to 255 ms. Needs its own round (off-thread or incremental cover).
- Orbit frame max 253 to 300 ms in every run (also 327 ms in m2fix4a, pre-existing, not an edit). DDC "Insufficient Storage" log noise at 97 percent disk, cosmetic.
- Failing-first of the new DOCTESTS on round-4a code: only the flat-cost test could be RUN on old code (it fails: 16 roads 40 ms, 225 roads 333 ms, 900 roads 1624 ms, fail_first_flat_cost_round4a.txt). The from_rules, pick surface_res, slope, tent, plan-order tests use API that did not exist, so on round-4a code the suite does not compile (fail_first_doctests_round4a_compile.txt); that is a fail, not a proof of the logic.
- The unreal-mcp editor connection was refused; all pictures come from -CPPlaytestStates runs. No BLOCKED items.

References opened: 9 of 9 listed (photos), plus docs/progress/m2fix4a/AUDIT.md. Opened: 04_cutting-netted-rock-with-wall-end.jpg, 12_cutting-vegetated-bypass-bend.jpg, 13_embankment-grass-slope-gorse-ireland.jpg, 38_cutting-chalk-benched-a27.jpg, 42_embankment-motorway-grass-field.jpg, 44_embankment-m6-stafford.jpg, 46_wall-gabion-retaining-end.jpg, 49_cutting-weymouth-relief-road.jpg, 73_veg-shelter-belt-new-road-3862748.jpg.

Case: road end (s31b relief) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/49_cutting-weymouth-relief-road.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/04_cutting-netted-rock-with-wall-end.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/46_wall-gabion-retaining-end.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/73_veg-shelter-belt-new-road-3862748.jpg
Case: cut and fill banks (n3b scarp) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/38_cutting-chalk-benched-a27.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/12_cutting-vegetated-bypass-bend.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/13_embankment-grass-slope-gorse-ireland.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/42_embankment-motorway-grass-field.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/44_embankment-m6-stafford.jpg

## What the photos say (all nine opened)

Every cutting and embankment photo shows a graded bank starting at a verge strip a metre or two wide, with grass or scrub on it and a distinct line where the bank leaves the verge. The road never sits on a smooth hillside. The game's graded ground already has the batter (diff maps); what the render lacks is the bank's colour/texture and the verge strip (m2fix4b).

## Prior audit items (m2fix4a AUDIT.md, 14 faults)

| Item | Status |
|---|---|
| 1 dark scar | owned by m2fix4b (not worked on) |
| 2 regrade cost grows with the network | FIXED: spatial index, per-road prepared roads re-prepared only for roads whose boxes reach the edit (prepare active mask). Doctest "the cost of one edit is flat in the size of the connected network" (16/225/900 roads, per-edit prepare count pinned, under 100 ms) fails on round-4a code (1624 ms at 900) and passes now |
| 3 100 ms target, guard flaky | FIXED: grading is off the game thread (worker, FIFO of plans; Poll applies tiles with a 10 ms frame budget). Edit call 1 to 33 ms, worst apply frame 11 to 12 ms (limit 33), ready (worker + apply) max 266 to 274 ms (limit 500), 3 runs reported below. Guard limit is the brief's 100 ms plus deterministic counts |
| 4 same-camera pair and imprint boundary picture | FIXED: same hover both sides (-CPNoImprint gives the before), plus 3 ground difference maps; COMPARE.md. Honest reading: the imprint on/off difference is small (kerb zone, few cm) |
| 5 HUD slope from natural ground | FIXED: FCPSimWorld::RenderedGroundSlope (3 m central difference on graded ground); check "Pick and HUD slope follow the engine mesh" fails pre-fix (HUD 0.0079 vs mesh 0.0837, fail_first_unreal_prefix_mesh_and_slope.txt) and passes |
| 6 assertions test less than named | FIXED: engine mesh readback (ICPTileMesh::SampleHeightCm via CPGroundLayer to CPRenderSubsystem); AssertPickOnRenderedGround and AssertGroundNatural read the engine mesh; shown failing pre-fix (undo check 40 cm and 791 cm off) and by the sync-mode run (8 failed) |
| 7 clean Unreal build | DONE: clean build of CityPainterEditor, 0 errors, 2 warning lines |
| 8 no photos for road end / banks | DONE: nine photos opened and named above |
| 9 imprint 0.08 limit had no rule | FIXED: ImprintParams::from_rules: rise_slope = region verge crossfall (UK 0.05), max_ceiling_correction = 1.2 x kerb upstand (UK 0.125 m); measured added gradient at most 1.13 x crossfall; doctest keeps defaults equal to the region pack and asserts the rule value |
| 10 imprint doctest weak spots | FIXED: doctest "no step at the structure threshold" (gap passes max_step along a ramp); print-only cost test removed (replaced by the asserting flat-cost test) |
| 11 reach constants for walls | FIXED: doctests "a long retaining-wall run on a slope, edits beside it, equal a from-scratch build" and "tile heights on a wall network equal the public pipeline over every road" |
| 12 pick ray step | FIXED: pick marches at min(cell/2, surface_res/2) near the surface; doctest with a thin ridge |
| 13 per-edit summary in results.json | FIXED: every edit writes edit_call_ms, edit_total_ms_incl_world_cover, world_cover_ms, plan_ms, worker_ms, apply_total_ms, apply_worst_frame_ms, ready_ms into metrics (38 groups per run); AssertAllRegrades fails on the limits |
| 14 road A 6.3 m embankment observation | owned by m2fix4b (not scored) |
| Prior (m2fix2) items 2-5, 7-10, 13, 15, 16 | owned by m2fix4b/c, not worked on |

## Timings (three runs, each reported)

| run | checks | edit call max | worst apply frame | ready max | world_cover max | orbit frame max |
|---|---|---|---|---|---|---|
| run4 (results_run4.json) | 247, 0 failed | 28.0 ms | 11.1 ms | 270.3 ms | 210.7 ms | 296.8 ms |
| run5 | 247, 0 failed | 25.6 ms | 12.3 ms | 265.6 ms | 251.5 ms | 259.4 ms |
| run6 | 247, 0 failed | 33.4 ms | 10.9 ms | 273.9 ms | 216.1 ms | 273.7 ms |
| sync (-CPSyncGround, old behaviour, must fail) | 247, 8 failed | 167.4 ms | 165.5 ms | 165.5 ms | 208.4 ms | 252.3 ms |

Single-edit example (run4): 500 m relief road: edit call 1.8 ms, worker 57 ms, apply 5 ms, ready 71 ms; undo: 0.19 ms.

## Suites

- MSVC (VS 18, Release), final tree: 458 test cases pass, 1 skipped, 4,305,159 assertions (2 failed as expected in the pre-existing should_fail case structures: the interchange bridge); suite_msvc.txt.
- gcc: see the last line of this file.
- Unreal: clean build of CityPainterEditor: BUILD SUCCEEDED in 401 s, 0 errors, 2 warning lines.
- Playtest -CPPlaytestStates: 247 checks, 0 failed in three consecutive runs.

## What changed (file: function)

- sim_core: graded_ground (spatial index, plan_update / execute / apply, GradedGround::slope), grading (prepare active mask), ground_imprint (from_rules, tent), ground_pick (surface_res), world_cache (layer_ms); tests test_graded_ground.cpp, test_ground_imprint.cpp.
- Unreal: CPGradedGround (async worker, Poll, Idle, Flush, -CPNoImprint), CPSimWorld (RenderedGroundSlope, timings), CPWorldSubsystem (Tick poll 10 ms, EditUpdateMs, -CPSyncGround), render module engine mesh readback, Playtest steps AssertRegrade, AssertAllRegrades, AssertGroundNatural, AssertPickOnRenderedGround, DumpGroundDiffMap.

gcc (MinGW g++, Release): 458 test cases pass, 1 skipped, 4,305,159 assertions (same 2 expected should_fail assertions); suite_gcc.txt.
