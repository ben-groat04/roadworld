VERDICT: send back

Auditor: fresh agent (not the builder, not the earlier-round auditor). Date 22 Oct 2026. Branch agent/tjunction2, tip 453c7c2. Only AUDIT.md was written; no code, test, data or builder document edited. My composites are in docs/reference/_compare/tjunction2-audit/ (private); my scratch is roadworld-scratch/tjunction2-audit/.

The T-junction mouth itself is a big step forward and I could reproduce it: the surface is carriageway plus minor road plus two fillets with no far-side slab and no ledge, the give-way line lies on the near edge line from tangent point to tangent point at 90, 60 and 45 degrees in both hands, the far edge line is unbroken, and the line length matches aerial 77 (about 21.9 m in my pixel measurement of b77 against 21.5 m in the photo). It is sent back because of one regression outside the T paths that is visible in two roundabout layouts, several photo-visible differences the builder wrote off as "palette" or "not built", a new test waiver, and a hand-in that skips the owner's rule (no "Prior audit items" table, two cited composites missing, scene check and MSVC not run).

## Skipped, refused or failed (mine)
- Mutation check of the new tests (half a lane short, 0.4 m overrun): NOT run by me (it needs a source edit in the worktree). Reasoned from the code only: the tangent-point tolerance is 0.6 m, so a half-lane (1.6 m) shortfall fails and a 0.4 m overrun passes. The builder's claim "2 test cases fail" is not reproduced.
- Aerial 82-85 (ghost islands, not this round): not opened. Aerial 78 and 79 were opened only through the builder's composites (b78, b79 middle panels, 560 px) and not as stand-alone files; 77, 80, 81, 89, 90, 91 were opened as stand-alone files and cropped/zoomed.
- No new photos downloaded.
- `node build.mjs` rewrote prototypes/road-draw/index.html; reverted with git checkout. Worktree clean.
- Tracked junk in the worktree root (not from this round, added in commit c887973): build-agent-rp.log, build-agent-rp.cfg.log, build-agent-rp-msvc.log, build-agent-rp-msvc.cfg.log. Delete them.

## Suite, scene and hand-in check (all run by me, clean builds, my own build dirs)
- gcc 16.1 Ninja Release, clean: sim_core_tests.exe 407 test cases, 407 passed, 1 skipped; 3,538,734 assertions, 2 failed (the known pier case). Matches the builder.
- MSVC 19.51 (Visual Studio 18 2026) Release, clean: sim_core_tests.exe 407 test cases, 407 passed, 1 skipped; 3,538,734 assertions, 2 failed (the known pier case). Matches gcc.
- prototypes/road-draw: `node build.mjs; node tools/scene.mjs --check`: 20/21, FAIL no_bare_steps (749/2207 bad, same as round 1 and the gate baseline). Gate (>= 20/21) met. The builder did not run it ("no prototype change"; the data keys did change).
- `node tools/check_handin.mjs docs/progress/tjunction2`: passed.
- Gates: scene_check >= 20/21 met; failed_assertions == 2 met; "no new test waiver, skip or should_fail": NOT met, see fault 6 (the camber follow test now skips the give-way line, triangle and centre stub).

## Reference files opened (before reading STATUS/FAULTS/COMPARE)
aerial (stand-alone, full size): 77_oxon_ortho_tjunction_rural_t15_12cm.png, 80_oxon_ortho_tjunction_rural_hatched_edge_t8_12cm.png, 81_oxon_ortho_tjunction_rural_t7_12cm.png, 89_oxon_ortho_lane_tjunction_single_track_c3_12cm.png, 90_oxon_ortho_lane_tjunction_single_track_c11_12cm.png, 91_oxon_ortho_lane_tjunction_single_track_c9_12cm.png. Zoomed crops (4x) of 80, 81, 89, 91 and a 3x edge crop of 77 (docs/reference/_compare/tjunction2-audit/z80_crop, z81_crop, z89_crop, z91_crop, edge77).
aerial 78 and 79: middle ("photo") panel of the builder's b78 and b79 composites (the same 560 px images).
Builder renders and composites: _compare/tjunction2/b77, b78, b79, b80, b81, c89, c90, c91 (render | photo | before) and roadworld-scratch/tjunction2/skews.png, z77.png.
Task and rules: tasks/tjunction2.md, road-marking-rules.md (as pasted in the brief), MATCHED.md, round 1 AUDIT.md.
References opened: 8 of 8 aerial files listed in the task (6 full size, 2 as composite panels), plus MATCHED.md, round 1 AUDIT.md and the task file.

## Measurements (8 px per metre; a UK lane is 3.2 to 3.65 m = 26 to 29 px)
| item | photo | render (HEAD) | verdict |
|---|---|---|---|
| 77 line length, tangent to tangent | (225,198)-(335,330) = 172 px = 21.5 m | b77 (238,200)-(352,333) = 175 px = 21.9 m | match |
| 77 rows | two rows on the lower-right half, one row on the upper-left half | same | match |
| 77 edge line to asphalt edge on the main road | edge line IS the asphalt edge; verge starts at the line (edge77.png right) | a 1.7 to 2 m lighter band of asphalt outside both edge lines (edge77.png left) | FAULT 2 |
| 77, 80 minor road edge lines | none | present on both renders (b77, b80, b81) | FAULT 3 |
| 80 main road | ladder/hatched edge strip along both sides, ticks stop in the mouth (z80_crop.png) | plain edge lines | FAULT 4 |
| 79 corners | about 16 m and 11 m | 13 m and 13 m (a single `--radius 13` override in gen.mjs; the layout format has per-corner overrides) | FAULT 5 |
| 81 mouth at a 60 degree skew | about 18 m, acute corner about 3 m | default radius gives about 23 m; the builder used `--radius 3.5` for both corners | FAULT 5 |
| 89 mouth | 18.7 m for a 4.4 m lane | 7 m radius gives about the same | match |
| 89, 90, 91 mouth markings | 90: double dotted line the whole mouth plus a triangle; 89 (z89_crop): a short broken row of dashes on the near edge and no triangle; 91 (z91_crop): a worn triangle/arrow glyph on the lane, the dotted line down the main road is its centre line | c89, c91, c90 renders: no give-way line and no triangle on any of the three | FAULT 8 |

## My fault list (most serious first; layout scored apart from look)
1. REGRESSION on roundabouts, outside the T paths (the builder's `paved_left()/paved_right()` edit in `compute_trims`, the corner and outline code of junction_geometry.cpp, applied to every kerbless arm). Images: _compare/tjunction2-audit/rb_watton_new_old.png, rb_brynich_new_old.png, rb_zoom.png (new = HEAD, old = round 1 audited binary, same layout, same camera, 4 px/m). On data/layouts/ref/watton_thetford_road_roundabout.json and brynich_roundabout.json every a_road_rural and b_road_rural arm (all of them but the residential/main street) now has asphalt about 2 m narrower than the kerb/footway strip beside it, so the strips float about 2 m clear of the carriageway over the whole flare and end in blunt cut-offs at the ring corners (rb_zoom.png: both strips of the SE arm of Watton). Round 1 had a step at the trim; HEAD trades it for detached kerbs. A highway engineer would say the kerb is not at the edge of the road. The 407 tests do not see it. Roundabout round 2 is running in the same files and will collide.
2. The main road carries a 2 m hard-strip band of asphalt outside both edge lines (edge77.png, left panel, 1.7 to 2 m wide); aerial 77, 80, 81 have the edge line at the asphalt edge and grass beyond. The builder logged it as "road-type palette, owner's data": under the owner's rule that is not a reason; the strip is wider than a lane's quarter and is seen in every render b77 to b81.
3. The minor road (b_road_rural) has edge lines in every render; aerial 77, 80, 81, 78, 79 minor roads have none (only a centre line, short stub at the mouth). Same "palette" reasoning, same answer.
4. Aerial 80 ("hatched_edge", named in the task as a case 1 photo): the ladder-hatched edge strips along both sides of the main road are not built (z80_crop.png: two lines about 1.2 m apart with cross-ticks about every 5 m, plain double line through the mouth). STATUS: "not in the fault list, needs a new marking". Not accepted.
5. Corner radii. The sim already takes a radius per corner (`junctions.corner_radii`, each with its own arm pair); gen.mjs only passes one `--radius`. 79 is rendered 13/13 instead of 16/11 and 81 needs both a 3 m override and has no per-side value. STATUS calls it residual R2 "one radius per T": that is a tool limitation, not a sim one. Also the default radius for a rural B onto a rural A (8 m) was fitted to 77 and 80 only; 81's 18 m mouth at 60 degrees comes out near 23 m without an override, and the hand-in says 81 "matches" only with the override. Say which numbers a player gets by default.
6. Test waiver (gate "no new test waiver, skip"): test_markings.cpp "surface height callback: every mark follows it within 1 mm" now `continue`s over GiveWayLine, GiveWayTriangle and node-attached CentreLine marks. These marks follow the junction blend (`chord_z`), which nothing checks. A mark can now float or sink in the junction and no test fails. Replace the skip by a check against the junction surface (the render_mesh JunctionSurface blend) within a stated tolerance.
7. Hand-in breaks the owner's 22 Oct rule: STATUS.md has no "Prior audit items" table (round 1 items 1 to 9; contract item 17). Two files in the "images that carry each claim" table do not exist in docs/reference/_compare/tjunction2/: z77_24pxm_vs_rectified.png and skews_90_60_45_both_hands.png (they are skews.png and z77.png in roadworld-scratch/tjunction2/). scene_check "not run" and MSVC "not run" are listed as residual; both are required by the gates and the main-session checklist (I ran both; results above).
8. Case 3 mouth markings. The builder reads 89 and 91 as "unmarked" and 90 as the counter-example and sets `skip_unmarked: true` for every lane mouth. My zooms: 90 has the full double dotted line and a triangle; 89 (z89_crop.png) shows a short broken row on the mouth's near edge; 91 (z91_crop.png) shows a worn triangle/glyph on the lane (the long dotted line there is the main road's centre line, not a give-way line). So all three photos have some give-way paint, two of them worn. The default render (c89, c91, c90) shows none. Medium confidence on 89 (the row could be an edge-line fragment): if the builder shows by measurement that it is, 89 stays unmarked, but 91's glyph and 90's line must then decide the default, and 90's line length (whole mouth, about 31 m at its skew) is the one the test already pins. The test "a single-track lane is left unmarked" pins this contested reading.
9. Case 2 has one true wide-mouth photo. The builder found that 78 is an ordinary mouth and used 81 (a skewed rural T) as the third photo; the brief asked for three matching photos of a triangle or wider mouth, to be fetched if missing (pre-approved). Only 79 qualifies. Fetch two more wide or triangle-mouth rural T photos and measure them.
10. The minor road centre stub at a 45 degree skew (skews.png, k45left, k45right) is a short detached segment next to the triangle, with a gap of about 3 m to the dashed line behind it; at 60 degrees likewise. No photo shows a gap in the centre-line pattern; in 77 and 80 the warning-pattern dashes run on to the line. Check the dash phase so the pattern is continuous to the stub (aerial 77, 80).
11. Photo 81 shows lane arrows and a ghost-style hatched pocket on the main road beside the mouth; photo 90 shows a continuous centre line and an arrow on the main road. Not rendered. Ghost islands are out of this round by the brief; the plain arrows and the solid centre line near the junction are not ghost islands. List: (a) ghost pocket excluded by the brief; the main-road arrows and solid centre line are not excluded.
12. c90 render (single-track lane, aerial 90): lane joins with a sharp acute corner and no centre line stub while the photo has a wide flared mouth with the minor road's centre dashes reaching the main road; the minor road in the render is a bare strip. With fault 8 this case is not matched.
13. Kerbed urban T (my renders urban_u1, urban_u2, multi_x5 in _compare/tjunction2-audit): the give-way line now runs corner to corner across the parking-bay zone of main_street (u1: 28 m at 6 px/m, bay ticks end 8 m short of each side), and the kerb tips of a residential arm joining a rural A (multi_x5, bottom arm) end in thin flares past the tangent point over the carriageway edge. No photo covers urban; flagged so the next builder either finds one or checks it is not worse than round 1 (it is better in u2, equal in u1).
14. Verge/footway ends at the mouth of kerbed arms (urban_u1, both sides): the kerb arc ends square at the main road edge. Cosmetic; include only with fault 13.
15. gen.mjs exports the main road at 500 m straight with no curvature; the photos' minor roads curve (77, 78, 81, 91). Not a fault for the mouth, but the "matches" verdicts in COMPARE.md are layout-only at the mouth. Say so there.

## Prior audit items (round 1 AUDIT.md "For the next builder")
| item | status | proof |
|---|---|---|
| 1 pair cases with valid photos, skews at 45/60/70, both sides, 8 px/m | fixed | b77..b81, skews.png; renders at the photos' angle and framing, 90 degree kept as layout |
| 2 skew: line parallel to the major edge, never inside a lane, remove the 50 degree fallback | fixed | skews.png (k60/k45 both hands: line on the near edge, no point inside a lane); test "give-way line lies on the major edge line ... at any angle" |
| 3 far-side edge line unbroken, near side broken | fixed | skews.png, b77; test "far edge line unbroken" |
| 4 apron: no fill beyond the carriageway, no ledge, test | fixed for the T (test "junction surface is the carriageway plus the minor road plus two fillets"; far_max == paved, no step at the trim); but the change also broke roundabout kerbs (fault 1) and was only tested on a_road_rural/b_road_rural, not country_lane, residential or dual |
| 5 lane road: line about one lane to one road width long | fixed (line = mouth length, test "line switched on"); default is no line, see fault 8 |
| 6 tests: skews x both sides, upper bound, far edge, apron, mutate by hand | mostly fixed (8 cases over 90/60/45, both hands; upper bound; far edge; apron). Mutation: builder says run, not reproduced by me |
| 7 cameras from the photo (driver's eye) | not a case this round (dropped in the brief) |
| 8 state that parking-bay ticks have no photo | task fault 6 said remove them from the fixture; they are no longer in the T renders (rural); the urban fixture was not re-checked by the builder (see fault 13) |
| 9 delete the build/ctest logs at the worktree root | NOT fixed: build-agent-rp*.log are still tracked in the repo (older commit; fault list item above) |

## Tests: where each expected value comes from (tests/test_tjunction_mouth.cpp unless stated)
| test | expected value from | note |
|---|---|---|
| surface = carriageway + minor + fillets (far_max == paved, no step at trim, mouth 18 to 27 m at 90 deg) | far side and no step: photos 77, 80, 81 (written in the comment); 18 to 27 m: aerial 77 22.9, 80 23.5, 89 18.7 (by eye) | sound; only rural a_road/b_road |
| give-way line on the edge line (+-0.46 m) and within 0.6 m of each tangent point | aerial 77, 80 measurements; tangent points come from the sim's own corner curves | 1.6 m (half a lane) shortfall fails, a 0.4 m overrun passes; fine |
| two rows then one | aerial 77 and 80 only (two photos) | the builder says so |
| far edge unbroken; no near-edge dash in the mouth | aerial 77, 80, 81 | sound |
| stub 0.3 m short of the line, triangle 2 to 5 m behind | 77 (4.5 m), 78 (2.1), 79 (3.0), 80 (3.15) by eye | the 0.3 m stub gap is the data value `centre_stub_end_m`, and fault 10 says the pattern is not continuous |
| lane left unmarked (89, 91) | contested reading of 89 and 91 (fault 8) | may pin a fault |
| lane line = mouth length when switched on | aerial 90 (about 31 m), 89 (18.7 m) | sound |
| test_markings "T junction give-way line" now s_min = 3.25 - 0.3 | b_road has no edge line facing the side street; the written rule in the test comment | derived from data, no photo; acceptable |
| test_markings "through route edge line" (far side unbroken, near side replaced) | aerial 77, 80, 81 | sound |
| test_markings "surface height callback" | none for the new exclusion | pins a fault: fault 6 |
| test_junction_round3 radii rows (a_road_dual/country_lane 10 to 7; a_road_rural/b_road 14 to 8) | 7: aerial 89 by eye; 8: aerial 77 (7.7, 8.3) and 80 (7.5, 9) | fitted to 3 photos |
| test_junction_geometry / connectors_fuzz (kerb_* to paved_*) | the new geometry; no photo | consistent with the edit, but they hide fault 1 (the roundabout kerb is not tested against the fill edge) |
| test_region_neutrality kerb_of counts a verge lane | none | follows the edit |

## For the next builder (every item is to be fixed; exclusions only (a) too pedantic or (b) the audit's reading doubtful, shown by the builder's own check)
1. Roundabout kerbs: after the narrowing of the fill to the paved edge, make the kerb/footway/kerb-line generation of kerbless arms follow the same edge (or restrict the change to the arms where it is needed) so no strip floats clear of the asphalt on data/layouts/ref/watton_thetford_road_roundabout.json and brynich_roundabout.json (arms a_road_rural, b_road_rural). Add a test that every kerb strip's inner edge meets the fill outline within 5 cm for kerbless arms, on a roundabout and a T. Coordinate with the roundabout round 2 builder (junction_geometry.cpp is shared); list every edit outside T paths.
2. Remove the 2 m asphalt strip beyond the edge lines on the rural A used for the T (aerial 77, 80, 81): through region data (a road type or its `hard_strip` slot), not a junction hack. Measure the edge line to asphalt edge in the photos (a few tens of cm at most) and test it.
3. Remove the minor road's edge lines for the rural B/lane minor roads in the case photos (aerial 77, 80, 81, 78, 79) through region data; keep them where a photo shows them.
4. Build the ladder-hatched edge strip of aerial 80 (marking-rules section on hatched edges; check road-marking-rules.md and gsv 175143 for the style), through region data, with the stop at the mouth as in z80_crop.png.
5. Per-corner radii in gen.mjs (use the layout's `corner_radii` per arm pair): 79 at 16 m and 11 m, 81 at its measured acute and obtuse radii (re-measure; give the metres), 78, 77, 80 with their measured pairs. State which radii a player gets by default and check them against all five photos (not only 77 and 80).
6. Replace the camber-test skip for give-way line, triangle and centre stub with a real check against the junction surface (tolerance written in the test).
7. STATUS.md: add the "Prior audit items" table (every item above and every item here), the paths of the composites that really exist, and run scene_check and MSVC yourself (both are required; both pass in my run). Delete or add the two missing composites.
8. Case 3: re-measure 89, 90, 91 mouths at 4x and decide per photo; put in STATUS the exact pixel locations of the marks you counted (z89_crop.png: row at crop (340-500, 237); z91_crop.png: glyph at (350,525)). If any of them is painted, `skip_unmarked` must not be the default for the lane mouth; if it stays, say why with numbers.
9. Case 2: fetch at least two more wide or triangle-mouth rural T aerial photos (pre-approved, log in aerial/INDEX.md), measure mouth, corners, triangle position, and render all three.
10. Centre line continuity into the stub at 60 and 45 degrees (fault 10), checked on skews.png after the fix.
11. Add plain arrows and the solid centre line on the main road near the junction where aerial 81 and 90 show them (not the ghost pocket, which the brief excludes).
12. Case 3 render of aerial 90: flared mouth, minor centre stub, wider minor road; compare at the photo's framing.
13. Urban kerbed T: either fetch a matching photo for the line over the parking-bay zone and the kerb-end flare, or show the render is not worse than round 1 (it is better in urban_u2 and the same in urban_u1); remove the kerb-tip flare that overhangs the carriageway edge (multi_x5).
14. Hygiene: delete the tracked build-agent-rp*.log files; fix COMPARE.md to say that mouth-layout matches are straight-road only.
