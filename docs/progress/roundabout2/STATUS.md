## Skipped, refused or failed

References opened: 21 of 21 listed (aerial 64, 65, 66, 68, 69, 70, 71, 72, 73; MATCHED.md; round-1 AUDIT.md, STATUS.md, FAULTS.md, after/R1_whole_topdown.png; road-marking-rules.md (grep of its roundabout and give-way lines only: it has no roundabout section, "Not yet extracted"); street 90, 91, 92 and gsv 175143 as the case-3 panels in K3 composites). Nothing "not opened".

- Restart: the inherited tree (about 13 modified files of an earlier builder) did not compile and failed 27 assertions. I kept its data (one-lane `roundabout_ring` plus `roundabout_ring_2lane`, island and corner values, ring-lane style), the splitter/ring/hatching changes and its tests, fixed what was broken (below) and reverted nothing wholesale.
- NOT MET: brief item 6 "kerb face": the paved island is pale and visible in the flat render (after/C2_arm_N_topdown.png) but the kerb has no distinct face or colour top-down; I did not change the renderer view. Reason: vertical faces are hairlines in the nadir camera. 
- NOT FIXED (look/data, shared): arm width (b_road lanes 3.25 m, photo arms about 7 m) and wide footways beside arms; photo 68 has less taper hatching and no lane-line needle past the island tip; fixture island 27 m vs 33 m in aerial 64.
- Brief item 1 (flare length/kerb radii): measured, not changed: aerial 68 flare about 35 m with island base 7 m (spread 3.5 m per side), which the inherited data (splitter_width 7, wedge 5, min taper 14 m) already gives; corner radii in region.json entry 10/12/12/18 m, exit 12/16/24: entry/exit radii from aerial 64/68 are about 12 m entry and 25 m exit by eye (+-30 %); class 2 values (10 / 12) kept as within that error, no precise measurement. Unverified.
- Unverified: MSVC build (gcc only this round, per "one compiler at a time"); Unreal not touched; `scene.mjs --check` not run (no prototype change).
- Surface test excludes marks within 70 m of the interchange fixture centre (its raised ring needs earthworks) and uses a 3 cm tolerance (junction mesh chord): it fails on the old code (21 cm chevrons, 58 cm edge lines) and passes now.

## Reference files opened

Case: 1 whole | Opened: aerial/64_oxon_ortho_bloxham_a361_roundabout_whole_12cm.png, aerial/65_oxon_ortho_winterbrook_wallingford_roundabout_whole_12cm.png, aerial/66_oxon_ortho_bloxham_north_roundabout_whole_12cm.png
Case: 2 arm | Opened: aerial/68_oxon_ortho_bloxham_a361_arm_N_50m.png, aerial/69_oxon_ortho_bloxham_a361_arm_W_50m.png, aerial/70_oxon_ortho_winterbrook_arm_SW_50m.png, aerial/71_oxon_ortho_winterbrook_arm_SE_50m.png, aerial/72_oxon_ortho_bloxham_north_arm_NE_50m.png, aerial/73_oxon_ortho_bloxham_north_arm_W_50m.png
Case: 3 driver's eye, unsignalised | Opened: street/90_kartaview_banbury_roundabout_approach1_37m.jpg, street/91_kartaview_banbury_roundabout_approach1_27m.jpg, street/92_kartaview_banbury_roundabout_approach2_48m.jpg
Also opened: gsv Watton 175143 (via the K3 composites; street 28 not re-opened this round)
Specs: docs/reference/MATCHED.md, round-1 AUDIT.md / STATUS.md / FAULTS.md, after/R1_whole_topdown.png, docs/road-marking-rules.md.

## Own fault list and residual

FAULTS.md: Pass 1 (compile break, stub give-way, footway-side entry, sinking strokes, camber), Pass 2 (whole and arm composites), Pass 3 (driver's eye), Residual R1-R5.

## Changes (file:function)

Shared-file edits (listed as required): `sim_core/src/markings.cpp` (compute_arm_layout ring_ext outer side; JGen::entry_arc whole-entry arc on the ring circle with the caller's surface; ring_markings fillet-bounded mouths and curved outer edge line, ring lane style key; generate_splitter_markings hatching only past the tip, island-hugging lane lines; new `densify_stroke` (0.5 m vertex rule) used by slip/mouth/dashed strokes; `emit_gore_poly` cut into 0.5 m slabs; Builder wear anchor), `sim_core/include/cp/markings.h` (`SplitterRule::ring_lane_style`). No edit to junction_geometry.cpp or region_pack.*.
Owned: `sim_core/src/junction_roundabout.cpp` (straight-sided island, tip 0.5 m, nose at end of flare hold), `data/regions/uk/region.json` roundabout block (paving islands, class lengths 7/12/16/24, wedge 5, flank 0), `data/regions/uk/road_types.json` (`roundabout_ring` one lane 6.5 m with outside footway; new `roundabout_ring_2lane`), `data/regions/uk/marking_rules.json` (give_way_ring 0.8/0.6, ring_lane 1/3), `sim_core/tools/scene_fixture.cpp`, `scene_roundabout.cpp` (variants roundabout3/5/small/large/2lane).
Tests: `tests/test_roundabout_markings.cpp` (rewritten earlier: island 1.8-2.6 lane widths, no bar beside island, whole-entry give-way, no dashes on a one-lane ring, 1/3 vs 2/4 ring dashes, edge line curves into mouths), new `tests/test_marking_surface.cpp`, `test_markings.cpp` ("roundabout entry lines span the entering lanes" rewritten: it pinned the one-lane stub, photos 64/68 show the line across the whole entry), `test_junction_roundabout.cpp` island radius 15.6 (R 20 minus 4.4), `test_street_lights.cpp` 25+4.4-0.3, `test_region_pack.cpp` 10 road types.

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| Whole layout vs photo | docs/reference/_compare/roundabout2/K1_whole_64.png, after/C1_whole_topdown.png, before/C1_whole_topdown.png |
| Give-way across whole entry, no beside-island ladder | K2_armN_68.png (after / aerial 68 / before) |
| Variants | variants.png |
| Driver's eye | K3_eye_90_91.png, K3_eye_91_92.png |

## Suite and checks

Clean build (build dir deleted, gcc 16 MinGW, Release, Ninja) of the final tree: ctest 100% (1 of 1), direct run 413 of 413 test cases passed, 1 skipped, 3,773,283 assertions, 2 failed = the known should_fail pier case (test_structure_mesh.cpp:945-946). 3 compiler warnings in the build log (not examined, none in files changed by this round as far as seen: unchecked). MSVC not run. scene.mjs --check not run.

## Next step

Auditor (fresh agent). Then: arm width/footway data, kerb colour in the mesh viewer, street furniture for the driver's eye.
