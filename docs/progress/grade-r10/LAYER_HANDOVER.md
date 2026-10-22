# Layer handover: what grade-r10 changes for the agent/gradelayer comparer

Branch agent/gradelayer is NOT merged and e88751d is not touched. `gradelayer_comparer.patch` (same folder) applies cleanly (`git apply --check`) on agent/gradelayer HEAD e5ec8d9 and changes only `grading_layer.h`, `grading_layer.cpp`, `tests/test_ground_layers.cpp`. It was not compiled against the layer branch (that branch has the old grading.h); it is written against the new grading.h in this worktree. The layer owner must build it after rebasing the layer on this round.

## Structs: removed, added, changed (sim_core/include/cp/grading.h)

| old (round 8) | new (round 10) | meaning |
|---|---|---|
| `WallPlan` (360 B) | removed | per-station wall decision, replaced by `SidePlan` |
| `TierSet` (80 B) | removed | tiers are gone (one wall per side) |
| `GradingSample` (800 B) | `RibbonStation` (840 B) | one station of the ribbon: x, y, zf, hw (half width), br/tu flags, ext (virtual run-out station), `side[2]` |
| (none) | `SidePlan` (400 B) | ONE section polyline per station per side: type, cut, h_raw, wall_h, wall_top, wall_foot, wall_nat, shared, daylight_e, e_end, height, n, e[40], z[40], seg[40] (segment class 0 ground, 1 wall, 2 rock, 3 median ramp, 4 retained bench) |
| `PortalPlane` (40 B) | unchanged (40 B) | tunnel portal plane |
| `SampledRoad` | + `ext_front`, `ext_back`, `refused` (160 B) | run-out lengths and refusal flag |
| `RoadSample` | + `ext`, `hw`, `pl[2]` (856 B) | per-sample plan values |
| `GradingRoad` | + `core` (Box2), `stations`, `reach` replaces halo-grown box (152 B) | `core` = real samples grown by half_width, kept so the layer's use of it stays valid |
| `GradeWorkspace` | different scratch arrays (fp_z, plat_z, cut_d, fill_d, cut_e, fill_e, rq_*, kind) | not compared |
| `GradingParams` (296 B) | 25 region keys; removed wall_slack, relax_*, tier keys; added wall_min_height, wall_end_rate, rock_max_ledges | see tunable count in STATUS.md |

`same_grading_road` must compare: half_width, reach, bbox, core, every station's x, y, zf, hw, br, tu, ext and both `SidePlan`s (all scalar fields plus the first `n` entries of e, z, seg), and every PortalPlane. The patch does exactly this (`same_side`, `same_box`). The `static_assert` is now `sizeof(SidePlan)==400 && sizeof(RibbonStation)==840 && sizeof(PortalPlane)==40 && sizeof(RoadSample)==856` (old: WallPlan 360, TierSet 80, GradingSample 800, PortalPlane 40).

## What the influence boxes and cluster rule depend on

- Influence box per road: every strip of two consecutive ribbon stations grown by `GradingRoad::reach` (the virtual run-out stations are part of the ribbon, so the free-end tongues are inside). No smoothing halo is added.
- Dependency box (`dependency_box`): `road_box(base) U road_box(final)`, where `road_box` is the road plus corridor_max (60 m) plus run-outs. A road's plan reads its own samples and the footprints of every road inside that box (contact, shared wall, median decisions); two roads can only interact when their boxes overlap, so overlapping boxes are a safe superset and the cluster rule can stay "boxes overlap => same cluster".
- The old per-texel dependency on all nine weights of neighbouring roads is gone: the raster combines roads by plain max of displacement, texel by texel.

## `grading_halo_m` shrinks: verified in numbers

Old: `(relax_iters + ceil(relax_margin / res) + 2) * res` = 13 m at res 0.5 (the test in test_ground_layers.cpp checks this formula). New: 0 m, because there is no relaxation pass and `grade_tile_into` is a pure function of (texel position, natural height at that texel, prepared roads). Evidence: the tile-size gate in tests/test_grading.cpp ("grading gate: the ground is identical for any tile or block size ...") shows 0 differing texels and max difference 0.000 m for blocks of 32/64/128/256 m against the one-call build on interchange and watton_thetford_road_roundabout; the unit tests for free-end fixtures and the dual end do the same.

Caveat for the layer owner: the audit item "tile-size dependence of the end run-out" on the layer branch came from the old halo/cull code; the pure raster removes the cause, but the layer's own block/halo logic must be re-run once rebuilt on this round (not done here).

## Test change in the patch
`tests/test_ground_layers.cpp`: the halo expectation becomes `CHECK(gs->halo_m == 0.0)`.
