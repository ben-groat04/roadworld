# Slow cases of the sim_core suite (measured 24 Oct 2026, gcc Release, one process, 3 other agents' test runs on the machine)

Serial run of the whole exe: 391 s for 433 cases (`sim_core_tests -r=xml -d`). Total by file: test_world_cache 272 s, test_vegetation 44 s, test_road_tool 27 s, test_grading 18 s, test_world 9 s, test_render_mesh 9 s, everything else under 4 s each.

| Seconds | Case | Cause |
|---|---|---|
| 164 (six seeds; seed 2 alone 70 to 140, seed 1 39, seeds 3 to 6 5 to 10) | world_cache: planar fuzz | `matches_fresh` does an incremental update AND a full `rebuild_all` after each of 40 steps per seed. Cost follows total road length: seed 2 grows a network of 16 edges with 2809 m of road (1 to 3 s per step for update and for the fresh build each), seed 6 has 90 m (0.1 s per step). About 1 s per 1000 m of road per full build, so a long random road is the whole cost. Not a hang. |
| 53 | world_cache: interchange layout with merges, bridge and roundabout; ring edits and undo | Same: many `matches_fresh` full rebuilds on the largest layout. One case, cannot be split further. |
| 26 | world_cache: fuzz without the planarity restriction (4 seeds, now 4 cases) | Same cause, shorter networks. |
| 24 | world_cache: timing, incremental update vs full rebuild | Builds a 12x12 grid and 8 full rebuilds on purpose (it measures). |
| 25 | vegetation: fuzz (3 seeds, now 3 cases) | Incremental vs full comparison per step. |
| 15 | vegetation: incremental update equals a full rebuild after scripted edits | Same. |
| 25 | RoadIndex: nearest point / node / end against brute force (4 seeds, now 4 cases) | The brute force samples every edge every 0.02 m for 200 queries per seed: about 10^6 point evaluations per query batch. |
| 9 | grading invariants: no crease | Texel scan of graded tiles. |

Engine finding (not fixed, outside this round): a full world_cache build costs about 1 s per km of road, so a full rebuild of a 20 km map is tens of seconds. The tests only expose it.

Split cases keep their old name for the first seed (the waiver guard reads a rename as a deletion); the other seeds are new cases named "... seed N".

## After this round
`ctest --test-dir build -j 8`: 8 ctest tests (7 shards plus the coverage check), 108 to 116 s wall with 2 other test runs on the machine (24 Oct 10:00 local), longest shard fuzz_planar_seed2 (108 s under load; about 70 s alone). Shard seconds in that run: rest 58, roadtool_and_grading 62, interchange 72, fuzz_planar_others 72, vegetation 74, timing_and_unrestricted 83, fuzz_planar_seed2 108.
Floor: the single case "planar fuzz seed 2" cannot be split (its steps depend on each other), so the suite cannot go below about 70 s without making that case cheaper.
