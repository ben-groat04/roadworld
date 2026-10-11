VERDICT: send back
Audited commit: af8d1c1 (branch agent/roundabout; differs from 306a16b only in one STATUS.md line; the tip did not move during the audit)

Auditor: a fresh agent, not the builder. I wrote my fault list from the renders and photos before opening FAULTS.md or the STATUS claims.

## Skipped, refused or failed (mine)

- Builds and suites ran in a scratch export of af8d1c1 (`roadworld-scratch/audit-roundabout`, made with `git archive`), not in `build-audit-*` dirs inside the builder's worktree: a `git worktree add` checkout stalled for minutes on LFS files, and the builder was still active when I started. The source is byte-identical to the tip for sim_core, tests, data, third_party and prototypes. The only changes in the scratch copy are my own test fixture (`rbvar`, scratch only, never in the worktree) and a junction to the main checkout's `node_modules`.
- `tools/check_handin.mjs` not run (branch cut before it existed; the coordinator runs it).
- Not done: a changed-value mutation run of the new tests (a rebuild of the test target costs about 10 minutes on this loaded machine). I judged the tests from their code instead (section "Measuring tools"). This is reasoning, not a run.
- Photo 63 (the builder's partner for R2) was opened by me for the first time at 512 px (it is 512 px, 64 m). I did not fetch new photos.
- Arrows on the arms: the fixture has one inbound lane per arm, so no arrow can appear; I did not test two-lane arms.
- Not run: Unreal; ring one-way test other than one outbound arm; two-lane ring.
- `prototypes/road-draw` `node build.mjs` ok, `node tools/scene.mjs --check`: 20 of 21 pass, FAIL `no_bare_steps` (749/2207 bad; worst bare ground step 6.87 m at road#0). The branch changed nothing under `prototypes/`, so this is on the base e0c0d4b too; I did not run the base to prove it.

## Reference files opened (all by me, as images)

aerial/64_oxon_ortho_bloxham_a361_roundabout_whole_12cm.png, aerial/66_oxon_ortho_bloxham_north_roundabout_whole_12cm.png, aerial/68_oxon_ortho_bloxham_a361_arm_N_50m.png, aerial/72_oxon_ortho_bloxham_north_arm_NE_50m.png, aerial/63_oxon_ortho_cutteslowe_south_arm_splitter_12cm.png, street/28_junction-roundabout-splitter-island-elevated.jpg, street/30_junction-roundabout-approach-zigzag.jpg, street/92_kartaview_banbury_roundabout_approach2_48m.jpg, gsv/Screenshot 2026-10-10 175143.png (Watton), docs/reference/MATCHED.md (case A rows read). Not opened: aerial 65, 67, 69, 70, 71, 73, 09, 10, street 90, 91, 93, gsv 180326 (the builder lists them as opened; I relied on MATCHED.md's description of them and did not re-check). Per view I opened 4 photos for the top-down views, 4 for the ground views.

Builder renders opened: after/R1 to R6, interchange/A and B. My own renders (scratch, not committed): interchange cameras X1, X3, X4; variants rb3, rb5, small (R 8 m), large (R 30 m), one-way arm, mirrored driving side.

## Pairing table (builder's render vs builder's photo)

| render | builder's photo | valid pair? | why | better photo |
|---|---|---|---|---|
| R1 whole, 4 arms, ring R 15 | aerial 64, 66 | yes for type and size (single-lane 4-arm, island 21 to 33 m). Framing no: R1 is a nadir at 75 m, 70 m tall footprint, the ring fills 63 % of the frame height; photos 64/66 are 130 m squares (ring 34 %). MATCHED.md asked for 113 m. | camera 1.7x too close | re-render at 113 m |
| R2 south arm top-down | aerial 63 (Cutteslowe) | NO. 63 is a signal-controlled multi-lane arm with traffic lights, crossings and cars (opened); the builder's own COMPARE says "busier four-lane arm". Near miss. | | aerial 68, 70, 72 |
| R6 north arm top-down | aerial 68, 72 | yes (one-lane Bloxham arms, ring at the right end, 50 m frame; footprint 50.4 m matches) | | |
| R3 driver's eye | street 30 | NO. 30 is a signalised town arm with zig-zag, a green light, a one-way arrow and a footway; the fixture has none of those, and the builder lists them as residual R-d. Camera also 1.6 m / 55 deg vs the dashcam set (1.2 m, 70 deg, horizon 40 %). | | street 90/91 (same type, Banbury, 37 m and 27 m), gsv 175143 (Watton, hatching and give-way) |
| R5 elevated | street 28 | weak. 28 is a 20 mph town street with a grass island 25 x 6 m, double yellow kerb lines and a tight kerbed ring; R5's rural 40 mph arm differs. MATCHED.md also grades it "A3 weak". | | gsv 180326 |
| R4 oblique whole | none named | no matching photo | aerial 09 is the only oblique, MATCHED rates it layout only | |
| interchange A, B | none | diagnostic only, no photo needed | | |

Valid pairs: 2 of the builder's 6 (R1 as a type match with a wrong zoom, R6). R2 and R3 are near misses; R5 weak; R4 has none.

## Fault list (mine, written before reading FAULTS.md), most serious first. Layout and markings are scored apart from look.

Layout and markings

1. Island width is too small and its shape is a spike, not the matched stub. Photos 64 and 68 (the north island of 64, 60 px by 100 px at 8 px/m = 7.5 x 12 m; 68 at 150 to 210 px wide = 7.5 m, tip rounded) and 72 (smaller islands about 5 x 6 m on the W arm of 66) show triangles with a blunt tip and a flat base on the ring; base 2 to 2.5 lane widths. Render R1/R2/R6: island base 4.8 m (1.5 lane widths), length 14 m, outline concave so that over the first third it is already a needle. This is the data class width 7.0 minus 2 x 1.1 m flank taken off the island (`junction_roundabout.cpp` `h_edge = h0 - flank`) and an exponent profile (`kIslandShape`). Visible in R1, R2, R4, R6.
2. Hatching in two places. Brief: hatching only in the nose taper. The render has the nose wedge (about 9 m, correct) AND a ladder of 5 to 7 bars beside the island on the entry side of every arm (R1 north and east arms, R2 top, R5). Photos 64 and 68 show no hatching at all beside the island; 72 shows a diagonal-hatched tip; only street 28 (a 20 mph street) shows a ladder beside a kerb. `test_roundabout_markings.cpp` requires `beside >= 4`, i.e. it enforces the fault.
3. Give-way line: in R1 the north and east arm lines are short chords from the island tip across the lane (about 3.5 m); photos 64/68 show dashes following the ring edge. Acceptable at this scale; the test (one circle, full lane span) holds. Minor.
4. Flare is long: the arm widens from 2 lanes to island plus 2 lanes over about 27 m (R2, 18 px/m, from y 500 to y 10); the matched Bloxham flares are about 20 m with a kerb radius 12 m. Unverified, one measurement.
5. No entry deflection: all arms run radially into the ring with a straight approach; photos 64/66 have offset or curved arms and 8 m kerb radii. A highway engineer would say entry path speed is too high. Not in the finish line.
6. Outer ring edge line stops at an angle at each mouth and does not curve into the entry as in photos 64 and 72 (the builder's R-e; confirmed in R1).
7. Ring lane dashes 2 m / 4 m. Photos 66 and 72 show about 1 m / 3 m (MATCHED.md, aerial 72; I could not measure the dash length myself at this resolution). The test would also pass at 1/3 (see Measuring tools).
8. No island kerb face, no yellow lines, no chevron sign, no arrows (builder's R-b, R-d). Arrows cannot be tested on this single-lane fixture.

Look

9. Island is grass on dark ground; photos 64, 65, 66, 68 show pale paved or tarmac islands with a pale kerb. The builder reverted from asphalt because "the island vanished on a flat-shaded render" (FAULTS item 5): that is a reason to fix the renderer (kerb face and a lighter paving), not to choose the surface that the photos contradict. Also the test `splitter_surface == "grass"` pins it.
10. Black speckles on the inner ring edge of the 3-arm variant (rb3, right side of the ring at the inner kerb): coincident faces. Not in the 4-arm renders.

Variants (my renders, `RB_*` environment fixture in the scratch copy)

- 3 arms (0, 120, 240 deg), 5 arms (72 deg apart): all arms get an island, give-way line on every entry, ring dashes continuous. rb3 shows the black speckle (item 10). Nothing crashes.
- Small ring R 8 m: the island is longer than the ring is wide (class 1 islands 12 m x 4 m plus a 9 m wedge on a 16 m outer diameter ring); markings crowd but remain legible. Ring dashes thin to a handful.
- Large ring R 30 m: islands keep 14 to 18 m length; ring has a lane dash; the ring end of each island is a straight radial cut and the give-way dashes sit on the arc. Looks consistent.
- One-way arm (north outbound): no island and no entry mark, as designed (R-f); the outbound arm still gets a flared mouth and a centre dash on a two-lane road. Fine.
- Mirrored driving side (right-hand): the give-way lines and the ladder flip to the correct (north) lane of the east arm; the layout is a true mirror. Passed.

## The island size decision

Decision for a single-lane 4-arm ring with an outer diameter of 35 to 45 m (the fixture; Bloxham 64/66, Winterbrook 65, Bicester 67): the matched photos win. Base about 7 m (2 to 2.5 lane widths), length about 10 to 14 m (3 to 4.5 lane widths), blunt rounded tip (radius about 0.5 m), pale paved or tarmac with a kerb. Evidence: aerial 64 (north island 7.5 x 12 m, east island 9 x 6 m), 68 (7.5 m base), 66/72 (smaller islands 5 x 6 m on the 21 m ring), and even street 28, the photo used for "narrow", shows a base about 2 lane widths. The "1.2 to 1.5 wide, 4 to 6 long" range comes from the earlier audit and from aerial 63, which is a signalised multi-lane arm of a different class; it does not fit this class. The builder's test `island 1.2-1.5 lane widths wide ... 4-6 long` locks in the contested number and would FAIL a photo-correct 2.3 lane-width island. Keep the length band, change the width band to 1.8 to 2.6 lane widths for classes 1 and 2.

## Item 7: the stone slab and the black contour lines

Verified true, with a render from different cameras. X4 (camera 25 m up, east of the bridge, `out/ic/X4`) shows the slab is the minor road's bridge: a concrete abutment, coping and parapet crossing the dual carriageway, with the south approach road climbing to it. X1 and X3 (cameras at ground level, 3 m and 9 m) show the elevated terminal roads hovering over flat green ground (z 0) with no embankment or cutting; the black arcs and long thin black lines are the vertical side faces of the ring and slips at z about 6.25 m seen at a grazing angle (visible as dark curves on the grass in X1, and hair lines above the horizon in X3). In the game the grading layer (earthworks) builds embankments, so a player will see this only where earthworks are off or fail; on the raw fixture it is a fixture artefact. The builder's explanation is correct. The "staircase" the owner saw is the abutment and approach slab seen from the deck cameras (B, K).

## Check 1: `region.json` changes, who reads them

Changed keys (UK `roundabout` block only): `size_classes[0..3]` fields `entry_corner_radius_m` (6/10/14/18 to 6/8/12/18), `exit_corner_radius_m` (8/16/24/32 to 8/12/18/32), `splitter_length_m` (14/20/26/30 to 12/14/18/24), `splitter_width_m` (2.0/3.0/4.0/4.8 to 4.0/7.0/7.5/8.0); new `splitter_flank_m` 1.1, `splitter_wedge_m` 9, and a comment key. Nothing outside the `roundabout` block changed. Readers: `junction_roundabout.cpp` (`build_roundabout`, corner radii, splitter shape, arm shape length which now includes `splitter_wedge`), `render_mesh.cpp:1574` (loop over `size_classes`, roundabout mesh only), `region_pack.cpp` (parsing), and tests `test_junction_round3.cpp`, `test_junction_roundabout.cpp`, `test_region_pack.cpp`, `test_roundabout_markings.cpp`. No T-junction, slip, merge, marking or Unreal code reads those keys (grep over sim_core, tests and the Unreal plugin sources; the Unreal hit is only compiled binaries). The testland pack has its own size classes and is untouched. The T-junction and slip branches therefore only conflict textually if they also edit the `roundabout` block of this file. Note the corner radius changes (class 2 entry 10 to 8 m, exit 16 to 12 m) have no photo behind them in the builder's notes: the builder only discusses island length, width, flank and wedge.

## Check 2: long marks sinking below the surface

The builder's strip fix (vertex pair every 0.5 m) is right for hatch bars. I tested the other marks on the interchange fixture (cambered dual carriageway and slips with vertical profile) by sampling every white-marking triangle against the asphalt mesh at 5 points (script `crown.mjs` in the scratch folder). Triangles with edges of 1 to 2 m (arrows, short strokes): none sank (minimum -0.6 mm). Triangles with edges of 2 to 8 m (gore hatching and chevrons on the slip diverges at x about 165 m): 40 sink between 5 mm and 8 cm below the surface at their centroid (worst -0.078 m, edges 8.0 m); this confirms the builder's suspicion for filled gore marks. Triangles with edges over 4 m: 162 samples more than 5 mm below, including two 50 m triangles at the slip taper (x 194 m) that sit 39 cm below the road, so those long strokes are buried under a vertical curve. That last one is not a crown effect but a missing vertex-density rule on long straight strokes; it is outside this branch's changes (pre-existing) but it would hide a line in the game. The same strip fix, applied generally in `triangulate_marking`, is the cure.

## Measuring tools

- views.json cameras: R2 and R6 give a 50.4 m footprint as MATCHED.md asks (54 m at 50 deg vs 43 m at 60 deg: same footprint). Good. R1 is 1.7x too close (see pairing). R3 uses 1.6 m / 55 deg and the horizon at 47 % instead of 1.2 m / 70 deg / 40 %; R5 is 7 m high at 52 m, street 28 is about 4 m high and 20 m from the island. The pairs for R3 and R5 are therefore looser than the composites suggest.
- `island count 4 of 4`: counts layout islands with polygon and paint at least 3 vertices. It cannot fail if the mesh builder drops an island and does not check size or position. Weak but not wrong.
- Give-way test: checks span of the entry lane (within 0.1 m), that it lies in the entry lane window, and that all points lie on one circle (rmax - rmin < 0.4 m). That one is real; it would fail for a straight bar or a half-width line.
- Hatching test: requires 3 bars past the nose and 4 beside the island. There is no check that hatching stays in the taper: a spill beyond the taper passes, and removing the beside-ladder (which the brief asks for) fails it. The test enforces the opposite of the brief.
- Island size test: hard-coded 1.1 to 1.55 lane widths wide, 4.0 to 6.2 long; fails a photo-correct island (see decision above).
- Ring dash test: allows a largest gap of 7.5 m and a count of at least 0.9 x C/6; a 1 m / 3 m style (C/4 dashes, gaps 3 m) passes, so it cannot tell the data style 2/4 from the photo style 1/3.
- Outer edge line test counts a third of the circle only; it cannot fail for the square end (R-e).
- Photo-named tests: the names cite aerial 09, 60, 63, 64, 66, 68, street 28, 30; several of these (60, 63, 30) are not valid matches (60 is a large multi-lane ring; 63 and 30 are signalised) so a test "demanded by the photo" is demanded by the wrong photo.

## Suite numbers (clean builds of af8d1c1)

- gcc 16 (MinGW, Release, Ninja, fresh build dir): 411 of 411 test cases passed, 1 skipped, 3,543,602 assertions of which 2 failed ("Failed as expected": the known `should_fail` pier case in `test_structure_mesh.cpp`). Status SUCCESS.
- MSVC (VS generator, Release): see the line below.
  Result: 411 of 411 test cases passed, 1 skipped, 3,543,602 assertions, 2 failed (the same expected pier case). Status SUCCESS. Both compilers match the expected "every case passes with exactly 2 failed assertions".
- Prototype: `node build.mjs` ok; `node tools/scene.mjs --check` 20 of 21, FAIL `no_bare_steps` (not touched by this branch).

## What the builder did not find

Faults 2 (the ladder is in the test), 1 (the width is subtracted by the flank; the builder frames it as an audit-range conflict only), 4, 5, 10, the pairing errors for R2 and R3 (the builder wrote that 63 is "busier" but still scored the pair), the R1 zoom, the weak tests, the corner-radius changes with no photo, the unrelated buried 50 m strokes, and the sunk gore hatching. Claims I could not reproduce: none; every claim of the builder that I tested held (ring marks all round, give-way across the whole entry, one island per two-way arm, item 7 cause). The builder's honesty items (R-a to R-h) are accurate; its "N of 25 opened" line is not verifiable from here.

Residual items that look fixable now: R-a (island shape, width, kerb and surface) and R-b (kerb face and yellow lines) are the main work and need no new engine feature, only the data and renderer; R-c (a ring dash style key); R-e (curve the outer edge line into the mouth); R-d is a separate two-lane-arm round; R-g needs no change (fixture artefact).

## For the next builder

1. Make the island a stub: base 1.8 to 2.6 lane widths (do not subtract the flank from the island on both sides: put the ladder strip on the entry side only, or drop it), length 10 to 14 m, tip radius 0.5 m, straight-sided triangle with the flat base on the ring. Change `test_roundabout_markings.cpp` `island 1.2-1.5 ...` to the photo band and cite aerial 64, 68 and street 28 base width.
2. Remove the ladder beside the island on the exit-free arms, or make it data-driven off per arm (`splitter_ladder: false` for the UK single-lane rural class), and change the hatching test to: bars only between the nose and the end of the wedge, none beside the island. Photos 64 and 68 have none.
3. Paved island with a kerb face and pale paving (Bloxham 64, 68, 65). If the flat shading hides it, fix the shader/colour of the paving, not the choice of surface. Change `splitter_surface` and the pinned test.
4. Re-pair the views: R2 with 68/70/72; R3 with street 90/91 and gsv 175143 at 1.2 m, 70 deg, horizon 40 %; R1 at 113 m for aerial 64/66; R5 with gsv 180326; say "no matching photo" for R4.
5. Give the ring its own dash style (1 m / 3 m) and a test that fails for 2/4; curve the outer edge line into the mouth with a test on the tangent at the entry.
6. Apply the strip triangulation (vertex pair every 0.5 m) to every long filled and stroked marking in `triangulate_marking`, then add a test on the interchange fixture: no marking triangle more than 5 mm below the asphalt at its centroid (my `crown.mjs` finds 40 gore triangles at up to 8 cm and two 50 m strokes at 39 cm today).
7. Check the corner radius changes (class 2 entry 10 to 8 m, exit 16 to 12 m) against a source before keeping them; the notes give none. Tell the T-junction and slip lanes the roundabout block of `region.json` changed (only that block; nothing else reads it).
8. Look at the black speckles on the inner kerb of a 3-arm ring (my rb3 render), and the 12 m island on an 8 m ring.
9. Do not commit any `docs/reference` content: the worktree's `docs/reference` is a link to the main checkout's private folder and shows as untracked (`?? docs/reference/`); delete the link before a commit that stages everything. Nothing from it is committed on this branch (checked with `git ls-files`).
