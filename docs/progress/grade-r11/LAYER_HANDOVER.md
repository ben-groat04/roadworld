# Layer handover: what grade-r11 changes for the agent/gradelayer comparer (supersedes grade-r10/LAYER_HANDOVER.md where they differ)

Branch agent/gradelayer is NOT merged, e88751d is not touched, the branch was not added as a remote. `gradelayer_comparer.patch` (this folder) is made against a scratch repo holding only `grading_layer.h`, `grading_layer.cpp` and `tests/test_ground_layers.cpp` as they are on agent/gradelayer (blobs read with `git show`); `git apply --check` on those three blobs passes. It was NOT compiled against the layer branch (that branch has the round 8 grading.h). Gradelayer round 2 must build it after rebasing the layer on this round.

## Struct changes since round 10 (sim_core/include/cp/grading.h); sizeof from a gcc 16 x64 build

| struct | r10 | r11 | what changed |
|---|---|---|---|
| `SidePlan` | 400 | 400 | unchanged fields |
| `RoadSample` | 856 | 848 | removed `ext` and `hw` (no run-out stations any more); `pl[2]` stays |
| `SampledRoad` | 160 | 128 | removed `ext_front`, `ext_back`; added `double end_len[2]` (filled by prepare_grading_roads) |
| `RibbonStation` | 840 | 840 | removed `ext` (padding keeps the size) |
| `GradingRoad` | 152 | 168 | added `double end_len[2]`: the decay window of a free end (0: no free end) |
| `GradeWorkspace` | | 216 | removed `plat_z` (not compared) |
| `WallRun` | | 56 | removed `tier` |
| `GradingParams` | 296 | 304 | removed wing_max, wing_ratio, wing_min_h, rock_berm_width, rock_bench_height, rock_max_ledges, wall_min_length; added rock_face_max, rock_catch_ratio, rock_catch_max, wall_parapet, drop_barrier_h, viaduct_end_land, viaduct_min_len, end_len_max (the last three are code constants, not pack keys); round_hinge and slope_run_slack are now defaults in code, not pack keys |

The new `static_assert` in the patch: `sizeof(SidePlan)==400 && sizeof(RibbonStation)==840 && sizeof(PortalPlane)==40 && sizeof(RoadSample)==848 && sizeof(GradingRoad)==168`.

`same_grading_road` must compare (the patch does): half_width, reach, **end_len[0], end_len[1]**, bbox, core, every station's x, y, zf, hw, br, tu and both `SidePlan`s (scalars and the first `n` entries of e, z, seg), every PortalPlane. `x.ext` is gone.

## What the layer's influence boxes and cluster rule depend on (changed)

- Free ends: there are no virtual run-out stations. The end station's section carries on past the end plane under a smoothstep window of length `end_len` (at most `end_len_max` 36 m, at least hw * end_taper_batter, long enough for the tallest wall of the end to die at wall_end_rate). The patch adds, per free end, a box of `reach + end_len` around the end station to `influence_boxes`.
- Two roads that share a wall / flat ground at their ends take the LONGER of the two windows (prepare_grading_roads), so the window of a road depends on its partner road: both must be in the same cluster (they are: their boxes overlap).
- `dependency_box` is unchanged in form (road_box = samples grown by corridor_max + hw); road_box no longer needs the run-out term but keeping it is a safe superset.
- The plan stage is per road cluster and does not depend on any road outside the cluster's boxes: the new test "grading gate: a plan made only from the roads near a block gives the same ground and the same wall geometry as the plan of the whole world" prepares each 64 m block from the roads within 60 m of it only (interchange and the Watton roundabout) and finds 0 differing texels and 0 differing wall points against the one-call plan.

## `grading_halo_m`: 0, verified in numbers
The raster has no smoothing pass; each texel is a pure function of its position, its natural height and the prepared roads. Evidence: tests "grading: the ground is identical for any tile or block size" and "grading gate: ..." (blocks of 32/64/128/256 m, 0 differing texels incl. free ends, bit identical) pass on gcc and MSVC. The layer's own block logic was not run (not on main).
