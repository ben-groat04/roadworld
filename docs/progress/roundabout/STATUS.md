## Skipped, refused or failed

References opened: 25 of 25 listed (the 9 files the brief lists, plus the 16 case-A rows of MATCHED.md). Nothing is "not opened". Honest note on the street INDEX: I read its first 80 lines and the roundabout entries (27, 28, 30, 87 to 89) rather than every line; the three approach photos it lists for roundabouts (27, 28, 30) were opened as images.

- Nothing refused. Nothing failed in the final state.
- NOT DONE, reported as residual with the reason in FAULTS.md: matched Bloxham islands are paved stub triangles (about 14 x 8 m), mine are grass teardrops 14 x 4.8 m (R-a); no kerb face or yellow lines on islands (R-b); ring lane dashes use the road 2/4 m style, photos 66/72 show about 1/3 m (R-c); no entry arrows or zig-zag (R-d); outer edge line ends square at the mouth instead of curving into the ring (R-e).
- Item 7 (stone slab, black contour lines): cause found, not fixed here. The slab is the minor road's bridge deck (parapet, coping, abutment) because cameras B and K of the interchange fixture stand on it; the black curves are the side faces of an elevated terminal (ring nodes at z 6.24 m) over flat terrain with no earthworks. Earthworks are not in this round's files. The new flat `roundabout` fixture has neither.
- One-way arms (the interchange fixture's slip arms) get no splitter island: no opposing flow to separate. Every two-way arm does (tests count 4 of 4).
- Conflict between sources, decided by me: the independent audit asks for islands 1.2 to 1.5 lane widths wide and 4 to 6 long; MATCHED.md measures the Bloxham islands at about 14 x 8 m. I followed the audit range (the test), and say so in FAULTS.md pass 3, item 13.
- Unverified: Unreal side (not touched; sim_core only). No change to the Unreal lane. The interchange fixture's marks changed (ring now has lane and edge lines from the layout); only its tests ran, not an Unreal import.
- `tools/check_handin.mjs` is not in this branch (cut before it existed); I ran the main checkout's copy on this folder.

## Reference files opened

Case: A1 one arm | Opened: aerial/63_oxon_ortho_cutteslowe_south_arm_splitter_12cm.png, aerial/68_oxon_ortho_bloxham_a361_arm_N_50m.png, aerial/69_oxon_ortho_bloxham_a361_arm_W_50m.png, aerial/70_oxon_ortho_winterbrook_arm_SW_50m.png, aerial/71_oxon_ortho_winterbrook_arm_SE_50m.png, aerial/72_oxon_ortho_bloxham_north_arm_NE_50m.png, aerial/73_oxon_ortho_bloxham_north_arm_W_50m.png
Case: A2 whole roundabout | Opened: aerial/09_m181_single_lane_roundabout_overcast.jpg, aerial/10_a16_a158_partney_roundabout_sun.jpg, aerial/60_oxon_ortho_wolvercote_roundabout_12cm.jpg, aerial/61_oxon_ortho_cutteslowe_roundabout_12cm.jpg, aerial/64_oxon_ortho_bloxham_a361_roundabout_whole_12cm.png, aerial/65_oxon_ortho_winterbrook_wallingford_roundabout_whole_12cm.png, aerial/66_oxon_ortho_bloxham_north_roundabout_whole_12cm.png, aerial/67_oxon_ortho_bicester_catalyst_roundabout_whole_12cm.png
Case: A3 driver's eye and elevated | Opened: street/27_junction-mini-roundabout-village.jpg, street/28_junction-roundabout-splitter-island-elevated.jpg, street/30_junction-roundabout-approach-zigzag.jpg, street/90_kartaview_banbury_roundabout_approach1_37m.jpg, street/91_kartaview_banbury_roundabout_approach1_27m.jpg, street/92_kartaview_banbury_roundabout_approach2_48m.jpg, street/93_kartaview_banbury_roundabout_approach2_39m.jpg, gsv/Screenshot 2026-10-10 175143.png, gsv/Screenshot 2026-10-10 180326.png

Spec documents opened: docs/road-marking-rules.md, the previous round's AUDIT.md (roundabout items 1 to 7 and process item 14), docs/reference/MATCHED.md (all of it up to table 2), docs/reference/street/INDEX.md (see above), plus the previous round's regen.sh and views.json.

What the photos showed that changed the work: 63 and 28 (bars on the entry side only, wedge barred across, line beside the kerb), 64/66/68/72 (give-way dashes curve with the ring and span the entry; 66 ring lane dashes; stubbier paved islands), 30 (kerb-side line up the approach, warning dashes), 09 (all four arms have islands). 60/61 are large multi-lane or painted-ring roundabouts: used for ring spiral/hatching only, not as pairs. 90 to 93 are worn dashcam shots at an angle, used for the island kerb and give-way line weight only.

## Own fault list and residual

Three passes, full text in FAULTS.md. Pass 1: island length, both-side bars, mis-oriented composite, edge lines starting at the flare end, invisible paved island, old tests. Pass 2: the camber bug that hid the middle of every long hatch bar (root cause: ear clipping of a flat quad, fixed with strips), ticks, chord lift, ring marks. Pass 3: conflicting photo proportions. Residual R-a to R-h are all look or data-style items or outside this round's files.

## Changes (file:function)

- `sim_core/src/junction_roundabout.cpp`: `build_roundabout` (flare length = island + wedge, island flank strip from data, ring extents stored on the layout, SplitterIsland::flank).
- `sim_core/include/cp/junction_roundabout.h`: `RoundaboutLayout::ring_in_ext / ring_out_ext`, `SplitterIsland::flank`.
- `sim_core/include/cp/region_pack.h`, `sim_core/src/region_pack.cpp`: `RoundaboutRules::splitter_flank / splitter_wedge` (keys `splitter_flank_m`, `splitter_wedge_m`).
- `data/regions/uk/region.json`: roundabout size classes (islands 12 / 14 / 18 / 24 m long, gap 4 / 7 / 7.5 / 8 m, fillets for class 2 8 m in / 12 m out), flank 1.1 m, wedge 9 m.
- `sim_core/src/markings.cpp`: new `ring_markings` (ring lane line, inner and outer edge lines), `JGen::entry_arc` (curved give-way across the whole entry), `generate_splitter_markings` (no closed outline on two-way splitters, kerb-side lines, bars to the end of the wedge as strips, entry-side ladder only, chord lift on junction z), `generate_edge_markings` (ring lane/edge lines suppressed when a layout supplies them).
- `sim_core/tools/scene_fixture.cpp`: new `roundabout` fixture.
- Tests: new `tests/test_roundabout_markings.cpp` (11 cases, each names its photo); updated `tests/test_junction_round3.cpp` (4 bounds), `tests/test_markings.cpp` (2 tests: bar end on line or kerb, wedge length). `tests/CMakeLists.txt` adds the file.
- `docs/junctions.md`: one paragraph on the round.

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| Every arm has an island, give-way curved across the entry, ring marks all round | after/R1_whole_topdown.png, composite roundabout/C1_whole.png |
| Wedge barred across its full width, line beside the kerb, no closed outline | after/R2_south_arm_topdown.png, roundabout/C2_arm_S.png (vs aerial 63) |
| Orientation-matched north arm | after/R6_north_arm_topdown.png, roundabout/C2b_arm_N.png (vs aerial 68, 72) |
| Entry-side ladder, bars in the wedge (street 28) | after/R5_south_arm_elevated.png, roundabout/C3_elev.png |
| Hazard line and kerb-side line up the approach | after/R3_south_arm_drivers_eye.png, roundabout/C4_driver.png |
| Same-camera movement | before/R1 to R6 beside each after image |
| Item 7 cause | interchange/B_roundabout_south_arm_aerial.png (camera on the deck), interchange/A_roundabout_aerial60.png (arcs at the elevated ring) |

## Suite and checks

Clean builds of the final commit on both compilers: `build-gcc` (MinGW g++, Release, deleted and rebuilt from scratch) and `build-msvc` (VS 2022 generator, Release, deleted and rebuilt from scratch before the last one-line shadow-warning fix; after it, rebuilt incrementally and the roundabout, markings, round3 and region tests re-run).
- gcc: full suite 411 of 411 test cases passed (2 assertion failures belong to the structure-mesh test marked should-fail upstream: "Failed as expected").
- MSVC: full suite 411 of 411 test cases passed (same expected-fail note).
- One new MSVC warning of mine (C4456 in `entry_arc`) was fixed; the other MSVC warnings are in files I did not touch (grading.cpp, render_mesh.cpp, street_lights.cpp, junction_roundabout.cpp line 876, existing dual-carriageway code).
- Not run: `scene.mjs --check` (prototype, unrelated to these files), Unreal.

## Next step

Island style for small rings (blunt paved triangle with a kerb face and hatched tip, aerial 64/65/68), a ring-lane dash style, entry arrows on two-lane arms, and a fix for the flat-quad camber problem for the other long filled marks. T-junction and slip rounds can start: this round touched `markings.cpp` only in the splitter, ring and entry-arc functions plus the suppressed ring edge lines.
