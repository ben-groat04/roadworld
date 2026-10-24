# STATUS: m6lights1 phase 2 (street lights in Unreal, case 1 residential street)

## Skipped, refused or failed

References opened: 13 of 13 listed

- Known fault: the arm in the renders is the kit's straight bar with an 8 degree rise (tools/blender_kit/lights.py); photos 102 and 103 show a hooked arm, 104 and 113 a straight one (FAULTS item 12).
- BLOCKED: per-road lit toggle (decision 8) | tried: `grep -n "lit" sim_core/include/cp/road_graph.h` | blocked by: grep exit 1, no lit field exists in `struct Edge` of `sim_core/include/cp/road_graph.h`, adding one changes the save format | see: C:/Users/bgbg0/Documents/Programming/roadworld-wt/m6lights1/build-msvc/blocked_lit.log | needs: the main session decides whether the lit flag lives on `Edge` (save format change) or on the road type in `data/regions/uk/road_types.json`
- BLOCKED: column materials | tried: kit import with `Run-EditorPython.ps1` (log copy of import.log) | blocked by: log line "LogPython: CP: no /Game/Materials/Surfaces/galvanised_steel/MI_galvanised_steel yet: slot 'galvanised_steel' left unassigned" | see: C:/Users/bgbg0/Documents/Programming/roadworld-wt/m6lights1/build-msvc/blocked_materials_import.log | needs: the file `/Game/Materials/Surfaces/galvanised_steel/MI_galvanised_steel` (and painted_steel, lantern_glass) created by a surface material library round
- BLOCKED: road look in the renders (carriageway mostly hidden, no houses or planting) | tried: playtest `-CPPlaytestLights` at five photo framings, flattest site chosen from the CPGRID lines | blocked by: terrain bumps of 0.3 m bury the road; the log lists only "LogCPRender: Layer 'road_mesh': tiles +1 ~0 -0 (3 sections)" and "Layer 'markings'" and street_lights, no earthworks or world_cover layer | see: C:/Users/bgbg0/Documents/Programming/roadworld-wt/m6lights1/build-msvc/blocked_road_look.log | needs: the grading wiring of `docs/tasks/grade-r10.md` and the vegetation round `docs/tasks/pvetrees.md` merged into the Unreal game
- Unverified: the 50k instance spike ran with -nullrhi, so GPU upload and render proxy costs are not in the numbers. The skinned pool is only created empty in an automation test (stub), no PVE mesh was drawn.
- Unverified: spacing 22 m rests on an assumed 65 degree field of view (range 19-26 m); 6 m height in photo 103 is assumed.
- Open decisions from phase 1: an 8 m raked-bracket style and a narrow two-way residential road type (FAULTS items 5, 6).
- No Unreal-side test compares the instance count per tile with the sim's street_lights(tile); only the log line and the renders.

Frames (playtest run -CPPlaytestLights, log C:/Users/bgbg0/Documents/Programming/roadworld-wt/m6lights1/docs/progress/m6lights1/playtest_frames.log, extracted from the run's game.log C:/Users/bgbg0/Documents/Programming/roadworld-wt/roadworld-scratch/m6lights1/pt8/game.log): render_32_lt_A_photo103.png, render_32_lt_B_photo101.png, render_32_lt_C_photo102_side.png, render_32_lt_C_photo113_through.png, render_32_lt_A_closeup.png, render_30_lt_00_empty.png, all in C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/_compare/m6lights1/.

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
