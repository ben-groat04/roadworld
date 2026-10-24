# HANDOFF: phase 2 of m6lights1 (Unreal instance layer and renders), from phase 1

Phase 1 (this folder, branch `agent/m6lights1`) changed only sim_core, region data, tests, a plotting tool and docs. Nothing in Unreal changed. Phase 2 starts from this branch tip.

## What phase 1 gives phase 2

Region data (`data/regions/uk/`):
- `region.json` new block `street_lights`: `lit_max_speed` (30 mph), `column_half_base_m` (0.075), `setback_by_speed` (0.8 / 1.0 / 1.5 m face clearance, BS 5489-1 6.1.3 Table 1), `outreach_cap_by_height` (Bracknell Forest 4.9). Every value has its source in the block's `_comment`.
- `road_types.json`: each `street_lights` object has a `source` key naming its evidence; `lit` and `setback_m` are omitted where they follow the tables. Case 1 values: residential 6 m column, outreach 0.6 m, spacing 22 m (photo 103), `staggered_min_width_m` 8 (single row on the one-way variant at 7.25 m, staggered on the two-way type at 10 m), back of footway (`footway_inset_m` 0.3), style `residential_column_6m`. `main_street` outreach 1.0 m, `a_road_dual` and motorway outreach 1.5 m (caps).

sim_core:
- `sim_core/include/cp/region_pack.h`: `StreetLightRules` (new `staggered_min_width`, `lit_explicit`, `setback_explicit`), new `SetbackBand`, `OutreachCap`, `StreetLightRegionRules` (`setback_for`, `outreach_cap_for`), `RegionPack::street_lights`.
- `sim_core/src/region_pack.cpp`: `parse_street_lights` (new keys), `parse_street_light_region`, end of `do_parse_region` resolves setback and lit from the speed limit and REFUSES a lit type whose outreach is over its cap; `StreetLightRegionRules::setback_for`, `outreach_cap_for`.
- `sim_core/src/street_lights.cpp`: `emit_pattern_column` (single_side becomes staggered when the carriageway is at least `staggered_min_width` wide), `compute_run` (drops a pattern column closer than `StreetLightParams::corner_pattern_gap` x spacing to a corner column of the same edge and side). `street_lights.h` param `corner_pattern_gap` (0.5).
- `sim_core/tools/dump_lights.cpp` (CMake target `dump_lights`): `dump_lights narrow|wide|tee` writes the generated columns as JSON; the plot script that made `columns_topdown.png` was a scratch script (PIL; any plotter will do).

Tests (`tests/test_street_lights.cpp`, last five cases, "street lights case 1: ..."): region tables, lit by speed, verge set-back by speed, golden per-tile counts, T junction plus mirror.

## How phase 2 drives case 1 in Unreal

1. Data path for the instance layer: `cp::WorldCache::street_lights(TileKey)` returns `StreetLightGroup { tile, origin, lights }` (`sim_core/include/cp/world_cache.h`, layer name `kLayerStreetLights`). Each `StreetLight` has `position` (world doubles, column base on the surface), `heading` (rad CCW from +x, the bracket direction toward the carriageway), `mounting_height`, `outreach`, `style` (the module id: `residential_column_6m`, `column_8m`, `column_10m`, `column_12m_twin`), `twin_arm`, `on_structure`. A mesh scale is NOT in the data: the mesh table in Render maps `style` to a static mesh and the pole height scales with `mounting_height` (a 6 m kit mesh scaled in Z only would stretch the lantern; build one mesh per style or put the lantern on a socket).
2. Where it plugs in: `unreal/CityPainter/Plugins/CityPainterCore/Source/CityPainterSim/Private/CPTileConvert.cpp` has the per-layer converters (`ConvertMarkings` and the table at line ~146 `{cp::kLayerMarkings, &ConvertMarkings}`): add `ConvertStreetLights` there producing an instance list in sim metres. The new `FCPInstanceLayer : ICPRenderLayer` goes in `CityPainterRender` next to `CPMarkingsLayer`/`CPTileSectionLayer` (see `ICPRenderLayer.h`, `CPRenderSubsystem.cpp`) with an ISM pool keyed by (tile, module id), `docs/unreal-architecture.md` section 2 last paragraph. The module id to mesh table is content in Render, not in sim.
3. Spike first (task file): add and remove 50k instances per tile swap, timed.
4. Meshes: free or scripted only (`tools/blender_kit/`). Needed for case 1: a 6 m tapered steel column with a short curved arm (photos 102, 103) and, as the next style, a post top. Photos 101 and 104 show an 8 m raked-bracket column on older streets (FAULTS item 3): not in the data yet; do not paint it onto the 6 m style.
5. Case 1 renders, same framing as the photos (open the files again; MEASURE.md has the numbers to compare item by item):
   - 103 framing: the one-way residential type, a straight 330 m road, camera at the near end at the footway back height 1.6 m looking along the road; count columns per span and compare 22 m / 3.8 H.
   - 101 framing: the two-way residential type, 10 m wide, staggered; compare left-then-right alternation, column against eaves (8.3 m in the photo against 6 m here: the heights will differ, say so, and note it is the older bracket class).
   - 102 and 113 framing: the T junction (`dump_lights tee`, plot `columns_topdown.png`): corner column just past the kerb radius on the arm.
   - Place the road in the open world through the player tool path (no hand-dressed level); the starting world holds nothing man-made.
6. Build commands: `cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/mingw64/bin/g++.exe -DCMAKE_BUILD_TYPE=Release` and `cmake --build build`; tests `build\tests\sim_core_tests.exe -tc="street lights*"` (about 3 s). The full suite takes about 9 minutes on gcc (the vegetation incremental test is the long one): run with `timeout 900`.

## Open for phase 2 or a later round (see FAULTS.md)
- Column opposite the T mouth (BS 5489-1 7.2): not implemented; photos 102/113 do not show it; the south side of the wide tee has a 75 m gap across the mouth.
- Per-road `lit` toggle (decision 8): the per-type override exists; a per-edge field does not (it would touch the save format); phase 2 or a later round decides where it lives.
- Street trees clear lights by 3 m (`vegetation.h` `light_clearance`, MK L2 min 2 m / L1 3 m): no change needed, the vegetation test is unchanged and passes.
