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
