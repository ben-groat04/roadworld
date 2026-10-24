## Skipped, refused or failed

References opened: 6 of 6 listed (CMakeLists.txt, tests/CMakeLists.txt, AGENT_CONTRACT.md items 8/25/26 via the brief, tools/check_handin.mjs + gates_lib.mjs measureCtest, docs/QUEUE.md suite follow-up, third_party/doctest/doctest.h filter options); also read: docs/progress/suitespeed/AUDIT.md in full, tools/run_suite.mjs, tools/gates_lib.mjs waiver guard.

- OPEN for the main session: `tools/run_suite.mjs` (not in this worktree, which branched before it; read from main) runs the single exe, not ctest, so the signed gate suite run is still serial (581 s under load; 9 min 42 s). Decision 1 said to change it "if it calls ctest": it does not, so I left it. Parallel is the documented command only (`ctest --test-dir build -j 8`, CLAUDE.md line 8, docs/HANDOFF.md line 51). A sharded run_suite would need its record format and check_handin's single-exe reading changed: your call.
- WAIVER KEY for the main session (decision 3, the guard reads a rename as a deletion): `deleted_test:world_cache: fuzz, planar roads at least 15 m apart (all layers incl. street lights), several seeds` (the old title; new title "world_cache: planar fuzz (roads at least 15 m apart; all layers incl. street lights) seed 1", same body, same seed). Needs an `allow_waiver deleted_test:world_cache: fuzz, planar roads` line.
- The worktree's tools/ is older than main (no run_suite.mjs); hand-in checks were run from the main checkout against this worktree path.
- Tool limit found: plain `ctest` without -j still takes about 430 s; unchanged, documented.

## Items

| Item | Status | Proof |
|---|---|---|
| 1 | done | `ctest --test-dir build -j 8` after a clean gcc build: 8/8, 157 s wall (plain exe, same tree, same machine load: 581 s); MSVC `ctest -C Release -j 8` 8/8 in 132 s; per-shard timeouts sum to 890 s serial; documented in CLAUDE.md line 8 and docs/HANDOFF.md line 51 |
| 2 | done | `docs/progress/suitespeed2/SLOW_CASES.md` (round 1 table plus round 2 timings and timeouts) |

## Prior audit items

| Item | Status | Proof (image or test) or reason a/b with evidence |
|---|---|---|
| 1 No default parallelism, no doc change | fixed | CLAUDE.md line 8 and docs/HANDOFF.md line 51 say `ctest --test-dir build -j 8`; wall before 581 s plain, after 157 s (gcc), 132 s (MSVC). run_suite.mjs not changed: it does not call ctest (see first section) |
| 2 900 s per shard, serial 7 x 900 | fixed | `CP_SHARD_<n>_TIMEOUT` in tests/CMakeLists.txt, sum 890 s; numbers in SLOW_CASES.md |
| 3 "several seeds" title runs one seed | fixed | renamed to "... seed 1" in tests/test_world_cache.cpp; waiver key listed above |
| 4 `<SC>` in coverage messages | fixed | tests/check_shards.cmake decodes `<SC> <LB> <RB>`; mutation (b) printed "merges, bridge and roundabout; ring edits and undo" |
| 5 rest exclusions duplicate shard patterns | fixed | rest is built from the same `_TC` / `_SF` lists; mutations (a) shard dropped, (b) duplicate, (d) pattern dropped from one shard only: all still fail the coverage test, real file passes (446 cases, 446 slots) |
| 6 MSVC not run by builder | fixed | clean MSVC build, `ctest -C Release -j 8` 8/8, 132 s |

## Reference files opened

Case: engine and tooling | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/CMakeLists.txt, C:/Users/bgbg0/Documents/Programming/roadworld/tests/CMakeLists.txt, C:/Users/bgbg0/Documents/Programming/roadworld/docs/AGENT_CONTRACT.md, C:/Users/bgbg0/Documents/Programming/roadworld/tools/check_handin.mjs, C:/Users/bgbg0/Documents/Programming/roadworld/docs/QUEUE.md, C:/Users/bgbg0/Documents/Programming/roadworld/third_party/doctest/doctest.h

## Own fault list and residual

See FAULTS.md (3 passes; residual: seed 2 floor, run_suite.mjs left for the main session).

## Changes (file:function)

- tests/CMakeLists.txt: shard lists in one place (`CP_SHARD_<n>_TC/_SF/_TIMEOUT`), `rest` derived, per-shard timeouts.
- tests/check_shards.cmake: decode list encoding before the error message.
- tests/test_world_cache.cpp: seed 1 TEST_CASE renamed.
- CLAUDE.md line 8, docs/HANDOFF.md line 51: `ctest -j 8`.

## Images that carry each claim

None (no-visual).

## Suite and checks

gcc Release clean build, 446 cases, ctest -j 8 8/8; MSVC Release clean build, 8/8; plain exe 446 passed, 3490418 assertions, 2 failed (the known should_fail). Signed log: suite_gcc.log (run_suite.mjs, single exe).

## Next step

Main session: decide whether run_suite.mjs should run the shards; add the waiver line.
