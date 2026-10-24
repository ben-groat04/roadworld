Auditor agent: a95563c2282724580
Verdict: accept
References opened: 6 of 6

## Files opened

CMakeLists.txt (root), tests/CMakeLists.txt (main checkout, old version, and the builder's version via git diff), docs/AGENT_CONTRACT.md items 8, 25, 26, tools/check_handin.mjs plus tools/gates_lib.mjs measureCtest (the part that reads a suite log), docs/QUEUE.md (suite follow-up, line 14), third_party/doctest/doctest.h (the sf / sfe / test-case filter options). Builder files, opened only after my fault list: STATUS.md, FAULTS.md, SLOW_CASES.md, INDEX.md, COMPARE.md. No images (no-visual round).

## Own fault list (written BEFORE opening the builder's FAULTS.md and STATUS.md)

1. The default command in CLAUDE.md and docs/HANDOFF.md (`ctest --test-dir build`) still runs the shards one after another: without `-j` the suite is the same ~430 s as before. Nothing in the build makes parallel the default, and no doc says "use -j".
2. Shard membership is spelled twice in tests/CMakeLists.txt (the named shards and the `rest` exclusion list). Drift is possible; only the coverage test guards it.
3. The first split case keeps the title "...several seeds" but now runs seed 1 only (world_cache planar fuzz). Misleading title.
4. The coverage script leaks its own list encoding into messages ("<SC>" in place of ";").
5. MSVC was not run by the builder (contract item 25): I ran it.
6. Every shard has the same 900 s timeout, so a serial `ctest` could take 7 x 900 s before it gives up. Contract item 26 says 15 minutes for a full suite.

## Faults, ranked worst first

1. (tests/CMakeLists.txt, CLAUDE.md line 8, docs/HANDOFF.md line 51) No default parallelism and no doc change. Agents following CLAUDE.md get no speedup (my plain exe run: 6 min 52 s; the sum of my shard times is 428 s). Fix: say `ctest --test-dir build -j 8` in CLAUDE.md, HANDOFF.md and the contract item 26 / make_brief text, or set a default (CTEST_PARALLEL_LEVEL in a preset or a `check` target).
2. (tests/CMakeLists.txt, ctest timeout) 900 s applies per shard, so serial total is bounded at 7 x 900 s, not the 900 s of item 26. Consider a per-shard limit near 300 s or a note that the 900 s is per shard.
3. (tests/test_world_cache.cpp, TEST_CASE "world_cache: fuzz, planar roads at least 15 m apart ... several seeds") title says several seeds, runs one. Rename (the builder kept it for the waiver guard; if the guard really reads a rename as a deletion, say so in the file).
4. (tests/check_shards.cmake) Error text shows `<SC>` for `;` in a case name. Cosmetic: decode before printing.
5. (tests/CMakeLists.txt) The rest-exclusion patterns duplicate the shard patterns. Build `rest` from the same list to remove the second place to edit.
6. (docs/progress/suitespeed/STATUS.md) Claims "MSVC not run" and "Clean build done as first build" which is honest; this audit ran MSVC (below). The builder's "116 s wall" and my 108 s agree.

No fault in the split itself.

## Builder's measuring tools checked against the data

MSVC (VS 18 2026, x64, Release), clean build of agent/suitespeed tip 523a9ce in C:\Users\bgbg0\Documents\Programming\roadworld-scratch\audit-suitespeed\build, `timeout 900 ctest -C Release -j 8`: 8 of 8 passed, 108.35 s wall. Machine load at start: CPU 73 %, 5 other sim_core_tests processes running (other agents); 37 % at the end. Per shard: coverage 0.5, roadtool_and_grading 31, rest 38, vegetation 58, fuzz_planar_others 62, interchange 64, timing_and_unrestricted 68, fuzz_planar_seed2 108 s. No time-out, no failed test.

Seed-split bodies: read the diff of test_world_cache.cpp, test_vegetation.cpp, test_road_tool.cpp. The loop header and closing brace are the only lines removed; the body (INFO, rng seed, steps, REQUIRE / CHECK lines) is byte-identical and now lives in `fuzz_planar`, `fuzz_unrestricted`, `veg_fuzz`, `roadindex_brute`, one TEST_CASE per old seed value (1-6, 11-14, 11-13, 1-4: the same seed sets). Nothing weaker; slightly stronger (a failure in one seed no longer hides the later seeds).

Equal assertions: the sharded run summed to 446 cases and 3,490,418 assertions (2 failed, the two known should_fail); the plain `sim_core_tests.exe` (no args, MSVC, 6 min 52 s, rc 0) printed 446 cases passed, assertions 3,490,418 | 3,490,416 passed | 2 failed. `--list-test-cases` lists 446. So the plain exe still runs all 446 and the shards add up to exactly the same assertions.

Coverage check: ran tests/check_shards.cmake against edited copies of build/tests/shards.txt. (a) drop the seed 6 pattern from fuzz_planar_others: FATAL "case in no shard: world_cache: planar fuzz ... seed 6". (b) drop the vegetation shard: 12 "case in no shard" lines. (c) add a duplicate shard on the interchange case: "case runs in two shards". Reasoning for a new TEST_CASE: in any file with no named shard it falls into `rest` (exclusion-based) and runs; in test_vegetation / test_road_tool / test_grading it joins that file's shard; a new case whose name matches an excluded pattern (e.g. "world_cache: planar fuzz ...") but no named pattern is reported as "case in no shard". A new case cannot be silently skipped. (I did not add a case and rebuild; the three mutations above exercise the same code path.)

check_handin / gates_lib: ran `measureCtest` from the builder's tools/gates_lib.mjs on a copy of my MSVC LastTest.log with the sources: tests 8, registered 8, cases 446, assertions 3490418, failed_assertions 2, failed_tests 0, crashed none. The sharded log is read correctly and the "single-exe output" path is unchanged.
