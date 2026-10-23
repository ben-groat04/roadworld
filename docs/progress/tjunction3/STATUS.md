## Skipped, refused or failed

References opened: 17 of 17 listed (aerial 77, 78, 79, 80, 81; aerial 89, 90, 91; MATCHED.md via its git copy MATCHED.e88751d-from-git.md because docs/reference/MATCHED.md is zero-filled; road-marking-rules.md; round 1 AUDIT.md, STATUS.md, FAULTS.md; round 1 after/B1_top_down.png; the auditor's r_skew60L, r_skew60R, r_skew45L top.png). Also opened: tjunction2 AUDIT.md and STATUS.md, new photos aerial 94, 95, 96, urban 86 and 87 (re-fetched), A34 74 (re-fetched), contact sheets of 64 candidate T junctions.
- DAMAGED REFERENCE FOLDER: the restore left 229 of 361 files zero-filled (INDEX.md, MATCHED.md, aerial 77 to 81 and 89 to 91 among them; the backup mirror is identical). I re-downloaded 77 to 81 from the Oxfordshire service at the coordinates in MATCHED.e88751d-from-git.md (each looked at: same junctions, decode fully, no blank rows) and copied 89 to 91 from roadworld-scratch/tjunction2/cand (c3, c11, c9; decode fully). docs/reference/INDEX.md and aerial/INDEX.md are zero-filled and were NOT rewritten by me. New photos to log (source: Oxfordshire 12.5 cm aerial service, 70 m box, private): aerial/94_oxon_ortho_tjunction_wide_mouth_a41_12cm.png (51.92409, -1.135973: rural T, 33 m mouth, ladder centre), aerial/95_oxon_ortho_tjunction_wide_mouth_tertiary_12cm.png (51.900925, -1.139912: urban wide corner, kerbed, not used), aerial/96_oxon_ortho_tjunction_wide_mouth_b4030_12cm.png (51.943694, -1.211178: wide mouth with ghost hatching, not used).
- Strip width measured only on photos that decode fully, all re-downloaded today: aerial 77, 80, 81 (single carriageway) and A34 aerial 74 (dual, 51.7541 -1.2969, 80 m). Not measured: b_road_rural minors (77, 80, 81 minors: no edge line, asphalt edge only) and country_lane (89 to 91: no edge line).
- OPEN, reason b (evidence: FAULTS.md R1): audit next-builder items 11 and 12 (plain lane arrows and a solid centre line on the main road of 81 and 90; the wide flared mouth and wider minor road of 90). The photos show them only beside an extra lane or ghost pocket (81: third lane at the approach; 90: a 12 m wide road with a solid line and an 8 m minor road), not on a plain two-lane T; the brief excludes ghost islands. The mouth marks of 90 (full-mouth double dotted line, triangle) are rendered (c90_b.png).
- OPEN, reason a/b: urban kerb end and the line over the parking zone (audit faults 13, 14): no photo has painted bays (aerial 86 and 87 re-fetched: cars parked with no bay paint). The T fixtures of this round have no bays (all rural). The urban render u1 still has bay dividers from region data (an estimate): flagged to the owner in FAULTS.md R3.
- Unreal not touched: the new region keys `new_build_hard_strip`, `new_build_width_m`, the line-style field `rungs` and road type `a_road_rural_hatched` are not wired there.
- Photo 80: the audit and MATCHED.md call it a hatched EDGE; my 6x crops show a hatched CENTRE (FAULTS.md Pass 1 item 1). Built as a centre marking.
- Photos 81 and 90 main roads are not two-lane: renders are two-lane there (COMPARE.md).
- Not verified: nothing run in Unreal; renders are straight-road layouts.

## Prior audit items

Round 2 AUDIT.md (tjunction2): fault list F1 to F15, then its "For the next builder" list.

| Item | Status | Proof |
|---|---|---|
| F1 kerb strips float about 2 m off the asphalt on rural roundabout arms | fixed | pavement bands, render_mesh conform snapping and splitter kerb lateral use paved_left/right; tests/test_kerb_edge.cpp (T fixtures, watton and brynich layouts) fail on the old code (mutation run: 23 assertion failures) and pass now; rb_watton.png, rb_brynich.png |
| F2 2 m asphalt beyond the edge lines of the rural A | fixed | hard_strip 0.125 m (+0.225 m inset = 0.35 m beyond the line centre; measured 77 0.48, 80 0.40, 81 0.15); test_region_pack and test_tjunction_mouth "asphalt beyond the main road's edge line" |
| F3 minor road edge lines | fixed | marking set rural_minor for b_road_rural; test "rural minor road has no edge lines" |
| F4 aerial 80 hatched strip | fixed, with a correction (it is the centre, not the edge: audit reading doubtful, b) | c80_b.png, c94_b.png; style ladder_centre with new `rungs` field; road type a_road_rural_hatched; markings tests |
| F5 per-corner radii | fixed | gen.mjs --rf/--rb; cases.sh: 77 7.7/8.3, 80 7.5/9, 78 8.5/8.5, 79 11/16, 81 10/3 (obtuse/acute, fitted to the 18 m mouth), 94 4/20. Defaults a player gets: rural B onto rural A 8 m, lane onto A 10 m (mean mouth of 89, 91, 90 = 24 m); wide mouths (79, 94) need overrides |
| F6 camber test skip | fixed | test_markings "surface height callback": give-way line, triangle and stub checked against render_mesh JunctionSurface within 2 cm (junction_checked > 50 asserts they were measured) |
| F7 hand-in: Prior audit table, composites, scene check, MSVC | fixed | this table; every composite in COMPARE.md exists; scene check 20/21; MSVC 444/444 below |
| F8 case 3 marks | fixed | 6x crops of 89, 90, 91: 90 and 91 carry the dotted line, 89 only a thin broken row (1 px wide, 1 to 2 m pitch = the broken edge line); give_way.skip_unmarked default false; tests flipped (lane has a mouth-long line plus triangle by default, the opt-in key keeps the old behaviour) |
| F9 case 2 third photo | fixed | aerial 94 fetched, measured (33 m mouth), rendered c94_b.png; 95 and 96 fetched, not used |
| F10 stub continuity | fixed | stub marks fitted to the stub (anchor_end): skews_sheet.png |
| F11 arrows, solid centre | open (b) | see above and FAULTS.md R1 |
| F12 case 3 render of 90 | partly: marks and mouth done, road widths not (b: photo is not a single-track lane) | c90_b.png |
| F13 urban kerbed T | open (a/b) | u1, u2 renders; u2 (rural A + residential): kerb strips end flush on the edge line, no overhang |
| F14 hygiene | fixed | tracked logs deleted (e39eec4); COMPARE.md says straight roads, mouth only |
| F15 straight road export | stated | COMPARE.md |
| Round 1 items 1 to 9 | as in the tjunction2 table; item 9 fixed (logs); item 4 (apron) now also holds for roundabouts (F1) |

## Reference files opened

Case: 1 plain rural T | Opened: aerial/77_oxon_ortho_tjunction_rural_t15_12cm.png, aerial/81_oxon_ortho_tjunction_rural_t7_12cm.png, aerial/80_oxon_ortho_tjunction_rural_hatched_edge_t8_12cm.png
Case: 2 wide mouth | Opened: aerial/78_oxon_ortho_tjunction_triangle_t16_12cm.png, aerial/79_oxon_ortho_tjunction_triangle_t36_12cm.png, aerial/94_oxon_ortho_tjunction_wide_mouth_a41_12cm.png, aerial/96_oxon_ortho_tjunction_wide_mouth_b4030_12cm.png
Case: 3 single-track lane | Opened: aerial/89_oxon_ortho_lane_tjunction_single_track_c3_12cm.png, aerial/90_oxon_ortho_lane_tjunction_single_track_c11_12cm.png, aerial/91_oxon_ortho_lane_tjunction_single_track_c9_12cm.png
Also opened: docs/reference/MATCHED.e88751d-from-git.md, docs/road-marking-rules.md, roadworld-wt-tjunction/docs/progress/tjunction/AUDIT.md, STATUS.md, FAULTS.md, after/B1_top_down.png, roadworld-scratch/audit-tjunction/r_skew60L/top.png, r_skew60R/top.png, r_skew45L/top.png, docs/progress/tjunction2/AUDIT.md, STATUS.md.

## Own fault list and residual

Three passes in FAULTS.md. Residual: R1 extra-lane layouts of photos 81 and 90 (ghost or turn lane), R2 straight 6.4 m minors against curved 5 to 8 m ones, R3 urban bay dividers (estimate), R4 wide mouths need overrides.

## Changes (file:function)

Measurements (rectified 12.5 cm photos, 8 px per m, by eye +-15 %): edge line centre to asphalt edge 77 0.48 m, 80 0.40 m, 81 0.15 m; A34 dual (74) about 1.2 m, kept at 1.0. Ladder: 7.3 m marks, 1.9 m gaps, lines 1.9 m apart, bars 3 m apart.
- sim_core/src/junction_geometry.cpp (pavement bands, about lines 382-421): bands start at paved_left/right. SHARED, applies to every junction incl. roundabouts.
- sim_core/src/render_mesh.cpp `conform_ring`: snap pavement vertices to the paved edge. SHARED.
- sim_core/src/junction_roundabout.cpp lines 856-857: splitter island lateral uses paved_*. ROUNDABOUT FILE, 2-line edit for the merger.
- sim_core/src/markings.cpp: `dashed_polyline(anchor_end)`, `approach_centre_stubs`, style parse `rungs`, `emit_rungs`, `emit_line` hook. SHARED with roundabout3.
- sim_core/include/cp/markings.h: `Rungs`, `LineStyle::rungs`.
- sim_core/include/cp/region_pack.h and src/region_pack.cpp: `RegionPack::new_build_hard_strip`, `CrossSectionSlot::new_build_width`.
- data/regions/uk: road_types.json (a_road_rural hard_strip 0.125 + new_build_width_m 1.0, b_road_rural markings rural_minor, new a_road_rural_hatched), region.json (new_build_hard_strip false, lane onto A corner 7 -> 10 m), marking_rules.json (style ladder_centre, sets rural_minor and rural_hatched, give_way.skip_unmarked false). marking_rules.json and region.json are shared with roundabout3.
- tests: new tests/test_kerb_edge.cpp (+ CMakeLists), test_tjunction_mouth.cpp (lane tests flipped, strip and minor-edge test, caps 27/40 m), test_region_pack.cpp (hard strip, toggle, 10 road types, marking set names), test_markings.cpp (surface test), test_junction_round3.cpp (lane row 10 m).
- Tools: docs/progress/tjunction3/gen.mjs (--rf/--rb), run.sh, cases.sh, skews.sh, comp.py.

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| Kerb strips meet the asphalt on roundabout arms | docs/reference/_compare/tjunction3/rb_watton.png, rb_brynich.png |
| Case 1 mouth, line, strip 0.35 m, no minor edge lines | c77_b.png, c80_b.png, c81_b.png |
| Ladder centre | c80_b.png, c94_b.png |
| Case 2 | c78_b.png, c79_b.png, c94_b.png |
| Case 3 | c89_b.png, c90_b.png, c91_b.png |
| 90/60/45 degrees, both hands, stub rhythm | skews_sheet.png |

## Suite and checks

gcc 16.1 Ninja Release, build dir <worktree>\build: sim_core_tests.exe 444 test cases, 444 passed, 1 skipped; 3,541,732 assertions, 2 failed (the known pier case in test_structure_mesh.cpp). MSVC 19.51 (Visual Studio 18 2026) Release, clean build in roadworld-scratch/tjunction3/build-msvc: 444 test cases, 444 passed, 1 skipped; 3,541,732 assertions, 2 failed (the same pier case). prototypes/road-draw: build.mjs then scene.mjs --check 20/21 (no_bare_steps, baseline); index.html reverted. check_handin: run at the end (see the report).

## Next step

Fresh auditor. Then: a ghost island / turn pocket round (photos 81, 90, 96), wiring of the new keys in Unreal, wide-mouth defaults by road class if the owner wants them.
