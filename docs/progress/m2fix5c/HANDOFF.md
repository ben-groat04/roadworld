# HANDOFF (m2fix5c phase 1)

Changes by file and function
- sim_core/include/cp/grading.h, src/grading.cpp: WallMemo (reset, invalidate_near), wall_window, plan_side_memo; classify_walls and prepare_grading_roads take memos (decision 1: re-plan only samples near the edit).
- sim_core/include/cp/graded_ground.h, src/graded_ground.cpp: Rec.memo, TileCache, block-wise regrade (make_job, grade_block, execute), partial imprint, dirty boxes (plan_tiles); update stats samples_planned/reused, blocks_graded/copied (decision 1).
- sim_core/src/ground_imprint.cpp: imprint_road_surfaces_region (decision 1).
- tests/test_edit_scaling.cpp: p95 over 54 edits at most 100 ms, worst per size at most 150 ms, bounded wall-plan count (decisions 1, 2). Fail-first: fail_first_edit_scaling_samples_planned.txt.
- unreal/.../Playtest/CPPlaytestConcurrency.cpp/.h, CPPlaytestRoadSteps.h (AssertRegrade timing check), CPPlaytestScript.cpp, unreal/tools/README.md (decision 3).

Commands
- gcc: `. /tmp/env.sh; cmake --build build --target sim_core_tests; ./build/tests/sim_core_tests -tc="edit scaling*"` (EDIT_SCALING_VERBOSE=1, EDIT_SCALING_REPS=n).
- Playtest: `powershell -NoProfile -ExecutionPolicy Bypass -File unreal\tools\Run-Playtest.ps1 -TimeoutSec 900` with -CPPlaytestStates / -CPPlaytestScale (see README).

Open: decision 1 speed (grade cost), engine runs, pictures, MSVC suite, clean Unreal build.
