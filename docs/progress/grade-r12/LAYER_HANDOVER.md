# Layer handover: what grade-r12 changes for the agent/gradelayer comparer (supersedes grade-r11/LAYER_HANDOVER.md where they differ; everything else in the r11 file stands)

Branch agent/gradelayer is NOT merged and was not touched. `gradelayer_comparer.patch` in this folder is the r11 patch with one number updated (`sizeof(RibbonStation) == 856`); it was not compiled against the layer branch (that branch holds the round 8 grading.h).

## Struct changes since round 11 (sim_core/include/cp/grading.h); sizeof from a gcc 16 x64 build of this tree

| struct | r11 | r12 | what changed |
|---|---|---|---|
| `SidePlan` | 400 | 400 | unchanged |
| `RoadSample` | 848 | 848 | unchanged |
| `SampledRoad` | 128 | 128 | unchanged |
| `RibbonStation` | 840 | 856 | ADDED `double ngx, ngy` (natural ground gradient at the centreline; sizes the free-end roll-over). They are a function of the ground, derived inside prepare_grading_roads |
| `PortalPlane` | 40 | 40 | unchanged |
| `GradingRoad` | 168 | 168 | unchanged (`end_len[2]` stays) |
| `GradeWorkspace` | 216 | 216 | unchanged |
| `WallRun` | 56 | 56 | unchanged |
| `StructureWallRun` (structure_mesh.h) | | 48 | ADDED `bool shared` (a wall shared by two roads: gets a rail and a foot channel) |
| `GradingParams` | 304 | 264 | removed rock_catch_ratio, rock_catch_max, end_taper_batter, end_len_max, viaduct_end_land, viaduct_min_len; added wall_batter (1.75, code default, also read from the pack) |

Pack keys: 22 in r11, 19 now (see STATUS tunables recount). Removed pack keys include slope_run_slack, wall_vis_min, reach_fade and the relax_* family (already gone in r11 code) and rock_catch_*; added wall_min_height, rock_face_max_m stays.

## What the comparer must do
- `static_assert`: RibbonStation 856 (the patch has it). The other four asserted sizes are unchanged.
- `same_grading_road` compares the same fields as in r11. It does NOT need to compare `ngx`/`ngy` (derived from the ground, which the layer compares through the ground height itself), nor `StructureWallRun::shared` (a mesh property, covered by the structure layer's mesh comparison: `same_content(MeshChunk)` sees the new rail and channel surfaces `wall_rail`, `wall_channel`, which are new surface names in structure_surface).
- Free ends: windows still come from `end_len`; the per-end box is `reach + end_len`. In r12 the window is short (0.5 of the formation half width scale, see the sheet labels "window 0.50"), so the r11 box is a safe superset.
- `grading_halo_m` stays 0: the raster is still a pure function of position (tests "ground is identical for any tile or block size" and the independent-plan gate pass on gcc and MSVC).

## Not done
The layer branch was not built against this tree. Gradelayer round 2 must rebase, apply the patch and run its dirty-path tests.
