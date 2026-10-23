## Skipped, refused or failed

- EDIT-SCALING TARGET: MET IN sim_core ON THE GAME THREAD, NOT MEASURED IN THE ENGINE. Measured now (gcc Release, wall clock, median of 5 edits plus 5 undos, machine shared with other builders): game-thread cost (WorldCache::update with world_cover included + plan_update + apply) at 20 / 228 / 932 roads: centre node move 67 / 28 / 44 ms, far-corner node move 58 / 53 / 45 ms, road joining two nodes 55 / 74 / 63 ms. Target 100 ms and growth <= 1.5x from 20 to 932: met in every cell (the doctest asserts both). Single edits in a series reach 100 to 127 ms under load (maxima 101.9, 106.2, 106.3 ms): the median passes, single edits touch the limit. The worker (ground regrade) takes 1.1 to 2.0 s per edit at 228 and 932 roads and 0.4 s at 20 (the far-corner edit at 932 roads was 4.5 s before the long-road split): the worker latency still grows with the length of the longest road touched (a 1900 m ring road is re-prepared whole when any part is touched). That is not within the brief's 100 ms and was not reduced further: stopped tuning on the coordinator's instruction (main session 22:20).
- ENGINE WORK NOT DONE (each item is OPEN; none is a reason a or b): (1) playtest measurement at >= 225 roads in the engine (D2); (2) ready time median of 5 runs and max, default and -CPPlaytestStates, with machine load (D3); (3) frame time on wall clock and the orbit hitch of 243 to 300 ms explained or fixed (D3); (4) sync-mode guard that fails on timing (D4); (5) concurrency playtest steps with the real worker: edit-while-pending, undo-while-pending, rapid edit-edit-undo, last-edit-wins on engine mesh readback (D5); (6) imprint before/after picture (same camera, diff map 1 to 6 cm, outline overlay on photo 49) and the explanation of the 1 to 2 cm dimple pattern (D6); (7) README line for -CPPlaytestStates (D6); (8) a recorded gcc suite file (D7; the MSVC suite and the clean Unreal build are done, see Suite and checks). The unreal-mcp editor connection was refused in this session and no engine playtest was run. The engine-side code changes (CPSimWorld.cpp: async cover flag, poll in PollGround, wait-poll in FlushGround; CPGradedGround.cpp publish loop) count as compiled only if the clean-build line under "Suite and checks" says so.
- The brief lists 25 reference files, almost all HUD, cue and look items owned by m2fix4b/4c, which this mechanics round did not touch: not opened (scope fence). Opened: the three bank photos below.

References opened: 3 of 25 listed

not opened: all HUD, cue and look reference files of the brief except 38_cutting-chalk-benched-a27.jpg, 49_cutting-weymouth-relief-road.jpg and 12_cutting-vegetated-bypass-bend.jpg (scope fence: look items are m2fix4b/4c; this round changed no look).

## Prior audit items

m2fix5a AUDIT.md, 11 faults. "Fixed" only where a test or measurement exists in this folder.

| Item | Status | Proof or reason |
|---|---|---|
| 1 100 ms excluded world_cover (goalpost) | FIXED in sim_core, OPEN in engine | world_cover now builds on one worker from a copy-on-write snapshot of the corridor model (WorldCache::poll merges); the edit's game-thread cost includes the layer update. Doctest "edit scaling: the game-thread cost of an edit is bounded and does not grow with the network" asserts median <= 100 ms (cache incl. world_cover + plan + apply). Engine playtest guard on total edit cost: not written (OPEN). |
| 2 flat-cost doctest did not test the claim | FIXED | replaced by the same doctest: connected lattice (shared nodes) with a ring of long b_roads and spokes, 20 / 228 / 932 roads, centre, far-corner and road-joining-two-nodes edits, growth <= 1.5x, re-prepared roads <= 1.5x the 228-road count (+4) and < a quarter of the roads, far edit touches <= 40 cover tiles. Fail-first: fail_first_edit_scaling_reprepare_all.txt (hop-1 reach widened to 400 m: 5 checks fail). |
| 3 100 and 33 ms never measured in the engine at the brief's sizes | OPEN | no engine run this round. |
| 4 ready time 266 to 274 ms, once 624 ms | OPEN | not measured this round. |
| 5 fail-first partial; tile_seq_ survived | FIXED (5a, 5b), 5c OPEN | doctests "stale ..." pin the tile_seq_ ordering in apply_job, apply_restore and publish of removed edges; mutations removing each check fail them: fail_first_tile_seq_apply_job.txt, fail_first_tile_seq_apply_restore.txt, fail_first_tile_seq_publish_removed.txt. 5c (sync guard fails on timing): OPEN. |
| 6 no concurrency test with the real worker | OPEN | engine playtest steps not written; the sim-level ordering tests (item 5) cover apply order only. |
| 7 imprint 1.2 factor unsourced; STATUS number wrong | FIXED | the factor is removed: max_ceiling_correction = the kerb upstand (UK 0.125 m) from ImprintParams::from_rules; code and this STATUS agree on 0.125. |
| 8 before/after pairs show no imprint boundary | OPEN | picture not made. |
| 9 orbit hitches 243 to 300 ms | OPEN | not investigated. |
| 10 STATUS row 3 and the timings table read better than they are | FIXED in this STATUS | the stall is stated: worker 1.1 to 2.0 s per edit at 228 and 932 roads; single edits touch 100 ms under load. |
| 11 default versus states playtest, README silent | OPEN | README line not written. |

## Reference files opened

Case: cut and fill banks, road end (mechanics only, no look change) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/38_cutting-chalk-benched-a27.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/49_cutting-weymouth-relief-road.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/12_cutting-vegetated-bypass-bend.jpg

What the three show (opened): 38 a chalk cutting with a benched bank and a verge strip between the lane edge and the bank; 12 a road in a vegetated cutting with a grass verge before the bank; 49 an earthwork road end in open fields. Nothing in this round alters those shapes: no claim about look is made.

## Own fault list and residual

See FAULTS.md. Residual: worker latency grows with the longest road touched; engine items listed under the first heading.

## Changes (file:function)

- sim_core/src/vegetation.cpp: CorridorModel copy-on-write snapshot and scopes, WorldCoverLayer worker (async cover, WorldCache::poll), RoadEdgeLayer::regen_many (vegetation pieces generated on up to 8 threads; vegetation layer 67 ms to 20 ms at 20 roads).
- sim_core/src/world_cache.cpp, render_mesh.cpp: poll/busy, per-object mesh pieces cached and meshed in parallel (road_mesh 100 to 500 ms to 10 to 60 ms per edit).
- sim_core/src/grading.cpp: road_chunk_boxes; neighbour pairing per run of 16 samples (walls, medians, shared structures, nbr) instead of whole bounding boxes; a neighbour is consulted only inside the part of its reach that touches the road; classify_walls splits a long road's per-sample plans over threads.
- sim_core/src/graded_ground.cpp: chunk index, chunk-based hop-1 and make_job nbr, capture-only plan_update with the work on the worker, tile_seq_ ordering.
- unreal CPSimWorld.cpp (async_cover flag, poll in PollGround, wait-poll in FlushGround), CPGradedGround.cpp (publish loop).
- tests/test_edit_scaling.cpp (asserting), tests/test_graded_ground.cpp (stale-plan ordering, chunk neighbours).

A finding for the audit: pairing roads by whole bounding box let a long road's batter slope shape ground far from it inside its bounding box (the old rule changed ground up to 24 m away in the lattice of the test world, side slope 0.9). Chunked pairing removes that: the doctest "neighbours by chunks" asserts the ground more than 120 m from the diagonal equals the lattice alone (0.0000 m difference) while the old rule differs by 2.91 m there. This changes ground only where roads do not touch.

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| bank and verge shape references | the three photos above |
| no new render this round | none |

## Suite and checks

- gcc Release suite (full tree, build dir of this worktree): 462 test cases passed, 1 skipped; 2 failed assertions = the 2 known pier assertions.
- fail-first outputs: see INDEX.md.
- MSVC (VS 18, Release) suite: 462 test cases passed, 1 skipped; 2 failed assertions = the 2 known pier assertions (suite_msvc.txt).
- Clean Unreal build (Build-Editor.ps1 -EngineRoot C:/UE_5.8 -MaxParallelActions 1, no Intermediate before): BUILD SUCCEEDED in 710 s, 0 errors, 2 warning lines. So the engine-side changes compile; they were not exercised in a playtest.

## Next step

Engine items under the first heading as one engine-lane round: playtest at >= 225 roads, ready time, frame wall time and hitch, concurrency steps, imprint picture. Then shorten worker latency for edits that touch a very long road (re-prepare only the samples near the edit).
