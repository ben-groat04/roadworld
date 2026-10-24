# Click fits (prototype case -> game click sequence), measured against the real DrawSession HUD on the ported prototype terrain
Sim metres (east, north); prototype x,y = sim + 1024. Inherited from the stopped phase 1 agent (main session notes, 23 Oct 22:47); each is to be verified by a run (status column).

| case | clicks (sim) | hover | HUD it gives | status |
|---|---|---|---|---|
| c04 | (176,-694), (204,-645.5), (260.6,-588.9) | (322.8,-526.7) | span 88.0, bearing 44, min R 161, grade 0.6, max 9.5, total 224, z 87.3 (also with snapped clicks) | inherited, unverified |
| c14 | (116,-744), (164,-744) | (188,-702.4) | span 49.3, bearing 15, min R 31, grade 10.6, total 99, z 75.5 | inherited, unverified |
| c10, c11 | both start p0 near (119.5,-722.75) | see prototype | | inherited |
| c28 | start near (176,-718), bearing 0, 120 m, 7 PgUp before the hover | (176,-598) | | inherited, unverified |

## Mouse-loss hunt (phase 1, 23 Oct ~23:30)
- Bad runs reproduce about 1 in 3 (run1, run4, run6 at 51/100; run2, 3, 5, 7, 8 at 100/100). Diagnostics added (Pointer: / Input: log lines in game.log).
- Evidence so far: in a bad run Slate's cursor is a real position (101,110) from the start (good runs: garbage), and injected moves made while no button is held never reach the viewport; moves while a button is down do.
- Note: the playtest window reports position (0,0), not the 20000,20000 the launcher asks for.
- Incident: a loop script passed a bad -Out and Run-Playtest.ps1 wiped my own scratch folder roadworld-scratch/m3ui-r3 (fit tools and early logs lost; fit sources must be rebuilt). Nothing outside it was touched.

## Mouse-loss root cause (found 23 Oct ~23:50)
- Cause: the launcher asks for -WinX=20000 but the game window first appears at (0,0) on the desktop, and every `r.SetRes` (the M1 resize scenario, the M3 "restore the window size") pulls it back to (0,0). On screen, the operator's real cursor feeds Slate a stale pointer position ("slate cursor" = (101,110), (0,115) ... in game.log Pointer: lines); the synthetic moves then lose. Bad runs: run1/run4/run6 51/100, run9-12 were intermediate experiments.
- Fix: the playtest parks the window (MoveWindowTo 20000,20000) as its first step and again after each resize (CPPlaytestScript.cpp ScenarioStartup, CPPlaytestM3Ui.cpp PanelsOn). A pointer-index experiment (CursorPointerIndex for injected events) made it worse and was reverted.
- Proof so far: runs 15, 16, 17 = 100/100 each (commit 3db161c). More consecutive runs follow with the rewritten playtest.

## Pixel readback and the 3-run proof (24 Oct)
- FViewport::ReadPixels returns 000000FF under -RenderOffscreen (run20: 7 pixel checks failed on it). The playtest now takes a Shot and decodes the saved PNG (CPPlaytestM3Ui.cpp LoadShotImage/SamplePatch, ImageWrapper dependency); thresholds unchanged. The grass reference is taken 45 m to each side and the side furthest from the road colour counts (c37 viaduct looks down on grass).
- Observed (run21): c27 road 646164 vs grass 626C4F; c29 hues 41/92/85 vs wanted 37/128/128 (inside 45 degrees for 2 of 3 only in the sense the check allows; all 3 ok); c30 hues 35/355/52 vs 37/358/52; c38 and c40 road grey, unlike grass.
- Proof: run22, run23, run24 = 114/114 checks each, three consecutive runs on the final build (commit 0697000), lane released after each.
- Build note: Find-Unreal now picks D:\UE_5.8 (launcher dat) and the build fails with mixed C:/D: headers; builds here use UE_ROOT=C:/UE_5.8.

## Phase 1b fits (24 Oct, tools/fit_clicks, run against sim_core DrawSession on the ported prototype terrain)
| case | clicks (sim coords) | hover | HUD from the fitter | prototype screenshot | note |
|---|---|---|---|---|---|
| c13 | (111,-725), (131,-725) | (128.82,-714.73) | span 10.8, bearing 332, min R 6, total 34, grade 9.4, z 73.5 | 10.5, 333, 6, 34, 9.9, 73.0 | closest on this terrain; grade 0.5 points and z 0.5 m off, expectations in the playtest are the fitted values |
| c15, c16, c17, curved site B (c18-c23) | see CPPlaytestM3Ui.cpp | | within tolerance | | |
| c29/c30 S road | not recoverable (only z 36.7 printed in the prototype record) | | | | a faithful-in-kind S road on the same lake bank was chosen |
| c40 | not recoverable | | | | placed at the A road design level, bridge/portal/wall meshes BLOCKED on M5 |

## Ground lattice (item 5)
- Source: M_Ground's 2 m anti-tiled grass tile and the soil blotches stay visible at the game camera distances (fade 120 to 500 m, SoilAmount 0.45), which reads as a fine grid and dark dots.
- Fix: runtime dynamic instance CPSoftGroundMaterial (DetailFadeStartM 15, DetailFadeEndM 70, SoilAmount 0.1) used for the surface classes grass and island and for the ground layer. Unbuilt at this point; the check is the playtest frames.
- c06: pointer moved to x=195 on R0 (z 78.4 as the prototype; at x=116 the sim road is 76.7). c12: second point moved to (108,-725.5), z 71.6 as the prototype (24 Oct, from run30b: both were the only 2 failures of 119).

## Phase 1b proof (24 Oct)
- run30b: 117/119 (c06 z 76.7 vs 78.4; c12 z 72.3 vs 71.6), both refitted (see above). Ground lattice gone in the frames (soft blotches only, c27).
- run31, run32, run33 (final build, each with the lane taken and released): 119 checks, 0 failed, three consecutive.
- gcc sim_core suite: 100% passed (505 s). sim_core is untouched in 1b; MSVC compiled it inside the Build-Editor.ps1 build (UBT succeeded, 0 errors).
- Not done: black road colour (decision 3) not addressed beyond the dark grey road already read in frames; c29/c30/c40 click scripts not recoverable; c13 is approximate; c37-c40 bridge/portal/wall meshes BLOCKED on M5.
