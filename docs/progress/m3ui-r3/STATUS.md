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
| 6 | done | note only, as asked: the ULineBatchComponent overlay will not draw in Shipping; nothing changed |
| 7 | done | the nine audit items follow as the next rows |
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

Case: c04 midstroke | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\04_midstroke.png, C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\03_hover_free.png, C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\26_stroke_3pts_before_finish.png
Case: c15 grade | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\15_advisory_grade.png, C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\16_advisory_bridge.png, C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\17_advisory_tunnel.png
Case: c23 tuning | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\23_tuning_panel_open.png, C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\24_perf_panel_F.png, C:\Users\bgbg0\Documents\Programming\roadworld\docs\progress\2026-10-11-prototype-ui\25_profile_hidden_P.png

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
