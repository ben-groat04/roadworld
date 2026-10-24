# STATUS: m6lights1 phase 1 (road lighting columns, case 1 residential street)

## Skipped, refused or failed

References opened: 14 of 14 listed

- Phase 1 scope: no Unreal run and no lane lock, as the brief orders (phase 2 does the renders).
- BLOCKED: column opposite the T mouth (BS 5489-1 7.2, FAULTS item 4) | tried: `docs/tasks/m6lights.md` decision 6 and photos 102 and 113 | blocked by: decision 6 text "T-junction opposite-mouth rule deferred" in `docs/tasks/m6lights.md` and no T mouth photo showing the opposite column | see: docs/tasks/m6lights.md | needs: main session lifts decision 6 or supplies a photo
- Unverified: spacing 22 m rests on an assumed 65 degree field of view (uncalibrated Commons downsizes; range 19-26 m). Height 6 m in photo 103 is assumed (carriageway then 6.7 m, a consistency check, not a measurement).
- BLOCKED: 8 m raked-bracket style and narrow two-way residential road type (FAULTS items 5, 6) | tried: `docs/progress/m6lights1/MEASURE.md` fits on photos 101, 103, 104 | blocked by: no `data/regions/uk/road_types.json` entry for a 6.7 m two-way residential road and no 8 m kit style in `tools/blender_kit`, both product choices (task file decision list has neither) | see: docs/progress/m6lights1/MEASURE.md | needs: main session chooses the type and style
- BLOCKED: per-edge lit toggle (decision 8) | tried: `sim_core/src/region_pack.cpp` resolve loop (per road type `lit` works, tested in "street lights case 1: lit follows the speed limit") | blocked by: `sim_core/include/cp/road_graph.h` Edge has no lit field and adding one changes the save format | see: docs/progress/m6lights1/HANDOFF.md | needs: main session decides where the toggle lives
- Suite results: see "Suite and checks" below.

## Items

| Item | State |
|---|---|
| MEASURE.md, five photos, lane widths and metres | done |
| road_types.json / region.json street-light values with sources, "recalled"/"estimate" removed | done |
| set-back by speed, lit by speed, outreach caps (loader refuses lit type over cap) | done |
| single row / staggered by carriageway width | done |
| corner column versus pattern column gap | done |
| golden per-tile count test and driving-side mirror test | done, pass |
| HANDOFF.md for phase 2 | done |
| Unreal instance layer and renders | phase 2 |

## Prior audit items

No prior audit.

## Reference files opened (14)

Case: residential street lighting columns, case 1 photos | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/101_lights-residential-kingston-road-oxford-1760579.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/102_lights-residential-overton-avenue-4478491.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/103_lights-residential-northfield-road-quarrington-row.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/104_lights-residential-stray-park-road-camborne-4792200.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/113_lights-junction-knowsley-tarbock-island-1.jpg
Case: residential street lighting columns, case 1 specs and code | Opened: docs/research/m6.research.md, sim_core/include/cp/street_lights.h, sim_core/include/cp/region_pack.h, data/regions/uk/road_types.json, sim_core/include/cp/vegetation.h, docs/unreal-architecture.md, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/INDEX.md, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/INDEX.md

## Own fault list and residual

FAULTS.md, three passes. Residual only unfixable: 4, 5, 6.

## Changes (file:function)

- `sim_core/include/cp/region_pack.h`: StreetLightRules (staggered_min_width, lit_explicit, setback_explicit), SetbackBand, OutreachCap, StreetLightRegionRules, RegionPack::street_lights.
- `sim_core/src/region_pack.cpp`: parse_street_lights, parse_street_light_region, do_parse_region resolve loop, setback_for, outreach_cap_for.
- `sim_core/src/street_lights.cpp`: emit_pattern_column, compute_run (corner gap), run_s_of.
- `sim_core/include/cp/street_lights.h`: corner_pattern_gap.
- `data/regions/uk/region.json`, `data/regions/uk/road_types.json`: values with sources.
- `tests/test_street_lights.cpp`: existing cases updated, five new "street lights case 1" cases.
- `sim_core/tools/dump_lights.cpp`, `sim_core/tools/CMakeLists.txt`: scene dump tool.
- Private (not committed): `docs/reference/street/INDEX.md` street/31 caption corrected (lamp columns in the outer verges, none in the median).

## Images that carry each claim

- `docs/progress/m6lights1/columns_topdown.png`: single row on the narrow street, alternation on the wide street, one corner column per junction side with no pattern column beside it, 75 m gap across the tee mouth (open item 4).

## Suite and checks

See CHECKPOINT.md and the final report for the gcc full-suite counts, scene check and the single MSVC run.

## Next step

Phase 2: Unreal instance layer and renders per HANDOFF.md. Main session decisions needed on items 4, 5, 6.
