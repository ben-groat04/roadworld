# Faults (own self-audit, engine/tooling round, no renders)

## Pass 1
1. Shard filter commas: doctest filters are comma separated, so a case named in a shard must contain no comma. The split cases had commas in their titles; renamed (semicolons and parentheses). Fixed; the coverage test would show a miss as an empty shard.
2. Case names hold `;` and `[`: CMake lists break on them in the coverage script. First run reported 354 false gaps. Fixed by encoding `; [ ]` before splitting lines (`tests/check_shards.cmake`).
3. Coverage check could pass vacuously: shown to fail on a dropped shard (354 "case in no shard") and on a duplicate (interchange case "runs in two shards").
4. Rest shard excludes by name patterns, so renaming a split case so that it no longer matches would move it into "rest" (still run, coverage still passes); acceptable, nothing is lost.

## Pass 2
5. Unbalanced shards: seed 2 of the planar fuzz dominates (70 s alone). Moved into its own shard, the other five seeds together; wall time still 108 s under load because seed 2 is the floor.
6. Running `sim_core_tests` by hand still runs everything (single-exe output for check_handin unchanged): checked.

## Pass 3
7. gates_lib `measureCtest` needs blocks >= registered tests and doctest cases >= 95 % of TEST_CASEs: 8 ctest blocks, 446 cases of 446 sources counted (433 plus 13 split cases): checked by running `node tools/check_handin.mjs`.

## Residual
- Seed 2 of the planar fuzz is about 70 s and cannot be sharded (sequential state); making the engine's full build cheaper is a separate round. Residual only unfixable: 5, cause named in SLOW_CASES.md.
