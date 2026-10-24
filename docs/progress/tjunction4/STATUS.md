## Skipped, refused or failed

References opened: 20 of 20 listed (aerial 77, 78, 79, 80, 81, 89, 90, 91, 94 (the case-2 third photo; fetched in round 3, opened again), docs/reference/MATCHED.md, docs/road-marking-rules.md, round 1 AUDIT.md, STATUS.md and FAULTS.md in full, round 1 after/B1_top_down.png, the auditor's r_skew60L, r_skew60R, r_skew45L top.png, round 3 AUDIT.md and FIRST_LOOK.md; also round 3 STATUS.md and FAULTS.md). Every photo was opened full size and again as 3x grid crops with a 5 m grid; photo masks (grass versus asphalt by colour) were used for the overlays.

- OPEN, reading doubtful (reason b, own check below): FIRST_LOOK c77 "the lower corner is tight, the upper wide". I scored the rendered mouth against the photo's asphalt mask (window of 25 m radius, intersection over union): rb (acute side) 12 with rf 10 = 0.941, rf 8 rb 12 = 0.925, rf 4 rb 12 = 0.894, rf 8 rb 8 = 0.908. A tight lower corner scores WORSE than a symmetric one. The default (10 / 10, no override) scores 0.932 (c77_b.png, ov77.png). Registration of the main road is within 0.1 m there (reg.py).
- OPEN (the brief excludes it): the hatched ghost pocket and central hatching at the approach of aerial 81 (and 82-85). Built from aerial 81: the 9.1 m width, the double broken centre strip 1.7 m wide, the plain lane arrows beside it, the 9.4 m minor road. Not built: the hatched pocket itself (turn_pockets is partial and off in the UK pack).
- OPEN (not road geometry): the gravel lay-by opposite the lane in aerial 89, hedges, verges, field texture, trees: the renders have flat dark ground. COMPARE.md says every verdict is paint and outline only.
- OPEN (aerial 94 vs 80 disagree): the through road's centre line across a WIDE mouth is drawn as the plain warning pattern (aerial 80: the ladder changes to dashes near the mouth); aerial 94 keeps the ladder through the 33 m mouth (c94_b.png). I followed 80.
- OPEN, not verified: the pale hard margin of aerial 90 is modelled as a symmetric 2.4 m hard strip each side; the photo has it on the village side only (the other side is the apron).
- Registration: cameras are set from the photo's main road axis (mask fit, 8 px per metre, north up). Checked numerically only where the photo mask is clean: 77 (lateral 0.03 m, heading 0.01 deg), 89 (0.02 m, 0.02 deg), 90 (0.06 m, 0.44 deg). The other cases (78, 79, 80, 81, 91, 94) were placed by overlay with errors of up to about 1.5 m (reg.py lists them); their masks are polluted by hedge shadow, car parks and gravel. Overlays within 1 m are therefore claimed only for 77, 89, 90.
- Not done (brief: No Unreal): nothing in Unreal was touched; the new region keys and road types are not wired there (see QUEUE lines below).
- Owned by roundabout3, NOT touched: FIRST_LOOK rb_watton and rb_brynich items (kerb wiggle beside the splitter, hatched slivers, blunt kerb ends) and audit item 8.
- Disk: 8 GB free during the round; build dirs are deleted at the end.

## Prior audit items

Round 3 AUDIT.md "For the next builder" (11 items), its fault list, the re-opened round 2 items 11 to 15, and FIRST_LOOK.md.

| Item | Status | Proof (image or test) or reason a/b with evidence |
|---|---|---|
| AUDIT 1 / R2-12: widths and lanes of 81, 90 | fixed | Road types `a_road_rural_pocket` (9.1 m, aerial 81 main 8.9), `rural_wide_minor_9m` (9.4 m, 81 minor 8.8 to 10.6), `a_road_rural_wide` (12.1 m of asphalt, aerial 90 12.75 with margins), `rural_track_5m` (5.2 m); widths pinned in tests/test_tjunction4.cpp "road types carry the asphalt widths"; c81_b.png, c90_b.png. The third (pocket) lane of 81 is the ghost island: open, see above |
| AUDIT 2 / R2-11: arrows and solid centre line | fixed | New marking-set keys `arrows_min_lanes` (a one-lane approach gets plain lane arrows) and sets `rural_plain_centre` (81: double broken strip, arrows) and `rural_solid_centre` (90: double white line, warning pattern in the last 40 m); tests "plain lane arrows" and "solid (double white) centre line"; c81_b.png (arrows at both ends), c90_b.png (arrows) |
| AUDIT 3: 90 mouth flare, no wedge, no circular void | fixed | Obtuse corner 36 m, acute 8 m on a straight 5.2 m lane: one smooth sweep (c90_b.png, ov90.png); before panel shows the wedge |
| AUDIT 4: wide mouths 79, 94, 96 need overrides | fixed for 79 and 94 (96 was not rendered: photo not matched to a case this round) | Wide mouths are a default of the minor road type: classes 36 to 39 (`rural_apron_9m`, `rural_apron_concrete_6m`) onto a road above 55 get 16 m on both corners (region.json corner_radius_by_class; test "the wide mouth is a default of the minor road type"). c94_default.png: default render, no override, 33 m mouth like the photo; c79_default.png. A player override stays available and is documented |
| AUDIT 5: c94 half disc | fixed | The 94 fillet is a smooth sweep tangent to the main edge on a 6 m minor lane (c94_b.png); the old disc came from a 10 m minor with R 20 |
| AUDIT 6: straight versus curved approaches | fixed (stated per case) | COMPARE.md per-case column. Curved minors rendered where the photo's minor curves (89: -5 deg per 10 m, 91: -3). 77 tested curved: heading change of plus or minus 2 deg per 10 m did not raise the window IoU above 0.932, so 77's minor is straight to measurement (the curve the audit saw is the mouth flare). 81 minor straight (heading 178 deg) |
| AUDIT 7 / R2-13, R2-14: bay dividers, give-way over the parking zone, kerb ends | fixed | Bay line and 6 m dividers removed from `urban_single` (no photo; aerial 86 and 87 show none), kept as opt-in set `urban_single_bays` that the old bay tests use; test "urban default has no parking bay lines"; u1_top.png and u2_top.png in INDEX: the line ends at the fillet tangent points on the driving-lane edge, no overrun over the parking zone. Kerb ends at the mouth of kerbed arms (u2): the pavement strip ends flush on the main edge line, no overhang; no taper (none is shown by a photo) |
| AUDIT 8: blunt kerb ends on roundabout arms | owned by roundabout3 | not touched (junction_roundabout.cpp is not mine) |
| AUDIT 9: wire hard strip, new_build_width, rungs, hatched road type in Unreal | open (brief: No Unreal) | Lines for docs/QUEUE.md, written for the main session: "Unreal: wire region keys `new_build_hard_strip`, `new_build_width_m`, line style `rungs`, marking-set keys `give_way_line` and `arrows_min_lanes`, corner-table row `skew`, and the 11 new rural road types (tjunction4); owner's gripe 11 Oct: 'remember that the photorealism must come from adding the road builder into this landscape, nothing else'" |
| AUDIT 10: index entries for aerial 94 to 96 | main session | I did not touch docs/reference/INDEX.md or aerial/INDEX.md: 94: Oxfordshire 12.5 cm service, 51.92409, -1.135973, rural T, 33 m mouth, ladder centre; 95: 51.900925, -1.139912, urban wide corner, kerbed, not used; 96: 51.943694, -1.211178, wide mouth with ghost hatching, not used |
| AUDIT 11: COMPARE.md states flat ground, paint and outline only | fixed | COMPARE.md header and verdict column |
| R2-15: straight roads | fixed (per case) | see AUDIT 6 |
| FIRST_LOOK c77 symmetric corners, minor edge lines | corners: open (b) with IoU table above; edge lines fixed | minor roads carry no edge lines (rural_minor set); the corner reading is doubtful, evidence under the first heading |
| FIRST_LOOK c78 wide flared lower corner, one dash on the minor | fixed | 78 uses corners 4 / 9 m (flared lower corner, tight upper) on a 9 m minor type with no centre line (the photo's single dash is the stub) c78_b.png |
| FIRST_LOOK c79 minor unmarked, wider, edge lines on main | fixed | `rural_apron_9m` (no centre or edge line), main `rural_b_main_noedge`, 16 m mouth; c79_b.png |
| FIRST_LOOK c80 hatch spacing, minor curve, edge lines | partly: ladder line width 0.12 to 0.2 m so the boxes read as in the photo (c80_b.png); minor edge lines gone. Open (b): the curve of 80's minor: a search over heading and curvature did not improve the window IoU (the mask there includes hedge shadow, IoU 0.74 at best) and the photo's boxes stop about 10 m short of the mouth as in the render |
| FIRST_LOOK c81 widths, third lane, arrows | widths and arrows fixed; pocket open (brief excludes ghost islands) | c81_b.png |
| FIRST_LOOK c89 give-way line and triangle absent in the photo; lane wider; skew | fixed | set `lane_unmarked` has no give-way line and no centre line; minor 5.2 m; minor leaves at 84 deg; test "a lane of the unmarked set carries no give way line"; c89_b.png |
| FIRST_LOOK c90 wedge, 12 m road with solid centre line | fixed | c90_b.png |
| FIRST_LOOK c91 skew about 30 deg, one big sweep, no main centre line | fixed | main 5.2 m (rule: no centre line under 5.5 m, test), minor leaves at 165 deg with corners 4 / 20 m; c91_b.png |
| FIRST_LOOK c94 hatch position, unmarked minor | fixed except the mouth zone (see above) | ladder along the whole road, minor `rural_apron_concrete_6m` unmarked; c94_b.png |
| FIRST_LOOK skews_sheet | fixed | skews_sheet.png: acute and obtuse corners now equal (10 m), line parallel to the main edge, 90, 60, 45 degrees, both hands |
| FIRST_LOOK roundabout items | owned by roundabout3 | not touched |

## Reference files opened

Case: 1 plain rural T, skewed | Opened: aerial/77_oxon_ortho_tjunction_rural_t15_12cm.png, aerial/81_oxon_ortho_tjunction_rural_t7_12cm.png, aerial/80_oxon_ortho_tjunction_rural_hatched_edge_t8_12cm.png
Case: 2 wide mouth | Opened: aerial/78_oxon_ortho_tjunction_triangle_t16_12cm.png, aerial/79_oxon_ortho_tjunction_triangle_t36_12cm.png, aerial/94_oxon_ortho_tjunction_wide_mouth_a41_12cm.png
Case: 3 lane joining a road | Opened: aerial/89_oxon_ortho_lane_tjunction_single_track_c3_12cm.png, aerial/90_oxon_ortho_lane_tjunction_single_track_c11_12cm.png, aerial/91_oxon_ortho_lane_tjunction_single_track_c9_12cm.png
Also opened: MATCHED.md, road-marking-rules.md, round 1 AUDIT.md, STATUS.md, FAULTS.md, after/B1_top_down.png, the three auditor skew renders, docs/progress/tjunction3/AUDIT.md, FIRST_LOOK.md, STATUS.md, FAULTS.md.

## Own fault list and residual

FAULTS.md, 3 passes. Residual: ghost pocket of 81; 94/80 centre pattern in a wide mouth; asymmetric hard margin of 90; ground and hedges; registration of six cases within about 1.5 m only.

## Changes (file:function)

- sim_core/include/cp/region_pack.h, src/region_pack.cpp: `CornerRadiusRule` optional `skew` block (`has_skew`, exponent, min, max), `JunctionRules::corner_skew_for`, `JunctionRules::skew_exponent`. SHARED file region_pack.* (region data), additive.
- sim_core/src/junction.cpp `resolve_corner_radii`: uses `corner_skew_for` (one line; behaviour unchanged where no row has a skew block, which is every UK row).
- sim_core/include/cp/markings.h, src/markings.cpp: `RuleSet::give_way_line` and `RuleSet::arrows_min_lanes` (parse in `parse_sets`; used in `compute_arm_layout` and `JGen::arrows`). SHARED with roundabout3 (markings.cpp): four small hunks, no roundabout code.
- data/regions/uk/road_types.json: 11 new rural types (b_road_rural_main, rural_lane_5m, rural_minor_5m5, rural_b_main_noedge, rural_track_5m, rural_lane_5m_unmarked, rural_apron_9m, rural_apron_concrete_6m, a_road_rural_pocket, rural_wide_minor_9m, a_road_rural_wide).
- data/regions/uk/marking_rules.json: style `double_dash_centre`; sets `lane_unmarked`, `rural_plain_centre`, `rural_solid_centre`, `urban_single_bays` (opt-in); `urban_single` bays and bay line removed; centre approach-zone styles need width 5.5 m (rural_single, rural_hatched, rural_minor); `ladder_centre` line and rung width 0.12 to 0.2 m. SHARED with roundabout3.
- data/regions/uk/region.json `junction.corner_radius_by_class`: apron row (16 m), rural minor 10 m (was 8 and 10), comment. SHARED with roundabout3.
- docs/junctions.md (one paragraph). tests: new tests/test_tjunction4.cpp (8 cases); changed tests/test_junction_round3.cpp (table rows), test_markings.cpp (bays default off, opt-in set), test_region_pack.cpp (21 types, set names), test_world_cache.cpp (b_road fixture because a residential street has no marks by default now).
- Tools in this folder: gen.mjs (curved minor `--kap`), run.sh (`OLD_EXE`, `OLD_DATA`, `DATA_PATCH`), go.py (camera from the photo axis, overlay), cd.py, search.py (window IoU search), spec.json (every case: axis, node, headings, types, overrides), reg.py, before.sh, mk_compare.sh, comp.py, skews.sh, cases.sh.

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| Case 1 mouths, widths, marks | docs/reference/_compare/tjunction4/c77_b.png, c80_b.png, c81_b.png, ov77.png, ov80.png, ov81.png |
| Case 2 wide mouths by default | c78_b.png, c79_b.png, c79_default.png, c94_b.png, c94_default.png |
| Case 3 lanes (no line on 89, 12 m road on 90, skew on 91) | c89_b.png, c90_b.png, c91_b.png |
| 90, 60, 45 degrees, both hands | skews_sheet.png |
| Urban default, no bay paint | scratch r/u1/u1_top.png, r/u2/u2_top.png (INDEX) |

## Suite and checks

Final code and data, one compiler at a time: gcc (MinGW 16, Ninja Release, build dir in the worktree): 452 test cases, 452 passed, 1 skipped; 3,442,719 assertions, 3,442,717 passed, 2 failed (the known should-fail pier case in test_structure_mesh.cpp, as on main). MSVC 19.51 (Visual Studio 18, Release, clean build in roadworld-scratch/tjunction4): identical counts (452 / 452, 3,442,719 assertions, 2 failed, the same pier case). Round 3 baseline was 444 cases; this round adds 8 (tests/test_tjunction4.cpp). The eight new tests fail when their rule is broken (mutation: `give_way_line` true, and the width condition removed from the centre approach zone). prototypes/road-draw: `node build.mjs` then `scene.mjs --check`: 20/21 (FAIL no_bare_steps, the same baseline earthworks failure); index.html reverted, tree clean. `node tools/check_handin.mjs docs/progress/tjunction4`: PASSED.

## Next step

Ghost pocket and central hatching (aerial 81, 82-85, 96) on the junction side; the Unreal wiring lines above; world cover (hedges, verges, lay-bys) for the photo look.
