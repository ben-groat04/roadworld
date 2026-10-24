# STATUS: m6lights1 phase 2 (street lights in Unreal, case 1 residential street)

## Skipped, refused or failed

References opened: 13 of 13 listed

- Not done: curved or hooked arm mesh (photos 102 and 103); the existing kit arm (straight, 8 degree rise) is used. FAULTS item 12.
- Not done: the per-road lit toggle (decision 8); Edge has no lit field and adding one changes the save format. Later item, FAULTS.md.
- Not done: column material (no MI_galvanised_steel / painted_steel / lantern_glass instances exist yet), columns render default grey. FAULTS item 11.
- Unverified: the 50k instance spike ran with -nullrhi, so GPU upload and render proxy costs are not in the numbers. The skinned pool is only created empty in a compile and automation test (stub), no PVE mesh drawn.
- Unverified: spacing 22 m rests on an assumed 65 degree field of view (range 19-26 m); 6 m height in photo 103 is assumed.
- Failed to match: carriageway partly buried by ground in the renders (no earthworks in the game yet), no houses or planting (no world_cover or vegetation yet); only the column rows compare to the photos (COMPARE.md).
- Open decisions from phase 1: 8 m raked-bracket style and a narrow two-way residential road type (FAULTS items 5, 6).
- No Unreal-side test compares the instance count per tile with the sim's street_lights(tile); only the log line and the renders.

## Items

| Item | State |
|---|---|
| Fix A: T through street keeps its pattern across the mouth, column opposite the mouth, test | done, pass (74d4d07) |
| Spike 50k instances per tile swap | done: add 30.7 / 4.5 / 5.0 ms (first, second, third run), swap 30.7 / 5.1 / 5.1 ms, remove all 0.3 ms (nullrhi) |
| FCPInstanceLayer + ConvertStreetLights, module table with component kind as property, skinned stub | done, built |
| Mesh: kit column, no Z stretch | done with existing kit mesh, arm straight (fault 12) |
| Unreal renders at photo framings via player tool path | done, five composites |
| Per-road lit toggle | later item |

## Prior audit items

No prior audit.

## Reference files opened (13)

Case: residential street lighting columns | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/101_lights-residential-kingston-road-oxford-1760579.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/102_lights-residential-overton-avenue-4478491.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/103_lights-residential-northfield-road-quarrington-row.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/104_lights-residential-stray-park-road-camborne-4792200.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/113_lights-junction-knowsley-tarbock-island-1.jpg
Case: specs and code | Opened: docs/research/m6.research.md, sim_core/include/cp/street_lights.h, sim_core/include/cp/region_pack.h, data/regions/uk/road_types.json, sim_core/include/cp/vegetation.h, docs/unreal-architecture.md, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/INDEX.md, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/INDEX.md

## Own fault list and residual

FAULTS.md, phase 1 three passes and phase 2 three passes. Residual only unfixable now: 5, 6, 9, 10, 11, 12.

## Changes (file:function)

- `sim_core/src/street_lights.cpp`, `sim_core/include/cp/street_lights.h`: LightOrigin::JunctionOpposite, pattern anchored on junction columns, through side across a T not split.
- `tests/test_street_lights.cpp`: T test; `sim_core/tools/dump_lights.cpp`: scene tee_south.
- `unreal/CityPainter/Plugins/.../Sim`: CPTileData.h (CPLayer::StreetLights, FCPInstance), CPTileConvert.cpp:ConvertStreetLights.
- `.../Render`: ICPInstancePool.h, CPInstanceModules.h/.cpp, CPInstanceLayer.h/.cpp, CPInstancePool.cpp (only file with instanced component headers), CityPainterRender.cpp (registers layer), Tests/CPInstancePoolAutomationTest.cpp.
- Game module: CPCameraPawn.h/.cpp:SetFreePose/ClearFreePose; Playtest/CPPlaytestLights.cpp, CPPlaytestRoads.h, CPPlaytestScript.cpp (-CPPlaytestLights).
- Content: four kit light meshes in Content/Meshes/Kit/Lighting (other imported kit assets left untracked).

## Images that carry each claim

- Composites in docs/reference/_compare/m6lights1/ (private); columns_topdown.png in this folder.

## Suite and checks

- gcc full suite: 439 test cases, 439 passed, 0 failed, 1 skipped.
- MSVC Release, one run: 439 test cases, 439 passed, 0 failed, 1 skipped (assertions 3491945 of 3491947; 2 assertion failures inside cases that pass, log msvc_test.log).
- scene_check: 20/21 (equals baseline 20/21).
- Unreal editor build clean (Build-Editor.ps1, engine C:/UE_5.8); playtest -CPPlaytestLights run, game.log in scratch.
