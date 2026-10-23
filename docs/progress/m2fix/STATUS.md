## Skipped, refused or failed

References opened: 25 of 25 listed (14 prototype screenshots 04, 12-22, 26, 28; 11 documents: M2 AUDIT, STATUS, FAULTS, COMPARE, hud_text, results_m2states.json, unreal-ui-parity.md, tools README, KNOWN_RISKS, ui.js, input.js; also the 14 `_vs_proto` composites of the old run). results_m2states.json was read by summary only (replaced by this round's own result files).

- NOT DONE, needs the owner: the prototype's warning sign (U+26A0) cannot be drawn: no font that ships in a packaged game has it (cmap of Roboto, DroidSansFallback, DroidSansMono and the editor-only fonts checked; the picture showed an empty box). Amber lines use U+25B2 (triangle). The cross (U+2715) works. A free font with U+26A0 (for example DejaVu Sans) is a download: not done without the owner's yes.
- NOT DONE (the brief says they stay gaps): the G2 tick (item 1 says add it, the fence says not to build on BuildLines which m3ui deletes: not built), profile panel, tuning/perf/help panels, colour modes, edit mode, offset-guide arc, line-batch overlay; earthworks items (asphalt under terrain is still visible in renders/20_st_n3_road_on_scarp.png); sandbox look.
- NOT POSSIBLE: "refusal picture for a real over-water bridge advisory": the sandbox world has no water (TestWorld has none; water plane is parity GAP-8, host work). Replaced by the dry valley: renders/20_st_n1_bridge_over_valley.png and the hill: renders/20_st_n2_tunnel_under_hill.png.
- NOT BUILT: the shallow-angle crossing scenario (see FAULTS.md Residual).
- Items 1 and 2 are MOOT after roadtool3 (finish_pick_px = 0): would_finish is never true. The state is the min-span error (s12) or, with the pointer off the last point, the ghost with readouts (s26, pictured). Only the unreachable cue text for fewer than 2 points was corrected.
- Step 1 (48 vs 51): the merger's run did not pass -CPPlaytestStates; the 3 state checks live behind that flag (750 steps = no flag). Confirmed: baseline main 802fe53 with the flag = 51 checks, 0 failed. Nothing was lost to the merge.
- Mouse flake: cause found (below) but only 2 lost runs were seen this round.
- Every run is -game; Esc inside PIE not run. Overlay is still ULineBatchComponent (not drawn in Shipping).

## Prior audit items

| Item | Status | Proof |
|---|---|---|
| 1 readouts on last point | moot (finish_pick_px 0); no G2 by the fence | renders/20_st_s26_stroke_3pts_before_finish.png; s26 asserts span, bearing, grade, total |
| 2 cue "click again here" | fixed (cue for fewer than 2 points); branch unreachable | BuildCue; s26 AssertCue |
| 3 refused crossing red ghost + text | fixed: the sim's crossing feedback gives error and ghost; host no longer tints for 5 s or prints twice | renders/20_st_s28_error_crossing_too_close.png, 20_st_s28b_after_refused_click.png; asserts ghost red, text once, 1 point, graph unchanged |
| 4 open-stroke undo | fixed; decision in docs/unreal-ui-parity.md I.1 | playtest "stroke undo": 7 checks FAIL on the pre-fix build, pass after |
| 5 glyphs | cross fixed; warning sign impossible, triangle used | renders/20_st_s14_advisory_radius.png |
| 6 max grade on flat ground | explained: the numbers were real. The HUD hover grade equals the hand chord grade in every state; the old 15-36% came from clicks on the 30-40% scarp. States now sit on the flat floor (max 0.5%) | grades.txt; 13 "HUD hover-segment grade equals the hand chord grade" checks |
| 7 harness | fixed: AssertHud per state, Esc PointCount, mesh vertex counts, edge ends within 0.5 m, exact undo depth, scenarios stroke undo / one-point / ghost over hill / slope road | results_final_full.json 186/0; results_prefix_build.json 186/13 |
| 7 shallow-angle crossing | open, reason (b): rule lives in sim_core (unit tests); Unreal refusal path pinned by s28 | FAULTS.md |
| 8 mouse lost | fixed as briefed: one line "MOUSE INPUT LOST: rerun" and an automatic rerun; cause found | below |
| 9 pictures | ghost through hills (n2) and valley bridge (n1) done; no water exists | renders |

Mouse finding: the game window was NOT parked (-WinX/-WinY ignored): windowPos=(0,0). In a lost run the controller read the operator's real cursor (sent (480,540), read (0,115), osCursor (0,115)); PlayerController::GetMousePosition follows the OS cursor when it is over the window. The playtest now parks the window (MoveWindowTo 20000,20000) first; afterwards the log shows windowPos=(20000,20000) and three full runs (post3, final1, pics1) had no loss. A drag-based probe was tried and REMOVED (it spoiled the later real drags); the probe is a pointer read-back, plus a verdict after the first camera checks (3 or more failed together: run void, one check, rerun by Run-Playtest.ps1).

## Reference files opened

Case: prototype states | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/04_midstroke.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/12_error_min_span.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/13_error_too_tight.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/14_advisory_radius.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/15_advisory_grade.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/16_advisory_bridge.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/17_advisory_tunnel.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/18_type3_dual_ghost.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/19_type4_motorway_ghost.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/20_type3_single_carriageway_O.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/21_type1_oneway.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/22_type2_b_road_ghost.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/26_stroke_3pts_before_finish.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/28_error_crossing_too_close.png

Also opened (documents): the old composites, the M2 AUDIT/STATUS/FAULTS/COMPARE/hud_text, unreal-ui-parity.md, tools README, KNOWN_RISKS, ui.js (renderHud line 37), input.js (undo line 4, Escape 414, Backspace 416, finishRoad 228, refuseFinish 223).

## Own fault list and residual

FAULTS.md.

## Changes (file:function)

- Sim: CPToolSession.cpp Hover (hud_name, bRefusalActive); CPSimWorld EdgeSummaries.
- Render: CPTileSectionLayer vertex counts, ICPRenderLayer::NumVertices, UCPRenderSubsystem::GetLayerVertexCount, UCPOverlayComponent ghost accessors.
- World: CPToolBridge (HasErrors = preview errors only).
- Game: CPTool OnUndo/OnRedo/GetStrokePointCount, CPRoadDrawTool, CPToolManager DoUndo/DoRedo, CPToolHudFormat (glyphs, no duplicate refusal, cue), CPPlayerController accessors.
- Playtest: RoadSteps.h assertions; RoadStates.cpp (flat-valley layout at (380,-170), natural states n1-n3, -CPPlaytestSurvey); Roads.cpp; Script.cpp probe, verdict, window park; Results; Driver abort; Run-Playtest.ps1 auto rerun.
- docs/unreal-ui-parity.md section I.

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| refused crossing red ghost, text once | renders/20_st_s28_error_crossing_too_close.png, 20_st_s28b_after_refused_click.png |
| warning box fixed | renders/20_st_s14_advisory_radius.png |
| header "A road / dual c'way" | composite s18 in docs/reference/_compare/m2fix/ |
| ghost through hill | renders/20_st_n2_tunnel_under_hill.png |
| bridge over the real valley | renders/20_st_n1_bridge_over_valley.png |
| asphalt still under terrain (earthworks, not mine) | renders/20_st_n3_road_on_scarp.png |

## Suite and checks

- Build-Editor -MaxParallelActions 1: 0 errors, 0 warning lines in every build.
- Full -CPPlaytestStates: 186 checks, 0 failed (final1); M2Only 150/0 (pics1); baseline main 51/0.
- New assertions shown to FAIL on the pre-fix behaviour: build = main 802fe53 plus harness and plumbing, with hud_name, OnUndo/OnRedo, glyph prefixes and refusal de-duplication reverted: 186 checks, 13 failed (results_prefix_build.json): s12/s14/s28 glyphs, s18/s20 header, s28 printed twice, 7 stroke-undo checks.
- Commit e362b03 on agent/m2fix (hand-in files committed after); not pushed.

## Next step

m3ui replaces BuildLines and must handle the U+26A0 gap. Earthworks next for the asphalt.
