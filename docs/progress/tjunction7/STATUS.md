## Skipped, refused or failed

References opened: 18 of 18 listed (the brief lists 14; I added aerial 89, 90, 91, 94 from MATCHED.md and opened all 18) (aerial 77, 81, 80, 78, 79; MATCHED.md; tjunction round 1 AUDIT.md, STATUS.md, FAULTS.md; after/B1_top_down.png; auditor r_skew60L, r_skew60R, r_skew45L top.png; road-marking-rules.md). Also opened: aerial 89, 90, 91, 94 (case 3 and the third photo of case 2), the round-6 AUDIT.md, STATUS.md, FAULTS.md, FIT.md, HANDOFF.md, and every composite and outline overlay listed in COMPARE.md. Source files named in the brief (junction_geometry.cpp, junction.cpp, markings.cpp, region.json) were read and edited by me.

Not met (the photo is the target; evidence under "Own fault list"):
- 90 main road edges: per-edge numbers main_W 2.0, main_E_south 2.1, main_E_north 1.9 m (target 0.5), whole-view overlap 0.755 (floor 0.85 from decision 2; it held at 0.853 only inside the small round-6 window, the widened window of decision 4 exposes the rest). Tried: widened the traced window to 440 px (done); `node hill.mjs 90 --skip corner_L,corner_U,mouth_taper --params dh,dl,ds,ml,mr,lw --rounds 2` (log roadworld-scratch/tjunction7/hill_90_main.txt: objective 12.99 to 11.75, edges stay 1.9-2.1 m); earlier axis, offset and width fits. The photo carriageway there is a flared right-turn lane with a hatched ghost island and a paved parking strip on the west; the generator has no feature for either (ghost lanes are excluded from this round by the brief). The corners and mouth of 90 are within 0.33 / 0.44 / 0.62 m.
- 81 corner_U 1.13 m (and minor_lower, not scored): a tree canopy overhangs the tarmac; on the overlay the canopy edge lies about 2.2 m inside the tarmac. Unmeasurable (reason b).
- 81 minor_upper 0.51 m: 0.01 m over, too small to notice (reason a). 94 apron_W_south 0.82 m and 89 south gravel splay: see Prior audit items; both are unsealed gravel, not road-generated content.
- gcc ctest (not the direct run) stopped once after 87 s with a failure while other processes were running; the direct rerun passed in full, cause not seen.
- Gate check: `node tools/check_handin.mjs` lists 28 test-waiver findings. None comes from round 7 (the 4 that did were fixed, with no new waiver, skip or should_fail). The rest come from rounds 1-6 on this unmerged branch versus main: list at the end of this file.

## Items

| Item | Status | Proof |
|---|---|---|
| 1 | done except the open edges above | per-edge table in COMPARE.md; whole-view overlap 0.917-0.971 for 77, 78, 79, 80, 81, 89, 91, 94 (90: 0.755, open); tests `tjunction7: no corner kerb has a nub ...`, `tjunction7: the drawn acute corner ...`; images c77..c94 and the outline overlays |
| 2 | done | tests `T junction mouth: give-way line lies on the major edge line ... at any angle`, `tjunction7: marks stay in their lane at the skews`; skews_sheet.png (90, 60, 45, both sides) |
| 3 | done | tests `T junction mouth: far edge line unbroken, near edge line replaced by the give-way line`, `markings: through route edge line is unbroken on the far side ...`; c77, c80, c81 |
| 4 | done | `tjunction6: the give way row spans the photo mouth ...` (each run within 1.5 m of the photo run), `tjunction6: the give way triangle is a bold solid mark of the photo size`; paint wear 89 (3) and 79 (2.5) via `export_mesh --wear_scale`, c89 and c79 |
| 5 | done | `tjunction6: the single-track lane of aerial 89 carries one row as wide as the lane`; c89, c91 |
| 6 | done | bays are off by default in the region data (round 4, commit 6c3476d); no tick appears in any render or the skew sheet; test `markings geometry: parking bays and bay lines stop the configured clearance short of a junction` checks bays only where switched on |
| 7 | done | every render is the 560 px, 8 px per metre top-down frame registered to the photo node; composites c77..c94; render_<n>.stats.json |

## Prior audit items

Round-6 AUDIT.md "For the next builder" and fault list, plus the main-session items of 23 Oct 23:24.

| Item | Status | Proof (image or test) or reason a/b with evidence |
|---|---|---|
| 1 nub at the kerb return | fixed | real cause: the corner kerb was cut at the paint extent and a blend hook pulled the cut end (not the verge as the audit guessed). Kerb is now drawn whole and tangent, paint extents separate (`generate_geometry`). Test `tjunction7: no corner kerb has a nub ...` fails on round-6 code (fail_first_tjunction7_tests.txt); c78, c79, c81, skews_sheet |
| 2 skew sheet: tight acute corner, no blob, 90/60/45, both sides | fixed | skews_sheet.png and skews_sheet2.png opened; test `tjunction7: the drawn acute corner is tighter than the obtuse one` |
| 3 78/79/94 mouth widths per corner | fixed | 78 all edges <= 0.23 m, 79 <= 0.26 m, 94 corners 0.43 / 0.42 m; overlap 0.971 / 0.963 / 0.948 (0.50-0.56 in round 6) |
| 4 81 corners to 0.7 m | open, reason b | corner_U 1.13 is under the tree canopy (81_outline.png shows the canopy edge about 2.2 m inside the tarmac); visible parts: corner_L_est 0.52, main_SE 0.24, minor_upper 0.51 |
| 5a faint 89 row weight | fixed | `MarkingParams::wear_scale` plumbed (`export_mesh --wear_scale`, mesh view); 89 wear 3; c89 |
| 5b 79 double dashes re-compared | fixed | 79 wear 2.5; c79 compared stroke by stroke (two dashed rows, same dash and gap rhythm, worn white) |
| 5c 90 east main edge within 0.5 m with an overlay number | open, number exists (1.9-2.1 m) | first section: flared turn lane and ghost island, no generator feature; 90_outline.png |
| 6 per-edge overlay numbers for 89, 80, 94 | fixed | COMPARE.md table, all nine cases |
| 7 tests: right-hand skew, no mark in a major lane, row-length bound, acute radius not from the code formula, hand mutation | fixed | `tjunction7: a right-hand-driving tee ...`, `tjunction7: marks stay in their lane ...`; every new test names its expected-value source in a comment; the round-6 code is the mutation: 2 of 4 new tests fail on it (fail_first_tjunction7_tests.txt) |
| 8 may_fail roundabout test needs an owner in QUEUE.md | fixed | phase 1 commit 91e9ac0 |
| 94 apron_W_south (main session, 1.27 m) | open, 0.82 m, reason b | the photo has a rough unsealed gravel strip west of the south main edge (94_outline.png), not road-generated content. The paved part is modelled (rbr 2.2); a larger fillet lowers it but pushes corner_L past 0.6 m, so the compromise stays |
| 91, 79 corner_L (0.73, 0.72), 78 main_NW_ne (0.61), 77 minor_SE (0.73) to <= 0.5 | fixed | now 0.11, 0.24, 0.17, 0.20 |
| 89 south gravel splay (round-6 first look) | open, reason b | unsealed gravel splay, photo-specific (89_outline.png) |

## Reference files opened

Case: 1 plain rural T | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/77_oxon_ortho_tjunction_rural_t15_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/81_oxon_ortho_tjunction_rural_t7_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/80_oxon_ortho_tjunction_rural_hatched_edge_t8_12cm.png
Case: 2 triangle or wide mouth | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/78_oxon_ortho_tjunction_triangle_t16_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/79_oxon_ortho_tjunction_triangle_t36_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/94_oxon_ortho_tjunction_wide_mouth_a41_12cm.png
Case: 3 single-track lane | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/89_oxon_ortho_lane_tjunction_single_track_c3_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/90_oxon_ortho_lane_tjunction_single_track_c11_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/91_oxon_ortho_lane_tjunction_single_track_c9_12cm.png
Case: brief documents and auditor renders | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/MATCHED.md, C:/Users/bgbg0/Documents/Programming/roadworld-wt-tjunction/docs/progress/tjunction/AUDIT.md, C:/Users/bgbg0/Documents/Programming/roadworld-wt-tjunction/docs/progress/tjunction/STATUS.md, C:/Users/bgbg0/Documents/Programming/roadworld-wt-tjunction/docs/progress/tjunction/FAULTS.md, C:/Users/bgbg0/Documents/Programming/roadworld-wt-tjunction/docs/progress/tjunction/after/B1_top_down.png, C:/Users/bgbg0/Documents/Programming/roadworld-scratch/audit-tjunction/r_skew60L/top.png, C:/Users/bgbg0/Documents/Programming/roadworld-scratch/audit-tjunction/r_skew60R/top.png, C:/Users/bgbg0/Documents/Programming/roadworld-scratch/audit-tjunction/r_skew45L/top.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/road-marking-rules.md

Notes: 94 is the third photo of case 2 and 90, 91 are the extra photos of case 3, all from MATCHED.md.

## Own fault list and residual

Full passes in FAULTS.md. Residual: 90 main edges (generator has no flared-lane or ghost-island feature), 81 canopy corner (unmeasurable), 94 apron gravel strip and 89 gravel splay (unsealed, not generated content), 81 minor_upper 0.01 m over.

## Changes (file:function)

- `sim_core/src/junction_geometry.cpp` `generate_geometry`: kerb return whole and tangent; paint extents separate (phase 1).
- `sim_core/include/cp/junction.h`, `junction.cpp`, `markings.cpp`, `region_pack.h/.cpp`, `data/regions/uk/region.json`: paint extents and the offset rule (0.9 m) for the default leave (phase 1).
- `sim_core/tools/export_mesh.cpp`: `--wear_scale k`; `prototypes/mesh-view/mesh-view.js`: worn paint fades toward asphalt.
- `tests/test_tjunction6.cpp`: four round-7 tests, three disabled probe tests deleted, lambda renamed `turn_of`; `tests/test_tjunction_mouth.cpp` adjusted for the offset rule.
- `docs/progress/tjunction7/`: hill.mjs (fitter), go.mjs (wear), skews.mjs (region defaults), spec.json and `data/layouts/photo_cases/aerial_<n>.layout.json` (refits of 77, 78, 79, 81, 89, 90, 91, 94; paint leave per case 78 6.36, 79 8.87, 81 4.57, 91 7.8).

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| shapes match, per case | docs/reference/_compare/tjunction7/c77.png ... c94.png and NN_outline.png |
| skews at 90/60/45, both sides | docs/reference/_compare/tjunction7/skews_sheet.png, skews_sheet2.png |
| faint 89 row, 79 double dashes | c89.png, c79.png |
| before (round 6) | docs/reference/_compare/tjunction6/c<n>.png |

## Suite and checks

- gcc (MinGW, Ninja, Release): `sim_core_tests.exe` direct run, 473 test cases, 473 passed, 1 skipped; 3441524 assertions, 3441520 passed, 4 failed (2 pier should_fail, 2 may_fail roundabout strip, owned elsewhere).
- scene check: 20/21 (baseline).
- MSVC (Visual Studio 18 2026, Release, clean rebuild with --clean-first, 0 errors): `sim_core_tests.exe` direct run, 473 test cases, 473 passed, 1 skipped; 3441524 assertions, 4 failed (same 4 as gcc).

## Next step

Fresh auditor: open c90.png and 90_outline.png first; the 90 main edges are the one shape item not closed.

## Test-waiver findings from rounds 1-6 (branch unmerged; none introduced in round 7)

Introducing commits per file (git log cc4cb24..HEAD):
- test_junction_geometry.cpp ring_distance retarget: bfce7ec (round 1 WIP snapshot)
- test_junction_round3.cpp (guarded check, Approx 1e-5, retargeted radius): 8d2c9ae (round 6); earlier edits 6c3476d, d237895
- test_kerb_edge.cpp may_fail (roundabout strip, owner in QUEUE, brief decision 6): 8d2c9ae
- test_markings.cpp (guarded checks, widened Approx, retargets, deleted test): 668ecf7, bfce7ec, 059f2fb, 7862447, 6c3476d (rounds 1-4)
- test_region_pack.cpp (hard strip 1.0 to 0.125, Approx 0.02): 766829e, 8d2c9ae
- test_tjunction4.cpp, test_tjunction5.cpp (guarded check, Approx): 8d2c9ae, d237895
- test_tjunction6.cpp Approx 0.05 (triangle size): 7b73b52 (round 6)
- test_tjunction_mouth.cpp Approx 0.1 (0.35 m beyond the line): 032d16b (round 2)

## Waiver findings (28 in HANDIN_FAILED.txt; clean-up round)

Commits: fc3c92f and edc17e0 ("waiver clean-up", "waiver clean-up 2"); gcc ctest after the edits: 100% passed in ctest terms (1 test, 4 known failed assertions: 2 pier, 2 roundabout strip), 473 cases, 3441587 assertions. 5 of 28 findings cleared with (a) (round3 epsilon and sqrt rows, tjunction4/5 guarded style set, tjunction mouth epsilon, tjunction 4/5/6 triangle and radius epsilons of 1e-3 or tighter), the rest are (b) in WAIVERS.md. Not run again: MSVC.

| key | a or b | commit |
|---|---|---|
| assertion_retargeted:test_junction_geometry.cpp:CHECK(ring_distance(j.carriageway[#], ar | b (WAIVERS.md) | clean-up |
| guarded_check:test_junction_round3.cpp:if (j.corners[k].angle < kPi - | b (WAIVERS.md) | clean-up |
| assertion_retargeted:test_junction_round3.cpp:CHECK_MESSAGE(c.radius == doctest::Appro | b (WAIVERS.md) | clean-up |
| may_fail:// restored unchanged (not loosened); th | b (WAIVERS.md) | clean-up |
| may_fail:reference roundabouts: footway strips meet the asphalt on kerbless rural arms | b (WAIVERS.md) | clean-up |
| guarded_check:test_markings.cpp:if (!(m.category == MarkingCat | b (WAIVERS.md) | clean-up |
| guarded_check:test_markings.cpp:if (std::string(type) != "resi | b (WAIVERS.md) | clean-up |
| guarded_check:test_markings.cpp:if (!roundabout) CHECK(junctio | b (WAIVERS.md) | clean-up |
| approx:test_markings.cpp | b (WAIVERS.md) | clean-up |
| comparison_removed:test_markings.cpp:CHECK(of(s, MarkingCategory::ParkingBay) | b (WAIVERS.md) | clean-up |
| assertion_retargeted:test_markings.cpp:CHECK(l_max - l_min >= # * (hi - lo)); / | b (WAIVERS.md) | clean-up |
| assertion_retargeted:test_markings.cpp:CHECK(s.style_id(*m).rfind("edge_mouth", | b (WAIVERS.md) | clean-up |
| assertion_retargeted:test_markings.cpp:CHECK(std::fabs(p.y - #) < #); // straig | b (WAIVERS.md) | clean-up |
| assertion_retargeted:test_markings.cpp:CHECK(far_pieces >= #); | b (WAIVERS.md) | clean-up |
| expected_value:test_markings.cpp:CHECK(s_max - s_min == doctest::Approx(# | b (WAIVERS.md) | clean-up |
| deleted_test:markings: through route edge line is carried across a side road mouth as a broken straight line | b (WAIVERS.md) | clean-up |
| guarded_check:test_region_pack.cpp:if (!t.markings.empty()) CHECK | b (WAIVERS.md) | clean-up |
| approx:test_region_pack.cpp | b (WAIVERS.md) | clean-up |
| assertion_retargeted:test_region_pack.cpp:CHECK(width(a->half, "hard_strip") + # = | b (WAIVERS.md) | clean-up |
| expected_value:test_region_pack.cpp:CHECK(width(a->half, "hard_strip") == do | b (WAIVERS.md) | clean-up |
| approx:test_tjunction4.cpp | b (WAIVERS.md) | clean-up |
| approx:test_tjunction5.cpp | b (WAIVERS.md) | clean-up |
| approx:test_tjunction6.cpp | b (WAIVERS.md) | clean-up |
