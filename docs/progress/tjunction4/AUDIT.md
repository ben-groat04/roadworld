VERDICT: send back (real progress: widths, lane arrows, unmarked lanes, bays, mouth defaults for 77 and 79 are right; the list below is fixable)

Auditor: fresh agent (not the builder, not an earlier auditor). 23 Oct 2026. Branch agent/tjunction4, tip d3b3987 (Opus FIRST_LOOK.md committed while I worked; I read it only after my own fault list was written, and it agrees with my list on the main points). Only AUDIT.md written.

## Skipped, refused or failed (mine)
- The builder's window-IoU numbers for 77 (0.941 / 0.932 etc.) were NOT recomputed: search.py needs Python and Python is not installed in this shell. I checked 77 by my own overlay instead (ov77: both corners of the cyan outline sit within about 1 m of the photo's kerb), so the claim "symmetric 10 / 10 matches 77" is confirmed by eye, the numbers are not reproduced.
- Overlays: I did not make new overlays; I traced the builder's cyan outlines (ov77..ov94) against the photo panel at 2x and measured on them (15.6 px per metre on the displayed ov images). Photos opened only through the builder's composite and overlay panels plus aerial 90 stand-alone (see References).
- The mutation check: reproduced (below). Unreal: none touched, none run (brief: No Unreal).
- gcc and MSVC suites run once each, clean builds, one at a time; build dirs deleted.

## FIRST LOOK (composites at normal size, before any claim was read), ranked
1. Case 90 (c90_b, ov90): the lower (obtuse) corner of the side road is a big circular bite. In ov90 the render's void edge sits about 100 px (6.4 m) further right and its top about 6 m lower than the photo's grass island, so the render has about 6 m more asphalt there and the double give-way dashes run past the island. The photo's lower corner is a much tighter curve (radius about 10 to 15 m by eye); the builder's 36 m (spec.json rb = 36) was chosen for the upper sweep and applied to this corner.
2. Centre-line patterns in the mouth zone (c94_b, c80_b, c90_b, c81_b): 94's ladder centre is drawn as plain dashes for about 44 m around the mouth where the photo keeps the ladder through; 80's plain-dash gap is about 38 m long against about 24 m in its own photo and the hatched boxes opposite the mouth are missing; 90's photo has one bold solid white line (about 3x the weight of the render's hairline pair) that ends before the mouth and dashes after it.
3. Defaults are symmetric but 5 of 9 photos are not (c94_default, c79, c91, c78): with no override 94 gets a 16 m sweep on the corner the photo keeps nearly square, and 79's upper corner is a large circle where the photo's kerb is nearly straight (ov79: render asphalt reaches about 4 m further up). The wide-mouth width is right, the shape is not.

## Fault list (most obvious first)
1. Case 90 lower corner R 36 m is a circular bite about 6 m too big (first look 1). Fit the corner to the photo's measured kerb (island top at about 6 m north of where the render puts it); the give-way line must end at the photo's island, not run past it.
2. Main-road centre pattern in the mouth zone is wrong on 94 (photo: ladder continues through the 33 m mouth), 80 (gap too long, about 38 m vs 24 m; hatched boxes opposite the mouth missing), 81 (photo: paired centre lines continue to the mouth, render shows one), 90 (photo solid then dashes; the render's double_white is a pair of hairlines, the photo a single bold line; also the render draws two arrows at the top where the photo shows one, near the bottom). The builder says "followed 80" (R3); 80 and 94 disagree, so the rule must carry a per-type value (a ladder type that keeps the ladder through the mouth), not a compromise that matches neither.
3. Side-road markings missing: 78 and 90 photos show centre dashes and a short solid approach stub on the minor road; the render has none (78 the type has no centre line, 90 `rural_track_5m` none). 80: the render's solid approach line from the triangle is about 9 m, the photo's stub about 4.5 m (ov80).
4. Marks dropped that the photos show: aerial 89 shows a worn broken give-way line along the main edge at the mouth (ov89, photo panel, about x 100 to 180) and aerial 91 a faint triangle on the side road (c91_b, photo, about (797, 285)). Round 3's FIRST_LOOK said "no give-way line at all" for 89; the photos show a faint one. Weathered paint is still paint: the owner compares the picture. Reinstate both (a "worn" variant is not needed; plain marks are fine).
5. Case 89: the main road's centre dashes have a gap of about 6.4 m at the lane mouth (ov89 render panel: gap about 100 px) where the photo's dashes run on at the normal 3 m gap. Opus first look agrees. Cause: a no-centre-mark zone at the mouth; make it follow the photo.
6. Wide-mouth defaults match only in width. 94 default (c94_default): both corners 16 m, the photo's obtuse corner is about 4 m; 79: the upper corner reaches about 4 m too far (ov79). 78 (4 / 9), 90 (8 / 36), 91 (4 / 20) and 94 (4 / 20) all need typed per-corner overrides to match their photos, i.e. 4 of 9 cases do not match by default, and the player's per-corner override is not wired in Unreal (STATUS says so). The builder's reading of "the photos disagree on which corner is swept" (dropped skew exponent) is partly right: acute is swept in 77 and 94, obtuse in 90 and 91. The side the sweep falls on is the side toward which the minor road bends or toward which the main-road edge is open (the field-entrance side); derive it from the minor road's curvature or its approach heading, or ship a measured per-type default (apron: one sweep 16 m, one 6 m) and show 94 and 79 defaults again. Exclusion (b) does not hold: four photos show it.
7. 81: Opus first look says the lower corner is a big circle set too low and the photo's lower side-road edge tapers into the main road with white diagonal lines not drawn. My reading of the overlay is doubtful there (shadow over the photo's lower mouth), so I list it as a check for the builder with an IoU number, not as a confirmed fault; the white diagonals in the photo's mouth are not drawn (confirmed by looking at c81_b).
8. Registration: only 80 is clearly off in the overlays (ov80: the render's far main edge sits about 3 m beyond the photo's tarmac edge, inside the hedge; either the camera is 1.5 m out and the road about 1.5 m too wide, or the width is wrong). 77, 79, 81, 90, 91 register within about 1 m in my reading of the overlays (better than the builder's claim of 1.5 m for six cases), so the builder's "within 1 m only for 77, 89, 90" is too pessimistic; but the rule says every case within 1 m: fit 80 on its lower-left edge line and the ladder boxes, not on the hedge mask.
9. u2 (rural A + kerbed residential): the pavement strips of the side road end in square ends that stand beside the kerbless main road (u2_top.png, about (180..520, 290..310)). Prior audit item 7 asked for the kerb ends at the mouth to be re-checked; the builder says "no photo shows a taper" and left it. A blunt block end is visible to the owner: taper or turn it down into the verge.
10. 79 and 90: the pale hard margin of 90 is symmetric, the photo's is one-sided (builder R4); fixable in data (asymmetric hard strip type), the exclusion "not verified" is not a reason. Photo 90: pale strip on the village (west) side only.
11. 80 photo minor road curves and its upper corner is larger (builder tried a curvature search, IoU 0.74, mask polluted by hedge shadow). Use the lane lines and kerb line, not the mask; or say per (b) with a registration number. Same for 81's lower edge and 78's stub.
12. Tests that pin a value without a photo behind it (see Tests): the apron class 16 m radius row (mean of 79 11 / 16 m and 94 4 / 20 m, no photo shows 16 / 16), the unused `skew` block test (pins code no data uses).
13. Unreal wiring (QUEUE line in STATUS): `new_build_hard_strip`, `new_build_width_m`, `rungs`, `give_way_line`, `arrows_min_lanes`, corner `skew`, 11 new types are not wired. Brief said No Unreal, so open is acceptable this round, but it must stay in docs/QUEUE.md with the owner's gripe: main session to add (the builder wrote the line in STATUS only).
14. Roundabout items (kerb wiggle, slivers, blunt ends): owned by roundabout3, not faults here. The 81 ghost pocket and central hatching: owned by the ghost-island round (the main session lists ghost islands and turn pockets as a later job), not a fault here. The photos' ground cover (hedges, gravel lay-by of 89): not a sim fault; COMPARE.md says so correctly.

## Outline overlay (contract item 18)
- ov77: both corners within about 1 m of the photo's kerb; the main road's edges register; the render's dashes land on the photo's dashes. Builder's claim confirmed. The give-way run on the main edge is about as long as the photo's.
- ov79: main road registers; the lower corner is right; the upper corner is the large circle that the photo's near-straight kerb does not have (about 4 m; fault 6).
- ov81: main road and upper corner register; lower corner uncertain (fault 7).
- ov90: main road and upper sweep register within about 0.5 m; the lower corner is wrong (fault 1).
- ov91: best of the set: both corners and the main road within about 0.5 m.
- ov94: main road registers, apron top edge within about 0.5 m; centre markings wrong (fault 2).
- Builder says only 77, 89, 90 register within 1 m and six to about 1.5 m. Acceptable? No, not as a statement of the rule ("within 1 m", main session), but my overlays show 79, 81, 91, 94 are within 1 m already, only 80 is not; fixable (fault 8).

## Corner rule decision and the c77 IoU
Dropping the skew exponent: right for 77, 78 and 79 (about square, symmetric is fine) and defensible as a default, not as the final answer (fault 6). The symmetric 10 / 10 for 77 is confirmed by ov77 (about 1 m). The IoU numbers are not reproduced (no Python). The rural-minor 10 m comes from one photo (77); 80's measured corners were 7.5 / 9 m (tangent extents), so the table row has one photo of IoU behind it, not three: say so in the test header.

## Prior audit items check (tjunction3 AUDIT.md and FIRST_LOOK.md)
| item | my check |
|---|---|
| AUDIT 1 widths and lanes of 81, 90 | FIXED (c81_b, c90_b; widths pinned in test "road types carry the asphalt widths", sources in the test header) |
| AUDIT 2 arrows and solid centre line | arrows FIXED (c81, c90). Solid line exists but is a hairline pair, photo 90 one bold line: re-opened (fault 2) |
| AUDIT 3 90 mouth flare | upper sweep FIXED (ov90), lower corner NOT (fault 1) |
| AUDIT 4 wide-mouth defaults 79, 94 | width FIXED, shape NOT (fault 6) |
| AUDIT 5 94 half disc | FIXED (c94_b smooth sweep) |
| AUDIT 6 straight versus curved approaches | stated per case in COMPARE.md; 80, 81, 78 stay straight with weak evidence (fault 11) |
| AUDIT 7 bay dividers, give-way over parking, kerb ends | bays and give-way FIXED (u1_top: line ends at the tangent points; bay tests pinned off and opt-in set tested). Kerb ends at the mouth: NOT (fault 9) |
| AUDIT 8 roundabout kerb ends | owned by roundabout3 |
| AUDIT 9 Unreal wiring | open, brief said No Unreal; QUEUE line to add (fault 13) |
| AUDIT 10 indexes for 94 to 96 | main session |
| AUDIT 11 COMPARE says paint and outline only | FIXED (header of COMPARE.md) |
| FIRST_LOOK c77 symmetric corners | open (b) confirmed by ov77, accepted |
| c77 minor edge lines | FIXED |
| c78 wide flared lower corner, one dash on minor | corners FIXED (4 / 9); minor centre dashes and approach stub missing (fault 3) |
| c79 minor unmarked, wider, no edge lines | FIXED |
| c80 hatch spacing, minor curve | ladder boxes bold now (FIXED); mouth-zone plain dashes too long (fault 2); curve open (fault 11) |
| c81 widths, third lane, arrows | widths, arrows FIXED; pocket owned by the ghost-island round |
| c89 give-way and triangle absent | the photo DOES show a worn line (fault 4); builder removed it; re-opened |
| c90 wedge and 12 m road | wedge FIXED, lower corner NOT, centre line weight NOT |
| c91 skew about 30 deg, one sweep, no main centre line | FIXED (ov91 best of the set); faint triangle dropped (fault 4) |
| c94 hatch position, unmarked minor | hatch along the road FIXED, through the mouth NOT (fault 2) |
| skews_sheet | corners equal now; mirror clean; fine |
| roundabout items | owned by roundabout3 |

## Tests: where the expected values come from
- tests/test_tjunction4.cpp (8 cases): widths: photo measurements by eye (header); arrows, solid centre line, no-line-under-5.5 m: photo (81, 90, 91) and docs/road-marking-rules.md; "urban default has no bay lines": rule only (photos 86, 87 show none); give-way off for 89 and 94: photo (but fault 4: 89's photo shows a worn line, so this test pins a fault until fixed, `give_way_line:false` for lane_unmarked); wide mouth: apron 16 m is a mean of two photos with different values, nothing measures 16 / 16 (pins a fault 6 default); chord > narrow + 4 m: a bound, not a measurement; the `skew` block test: pins code no data uses (code is dead in the UK pack).
- tests/test_junction_round3.cpp: new rows 10 m (aerial 77 IoU fit, one photo) and 16 m (above).
- tests/test_markings.cpp: bay tests moved to the opt-in set, default asserts empty; surface test lets residential be empty. Sound.
- tests/test_region_pack.cpp: "21 types" pins a count only; set names list. tests/test_world_cache.cpp: fixture b_road. Fine.
- Mutation check repeated by me: `data/regions/uk/marking_rules.json` line 185 `give_way_line` false -> true: 1 test case failed (4 assertions) in "a lane of the unmarked set carries no give way line" (gcc build, `-tc="tjunction4*"`: 8 cases, 191 assertions, all pass unmutated). Reverted (git status clean).
- Every sim_core/src/*.cpp (35 files) has an Unreal wrapper in unreal/CityPainter/Plugins/CityPainterCore/Source/CityPainterSim/Private/SimCore (38 Wrap_ files incl. three clipper2). No new sim_core .cpp this round; nothing to add.

## Suite, scene, hand-in
- gcc 16.1 (MinGW, Ninja Release, clean build): ctest 1/1 passed (376 s). tjunction4 filter: 8 cases, 191 assertions, all pass.
- MSVC 19.51 (VS 18, Ninja Release, clean build): 452 test cases, 452 passed, 1 skipped; 3,442,719 assertions, 3,442,717 passed, 2 failed (the known pier case). Same as the builder.
- prototypes/road-draw: `npm install` (needed in this worktree), `node build.mjs; node tools/scene.mjs --check`: 20/21 passed (baseline failure no_bare_steps); git status clean after (index.html unchanged/ignored).
- STATUS claims checked: widths table, give-way / arrows keys, 21 types, mutation result: true. "Defaults match 79 and 94 without override": width true, shape not (fault 6). "Within 1 m for 77, 89, 90 only": too pessimistic (fault 8). "Fixed: AUDIT 5, AUDIT 7": true except the kerb end.

## For the next builder (EVERY item; exclusions only (a) too pedantic or (b) my measurement doubtful, said per item)
1. Refit 90's obtuse corner to the photo's island (about 6 m less asphalt); end the give-way dashes at the island. Photo: ov90, aerial/90.
2. Main-road centre pattern in the mouth zone per photo: 94 ladder through the mouth (add a type key so 94 keeps the ladder and 80 its own gap, with the 80 gap measured at about 24 m not 38 m), hatched boxes opposite the 80 mouth, 81 paired centre lines to the mouth, 90 one bold solid line (about 0.3 m, measured) then dashes, and 90's arrows as in the photo (one, lower).
3. Side-road markings: 78 and 90 minors get centre dashes and the short solid approach stub; 80's approach line shortened to about 4.5 m.
4. Put back 89's worn give-way line and 91's faint triangle (and fix the test that pins them absent).
5. 89: close the 6.4 m centre-dash gap at the mouth.
6. Wide-mouth default shape: 94 obtuse corner about 4 m, 79 upper corner about 4 m less; find a rule from the minor road (bend direction or open side) or a per-type asymmetric default; show c94_default and c79_default again; replace the 16 / 16 test value by the measured pair. Show 78, 90, 91 defaults beside the photos too.
7. 81: measure the lower corner with an IoU against the photo (mine is doubtful: shadow) and draw the white diagonals of the photo's lower mouth if they are paint; (b) for the lower corner only, if your IoU shows it matches.
8. Register 80 to within 1 m on the lower-left edge line and ladder boxes, then re-measure its width and corners.
9. Taper or turn down the square ends of the kerb/pavement strips on kerbed side roads at the main edge (u2); show u2 after.
10. Asymmetric hard margin for 90 (data), or an (b) with a measurement.
11. 80, 81, 78 approach curvature: use lane lines and the kerb edge rather than the hedge mask; if still no gain, record the IoU numbers per (b).
12. Tests: rewrite the 16 / 16 and chord tests to the measured values, delete or justify the unused `skew` test (the code path is dead in the UK pack: remove the block or use it), note in the table-test header that 10 m rests on one photo (77) plus 80's 7.5 / 9 tangent extents.
13. Add the Unreal wiring lines to docs/QUEUE.md (main session) with the owner's gripe attached.
14. Main session: restore docs/reference INDEX entries for 94 to 96 (from STATUS).

## References opened: 10 of 10 listed for my method (plus builder composites)
Photos: aerial/90_oxon_ortho_lane_tjunction_single_track_c11_12cm.png stand-alone full size; aerial 77, 78, 79, 80, 81, 89, 91, 94 and 90 through the builder's composite and overlay panels (c77_b, c78_b, c79_b, c80_b, c81_b, c89_b, c90_b, c91_b, c94_b, c94_default; ov77, ov78, ov79, ov80, ov81, ov89, ov90, ov91, ov94, skews_sheet) in docs/reference/_compare/tjunction4/. u1_top.png and u2_top.png in roadworld-scratch/tjunction4/r/. Photos 82 to 88, 95, 96 not opened (not this round's cases). Documents: tjunction3 AUDIT.md and FIRST_LOOK.md, tjunction4 STATUS.md, FAULTS.md, COMPARE.md, INDEX.md and FIRST_LOOK.md (after my fault list), spec.json, tests/test_tjunction4.cpp and the diff of sim_core, data and the other tests. docs/road-marking-rules.md and docs/tasks/tjunction2.md were NOT re-read by me this session (rule numbers taken from the test headers); CLAUDE.md as injected.
