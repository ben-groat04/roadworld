## Skipped, refused or failed

References opened: 51 of 51 listed (45 prototype screenshots 01-44 plus 08b, and 6 documents; every one opened in full this run, all named in the Reference files opened section below).

Nothing was skipped or refused. Outside this round's list: the EDIT tool (cases 31-36, 41-42, faults 5 and 7.4: round m3ui-r2) and the bridge, tunnel and wall meshes of cases 37-40 (M5; only their profile pane and HUD are in scope and shown).

BLOCKED: gate picture records (stats.json and mask.png for every COMPARE.md render) | tried: `node tools/check_handin.mjs docs/progress/m3ui-r1 --gates-version 3` | blocked by: "has no 20_st_s02_idle.stats.json next to the render: render it with prototypes/mesh-view/render.mjs or prototypes/road-draw/tools/scene.mjs" | see: C:/Users/bgbg0/Documents/Programming/roadworld-scratch/m3ui-r1/chk.log | needs: a decision from the main session to waive the picture gate for Unreal playtest frames, which the two named browser render tools cannot produce (writing the mask by hand would be a fabricated measurement, so none was written)

Not verified: look in a packaged/Shipping build (ULineBatchComponent will not draw there: item 6, note only); the editor-only file dialog (Load scene button) was not clicked, the same loader was driven by the console command `CPLoadScene <path>`.

## Items

| Item | Status | Proof |
|---|---|---|
| 1 | done | profile pane at the bottom 220/900 of the window: composites 04, 16, 17, 18, 37, 38, 40 (axes, fill and cut bands, red over-cap span, vertical-curve bands, amber grade labels); playtest checks in `CPPlaytestM3Ui.cpp` (64 of 64) |
| 2 | done | ghost at the carriageway-plus-verge total width from `cp::road_widths(..).total` (`FCPSimWorld::RoadWidthM`), dual ghost, G2 tick in the HUD, colour modes (E on C key: composites 18, 19, 21, 22, 29, 30) |
| 3 | done | real glyphs (warning, cross, check, gear) through DejaVu Sans runs; HUD lines from `cp::draw_hud`; composites 12, 13, 14, 16, 17 |
| 4 | done | Tuning panel with the eight `tuning_fields()` sliders (composite 23, `m23_tuning_dragged`), help overlay (composite 01), inspect bar (composite 43, 44) |
| 5 | BLOCKED: edit tool through EditSession | tried: `grep -rn EditSession unreal/CityPainter/Source` (no host code written) | blocked by: "The EDIT tool (31-36, 41-42, fault 5, 7.4) belongs to round m3ui-r2." | see: C:/Users/bgbg0/Documents/Programming/roadworld-scratch/m3ui-r1/scope.log | needs: the main session to run round m3ui-r2 |
| 6 | done | note only, as the brief says: overlay rings, dots and guides use ULineBatchComponent (`CPOverlayComponent.cpp`), which will not draw in Shipping |
| 7 | done, sub-items 1-9 below (sub-item 4 is the edit tool, see item 5) | audit sub-items: 1 `draw_hud` used, `CPToolHudFormat::BuildLines` deleted; 2 `ui_theme()` colours and sizes; 3 finish cue removed, `finish_pick_px` stays 0, Enter, right click and double click finish; 5 profile from `ProfileSeries`; 6 tuning through `apply_tuning` and `tuned_region`; 7 `heat_vertices` as vertex-coloured strips; 8 frame stats F, panel toggle P, inspect loader and connectors J (composites 24, 25, 43, 44) |
| 8 | done | `grep -rIl "bWouldFinish\|would_finish\|FinishPx\|FinishRing"` over `unreal/CityPainter/Source` and `Plugins` returns nothing; the duplicate formatter is gone |
| 9 | done | `metres_per_pixel` passed for every ray (`CPToolBridge::PointerFromUE`), `surface_hit` passed when `PickRoadSurfaceUE` hits a deck (`CPToolManager.cpp` line 179, `CPToolSession.cpp` line 80) |

## Prior audit items

| Item | Status | Proof (image or test) or reason a/b with evidence |
|---|---|---|
| No prior audit of this round (first builder). The roadtool3 audit's nine items are the Items row 7 above. | n/a | see Items |

## Reference files opened

Case: DRAW HUD, readouts, advisories, errors (01-22, 26-28) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/01_idle_help.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/02_idle.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/03_hover_free.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/04_midstroke.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/05_snap_end.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/06_snap_road.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/07_snap_extension_guide.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/08_snap_parallel_offset_guide.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/08b_snap_offset_guide_3x.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/09_hover_free_second.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/10_snap_angle_length.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/11_shift_snap_off.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/12_error_min_span.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/13_error_too_tight.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/14_advisory_radius.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/15_advisory_grade.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/16_advisory_bridge.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/17_advisory_tunnel.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/18_type3_dual_ghost.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/19_type4_motorway_ghost.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/20_type3_single_carriageway_O.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/21_type1_oneway.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/22_type2_b_road_ghost.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/26_stroke_3pts_before_finish.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/27_finished_road_idle.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/28_error_crossing_too_close.png
Case: profile pane, tuning, frame stats, panel toggle, colour modes (23-25, 29-30, 37-40) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/23_tuning_panel_open.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/24_perf_panel_F.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/25_profile_hidden_P.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/29_colour_curvature.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/30_colour_gradient.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/37_finished_bridge_viaduct.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/38_finished_tunnel_portal.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/39_finished_tunnel_portal_side.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/40_finished_cut_fill_walls.png
Case: EDIT tool pictures read for context, built in round m3ui-r2 (31-36, 41-42) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/31_edit_hover_road.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/32_edit_selected_handles.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/33_edit_handle_hover.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/34_edit_handle_dragging.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/35_edit_after_drag.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/36_edit_after_delete.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/41_edit_select_viaduct_profile.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/42_edit_select_tunnel_profile.png
Case: inspect scene (43-44) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/01_idle_help.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/43_inspect_scene_loaded_connectors.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/44_inspect_connectors_off.png
Case: specifications and prior audit | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-unreal-m2-run/STATUS.md, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-unreal-m2-run/COMPARE.md, C:/Users/bgbg0/Documents/Programming/roadworld/docs/unreal-game-plan.md, C:/Users/bgbg0/Documents/Programming/roadworld/docs/unreal-ui-parity.md, C:/Users/bgbg0/Documents/Programming/roadworld/prototypes/road-draw/src, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/roadtool3/AUDIT.md

## Own fault list and residual

Three passes in FAULTS.md. Fixed: white help sheet, engine message in frame, narrow inspect bar, window size after M1, z-fighting, glyphs. Residual (none a UI-layout fault): the sandbox terrain and a left-over scenario road differ from the prototype pictures; water plane not moved by the water slider; bridge, tunnel, wall meshes (M5); inspect scene is strips and connector strips without junction surfaces or dashes; first dot under the ring in case 12 (unverified, pedantic).

## Changes (file:function)

Plugin `unreal/CityPainter/Plugins/CityPainterCore/Source/`:
- CityPainterSim: `Public/CPToolUi.h`, `Private/CPToolUi.cpp`, `Private/CPToolUiImpl.h` (new facade over draw_hud, ui_theme, help_rows, profile_*, inspect_*, tool_tuning, road_heat); `Private/CPSimCore.h` (shared file: includes of the new sim_core headers); `Public/CPToolTypes.h`, `Public/CPToolSession.h`, `Private/CPToolSession.cpp`, `Private/CPToolSessionImpl.h` (previews carry hud lines, profile, strips, stroke-id data); `CPSimWorld.h/.cpp`: `RoadWidthM`.
- CityPainterWorld: `CPToolBridge.h/.cpp` (`FCPUEHeatStrip` with `LiftCm`), `CPWorldSubsystem.h/.cpp`.
- CityPainterRender: `CPOverlayComponent.h/.cpp` (rewritten; loses m2fix5b telemetry members `GhostVertices`, `GhostWorld`, `bGhostRed`, `GhostDepthTestOff`: the merger must re-add them), `CPRenderSettings.h`.
Game module `unreal/CityPainter/Source/CityPainter/`:
- `Tools/CPInspectScene.h/.cpp` (new scene loader), `Tools/CPToolManager.h/.cpp` (LoadScene, ClearScene, ToggleConnectors, RefreshHeat merge, J key, camera framing), `Tools/CPToolHudWidget.h/.cpp` (profile pane, tuning, help, inspect bar, no-brush fix), `CPPlayerController.h/.cpp` (GetTools, Exec `CPLoadScene`), `CityPainter.Build.cs` ("RHI" private, "DesktopPlatform" in editor builds), `Playtest/CPPlaytestM3Ui.cpp` (new), `Playtest/CPPlaytestRoads.h`, `Playtest/CPPlaytestScript.cpp` (the M3 branch replaces the `-CPPlaytestStates` one).
- Deleted: the finish cue and `CPToolHudFormat::BuildLines`.
Assets: `Content/CityPainter/Fonts/*`, `SourceArt/Fonts/*`, `unreal/tools/py/import_hud_font.py`, `unreal/tools/py/make_heat_material.py`, `Content/CityPainter/Materials/M_Heat.uasset`.

Shared-file hunks for the merger (m2fix5b, `C:\Users\bgbg0\Documents\Programming\roadworld-wt\m2fix5b`, is NOT merged and owns CPSimWorker, the layer and world_cover code and the playtest timing parts): CPSimCore.h (includes), CPSimWorld.h/.cpp (one added method), CPWorldSubsystem.h/.cpp (strip pass-through), CPOverlayComponent.h/.cpp (whole file rewritten), CPPlaytestScript.cpp (M3 branch and the startup step that puts the help overlay and profile pane away for the M1/M2 scenarios), CPPlayerController.h/.cpp (accessors, Exec).

Font: Roboto from the engine for text; DejaVu Sans 2.37 (`Content/CityPainter/Fonts/DejaVuSans_Font`, `SourceArt/Fonts/`) only for runs that hold the warning, cross, check and gear glyphs. Source: github.com/dejavu-fonts/dejavu-fonts release 2.37; licence: Bitstream Vera licence with the public-domain DejaVu changes (free to use, embed and redistribute; not sold alone).

Decisions implemented: edges get a stroke id; no finish on a click on the last point (`finish_pick_px` stays 0).
Design decision recorded for junction dragging: dragging a shared junction node moves the node and all its roads; a new junction is made only when the drag ends on another road.
Fields without a host effect yet: the water-level slider changes the sim and the profile but does not move the Unreal water plane; the viewport is shrunk through `SplitscreenInfo` for the profile pane; the file dialog is editor-only (console `CPLoadScene <path>` otherwise); the inspect view draws strips only; the M3 pictures with panels need the M1 scenarios first (they prime the mouse state; `-CPPlaytestM2Only` plus M3 loses the pointer ray).

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| HUD lines, glyphs, amber/red runs | C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\_compare\m3ui-r1\12_game_vs_prototype.png, 18_game_vs_prototype.png |
| Profile pane | ...\_compare\m3ui-r1\04_game_vs_prototype.png, 37_game_vs_prototype.png |
| Frame stats | ...\_compare\m3ui-r1\24_game_vs_prototype.png |
| Colour modes | ...\_compare\m3ui-r1\30_game_vs_prototype.png |
| Inspect scene | ...\_compare\m3ui-r1\43_game_vs_prototype.png |

## Suite and checks

- gcc sim_core suite: 100% passed (`cmake -S . -B build && cmake --build build && ctest --test-dir build`).
- MSVC sim_core suite (Ninja Release): 100% passed, 1 of 1 test binary, 396.5 s.
- Unreal: clean build then full build succeeded (Build-Editor.ps1). Playtest `-CPPlaytestStates` 51 of 51; `-CPPlaytestM3` (M1 first) 64 of 64 on the final build.
- No `sim_core/src` file added, so `check_wrappers.mjs` was not needed.
- Build dirs and Unreal Intermediate deleted at the end.

## Next step

Round m3ui-r2: EDIT tool (cases 31-36, 41-42, faults 5 and 7.4) with the junction-drag decision above; merge m2fix5b after this round and re-add its overlay telemetry members.
