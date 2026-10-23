# FAULTS (m2fix4a, own list)

## Pass 1 (after the first playtest run and the s31b, s31, n3b composites)

1. The dark scar at the s31b road end is unchanged. Not caused by the imprint step. Owned by m2fix4b; evidence composite.
2. Regrade 118 ms (S) and 228 ms (T) in run1: above the 100 ms target. Fixed partly in pass 2 (threads 6 to 12, half the tiles no longer graded for neighbours).
3. The first imprint put a 22 cm step at the footway's outer edge (terrain under the footway took the asphalt plane for 2 m, then jumped to the footway height); doctest measured it before the rewrite (0.221 m per metre). Fixed: fade plus ceiling.
4. Cross-slope case: re-targeting outside the surface pulled a rising cut batter down and added a 17 cm step where the 1 m limit cut in. Fixed: the outside imprint is a faded correction taken at the nearest surface point, not a target.
5. The mesh layer's ChangeList carried no edge ids (layer reports were empty), so an incremental consumer could not follow edits. Fixed in world_cache.cpp; doctest added.
6. Neighbour roads regraded over their whole footprint on every edit (12 tiles graded for one 150 m road): now only tiles within 100 m of the change.

## Pass 2 (after 12 threads, 250 ms guard, runs 2 and 3: 237/0 twice)

7. Edits above 100 ms: 12 of 32 (max 140.7 ms): prepare (cluster re-prepared as a whole) and block grading. Open, see STATUS.
8. 4 to 6 tiles are graded for an edit that changes 1 to 2 (footprint margins are conservative). Cheap per tile when no block is near, but still imprinted. Open.
9. Interaction range of 100 m for neighbouring roads is an assumption (wall runs, ramps and shared structures are tens of metres). Held by the incremental == from-scratch doctests on crossing, joining and split roads; not proven for a long wall run.
10. The picks and the cursor follow the graded ground, but the ghost ribbon and the profile still use the natural ground (design: analysis stays on the original ground, per road_tool.h). Not a fault, noted.

## Residual

Only things I could not fix in this round: items 1, 7, 8 above (1 belongs to m2fix4b; 7 and 8 need a faster `prepare_grading_roads` / tile cull in sim_core grading or grading off the game thread). Untested: undo-natural and graded-pick assertions against pre-fix code.
