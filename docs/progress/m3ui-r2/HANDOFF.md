# m3ui-r2 phase 1 hand-off (builder phase; phase 2 renders and writes STATUS/COMPARE)

## Skipped, refused or failed (first)
- EDIT tool (cases 31-36, 41, 42; brief items 5 and 7.4): goes to round m3ui-r3 by main-session decision. Phase 2 writes one STATUS line.
- Last playtest runs (run5..run8, after the app restart) lose ALL mouse input (M1 camera checks fail too, 51 of 100 fail, identical in 4 runs). Not caused by my code. The c02 fix (low-pitch camera, pointer over sky) is therefore UNVERIFIED. Last good run: run4 (100 checks, 1 failed = old c02 only). Phase 2: run once; if input is still dead, tell the main session (window parking / session state).
- Ground colour, light and the water plane at 14 m are NOT ported (CPGroundLayer / sky are off limits). Terrain HEIGHTS match the prototype; the look is still the Unreal ground layer (dark, wavy). Main session decision needed.
- Earthworks are not meshed (M5): finished roads in cut are buried by the uncut terrain mesh (c08, c27, c40 show a thin line). Viaduct, tunnel and wall meshes are M5 (state in COMPARE rows).
- Case 04: prototype had 3 legs (total 224 m, max 9.5 %); ours is one 88 m leg (max grade not compared). Case 15: one 80 m segment (prototype two of 40 m). Case 16: site found only by the end heights; the HUD grade is -3.3 % against the prototype 17.4 %. Case 17: flat site, PgDn 20 m (prototype 22). Cases 29/30: site not the prototype's (no profile numbers to match), road up a bank with an S in plan.
- No sim_core change, so no MSVC run. Picture-gate records (stats.json/mask.png) cannot be made for Unreal frames (decision 8): one STATUS line.
- Last-run evidence image only; no composites made (phase 2).

## What changed (by file and function)
- sim facade `CityPainterSim/Private/CPSimWorld.cpp`: `ProtoHash/ProtoValueNoise/ProtoFbm/MakeProtoTerrain` (port of prototypes/road-draw/src/terrain.js genTerrain, 513x513 at 4 m, origin -1024), `GroundSlope` (central difference, used by `SlopeRiseRun` and `PickGround`); `Create` swaps `Bundle.terrain` and `ground_height` and skips vegetation when `bPrototypeTerrain`. `Public/CPSimWorld.h`: `FCPSimWorldConfig::bPrototypeTerrain`.
- `CityPainterWorld/Public/CPSettings.h` `bPrototypeTerrain`; `Private/CPWorldSubsystem.cpp` `Initialize` sets it from the setting or `-CPPrototypeTerrain`. Serves cases 3-30, 37-40 (same state, same terrain).
- `CityPainterRender/CPOverlayComponent` (.h/.cpp): re-added `GhostVertices`, `GhostWorld`, `bGhostRed`, `GetGhostVertexCount`, `IsGhostRed`, `GetGhostWorldVertices`, `GhostDepthTestOff`; set in `DrawRibbon`, reset in `Clear`. Ghost is full carriageway width (unchanged from r1) and red only on errors.
- Game `Tools/CPToolHudWidget.cpp/.h` `BuildTuningBody`, `TuningFraction`: drawn track (4 px) plus accent fill, clear-bar SSlider on top so handles sit on their rows. Case 23. Seen in run4 picture m3r2_c23_tuning_open.png.
- `Playtest/CPPlaytestM3Ui.cpp`: rewritten. One function per case group on a clean sandbox (`EndCase` = Escape, undo what was finished, graph must be 0/0). Real input only. `ExpectHud` parses the HUD text the game produced (span, bearing, grade, max, cursor z, total within 10 %, bearing 5 deg, z 3 m, words like "snap: end"); no script-set state is asserted. `PanelsOn` checks the mouse reaches the tool (priming check). The M2 road states no longer run inside M3.

## Sites (sim metres E,N; prototype = sim + 1024), found with scratch locate*.mjs by matching printed ground profiles
A R0 (76,-674)-(180,-674)-(276,-674), ground 76.1/77.6/79.2 (cases 5-9, 26-28, 24, 25; 10-13 south of it at y -722..-728); B P0 (20,-622) bearing 61 (cases 18-23; ground 75.1/80.4/85.7); C (38,-346) bearing 44 (3, 4); 14 (110,-750),(150,-742); 15 (-588,-872) bearing 345; 16 (-148,100) east 232 m; 17 (-120,-464) bearing 150; 29/30 up the bank at (-30..180,-470..-505); 37 = 16 finished; 38/39 = 17 finished; 40 (40,-420..-260).

## How to drive each case (all in CPPlaytestM3Ui.cpp, labels m3r2_cNN_*)
c01 open help (Hud API), real click closes it. c02 pointer over sky. c03 pointer on ground. c04 click + hover. c26/27 Shift, click P0,P1, hover P2, click, Enter. c05-09 hover on R0 end / road / extension / offset / free. c10 click then hover bearing 105. c11 Shift hover. c12 click then hover 3.6 m away. c13 two clicks and hairpin hover. c28 PgUp x10 across R0. c14 key 2 + 2 clicks + hover. c15-17 clicks, PgUp/PgDn (Shift: 5 m steps). c18-22 keys 3,4,3+O,1+O,2. c23 click on the Tuning header, drag wall_cap slider (read back from sim). c24 F, c25 P, c29/30 C. c37-40 finished via Enter. c43/44 `LoadScene` interchange.json, J.

## Exact commands (always under a time limit, one copy at a time; take the lane lock first)
mkdir C:\Users\bgbg0\Documents\Programming\roadworld\.claude\state\unreal_lane.lock (write owner.txt; release after)
timeout 900 powershell -NoProfile -ExecutionPolicy Bypass -File unreal/tools/Build-Editor.ps1
timeout 900 powershell -NoProfile -ExecutionPolicy Bypass -Command "& unreal/tools/Run-Playtest.ps1 -Out <dir> -ResX 1600 -ResY 900 -ExtraArgs @('-CPPlaytestM3','-CPPrototypeTerrain')"
(ExtraArgs must be passed as a PowerShell array through -Command; through -File with commas it becomes one argument and M3 does not run.) A run takes about 100-180 s and writes results.json, game.log and 71 screenshots (m3r2_c*.png). Run4 is the reference good run (scratch run4, 100 checks, only c02 failed before the fix).

## Phase 2 notes
- Compare each m3r2 frame to its prototype screenshot at `docs/progress/2026-10-11-prototype-ui/NN_*.png`; case names map by number.
- Heat colours in c29/30 and the ghost in c18-22 were legible in run4 pictures; judge the rest.
