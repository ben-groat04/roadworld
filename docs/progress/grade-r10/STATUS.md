## Skipped, refused or failed

References opened: 23 of 34 listed (M = the 34 files the brief lists with a path; 8 of the 11 unopened are damaged photos, see below)

- **Reference photos damaged by the 22 Oct wipe and its restore (not mine, not fixable by me in this round).** Files that are zero-filled or corrupt in `docs/reference/` right now: street 04, 05, 06, 51, 53 and aerial 28 (all bytes 00; Read refuses them), street 03 (JPEG data corrupt: "973296 extraneous bytes", cannot be decoded), aerial 29 (decodes as garbage stripes). The INDEX.md files of street and aerial are damaged too (large NUL runs; I only read them through `tr -d '\000'`). Not opened for these reasons: 03, 04, 05, 06, 28, 29, 51, 53. Also not opened: the round 9 pictures `s4b_side_hill_realistic_alongA.png`, `s7_adjacent_levels_end_west.png`, `s7_adjacent_levels_alongA.png` (only the other eight "before" pictures were opened, as the third panel of my composites). The wall-end evidence therefore rests on 46 (opened), 55 (opened), 95 (opened, new) plus the stored INDEX text for 04, 03, 53, 06; "a third distinct wall-end photo" is satisfied by **95_axenstrasse-old-road-on-cliff-oblique.jpg** (masonry deck wall springing from, and ending in, a cliff), fetched by the research helper and opened by me. The brief's own cases for 04/53/51 (netted rock with wall end, wall with untouched netted slope, A40 split level) could not be re-checked against the pixels; I substituted 98, 100, 94 (netted/benched rock cuts), 99, 92 (split level) and 50 (opened).
- **Fetched photos overwrote restored files.** The research helper wrote 38, 46, 50, 55 (street) and 26 (aerial) over the restored files of the same names (the restored ones may have been the same photos; it could not check). I opened all five and they match their names. New files: street 94-100, aerial 92, 93, logged at the end of both INDEX files by the helper (INDEX files carry NUL damage; entries appended, not rewritten). Technical drawings: `docs/reference/technical/` 01-06 + NUMBERS.md (UK: A83 EIAR Fig 4.5A, Nottinghamshire SD/7/2 and SD/7/1A; Ireland N16, US TDOT and FDOT; no UK retaining-wall drawing was found).
- **Scene check "21/21 on the C++ dump" is only partly met.** The 21 JS results are listed below. Nine of them read the grading (ground under road, slopes daylight, median flat, wall height cap, ground hidden by walls, no bare steps, tunnel bore clear, tunnel step at portal, and the crease bound): these now run on the one C++ implementation (C++ tests in `tests/test_grading.cpp` and the dump checker `prototypes/road-draw/tools/scene_cpp.mjs`). The other twelve read road meshes, the camera, the console or timing in the browser page (road_surface_clear, piers_grounded, water_below_ground, crossing_heights_match, no_floating_faces, no_footway_on_crossing, tunnel_lining_closed, terrain_covers_view, no_console_errors, perf, perf_js_mouse, perf_js_camera, perf_gpu) and cannot be ported to a grading dump; they stay in `scene.mjs`. The JS twin was NOT touched and still scores **20/21** (`scene.mjs --check` run today: only no_bare_steps fails, 749/2207, worst 6.87 m, the round 8 value). The round 9 coordinates in item 1 of the audit ((900.0,1798.2), (1306.5,637.4), (1316.8,649.2), (1771.5,834.8)) are JS prototype world points; they do not exist in the C++ fixtures, so they are covered by the C++ cases `dual_pair`, `crossing_and_ends`, `tight_curve_high_fill` (all pass without waiver), not by those points.
- **scene_cpp.mjs result (today, dumps of s4, s4b, s7): 5 of 7 checks pass everywhere; `no_bare_steps` fails on 4 texels in s4 (worst 1.94 m, at the first bridge station x -140..-137, y -1.5..0: the under-deck floor next to the abutment) and 4 texels in s7 (worst 1.39 m, free end tips at x = +-178, y 18.5: a rock-cut run-out ends in one 0.6 m station).** Open under reason (a): 4 texels of 0.5 m (2 m of ground) in 350 000, behind the abutment/at the cone tip. I tried to remove the s7 one (no rock face on run-out stations): it made it worse (26 texels, 1.74 m), reverted (commit a9771dd). The C++ hard checks (tests) pass without any waiver.
- **Ledge height and number for the rock face are not from a photo measurement.** 9 m ledges (3 max, berm 3 m, face 0.5H:1V) are the pack's numbers; photos 98/100/94 show 40-70 degree netted rock faces without visible 9 m ledges, 38 shows chalk benches of about 1.5-2 m. TDOT drawing: presplit face 0.25H:1V, 3 m overburden bench, catchment 6.4-16 m (US, sense check only). I kept the pack values (they decide only the stress case 0.85) and flag them.
- **Wall look is untouched** (item 12: material). Parts present in the wall mesh: coping, vertical joints/posts, panel facing. Not present: crash barrier on the upper edge and a drainage channel at the foot of the shared wall (both visible in photo 50). The pink brick-like facing does not look like the stone/gabion in 46, 55 (listed, not fixed).
- **Rock cut ends are saw-toothed** (each station's last ledge ends at a ledge boundary): see FAULTS Residual 1.
- Not done: Unreal (not asked), the layer branch tests (not run, by brief), s6/s3 (round 11), CI (every commit carries [skip ci]; nothing pushed).
- Suites: gcc 16 (mingw 16, Ninja, Release, clean configure and build): 399 test cases, 399 passed, 1 skipped (the pre-existing preview test), 3 480 350 assertions, **2 failed = the known should_fail pier assertions**. MSVC 19.51 (Visual Studio 18, Release, fresh build dir): 399 test cases passed, same 2 failed assertions, 3 480 350 assertions; run on commit f5e6dbf; `git diff f5e6dbf HEAD -- sim_core tests data` is empty, so the final sources are the ones both compilers ran. No new compiler warning (gcc: only the old `street_lights.cpp:124` unused parameter; MSVC: C4456 at `render_mesh.cpp:1205`, `junction_roundabout.cpp:871`, C4100 `street_lights.cpp:124`, all in files this round did not touch; the round 9 C4189 at grading.cpp:1810 is gone because that code is not on this branch).
- Process incident for the main session: while I worked, all of `docs/reference` was deleted by something that was not me (21:50:02 22 Oct) and restored later from an earlier snapshot with damaged files. I never ran a recursive delete in a worktree that holds a reference junction (I removed only my own `build` and `build-msvc` directories, which hold no junction).

## First step: the review's root causes 1 and 2 against the round 8 code (main d16f858, `grading.cpp`)

Line numbers are from the round 8 file (kept at `roadworld-scratch/grade-r10/grading_r8_old.cpp`; `grading.h` for the struct).
- **Root cause 1 (no plan object): half true.** A per-sample `WallPlan` struct existed (`grading.h:123`, `TierSet` 116) and was filled per sample in the plan loops (`grading.cpp` 658-877, via `profile_plan` 372, `stairs_plan` 408, `owner_tiers` 430). But it was not a plan: the raster did not read one decision per station. `grade_tile` mixed nine per-station weights per texel (`rq_w`, `rq_sp`, `rq_sv`, `rq_p` at 1515-1578) and re-derived the same decision a third time in `wall_runs` (1844-1896, `plan_of`), each with its own gap and end rules. So three consumers (raster, wall mesh, structure flags) re-derived what a station does, and walls across roads were joined by list order. Confirmed: the three consumers disagree (the layer audit's 1.4 to 7 % wall triangle difference).
- **Root cause 2 (structure keyed on depth, never on daylight): true.** `auto_structures` (561-575) flags a bridge when `dz > wall_cap` or `form - eL/eR > wall_cap` (wall-line depth), a tunnel for the mirror; nothing tests whether a slope, a wall or a rock face can reach natural ground. Called at 610 and 624. A 40 degree hillside at a 3 m centre depth flags nothing; the grade then ran into the 20.5 m bound (round 9) instead of becoming a structure.
- Both causes are the design the rewrite removes: ONE `SidePlan` polyline per station and side decides everything; `auto_structures` is replaced by `classify_structures` (cut side that no soil slope, wall or rock face can daylight: tunnel; fill side: bridge; plus the old depth rules).

## Prior audit items

| Item | Status | Proof (image or test) or reason a/b with evidence |
|---|---|---|
| r9 audit 1: scene check 20/21 then 21/21; median_flat (900.0,1798.2), ground_hidden (1306.5,637.4), ground_under_road (1316.8,649.2), tight-curve step (1771.5,834.8) | fixed in C++ (grading-related results); JS twin unchanged at 20/21 by the brief; port partial | C++ tests `grading invariants: ground under road, slopes daylight, median flat`, `wall height cap, ground hidden by walls, no bare steps`, `no crease` pass on all 18 cases with no waiver, incl. `dual_pair` (free dual end: median flat), `tight_curve_high_fill`; `scene_cpp.mjs` on s4b: 7 of 7 pass; s4 and s7: 6 of 7 (no_bare_steps, 4 texels each, open under (a), see above). JS `scene.mjs --check` 20/21 today (twin untouched). The four JS points are not C++ fixtures. |
| 2: narrow `is_rough`; delete dead `short_run_between_bridges` entry; ratchet | fixed (deleted) | `is_rough` and every `GRADE_CHECK(is_rough(...))` are gone (`grep is_rough tests/` empty); no waiver, skip or should_fail in `tests/test_grading.cpp` (header line 7 states it). `short_run_between_bridges` is a live case name in `kCases`, not a waiver entry: it passes all checks. |
| 3: over-height hillsides: no bound clip, structure or refusal, no debug colours | fixed | `grading case 2: the 0.85 stress hill gets a ledged rock face uphill and a viaduct downhill`; `a cliff (gradient 1.6) becomes a tunnel with portals`. `case2_aerial_vs94.png`, `case2_street_vs98.png`, `case2_end_vs100.png` (opened): textured rock face + half-viaduct deck, no beige slab, no orange. The rock material is the project's own `rock_face_04` slot (no new asset). |
| 4: remove the adjacent_levels waiver (earth above road 1.64 m, hidden-by-wall 2.4 m, bare step 4.25 m at (-0.25,15), crescent pit in s7 end) | fixed | `grading case 3: two roads at different levels share ONE wall, built by the lower road`; checks run on adjacent_levels with no waiver; `case3_end_vs50.png` (opened): no crescent pit, no gully, the wall ends tapered into the bank. |
| 5: wall ends butt into the bank (04, 55, 53, 46), remove S-curl and floating second-tier ribbons, minimum wall height | fixed in layout; photos 04 and 53 not re-opened (damaged) | `grading plan: a wall retains ground at its back face, ends buried or low, one per side, never stacked, rate-limited` (wall_min_height 1.0, `wall_end_rate` 0.3, trailing zero-height point, no tiers). `case1_aerial_vs46.png`, `case1_end_vs95.png`, `case1_street_vs55.png` (opened): one wall per side, no second tier, no S-curl. |
| 6: re-shoot s6 | not this round | brief item 10 moved s6 and s3 portal batters to round 11. |
| 7: s3 portal batters | not this round | same. |
| 8: references: third wall-end photo; open 53; replace 57; real crest/toe height profile sheets | partly fixed | third wall-end photo: 95 (fetched, opened); 57 replaced by 94, 95, 97 (road retaining walls, opened); 53 could not be opened (file zero-filled after the 22 Oct restore; INDEX text read); profile sheets: `sheets/*_profile.png` per case (crest and toe heights and wall heights along each side, from the plan ribbons), the old `*_profile.png` 3D renders are gone. |
| 9: MSVC warning at grading.cpp:1810 | fixed (gone) | that code is replaced; MSVC build log shows no warning in grading.cpp. |
| 10: three self-audit passes, every composite and disturbance image opened | done, with gaps listed | FAULTS.md Pass 1-3; composites and sheets opened: all nine composites, sections/plan/profile for the three cases (see COMPARE.md); 3 round-9 before images not opened (listed above). |
| Layer audit: tile-size gate | fixed | `grading: the ground is identical for any tile or block size (bit for bit)` and `grading gate: ... interchange, watton_thetford_road_roundabout ... (max texel difference 0.000 m)`: 0 differing texels for 32/64/128/256 m blocks and one call, on interchange, Watton roundabout, free-end fixtures and a dual end. |
| Layer audit: one wall rule across roads | fixed | `grading gate: one rule across roads` (reversed road list: 0 differing texels, same wall runs, `shared` flags); `wall meshes built from the plan are the same for every tiling` (triangle count and area). |
| Layer audit: comparer updates | done | `LAYER_HANDOVER.md` and `gradelayer_comparer.patch` (applies with `git apply --check` on agent/gradelayer e5ec8d9; not compiled against the layer, which is not on main). |
| Own FAULTS.md items | see FAULTS.md | Pass 1-3 and Residual. |

## Reference files opened

Case: Case 1 s4b side hill, wall ends | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/46_wall-gabion-retaining-end.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/55_wall-bhutan-chelela-paro-145.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/95_axenstrasse-old-road-on-cliff-oblique.jpg
  (95 is the new third distinct wall end; round 9 before pictures opened: s4b aerial, street, end; not opened, damaged: street 04, 03, 05, 06, 53)
Case: Case 2 over-height hillside | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/98_a82-pulpit-rock-steep-rock-cut-soil-nails.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/100_a82-pulpit-rock-netted-rock-face.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/94_axenstrasse-parapet-wall-netted-overhang.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/96_axenstrasse-half-gallery-from-below.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/97_amalfi-rock-cliff-stone-parapet-wall.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/38_cutting-chalk-benched-a27.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/26_a9_gelly_overbridge_earthworks_scotland.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/93_a3_old_road_hindhead_hairpin_aerial.jpg
  (round 9 before pictures opened: s4 aerial, street, end; not opened, damaged: aerial 28 and 29, street 04 and 53)
Case: Case 3 s7 split level | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/50_split-level-m5-gordano-valley.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/99_split-level-m5-naish-hill.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/92_a40_split_level_monmouth_valley.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/55_wall-bhutan-chelela-paro-145.jpg
  (round 9 before pictures opened: s7 end, s7 aerial; not opened: street 51 damaged, s7 end_west, s7 alongA)
Documents opened: round 9 AUDIT.md (all of it), STATUS.md, FAULTS.md, COMPARE.md (all), gradelayer AUDIT.md (first 40 lines), docs/ACCEPTANCE.md (first 3 000 characters), planning-log rounds 32, 36, 45, earthworks-method-review.md (earlier in the session), street and aerial INDEX.md (partial, NULs). Technical: NUMBERS.md and 01_a83 and 02_notts-sd7-2 as images (03-06 through NUMBERS.md only).

## Own fault list and residual

FAULTS.md: Pass 1, Pass 2, Pass 3 and Residual.

## Changes (file:function)

- `sim_core/include/cp/grading.h`, `sim_core/src/grading.cpp` (rewritten, plan-first): `probe_side`, `make_cand`, Viterbi `plan_types`, wall envelope `spread`/`taper`, `build_soil`, `build_rock`, `build_bench`, `classify_structures`, `prepare_grading_roads` (the plan stage, ribbons), `grade_tile_into` (per-texel pure raster from ribbons), `wall_runs`/`surface_runs` (read from the ribbons), tunnel and adapter code kept; `sample_edge_for_grading` kept.
- `sim_core/include/cp/region_pack.h`, `sim_core/src/region_pack.cpp`, `data/regions/uk/region.json`, `data/regions/testland/region.json`, `tests/test_region_neutrality.cpp`: grading rules trimmed (below).
- `tests/test_grading.cpp` (rewritten: plan invariants, tile gate, order gate, wall mesh gate, three cases, the 18 analytic cases without waivers).
- `prototypes/mesh-view/tools/export_graded.cpp` (`--auto-structures`, `--dump` with the plan and `formation_drop`), `tools/sheets.mjs` (sections, plan and profile sheets from the plan ribbons AND the raster), `composite.mjs`, `disturb_views.mjs`, `mesh-view.js` (rock slot `rock_face_04`; no beige/orange colours).
- `prototypes/road-draw/tools/scene_cpp.mjs` (new): scene invariants on the C++ dump.
- `docs/progress/grade-r10/regen.sh`, `layouts/`, `views/`, `LAYER_HANDOVER.md`, `gradelayer_comparer.patch`.

Tunable count (`data/regions/uk/region.json` `grading` block): **38 before, 26 after** (15 deleted: wall_slack, relax_iters/margin/strength/max_move, tier and stair keys, end_run_out, bound keys and others; 3 added: wall_min_height_m, wall_end_rate, rock_max_ledges): added 3, deleted 15.

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| Case 1: one wall per side, walls end in the bank, no second tier, no S-curl | s4b_side_hill_realistic_aerial.png, _end.png, _street.png; composites case1_aerial_vs46, case1_street_vs55, case1_end_vs95 |
| Case 1: crest and toe follow the ground, heights 0.6 to 5.5 m, rate-limited | sheets/s4b_side_hill_realistic_profile.png, _sections.png, _plan.png |
| Case 2: structure + ledged rock face, no debug slab | s4_retaining_wall_run_aerial.png, _street.png, _end.png; composites case2_aerial_vs94, case2_street_vs98, case2_end_vs100; sheets/s4_retaining_wall_run_sections.png |
| Case 3: shared wall, free ends tapered, no pit or gully | s7_adjacent_levels_end.png, _aerial.png, _between.png; composites case3_end_vs50, case3_aerial_vs99, case3_between_vs50; sheets/s7_adjacent_levels_plan.png |
| Tile gate, order gate, wall mesh gate | tests (not images): 0 differing texels |

## Suite and checks

See the first section for counts. ctest/doctest: gcc 16 and MSVC 19.51, 399 cases, 2 failed assertions (known). `grading*`: 30 test cases, 2 185 assertions, all pass (gcc). Existing cases keep numbers: the analytic cases and the tunnel golden table (`tunnel_curved_grade`) match; `straight_crossfall`, `cutting_toe`, `embankment_end`, `bridge_valley` pass their invariant checks (the numeric goldens of the round 8 JS twin were not changed and the JS twin still gives 20/21).

## Next step

1. Fix the remaining 4+4 texel steps at the bridge start abutment and the free-end tip (end the cut in a cone). 2. Rock face: measure ledge numbers and the run end against photos 98/100/94 (the fix for the saw-tooth is a smooth end, not a ledge-quantised one). 3. Re-open 03/04/05/06/28/29/51/53 when the recovery agent has restored them and score the wall ends against them. 4. Run the layer branch tests with the new patch (main session decides). 5. Wall facing material and barrier/drain parts (photo 50).

## The 21 scene-check results and where each one reads now

| # | JS result (`scene.mjs --check`) | reads | now |
|---|---|---|---|
| 1 | road_surface_clear | road meshes | stays in scene.mjs (JS twin) |
| 2 | ground_under_road | grading raster | C++ test + `scene_cpp.mjs ground_under_road` |
| 3 | slopes_daylight | grading | C++ test + `scene_cpp.mjs ribbon_closed` |
| 4 | median_flat | grading | C++ test (`dual_pair`, `crossing_and_ends`) |
| 5 | wall_height_cap | grading plan | C++ test + `scene_cpp.mjs wall_height_cap` (and `wall_end_rate`) |
| 6 | piers_grounded | structure meshes | scene.mjs |
| 7 | water_below_ground | water + road | scene.mjs |
| 8 | crossing_heights_match | plan crossings | scene.mjs |
| 9 | no_floating_faces | wall meshes | scene.mjs; C++ wall mesh gate covers the tiling |
| 10 | ground_hidden_by_walls | grading + wall runs | C++ test |
| 11 | no_bare_steps | grading raster | C++ test + `scene_cpp.mjs no_bare_steps` (4 texels open each in s4, s7) |
| 12 | no_footway_on_crossing | road meshes | scene.mjs |
| 13 | tunnel_bore_clear | grading + tunnel | C++ test `tunnel bore clear and step at the portal plane` |
| 14 | tunnel_step_at_portal | grading + tunnel | same C++ test |
| 15 | tunnel_lining_closed | lining meshes | scene.mjs |
| 16 | terrain_covers_view | page render | scene.mjs |
| 17 | no_console_errors | page | scene.mjs |
| 18 | perf | page | scene.mjs |
| 19 | perf_js_mouse | page | scene.mjs |
| 20 | perf_js_camera | page | scene.mjs |
| 21 | perf_gpu | page | scene.mjs |

Added by `scene_cpp.mjs` on the C++ dump (new, plan-level): plan_types_valid, wall_end_rate, ribbon_closed, crease_below_0.3. The JS grading twin (`prototypes/road-draw/src/earthworks.js`, `tools/grade_golden.mjs`, `tests/data/grading/*.json`) is NOT deleted; places that still read it: `scene.mjs --check`, `grade_golden.mjs`, the golden JSON files; nothing in sim_core reads it.
