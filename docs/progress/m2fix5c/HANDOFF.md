# HANDOFF (m2fix5c phase 1b)

Changes by file and function
- sim_core/src/graded_ground.cpp: `plan_tiles` skips an edge whose stations are identical (`same_input_road`, stat `roads_unchanged`). Dirty tiles are marked from each road's real reach (`tight_boxes`: runs of 6 samples grown by reach / end_ext + 24 m) in `plan_tiles` and `mark_prepared_change`. Worst-case chunk boxes still decide neighbours and memo invalidation.
- sim_core/src/grading.cpp: `path_hits_footprint` tests only segments whose box meets the path box (exact, same order and tie rule). Strip evaluation experiment reverted.
- sim_core/include/cp/graded_ground.h: stat `roads_unchanged`.
- tests/test_edit_scaling.cpp: guards and #ifdef removed; worker regrade median <= 300 and max <= 500 ms at 228 and 932 roads; new test "incremental ground equals a full regrade after every edit kind, and regrades few blocks" (bit for bit; blocks graded <= 60, 41 now, 121 before: fail_first_edit_blocks_graded.txt).
- docs/progress/m2fix5c: suite_gcc.txt, suite_msvc.txt, msvc_build.log, scene_check.txt, edit_scaling_run3.txt (noisy), WAIVERS.md, worker_regrade_table.png.

Numbers: STATUS.md. Quiet runs about 200 ms median, 290-311 ms max; before 550 ms median.

Commands
- gcc: `. /tmp/env.sh; cmake --build build --target sim_core_tests -j 4; ./build/tests/sim_core_tests -tc="edit scaling*"` (EDIT_SCALING_VERBOSE=1 prints stage times).
- MSVC: `C:\Users\bgbg0\Documents\Programming\roadworld-scratch\m2fix5c\msvc.ps1`.
- Playtest (phase 2): unreal\tools\Run-Playtest.ps1 with -CPPlaytestStates / -CPPlaytestScale (unreal\tools\README.md).

Open for phase 2: engine runs, pictures, clean Unreal build, quiet re-measure of decision 1 (check tasklist for compilers first; build with -j 4 while RAM is low).
