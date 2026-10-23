## Skipped, refused or failed

References opened: 25 of 25 listed (14 prototype screenshots: 04, 12-22, 26, 28; 11 documents: the M2 AUDIT.md, STATUS.md, FAULTS.md, COMPARE.md and the 14 compare/*_vs_proto.jpg of that run (s04, s12-s22, s26, s28 all opened), hud_text.txt, results_m2states.json (head), docs/unreal-ui-parity.md (sections 0, A, glyph item), unreal/tools/README.md, KNOWN_RISKS.md (head), prototypes/road-draw/src/ui.js (renderHud builds every HUD line: header, cursor, span/bearing/R, grade/G2/total, red cross lines, amber warning lines), input.js (undo line 4, finishRoad 228, refuseFinish 223, Escape 414, Backspace 416)). Also opened: the m2fix AUDIT.md (the 11 items) and the m2fix STATUS.

- DISK FULL (the machine, not my files): C: reached 0 bytes free twice during this round (other agents' scratch dirs of 1.3 to 1.5 GB each, Temp\claude 4.4 GB). One run lost its screenshots (zero-byte PNGs) and one run died; both were rerun after space came back. I deleted only my own scratch. The main session should clear old scratch.
- NOT DONE, stays as gaps (brief fence, unchanged): M3 items (profile panel, G2 tick, total ribbon width, tuning/perf/help panels, colour modes, edit mode, offset-guide arc, line-batch overlay replacement); bridge, tunnel and retaining-wall MESHES (the graded ground has the cut and fill, the walls and decks are not drawn); sandbox look. Audit item 10 (extra bottom-left coordinate block and bottom cue bar vs the prototype) is an OWNER DECISION on UI parity: I did not drop them, they are still there.
- LIMITS of the new ground: (1) ground picking and the tool session still read the NATURAL heightfield, so a click right beside an existing road reads natural height; (2) an edit re-grades synchronously, 300 to 900 ms per commit in the playtest (game.log "Edit 'submit" lines), not yet on a worker; (3) tile joins: normals come from 1 m sampling on graded tiles and 4 m on natural ones, no seam seen in the pictures, not measured; (4) the imprint keeps graded ground where road and ground differ by more than 1 m (bridge deck, tunnel), but no structure meshes exist yet.
- Public API only: sim_core grading consumed through cp::sample_graph_for_grading, classify_road(Authored), prepare_grading_roads, grade_tile_smooth_into, plus the road mesh chunks of cp::WorldCache. Nothing from the grade-r10 internals. No sim_core change.
- Undo departure (Ctrl+Z inside a stroke removes the last point) stays as decided; the main session tells the owner (docs/unreal-ui-parity.md I.1).
- Lost-mouse path: probe path tested with the final script (84 checks, 0 failed after the forced loss, one message line); drags path tested with the earlier script version (one message, clean rerun 120/0); only the message wording changed since.
- Esc inside play-in-editor still not run (-game only).

## Prior audit items

| Item | Status | Proof |
|---|---|---|
| 1 torn finished road, gap as a number | FIXED | New CPGradedGround (terrain graded around every road, rendered road surface imprinted into it) and AssertRoadsOnGround (asphalt minus rendered terrain every 2 m along every road AND at every asphalt vertex across the width): 2.1 to 4.6 cm in all 15 road checks (results_final_g7.json, 231/0). FAILS on the m2fix behaviour (-CPNoGrade): results_nograde_m2fix_behaviour.json, 16 failures, gaps -3.2 m to +7.8 m (roadgap_nograde.txt). Pictures before/ vs renders/, composites s27*, s30b, s31* |
| 2 loose white slivers in the field | FIXED | They were R0 markings and kerbs hanging over lower ground; gone when the ground meets the road (s27, s27b, s27c; the right column of each composite is the before) |
| 3 warning glyph | FIXED | DejaVu Sans 2.37 (free, licence in unreal/CityPainter/SourceArt/Fonts/), imported by py/import_hud_font.py, used by UCPToolHudWidget; HUD asserted with U+26A0 and U+2715; composite s14 shows the real sign |
| 4 shallow-angle crossing | FIXED | Scenario in CPPlaytestRoadStates.cpp: R0 crossed at 15 and 28 degrees (refused at 1.5 m apart: red ghost, reason with the hand-computed metres, nothing built, click adds no point) and 20 degrees (joined at 0.3 m: no error, white ghost, finishing makes a junction, 5 nodes 4 edges, road on ground). Pictures s29_*, s30_*, s30b |
| 5 n1/n2/n3 relief | FIXED | Raking sun for review pictures only (LowSun) plus numbers: AssertGhostVsGround (n1 ghost above the valley floor, n2 below the hill, vertices against the rendered terrain). Pictures n1b, n2, n2b, n3b |
| 6 s18/s19 dual ghost gap | FIXED (reading was doubtful, checked) | Pixel profile across the ghost on the game picture and on prototype 18: game 16 px band, 4 px gap, 17 px band (gap 10.8%); prototype 22, 5, 20 (10.6%). Two ribbons with a gap, same proportion. No change needed |
| 7 vertex-count assertions | FIXED | CheckRoadMesh relabelled "presence only"; the gap checks replace it where a road is drawn |
| 8 MOUSE INPUT LOST path | FIXED | Hooks -CPForceMouseLoss=probe and =drags; one-line message and clean automatic rerun seen for both (mouse_loss_tests.txt). Found and fixed a rerun script bug (hook token not stripped from a single-string ExtraArgs; message now quotes the lost check) |
| 9 README: window parked | FIXED | unreal/tools/README.md "Playtest notes added in m2fix2"; screenshots unaffected (every run's pictures are taken with the window parked) |
| 10 bottom-left block, cue bar vs prototype | OPEN, owner decision | Audit says it is the owner's call; listed above |
| 11 Ctrl+Y status line | FIXED | AssertHud "Ctrl+Y inside a stroke says why it did nothing" ("finish or cancel the stroke first") and picture 31_ctrl_y_in_stroke |
| auditor: glyph assertion pinned the stopgap triangle | FIXED | WarnCh is U+26A0 now |

Download logged: DejaVu Sans 2.37, https://github.com/dejavu-fonts/dejavu-fonts/releases/download/version_2_37/dejavu-fonts-ttf-2.37.zip (5.5 MB zip, 757 KB ttf), 23 Oct 2026, approved free asset.

## Reference files opened

Case: states touched (HUD, glyphs, ghost, crossing) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/04_midstroke.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/12_error_min_span.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/13_error_too_tight.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/14_advisory_radius.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/15_advisory_grade.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/16_advisory_bridge.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/17_advisory_tunnel.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/18_type3_dual_ghost.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/19_type4_motorway_ghost.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/20_type3_single_carriageway_O.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/21_type1_oneway.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/22_type2_b_road_ghost.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/26_stroke_3pts_before_finish.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/28_error_crossing_too_close.png
Case: finished road on graded ground (prototype 28 shows asphalt with banks) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/28_error_crossing_too_close.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/04_midstroke.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/18_type3_dual_ghost.png
Case: ghost through terrain (n1, n2) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/16_advisory_bridge.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/17_advisory_tunnel.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/15_advisory_grade.png

## Own fault list and residual

FAULTS.md (Pass 1 to 3 and Residual).

## Changes (file:function)

- Sim: Private/CPGradedGround.{h,cpp} (new: FCPGradedGround::Update, BuildTile, ImprintRoadSurfaces, MakeMesh, RenderedHeight); CPSimWorld.cpp (Ground member, RunCacheUpdate, SnapshotAll, EdgeCentreline, RenderedGroundHeightM); Public/CPTileData.h (FCPGroundTile, FCPChangeSet::Ground); CPSimWorld.h config (GroundTileCells, bGradeGround).
- World: CPWorldSubsystem.cpp (-CPNoGrade).
- Render: CPGroundLayer.{h,cpp} (OnTilesChanged swaps graded tiles, unique names); CPOverlayComponent (GetGhostWorldVertices).
- Game: Tools/CPToolHudFormat.cpp (U+26A0), Tools/CPToolHudWidget.{h,cpp} (DejaVu font asset).
- Assets: Content/CityPainter/Fonts/DejaVuSans.uasset and DejaVuSans_Font.uasset; SourceArt/Fonts/; tools/py/import_hud_font.py.
- Playtest: RoadSteps.h (AsphaltZNear, AssertRoadsOnGround, AssertGhostVsGround, LowSun, CheckRoadMesh relabel); RoadStates.cpp (shallow and relief scenarios, glyph, ground asserts); Roads.cpp (ground asserts, Ctrl+Y); Input.cpp, Script.cpp (mouse-loss hooks); tools/Run-Playtest.ps1.
- Docs: unreal-architecture.md section 8, unreal-ui-parity.md glyph item, tools/README.md.

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| finished road sits on the ground, after vs before | docs/reference/_compare/m2fix2/s27c_finished_low_oblique_after_before.jpg, s31_relief_topdown_after_before.jpg, s31b_relief_drivers_eye_after_before.jpg |
| real warning sign | _compare/m2fix2/s14_advisory_radius_game_proto_before.jpg |
| refused-crossing red ghost still right, roads on ground | _compare/m2fix2/s28_error_crossing_too_close_game_proto_before.jpg |
| dual ghost has a gap | renders/20_st_s18_type3_dual_ghost.jpg plus the pixel numbers above |

## Suite and checks

- Build-Editor.ps1 -MaxParallelActions 1: 0 errors, 0 warning lines in every build of this round.
- Full -CPPlaytestStates: 231 checks, 0 failed, four times on the new code (g5, g6, g7, g8; g7 and g8 on the final binary): results_final_g7.json. The 51 milestone 1 and 2 checks pass in them. Roads-on-ground gap min/max per state 0.021 to 0.046 m.
- New assertions shown to FAIL on the m2fix behaviour: same binary with -CPNoGrade (terrain natural under roads, what m2fix did): 231 checks, 16 failed (results_nograde_m2fix_behaviour.json). It is a flag on the new code, not a rebuild of the m2fix commit; the tool and HUD code are the same, only the terrain differs.
- Lost-mouse hooks: probe 84/0 after the forced loss, drags 120/0.
- Commits on agent/m2fix2, not pushed.

## Next step

Merge; then m3ui (uses the DejaVu font asset and the roads-on-ground check). Earthworks: wall and bridge/tunnel meshes, ground picking from graded heights, grading on a worker.
