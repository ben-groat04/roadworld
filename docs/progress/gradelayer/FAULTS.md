# Faults (gradelayer, engine work: the "render" is the test output, the "photo" is the bit-exact rebuild)

The finish line for this round is not a picture: it is "the ground a drawn road gets in the game equals what a from-scratch build gives, only the tiles that changed are touched, undo restores it exactly". The self-audit therefore asks the engine version of "what would a driver, engineer or reviewer say is wrong": what could make a tile stale, what would a reviewer find in the dirty rules, what does the host get wrong if it trusts this. Evidence is `tests/test_ground_layers.cpp` (run with `CP_TEST_VERBOSE=1` for the numbers).

## Pass 1 (read the code and the brief after the first working version; faults NOT in the brief's list)

1. **A dense street grid is one cluster.** 24 roads 70 m apart: one moved node re-prepares all 24 (prepare 80-150 ms) and, first version, graded 117 blocks (about 800 ms). Cause: `prepare_grading_roads` lets a road read the intermediate state of every road whose box overlaps, in index order, so exactness needs the transitive closure (a subset prepare is NOT equal to the full one in theory: road a reads b's pass-1 state, b's pass-1 state read c's). FIXED in part (see Pass 2); the prepare cost stays (request to the grading owner in STATUS.md).
2. **Hand-written dirty rules can silently miss a case.** Three rules decide what is recomputed: the cluster closure, the influence boxes plus smoothing halo, and "an unchanged neighbour only changes within its reach of a changed neighbour's footprint". Each is an argument, not a proof. Mitigation: three independent checks (below) compare the incremental state with a rebuild after every step.
3. **`same_grading_road` compares WallPlan / TierSet field by field.** If grading round 9 adds a field, an unchanged-looking road could be judged unchanged and a tile left stale. Mitigation: `static_assert` on the four struct sizes in `grading_layer.cpp`: the merge breaks at compile time until someone updates the comparer (intended).
4. **The old tile was reused inside `rebuild_all()`** in my first draft (a rebuild must start from nothing, otherwise it cannot catch a stale block). Fixed before the first test run (`use_old` false in the rebuild path).
5. **The cluster loop stopped after growing without re-preparing the new members** (first draft). Fixed before the first run (`prepared = false` after growth).
6. **A tile that disappears (road deleted) reported no changed rectangle**, so the structures layer would not rebuild owners standing on ground that went back to natural. Fixed: removed tiles report their blocks in `GradingState::changed_rects`.
7. **Walls are built per road**, not for the whole network as `export_graded.cpp` does (`build_structures` with all runs in one call). A wall run never joins a run of another road here. Not compared against export_graded output (UNVERIFIED that the two give the same meshes for the same scene).
8. **Parapet posts and tunnel lamps** (`StructureMeshes::instances`), `bridges` and `tunnels` info records are dropped by the structures layer (only the chunked meshes survive `build_structure_chunks`).
9. **No threading, no terrain-edit path.** A change of the natural heightfield needs `rebuild_all()`.
10. **Test cost:** the new file adds about 90 s to the suite.

## Pass 2 (tests written against those faults, and what they found)

- `no texel outside the dirty set changes` (7 edits on a sparse scene, plus the street grid): 0 texels outside the set in every case (the set is the old and new influence boxes of changed roads grown by the 26-texel halo + 1 texel). On the street grid the first version was correct but not tight (fault 1: every cluster road dirty).
- Fault 1 (grid): dirty region narrowed from every cluster road to "changed roads, plus the zone within a neighbour's reach of a changed footprint". Blocks graded for one moved node: 117 -> 76 (of about 144 in the 9 tiles). Still checked bit-exact against the rebuild and against the dirty bound on the same grid.
- Fuzz (5 seeds x 16 steps of draw / delete / move node / bridge-or-tunnel / undo / redo, 3 sparse seeds and 2 dense ones; largest cluster 6-7 roads): incremental equals rebuild after every step, both layers, every tile, bit for bit. No mismatch was found by the fuzz at any point, so it did not locate a bug; it is the guard for faults 2 and 3.
- Cut independence: blocks of 32, 64, 128 and 256 cells give bit-identical tiles for the same scene (so the result does not depend on how or in what order the world is cut). Seams: east and north neighbours share their edge row and column bit for bit.
- Also: 20 km from the origin (tile keys i > 100, j < -200); a dual carriageway pair with medians (`mL/mR` set on more than 20 stations, cluster of 2); a tunnel (bores on the ground tiles, lining on the structures layer, both gone when the span is cleared); another texel size (1 m) and tile size (200 m); a no-op edit changes no tile and no version; a held snapshot is not modified by later updates; `rebuild_all()` on an up-to-date cache reports no tile change.
- Found while writing these: only test mistakes (wrong expected road height, comparing iterators of two temporaries, a stray newline in a printf). No fault in the layer code was found by Pass 2.

## Pass 3 (compilers, budget, host)

- MSVC 19.51 and gcc 16, Release: both compile warning-free for the new files; the `static_assert` sizes hold on both. Suite counts are in STATUS.md.
- Budget (300 m road, quiet machine, both compilers): flat 50-75 ms per edit, hilly 245-305 ms; prepare is 1-5 ms of that, grading of the dirty blocks the rest (5-8 ms per 64 m block, 12 blocks flat, 36 hilly); deleting the only road < 1 ms. A street grid edit: 0.65-1.1 s. Numbers in `budget.txt`.
- Host contract written (`docs/unreal-architecture.md` section 8) from the Render and Sim sources actually in the tree (`CPGroundLayer.cpp`, `ICPRenderLayer.h`, `CPSimWorld.cpp`, the `Wrap_*.cpp` guard in `CityPainterSim.Build.cs`). UNVERIFIED in Unreal: nothing of it has been compiled or run there.

## Residual (things I cannot fix here, and why)

1. **Edit cost in a dense district** (one cluster = the district; 24 roads about 1 s). Needs a grading.h change (a prepare that takes the cached state of the neighbours); that file is being changed by earthworks round 9. Request in STATUS.md.
2. **Unreal side** (ground tiles from `GradedGround`, wall / bridge / tunnel meshes, bore table, rock material): the Unreal lane belongs to the milestone 2 run. Steps in section 8 of `docs/unreal-architecture.md`.
3. **Terrain edits** are not incremental (map editor "far later" per the owner).
4. **Walls per road vs per network** and the dropped instance lists (faults 7, 8): not compared against `export_graded` output; a follow-up for whoever ports the structure instancing.
5. **Round 9 merge:** the field comparer and the influence-box approximation (`seg_boxes` + both end boxes of `reach + end_ext`) must be re-checked when round 9 lands; the tests will fail loudly (static_assert, dirty-bound test, fuzz) if they are wrong.
