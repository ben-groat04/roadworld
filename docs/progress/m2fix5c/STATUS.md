## Skipped, refused or failed

State: phase 1b (mechanics and tests, no engine run, no pictures). A phase 2 agent does the engine runs.

References opened: 0 of 3 listed. not opened: 38_cutting-chalk-benched-a27.jpg, 49_cutting-weymouth-relief-road.jpg, 12_cutting-vegetated-bypass-bend.jpg (reason: mechanics-only phase; the photos are needed for the phase 2 imprint picture). HUD and cue references are owned by m2fix4b/4c (main session note). Documents opened in phase 1b: phase 1 HANDOFF.md and STATUS.md, docs/progress/m2fix5b/AUDIT.md, the performance review.

- Decision 1 (worker regrade at most 300 ms median, 500 ms max at 228 and 932 roads) is met on QUIET runs and NOT met under heavy load.
  - gcc suite run (suite_gcc.txt; 2 other sim_core_tests running, no compiler): 228 roads median 199 ms, max 290 ms; 932 roads median 205, max 231.
  - MSVC run (suite_msvc.txt; machine mostly idle): 228 roads median 200, max 311 ms; 932 roads median 194, max 207.
  - Noisy run (edit_scaling_run3.txt; a cc1plus, a cl.exe and an UnrealEditor-Cmd running): 228 roads median 369, max 871 ms, FAIL.
  - Before this phase about 550 ms median. No limit was moved.
- Decision 2: test_edit_scaling takes 53.5-54.6 s with little load (limit 60 s) and 65.5 s under heavy load. The game-thread median, p95 and max checks also fail under heavy load (run3: p95 181 ms) and pass in the quiet suite runs.
- Scene check (scene_check.txt): 20 of 21 pass; no_bare_steps FAILS (749/2207 bad). No JS or prototype file touched in this round; not investigated.
- The 2 known pier assertions (test_structure_mesh.cpp:945-946) fail in gcc and MSVC: earthworks-owned, untouched.
- Not done, for phase 2: engine runs (-CPPlaytestScale, -CPPlaytestStates, concurrency steps), imprint before/after picture, chunk-neighbour picture, clean Unreal build, quiet re-measure of decision 1. The Unreal lane lock held by phase 1 is the main session's to release; I did not touch it.
- Waiver-guard findings from the m2fix5b merge: the `if (i > 0)`/`if (j > 0)` guards and the `#ifdef _WIN32` in test_edit_scaling.cpp were removed. The rest are explained in WAIVERS.md.
- The new test compares every tile height bit for bit against a fresh full GradedGround after each edit kind and its undo.
- RAM note: coordinator reported 0.4 GB free late in the run; no build or test of mine is running at hand-in.

## Prior audit items (m2fix5b AUDIT.md, in scope)

| Item | State |
|---|---|
| 2 worker latency | fixed on quiet runs (median about 200 ms, max 290-311 ms); open under heavy load |
| 3 max not median | fixed: p95, per-size max and worker max asserted; they fail under load |
| 4 growth on MSVC | growth check ran on MSVC (suite_msvc.txt); local-edit saving pinned by the blocks-graded test (41, was 121) |
| 5 chunk neighbours picture | phase 2 |
| 6 pier assertions | earthworks-owned, untouched |
| 7 clean build log | gcc and MSVC logs saved; clean Unreal build phase 2 |
| 1 engine items D2-D6 | phase 2 |

## Changes and checks

See HANDOFF.md. gcc and MSVC suites: only the 2 pier assertions fail (suite_gcc.txt, suite_msvc.txt).
