## Skipped, refused or failed

References opened: 37 of 51 listed (the 37 prototype screenshots of the cases in this round, each opened as the right half of its game-vs-prototype composite; names in the Reference files opened section). NOT opened this phase, with reason: the 8 edit-tool frames 31-36, 41, 42 (round m3ui-r3) and the 6 specification documents (read in the round m3ui-r1 hand-in; this phase read HANDOFF.md and the m3ui-r1 AUDIT.md only).

NOT BUILT, by the brief: the EDIT tool cases 31-36, 41, 42 belong to round m3ui-r3 and have no render or composite.

Not fixed, stated plainly: (1) ground look: the game ground is the Unreal terrain, not the prototype's smooth green (every composite). (2) Earthworks meshes are M5: bridge, viaduct, tunnel portal, walls and cuts are not built, so cases 37-40 show a flat slab or a road buried by the uncut terrain mesh (case 39 shows almost nothing at the portal). (3) Approximate sites: the game draws on the nearest sim site (A, B, C), not the prototype's exact ground, so roads are straight where the prototype's curve (cases 14, 20, 22: no radius advisory in the game) and numbers differ by a few tenths (grade 7.4 against 7.5). (4) Inspect scene (43, 44) is flat strips, no junction surfaces or dashes (world-layer work).

INPUT FAULT (environment, not our code as far as proven): synthetic mouse input is lost intermittently. Of 13 playtest runs this phase, 51 of 100 checks failed in the bad ones (pointer stuck at one world point, all later cases dead). It is not resolution: 1600x900 failed, 1280x720 passed once and failed later. Root cause not proven (Slate OnMouseMove OS-cursor path, focus or activation suspected; read in SlateApplication.cpp, not confirmed). Mitigation: rerun until the run reports 100 of 100 with the pointer moving. Frames handed in come only from run p2run13 (100 checks, 0 failed; also p2run2, p2run7, p2run12 and a final re-run loop2 passed 100/100 with the same build). No frame from a dead-input run is handed in.

The main session waives the picture-gate record lines (stats.json and mask.png) for Unreal frames (decision 8); no record was written by hand.

Nothing else skipped or refused. All frames are [unreal].

## Items

| Item | Status | Proof |
|---|---|---|
| 1 read brief, HANDOFF.md, m3ui-r1 AUDIT.md; delete CHECKPOINT.md | done | no CHECKPOINT.md in the folder |
| 2 check mouse input | done, found intermittent | see INPUT FAULT above; build then run, repeated 13 times |
| 3 drive all cases except edit-tool cases | done, 37 rows | renders/*.jpg, COMPARE.md |
| 4 composites at prototype framing | done | composites in docs/reference/_compare/m3ui-r2 (private), columns in COMPARE.md |
| 5 self-audit up to 3 passes and fix | done | FAULTS.md |
| 6 STATUS, FAULTS, COMPARE, INDEX | done | this folder |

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
