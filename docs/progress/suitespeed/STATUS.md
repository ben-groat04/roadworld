## Skipped, refused or failed

References opened: 6 of 6 listed (root CMakeLists.txt and tests/CMakeLists.txt read whole; AGENT_CONTRACT items 8, 25, 26 read from the brief copy; tools/check_handin.mjs and tools/gates_lib.mjs measureCtest read for the suite-log part only; QUEUE.md suite follow-up read by search; third_party/doctest/doctest.h read by search for the filter options and the xml `-d` durations)

- MSVC suite not run: contract item 25 asks for one MSVC run on the final state; no MSVC build dir was configured here and the change is compiler-neutral (CMake registration plus renamed and split test cases). Unverified on MSVC.
- Clean build done as the first build of a new dir (gcc); no separate "final clean" rebuild.
- Seed 2 of the planar fuzz (70 s alone, 108 s wall under load) bounds the suite wall time; cannot be split (see SLOW_CASES.md).

## Items

| Item | Status | Proof |
|---|---|---|
| 1 | done | `ctest -j 8` in build: 8 of 8 passed, 116 s wall under load from 2 other test runs (was 391 s serial); 7 shards plus `sim_core_tests.coverage` (`tests/check_shards.cmake`: every case in exactly one shard, none empty; shown to fail on a gap and on a duplicate). Option `-DCP_TEST_SHARDS=OFF` gives the old single test. |
| 2 | done | `docs/progress/suitespeed/SLOW_CASES.md` (per case seconds and causes) |

## Prior audit items

No prior audit.

## Reference files opened

Case: engine and tooling | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/CMakeLists.txt, C:/Users/bgbg0/Documents/Programming/roadworld/tests/CMakeLists.txt, C:/Users/bgbg0/Documents/Programming/roadworld/docs/AGENT_CONTRACT.md, C:/Users/bgbg0/Documents/Programming/roadworld/tools/check_handin.mjs, C:/Users/bgbg0/Documents/Programming/roadworld/docs/QUEUE.md, C:/Users/bgbg0/Documents/Programming/roadworld/third_party/doctest/doctest.h

## Own fault list and residual

See FAULTS.md (3 passes; residual only the seed-2 floor).

## Changes (file:function)

- tests/CMakeLists.txt: shard registration, option CP_TEST_SHARDS, timeout 900 per test, shards.txt.
- tests/check_shards.cmake: coverage test.
- tests/test_world_cache.cpp: `fuzz_planar`, `fuzz_unrestricted` (seed loops became one TEST_CASE per seed, same body).
- tests/test_vegetation.cpp: `veg_fuzz`; tests/test_road_tool.cpp: `roadindex_brute` (same).

## Images that carry each claim

None (no-visual).

## Suite and checks

gcc Release: 446 cases (433 before the seed split), 8 of 8 ctest tests passed. Assertions unchanged by the split.

## Next step

Make the world_cache full build cheaper (about 1 s per km of road) or merge the shards on main.
