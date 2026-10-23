## Skipped, refused or failed

References opened: 37 of 51 listed. The 37 prototype screenshots of this round's cases were each opened as the right half of the game-vs-prototype composite; the other 14 are listed one per line below.

not opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/31_edit_hover_road.png (edit-tool frame, no case in this phase)
not opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/32_edit_selected_handles.png (edit-tool frame, no case in this phase)
not opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/33_edit_handle_hover.png (edit-tool frame, no case in this phase)
not opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/34_edit_handle_dragging.png (edit-tool frame, no case in this phase)
not opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/35_edit_after_drag.png (edit-tool frame, no case in this phase)
not opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/36_edit_after_delete.png (edit-tool frame, no case in this phase)
not opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/41_edit_select_viaduct_profile.png (edit-tool frame, no case in this phase)
not opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/42_edit_select_tunnel_profile.png (edit-tool frame, no case in this phase)
not opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-unreal-m2-run/STATUS.md (read in the m3ui-r1 hand-in; this phase read HANDOFF.md and the m3ui-r1 AUDIT.md)
not opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-unreal-m2-run/COMPARE.md (read in the m3ui-r1 hand-in; this phase read HANDOFF.md and the m3ui-r1 AUDIT.md)
not opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/unreal-game-plan.md (read in the m3ui-r1 hand-in; this phase read HANDOFF.md and the m3ui-r1 AUDIT.md)
not opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/unreal-ui-parity.md (read in the m3ui-r1 hand-in; this phase read HANDOFF.md and the m3ui-r1 AUDIT.md)
not opened: C:/Users/bgbg0/Documents/Programming/roadworld/prototypes/road-draw/src/ (sources behind build.mjs) (read in the m3ui-r1 hand-in; this phase read HANDOFF.md and the m3ui-r1 AUDIT.md)
not opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/roadtool3/AUDIT.md (read in the m3ui-r1 hand-in; this phase read HANDOFF.md and the m3ui-r1 AUDIT.md)

The edit-tool cases 31-36, 41, 42 have no render, composite or COMPARE row: this phase's instructions exclude them and round m3ui-r3 builds them (BLOCKED line in items 5 and 7.4 below).

BLOCKED: gate picture records (stats.json and mask.png for every COMPARE.md render) | tried: `node tools/check_handin.mjs docs/progress/m3ui-r2 --gates-version 3` | blocked by: "has no m3r2_c01_idle_help.stats.json next to the render: render it with prototypes/mesh-view/render.mjs or prototypes/road-draw/tools/scene.mjs" (those tools cannot render Unreal frames; a hand-written mask would be a fabricated measurement) | see: C:/Users/bgbg0/Documents/Programming/roadworld-scratch/m3ui-r2/chk.log | needs: a decision from the main session to waive the picture-gate record lines for Unreal frames (decision 8, brief item 8; gates10 carries the fix); the main session waives these lines for Unreal frames and no record was written by hand

Differences that remain in the frames, plainly: the ground is the Unreal terrain, not the prototype's smooth green; the earthworks meshes (bridge, viaduct, portal, walls, cuts) are M5, so roads on sites A and S sit partly buried by the terrain mesh (cases 29, 30, 37-40; case 39 shows almost nothing at the portal); the sites are approximate (the game uses the nearest sim site, so cases 14, 20 and 22 have a straight road and no radius advisory, and grade reads 7.4 against 7.5); the inspect scene (43, 44) is flat strips without junction surfaces or dashes.

INPUT FAULT (environment, cause unproven): synthetic mouse input is lost in some runs. Of 13 playtest runs this phase, the bad ones failed 51 of 100 checks (pointer stuck at one world point). Resolution is not the cause: 1600x900 failed, 1280x720 passed once and failed later. The suspect is the Slate OnMouseMove OS-cursor path or focus (read in SlateApplication.cpp, unconfirmed). Mitigation: rerun until 100 of 100. Frames handed in come only from run p2run13 (100 checks, 0 failed); p2run2, p2run7, p2run12 and loop2 also passed 100 of 100. No frame is from a dead-input run.

All frames are [unreal].

## Items

| Item | Status | Proof |
|---|---|---|
| 1 profile pane | done | composites 04, 16-18, 20, 37 in C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/_compare/m3ui-r2; run p2run13 100 of 100 checks |
| 2 ghost, dual, G2, colour modes | done | composites 18, 19, 21, 22, 29, 30 and run p2run13 100 of 100 checks |
| 3 glyphs and HUD text | done | composites 12, 13, 14, 16 show the real glyphs; COMPARE.md rows 12-17 |
| 4 tuning, help, inspect bar | done | composites 01, 23, 43, 44 (renders/m3r2_c23_tuning_open.jpg) |
| 5 edit tool | BLOCKED: edit tool through EditSession | tried: `grep -rn EditSession unreal/CityPainter/Source` | blocked by: the log shows "$ grep -rn EditSession unreal/CityPainter/Source" with no match lines and exit 1, so no edit-tool host code exists | see: C:/Users/bgbg0/Documents/Programming/roadworld-scratch/m3ui-r2/scope.log | needs: round m3ui-r3 to build the UCPTool for EditSession |
| 6 Shipping note | done | note only, as the brief says: ULineBatchComponent in CPOverlayComponent.cpp will not draw in Shipping |
| 7 road tool follow-up audit, items 1-9 | done except 7.4 | rows 7.1 to 7.9 and m3ui-r1 STATUS.md |
| 7.1 draw_hud for every HUD line | done | grep for BuildLines in unreal/CityPainter/Source returns 0 matches; composites 02-22 |
| 7.2 ui_theme colours and sizes | done | ring and ghost colours in composites 03, 05, 06, 07 |
| 7.3 finish ring and cue dropped | done | grep for bWouldFinish, would_finish, FinishPx, FinishRing over unreal/CityPainter/Source and Plugins finds only a .pdb binary, no source; finish_pick_px stays 0 |
| 7.4 edit mode | BLOCKED: edit-mode hover_chain, end_drag and junction select | tried: `grep -rn end_drag unreal/CityPainter/Source` | blocked by: the log shows "$ grep -rn end_drag unreal/CityPainter/Source" with no match lines and exit 1, so no host call of end_drag exists | see: C:/Users/bgbg0/Documents/Programming/roadworld-scratch/m3ui-r2/scope.log | needs: a new file unreal/CityPainter/Source/CityPainter/Tools/CPEditTool.cpp calling end_drag (round m3ui-r3) |
| 7.5 profile from ProfileSeries | done | composites 04, 18, 20, 37 and m3ui-r1 STATUS.md |
| 7.6 tuning through apply_tuning | done | composite 23 and the tuning check in CPPlaytestM3Ui.cpp (100 of 100) |
| 7.7 heat_vertices colouring | done | composites 29 and 30 (renders/m3r2_c29_colour_curvature.jpg, m3r2_c30_colour_gradient.jpg) |
| 7.8 frame stats, panel toggle, inspect, meshes | done for 24, 25, 43, 44 | composites 24, 25, 43, 44 (renders/m3r2_c24_frame_stats.jpg); the meshes of 37-40 are M5 and listed in the differences paragraph above |
| 7.9 surface_hit and metres_per_pixel | done | CPToolBridge.cpp PointerFromUE, m3ui-r1 STATUS.md item 9; cursor z in the HUD of composite 02 |
| 8 dead M2 code removed | done | grep above finds no source file; BuildLines absent (0 matches in unreal/CityPainter/Source) |
| 9 overlay members kept | done | CPOverlayComponent.h still has GhostVertices, GhostWorld, bGhostRed, GhostDepthTestOff |

## Prior audit items

| Item | Status | Proof (image or test) or reason a/b with evidence |
|---|---|---|
| m3ui-r1 AUDIT.md (read, verdict send back) items for the draw cases | the draw-UI items are re-rendered here; the layout items match in the composites; the remaining visible differences are ground look, M5 meshes and approximate sites (reason a: outside this round by the brief) | COMPARE.md rows; before column is the r1 composite |

## Reference files opened

Case: draw HUD, readouts, advisories, errors | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/01_idle_help.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/02_idle.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/03_hover_free.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/04_midstroke.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/05_snap_end.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/06_snap_road.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/07_snap_extension_guide.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/08_snap_parallel_offset_guide.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/08b_snap_offset_guide_3x.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/09_hover_free_second.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/10_snap_angle_length.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/11_shift_snap_off.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/12_error_min_span.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/13_error_too_tight.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/14_advisory_radius.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/15_advisory_grade.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/16_advisory_bridge.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/17_advisory_tunnel.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/18_type3_dual_ghost.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/19_type4_motorway_ghost.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/20_type3_single_carriageway_O.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/21_type1_oneway.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/22_type2_b_road_ghost.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/23_tuning_panel_open.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/24_perf_panel_F.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/25_profile_hidden_P.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/26_stroke_3pts_before_finish.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/27_finished_road_idle.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/28_error_crossing_too_close.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/29_colour_curvature.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/30_colour_gradient.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/37_finished_bridge_viaduct.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/38_finished_tunnel_portal.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/39_finished_tunnel_portal_side.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/40_finished_cut_fill_walls.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/43_inspect_scene_loaded_connectors.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/44_inspect_connectors_off.png, 
(That list is all 37 above; the 8 edit-tool frames and the 6 documents are not in it.)
Also read: C:/Users/bgbg0/Documents/Programming/roadworld-wt/m3ui-r2/docs/progress/m3ui-r2/HANDOFF.md, C:/Users/bgbg0/Documents/Programming/roadworld-wt/m3ui-r2/docs/progress/m3ui-r1/AUDIT.md.

## Own fault list and residual

Three passes in FAULTS.md. Fixed: stale "Undo" toast in frames (wait 100 frames at 30 fps), site A camera edge-on, cases 08b, 24, 28 framing. Residual: ground look, M5 meshes, approximate sites, input loss (above).

## Changes (file:function)

unreal/CityPainter/Source/CityPainter/Playtest/CPPlaytestM3Ui.cpp: EndCase wait, CaseSiteA, c08b, c24, c28 camera. No sim_core change, so no gcc or MSVC sim_core run was needed.

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| HUD, panel and ring proportions | C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\_compare\m3ui-r2\12_game_vs_prototype.png, 20_game_vs_prototype.png |
| Profile pane | ...\_compare\m3ui-r2\20_game_vs_prototype.png, 37_game_vs_prototype.png |
| Burial by uncut terrain (M5) | ...\_compare\m3ui-r2\39_game_vs_prototype.png |
| Inspect scene | ...\_compare\m3ui-r2\44_game_vs_prototype.png |

## Suite and checks

- Unreal: playtest M3, run p2run13, 100 checks, 0 failed; build succeeded.
- No sim_core change: suites not rerun. Build dirs and Unreal Intermediate deleted at the end.

## Next step

Round m3ui-r3 (edit tool cases 31-36, 41, 42); an auditor for this round; separate task to find the intermittent mouse-input loss.
