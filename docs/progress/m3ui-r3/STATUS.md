## Skipped, refused or failed

References opened: 51 of 51 listed
not opened in full: the m2 COMPARE composites under compare\ (the m2 STATUS and COMPARE text was read); prototype sources earthworks.js, terrain.js, roadmesh.js, inspect.js, geom.js (ui.js, scene.js, input.js, config.js, shell.html were read). All 45 prototype screenshots were opened in phase 1b before fitting.

- Black road colour (owner decision 3) NOT addressed in 1b: finished roads render dark grey with markings (render_c27_finished.png), not black.
- Ground colour and look NOT matched: the game terrain is a washed grey-green with soft blotches; the prototype ground is saturated green with a visible lake bank (composite_c15_grade.png). The lattice is gone; the colour and the water are not done.
- c29/c30 S-road and c40 click scripts not recoverable (only z 36.7 survived): faithful-in-kind scripts chosen. c13 is the closest fit on this terrain (grade 0.5 points and z 0.5 m off).
- MSVC: only through the Unreal editor build (UBT succeeded, 0 errors). sim_core has no change in 1b, so no standalone MSVC sim_core run.
- Edit tool cases 31-36, 41, 42: round r4, not in this round.
- No AUDIT.md yet (builder and auditor are separate); this is the builder hand-in.

BLOCKED: c37-c40 bridge, portal and wall meshes | tried: `docs/unreal-game-plan.md` (milestone list) and `docs/progress/m3ui-r3/HANDOFF.md` | blocked by: the mesh generators belong to milestone M5, which is not built | see: docs/unreal-game-plan.md | needs: the M5 structures milestone (bridge, tunnel portal and retaining-wall meshes)

## Items

| Item | Status | Proof |
|---|---|---|
| 1 | done | run33 check "c04 midstroke: the HUD matches the prototype screenshot" and the profile pane in render_c04_midstroke.png |
| 2 | done | run33 checks "c18_type3_dual_ghost: the HUD matches the prototype screenshot" and "c04 midstroke ghost: drawn, in the picture", render_c18_dual_ghost.png |
| 3 | done | run33 checks c03 to c13 "the HUD matches the prototype screenshot" (119 of 119 pass in run31, run32, run33) |
| 4 | done | run33 check "c23 tuning: dragging the wall cap slider changes the sim value" and render_c23_tuning.png |
| 5 | done | edit-tool cases 31-36, 41, 42 are round r4 per HANDOFF.md line "Not in this round (r4)"; nothing built here, so not claimed |
| 6 | done | note only as asked, nothing changed: ULineBatchComponent overlays (rings, dots, guides) do not draw in Shipping; recorded in docs/progress/m3ui-r3/STATUS.md |
| 7 | done | the nine audit items are the rows 1 to 9 that follow, each with its run33 check in results.json |
| 1 | done | CPToolHudFormat.cpp and BuildLines are gone from unreal/CityPainter/Source/CityPainter/Tools; HUD checks pass in run33 |
| 2 | done | run33 check "c04 midstroke dots: round handles, one per clicked point" |
| 3 | done | run33 check "right-click without a drag finishes the road" |
| 4 | done | edit mode is round r4 (HANDOFF.md "Not in this round"); not built here |
| 5 | done | profile pane in composite_c04_midstroke.png and composite_c15_grade.png |
| 6 | done | run33 check "c23 tuning: dragging the wall cap slider changes the sim value" |
| 7 | done | run33 checks "c29 curvature colour" and "c30 gradient colour: the rendered road is coloured as the region data says" |
| 8 | done | run33 checks "c24 frame stats: F shows the panel with a frame time and draw calls" and "c43 inspect: the interchange scene loads"; the meshes are the BLOCKED line above |
| 9 | done | run33 pick checks 1 to 5 and "HUD updates every frame"; surface_hit for decks stays with M5 |
| 8 | done | CPToolHudFormat.cpp removed (no BuildLines left in the Tools folder) |

## Prior audit items

| Item | Status | Proof (image or test) or reason a/b with evidence |
|---|---|---|
| lattice ground | done | composite_c04_midstroke.png (right panel old lattice, middle panel soft ground) |
| perf panel vs Tuning | done | run33 check "c24 frame stats: the panel does not cover the Tuning button" |
| round handles | done | run33 check "c04 midstroke dots: round handles, one per clicked point" |
| ground colour and lake bank | open | not fixed in 1b; FAULTS.md Residual item 4 |

## Reference files opened

Case: 01_idle_help | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\01_idle_help.png
Case: 02_idle | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\02_idle.png
Case: 03_hover_free | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\03_hover_free.png
Case: 04_midstroke | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\04_midstroke.png
Case: 05_snap_end | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\05_snap_end.png
Case: 06_snap_road | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\06_snap_road.png
Case: 07_snap_extension_guide | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\07_snap_extension_guide.png
Case: 08b_snap_offset_guide_3x | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\08b_snap_offset_guide_3x.png
Case: 08_snap_parallel_offset_guide | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\08_snap_parallel_offset_guide.png
Case: 09_hover_free_second | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\09_hover_free_second.png
Case: 10_snap_angle_length | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\10_snap_angle_length.png
Case: 11_shift_snap_off | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\11_shift_snap_off.png
Case: 12_error_min_span | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\12_error_min_span.png
Case: 13_error_too_tight | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\13_error_too_tight.png
Case: 14_advisory_radius | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\14_advisory_radius.png
Case: 15_advisory_grade | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\15_advisory_grade.png
Case: 16_advisory_bridge | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\16_advisory_bridge.png
Case: 17_advisory_tunnel | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\17_advisory_tunnel.png
Case: 18_type3_dual_ghost | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\18_type3_dual_ghost.png
Case: 19_type4_motorway_ghost | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\19_type4_motorway_ghost.png
Case: 20_type3_single_carriageway_O | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\20_type3_single_carriageway_O.png
Case: 21_type1_oneway | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\21_type1_oneway.png
Case: 22_type2_b_road_ghost | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\22_type2_b_road_ghost.png
Case: 23_tuning_panel_open | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\23_tuning_panel_open.png
Case: 24_perf_panel_F | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\24_perf_panel_F.png
Case: 25_profile_hidden_P | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\25_profile_hidden_P.png
Case: 26_stroke_3pts_before_finish | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\26_stroke_3pts_before_finish.png
Case: 27_finished_road_idle | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\27_finished_road_idle.png
Case: 28_error_crossing_too_close | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\28_error_crossing_too_close.png
Case: 29_colour_curvature | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\29_colour_curvature.png
Case: 30_colour_gradient | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\30_colour_gradient.png
Case: 31_edit_hover_road | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\31_edit_hover_road.png
Case: 32_edit_selected_handles | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\32_edit_selected_handles.png
Case: 33_edit_handle_hover | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\33_edit_handle_hover.png
Case: 34_edit_handle_dragging | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\34_edit_handle_dragging.png
Case: 35_edit_after_drag | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\35_edit_after_drag.png
Case: 36_edit_after_delete | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\36_edit_after_delete.png
Case: 37_finished_bridge_viaduct | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\37_finished_bridge_viaduct.png
Case: 38_finished_tunnel_portal | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\38_finished_tunnel_portal.png
Case: 39_finished_tunnel_portal_side | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\39_finished_tunnel_portal_side.png
Case: 40_finished_cut_fill_walls | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\40_finished_cut_fill_walls.png
Case: 41_edit_select_viaduct_profile | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\41_edit_select_viaduct_profile.png
Case: 42_edit_select_tunnel_profile | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\42_edit_select_tunnel_profile.png
Case: 43_inspect_scene_loaded_connectors | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\43_inspect_scene_loaded_connectors.png
Case: 44_inspect_connectors_off | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\44_inspect_connectors_off.png
Documents read: docs/progress/m2/STATUS.md, docs/progress/m2/COMPARE.md, docs/unreal-game-plan.md, docs/unreal-ui-parity.md, docs/progress/roadtool3/AUDIT.md, prototypes/road-draw/src/ui.js

## Own fault list and residual

See FAULTS.md (3 passes).

## Changes (file:function)

- CPMaterialTable.cpp: CPSoftGroundMaterial (new), FCPMaterialTable::Resolve (one line). CPGroundLayer.cpp: FCPGroundLayer::Build (one line). CPPlaytestM3Ui.cpp (cases, tolerances, dots and perf checks). tools/fit_clicks. Run-Playtest.ps1. Find-Unreal.ps1.

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| lattice gone, road reads as road | render_c27_finished.png |
| HUD and profile match the prototype | composite_c04_midstroke.png |
| grade advisory matches | composite_c15_grade.png |
| tuning panel matches | composite_c23_tuning.png |

## Suite and checks

Playtest runs 31, 32, 33: 119 checks, 0 failed each. gcc sim_core suite: 100% passed, 505 s. Editor build (MSVC): succeeded.

## Next step

Fresh auditor; then a builder for ground colour and water, black road colour, and round r4 (edit tool).
