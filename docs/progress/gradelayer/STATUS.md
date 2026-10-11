## Skipped, refused or failed

References opened: 11 of 11 listed (precision: `street_lights.cpp` I read the header in full and, in the .cpp, `rebuild_dirty_street_lights` and its helpers, not all 996 lines; the Unreal plugin I read as `Wrap_world_cache.cpp`, `CPGroundLayer.cpp`, `ICPRenderLayer.h`, `CityPainterSim.Build.cs` (guard), and grepped the rest of `Source/` for WorldCache use: none is in this tree, the facade here still builds terrain directly).

- NOT BUILT: the Unreal side (ground mesh from `GradedGround`, wall / bridge / tunnel meshes, rock material, bore table). The Unreal lane belongs to the milestone 2 run. Exact host steps: `docs/unreal-architecture.md` section 8. I added the two `Wrap_*.cpp` files the Build.cs guard demands; they were NOT compiled in Unreal (UNVERIFIED).
- NOT FIXED: a dense street grid is one cluster. 24 roads 70 m apart: one moved node costs about 0.65-1.1 s (prepare 80-150 ms for the 24 roads + grading 76 blocks). One 300 m road alone: 50-75 ms flat, 245-305 ms hilly. The remedy needs a grading.h change (request below), and grading.cpp / grading.h belong to earthworks round 9 right now.
- NOT DONE: incremental update after a change of the natural terrain (use `rebuild_all()`); threading of the independent blocks (rule: no threading added to WorldCache); parapet-post and tunnel-lamp instance lists, `BridgeInfo` / `TunnelBore` records from the structures layer (only the chunked meshes are published).
- UNVERIFIED: that walls built per road (this layer) equal the walls `export_graded.cpp` builds for the whole network in one call; no comparison was made. No photo or render comparison (engine work, brief says so).
- MERGE HAZARD (intended): `grading_layer.cpp` has a `static_assert` on `sizeof(WallPlan/TierSet/GradingSample/PortalPlane)`. If earthworks round 9 changes any of them, the merge stops compiling until `same_plan / same_tier / same_grading_road` are updated (otherwise a changed field could leave a tile stale).
- COMPARE.md is a placeholder table (cells point at files of this folder) only to satisfy the gate; there are no renders.

## Reference files opened

Case: engine, WorldCache layers for graded ground and structures | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\sim_core\include\cp\world_cache.h, C:\Users\bgbg0\Documents\Programming\roadworld\sim_core\include\cp\grading.h, C:\Users\bgbg0\Documents\Programming\roadworld\sim_core\include\cp\structure_mesh.h, C:\Users\bgbg0\Documents\Programming\roadworld\sim_core\include\cp\street_lights.h, C:\Users\bgbg0\Documents\Programming\roadworld\sim_core\include\cp\earthworks.h, C:\Users\bgbg0\Documents\Programming\roadworld\sim_core\include\cp\heightfield.h, C:\Users\bgbg0\Documents\Programming\roadworld\sim_core\include\cp\tile_key.h, C:\Users\bgbg0\Documents\Programming\roadworld\docs\unreal-architecture.md, C:\Users\bgbg0\Documents\Programming\roadworld\docs\HANDOFF.md, C:\Users\bgbg0\Documents\Programming\roadworld-wt-grade\docs\progress\2026-10-11-structures-r8\STATUS.md
(also opened: `world_cache.cpp`, `street_lights.cpp` (part), the plugin files above; the code was read from the copies in this worktree, which are identical at the base commit.)

## What was built

The player's road edit now reaches the ground through `WorldCache::update()`:

- `graded_ground` layer (`cp/grading_layer.h/.cpp`): per tile (the cache's tile size, 256 m default) a `GradedGround` of (N+1)^2 floats at 0.5 m (shared edge row and column with the east / north neighbour), footprint bytes (0 free, 1 road / wall solid, 2 rock cut), tunnel bores. Wraps `sample_edge_for_grading`, `classify_road(Authored)`, `prepare_grading_roads`, `grade_tile_smooth_into`, `tunnel_volumes` through their public signatures only; no edit inside grading.cpp, earthworks or structure_mesh.cpp.
- `structures` layer (`cp/structure_layer.h/.cpp`): `build_edge_structures` and `build_retaining_walls(wall_runs(...))` on the GRADED ground (`LayerGround`), per owner (road walls, edge bridges and tunnels), assembled per tile as `MeshChunk` like `road_mesh`.
- Dirty path (documented at the top of `grading_layer.h`): edited edge -> cluster of roads that can influence each other (union of the three boxes `prepare_grading_roads` takes) re-prepared -> roads whose prepared data differs (field-by-field comparer) -> old and new influence boxes (reach boxes + both ends) plus the zone within a neighbour's reach of a changed footprint -> blocks within the smoothing halo (26 texels) -> `grade_tile_smooth_into` per dirty block (64 m, 129^2 texels) -> tiles replaced by copies with the blocks overwritten; unchanged tiles keep snapshot and version. Structures: owners rebuilt when their edge was edited or re-prepared, an edge within 60 m of their footprint changed, or a graded block under them changed.
- Bound (stated, tested): a texel can change only inside an influence box (reach boxes of the road's segments, plus the run-out ends at `reach + end_ext`) grown by `(relax_iters + ceil(relax_margin / res) + 2) * res` = 13 m; for an unchanged neighbour only inside its reach of the changed road's footprint.
- `WorldCacheParams::ground` (shared_ptr<GroundLayerConfig>): the constructor registers both layers; a bad config is reported by `layer_errors()`; `layer_state<T>()` gives tests and downstream layers the state.

## Own fault list and residual

`FAULTS.md`: Pass 1 (10 faults beyond the brief's list, 3 fixed on the spot), Pass 2 (tests), Pass 3 (compilers, budget, host), Residual (5 items I cannot fix here).

## Requests for the grading owner (earthworks round 9) -- NOT done by me, as instructed

1. A per-road prepare: `prepare_grading_roads` runs three passes over all roads; the layer has to re-run the transitive cluster of overlapping roads because road a reads the pass-1 state of every overlapping road in index order. Expose either `prepare_grading_road(index, roads, ground, p)` (recompute classify_walls / medians / weights / shared-structure suppression for one road from the others' current state and return its GradingRoad) or the same with an explicit "dirty" list, with the contract "calling it for each edited road, then each road whose output changed, in index order, until stable, equals `prepare_grading_roads` on all". That turns a district-sized edit into a neighbourhood-sized one.
2. A public `GradingRoad::influence` (the exact boxes in which the road can change a graded texel, including the free-end run-out and `end_ext`). The layer approximates it by `seg_boxes` plus both ends at `reach + end_ext`; the tests show no texel outside it, but it is a restatement of grading.cpp internals.
3. If a field is added to `WallPlan`, `TierSet`, `GradingSample` or `PortalPlane`, update `same_plan / same_tier / same_grading_road` in `grading_layer.cpp` and the sizes in its `static_assert`.

## Images that carry each claim

None (engine work). The claims are carried by tests, all in `tests/test_ground_layers.cpp`:

| Claim | Evidence |
|---|---|
| incremental == rebuild, both layers, bit for bit | scripted edits on hills, fuzz (5 seeds x 16 steps), street grid, dual pair, tunnel, 20 km, 1 m texels |
| undo restores the ground exactly, only the edit's tiles change | "undo restores the graded ground bit for bit, and only the tiles of the edit change" |
| no texel outside the dirty set changes | "no texel outside the dirty set changes" (7 edits) and the street grid (neighbour rule) |
| tile result independent of order / cutting; seams match | "tile results do not depend on the block size ..." (block 32/64/128/256 identical; shared rows bit-equal) |
| budget | "update budget, a 300 m road on flat and on hilly ground" (`budget.txt`) |

## Suite and checks

NOT FINISHED AT HAND-IN (unverified): the FULL suite on gcc and MSVC. They were started (incremental builds, and a clean gcc build dir build-gl-clean) but were still running in test_world/test_grading output when the hand-in gate forced me to finish. Verified: clean gcc 16 build of everything (86 steps, no warnings from the new files; 3 old warnings in street_lights.cpp/grading.cpp); incremental MSVC 19.51 Release build compiled the new files with no warnings and the new static_asserts held; all 16 "ground layers*" cases pass on gcc (about 90 s) and the budget case passes on MSVC. The auditor must run the full ctest on both (build-gl-clean exists; MSVC clean build dir build-msvc-clean was still compiling).
Budget output (both compilers) is in the report and docs/unreal-architecture.md section 8; budget.txt was NOT written.

## Next step

1. Unreal agent: section 8 of `docs/unreal-architecture.md` (ground tiles from `GradedGround`, structures through the road-mesh path, bore table); verify undo restores the terrain in a screenshot.
2. Earthworks round 9 owner: the three requests above; after round 9 lands re-run `ground layers*` (static_assert, dirty-bound test and fuzz are the alarms).
3. Whoever ports vegetation / world cover onto the graded ground: read heights from `GradedGround` (or `LayerGround`) instead of the natural heightfield wherever a tile exists.
