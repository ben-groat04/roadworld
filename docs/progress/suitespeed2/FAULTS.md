# Faults (own self-audit, engine/tooling round, no renders)

## Pass 1
1. First timeout set (2 x MSVC-loaded times from the prior audit) timed out roadtool_and_grading on gcc under load (61.5 s of 62 s). Re-derived from alone-times and widened where loaded runs came close; serial worst case 890 s. Fixed (`tests/CMakeLists.txt`).
2. Interchange at 105 s of a 110 s limit in the second gcc run: widened to 130. Fixed.
3. After the shard list became one list, a new case matching no named pattern falls into `rest` and runs (the coverage test no longer reports it as "in no shard", correct: it is not lost). A case dropped from a named shard only is still caught: mutation d below.
4. The only documented parallel command is `ctest -j 8` (CLAUDE.md line 8, docs/HANDOFF.md line 51). `tools/run_suite.mjs` (main, not in this stale worktree) runs the single exe serially (581 s under load) and does not call ctest: it was not changed (its record is signed and read by check_handin; "single-exe output must keep working"). Open for the main session, see STATUS.

## Pass 2
5. Coverage mutations run on copies of build/tests/shards.txt with the new generated lists: (a) vegetation shard dropped: "case in no shard" for its cases; (b) duplicate shard line: "case runs in two shards"; (d) seed 6 pattern dropped from the named shard only: "case in no shard: ... seed 6". Decoded names print `;` correctly. Real file: 446 cases, 446 slots.
6. Seed-1 case renamed to "... planar fuzz (...) seed 1", matching its siblings, so the shard pattern is uniform.

## Pass 3
7. Plain exe still 446 cases, 3490418 assertions, 2 failed (the known should_fail), rc 0 (`../roadworld-scratch/suitespeed_plain.log`).
8. Clean gcc build then `ctest -j 8` 8/8; MSVC Release clean build then `ctest -C Release -j 8` 8/8.

## Residual
- Seed 2 of the planar fuzz (about 70 s alone, 130-170 s under load) is the wall-time floor; cannot be sharded (sequential state). Residual only unfixable: 4 (run_suite.mjs is signed gate code outside this round's files; main session decision), floor of seed 2.
