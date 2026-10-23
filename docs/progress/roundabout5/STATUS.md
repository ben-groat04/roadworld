## Skipped, refused or failed

References opened: 18 of 18 listed

Opened as images: aerial 64, 65, 66, 68, 69, 70, 71, 72, 73; street 90, 91, 92, 93; R1_whole_topdown.png (in the before composites). Opened as text (excerpt): docs/reference MATCHED.md, docs/road-marking-rules.md, street INDEX.md, round-1 STATUS/FAULTS/AUDIT.

- UNVERIFIED / PARTIAL (read these first)
  1. Central island tone: the island is a dark olive disc, not the photo's mid green; the 0.7 m mound shows as a kerbed rise but hides little at eye height (E_S_27m). Not fixed to the photo tone.
  2. Crossing slabs (item 21) exist as geometry (two per splitter, 1.2 m, on the tactile paving surface) but have the same tan as the footway, so they read only as geometry, not as the photo's pale buff slabs.
  3. A thin white "hook" stroke beside the give-way arc on the W and S arms (about (-25, -7)). Identified as marks `roundabout_entry give_way_ring` (edge 8, node 12) plus a `lane_line warning_low` ending at (-24.6, -6.5); not changed: I did not prove it wrong against the photo.
  4. Hairline seams at arm trim lines in the top-down render (no crack in the mesh: seam test passes).
  5. Island outline bound is 1.0 m (main-session ruling for item 20); audit item 6 wanted 0.5 m. Measured worst: E 0.60, N 0.95, S 0.78, W 0.69 m. Not met at 0.5. Evidence for reason (b): the worst points are the island base corners on the ring circle (N (3.59, 25.10) radius 25.35, E (24.9, 5.9) radius 25.6) where the hand trace itself lies 0.35-0.6 m outside the traced 25.0 m ring radius.
  6. `node prototypes/road-draw/tools/scene.mjs --check` ran: 20/21 pass; FAIL no_bare_steps (749/2207, worst 6.9 m at (1681,1848)) is in the browser prototype's terrain; no file under prototypes/ was changed by this round; not investigated.
  7. Class 2 ring (aerial 65, 66, 70-73), its chevron kerb and ghost box, and classes 1 and 4: NOT in this round (main-session scope split; next round). Items 3, 12, 14 below.
  8. MSVC full suite did not complete in 900 s: unverified (subset 118/118 passed). See "Suite and checks".
- No BLOCKED items: no test bound was loosened (one test expectation changed with a source, see Changes: the paving-area test now allows the crossing slabs).

## Prior audit items

| Item | Status | Proof (image or test) or reason a/b with evidence |
|---|---|---|
| 1 splitter islands read as paint | fixed | after/A_N.png, A_W.png, E_S_27m.png: paved pale top (`splitter_surface` "paving"), raised kerb face, bollard each; tests test_region_pack and "render mesh: roundabout islands take their surfaces" |
| 2 central island no fill or height | partly fixed | grass surface, kerb face, 0.7 m mound (`central_island_mound_m`); tone dark olive, see unverified 1 |
| 3 class 2 untraced (65/66) | next round (main-session scope split) | Next step |
| 4 kerb within 1.0 m at every 1 m station | fixed | test "trace Bloxham A361 (aerial 64): the generated kerb outline follows ..." bound 1.0 m, zero stations over, no percentage allowance; P1 composite |
| 5 lane beside splitter within 0.5 m, 3 stations per arm | fixed | test "... splitter islands match the traced outlines, and the lanes beside them keep the photo's width", bound 0.5 m |
| 6 island outline bound 0.5 | open, reason (b) | unverified item 5 |
| 7 per-arm overrides hiding fillet error | fixed | class defaults in region.json (class 3 entry_tip 6.8, exit 7.5, exit_tip 7.3) reproduce the arms within the bounds; remaining overrides are the traced `corner_fit` pairs and island sizes in bloxham_a361.json |
| 8 kerb kinks | fixed | new test "trace Bloxham A361: the generated approach kerbs have no kinks"; kerbs from the traced polylines; pavement outer edge offset along its own normal (junction_geometry.cpp); A_W, A_N |
| 9 entry deflection in K3 | fixed | after/E_S_27m.png, E_S_37m.png: tight curved kerb into the ring, splitter and bollard visible; compare street 90-93 |
| 10 relaxed test bounds | fixed | band variation 0.8, dash gap >= 1.3, `len > prev_len` restored (test_roundabout_markings, test_junction_round3) |
| 11 footway on every side | fixed | per-side data option: road types `b_road_foot_nearside` / `b_road_foot_offside` (road_types.json); smooth outer edge; A_N, A_W |
| 12 chevron central kerb 65 / ghost box 66 | next round (main-session scope split) | class 2 |
| 13 merge with tjunction | merge of main done (7632657); shared-file list below; overlap with agent/tjunction5 noted, the main session merges | |
| 14 photos for classes 1 and 4 | next round (main-session scope split) | |
| 15 scene check not run | done | unverified 6 |
| 16 junction mesh off the surface by up to 2.25 cm, lift hides it | fixed | adaptive junction refine (render_mesh.cpp, build_junction_mesh): global pass at 0.75 x edge length, then local splits only on triangles more than 0.2 x chord tolerance (4 mm) off the blend, with `on_seam` guard; tests "junction mesh: every interchange junction stays within the chord tolerance" and "markings: no marking vertex sinks ..." (0 sunk vertices on both scenes); interchange junction triangles 111k (101k before, 784k with my first global refine) |
| 17 width helper returns 0.0 on a miss | fixed | helper fails the test on a miss (test_roundabout_traces.cpp) |
| 18 trace report cases assert nothing | fixed | each converted to an assertion or deleted |
| 19 before panels not same fixture and camera | fixed | before/ renders: round 4 state on the same fixture, same cameras (views_final.json) |
| 20 N arm island nose past the photo | fixed within 1.0 m | N island worst 0.95 m; P2 composite |
| 21 pale crossing slabs missing | partly fixed | geometry present, tone not distinct (unverified 2) |
| 22 S arm skewed kerbs | fixed | folded into item 4: zero stations over 1.0 m; A_S |
| 23 MSVC not verified by the auditor | see Suite | |

## Reference files opened

Case: single-lane class 3 roundabout (aerial 64 Bloxham A361) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/64_oxon_ortho_bloxham_a361_roundabout_whole_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/68_oxon_ortho_bloxham_a361_arm_N_50m.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/69_oxon_ortho_bloxham_a361_arm_W_50m.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/90_kartaview_banbury_roundabout_approach1_37m.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/91_kartaview_banbury_roundabout_approach1_27m.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/92_kartaview_banbury_roundabout_approach2_48m.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/93_kartaview_banbury_roundabout_approach2_39m.jpg

Also opened (class 2, read for the next round only): aerial 65, 66, 70, 71, 72, 73.

## Own fault list and residual

FAULTS.md. Residual: unverified items 1-5 above.

## Changes (file:function)

- data/regions/uk/region.json: class 3 widths, `central_island_mound_m`, `splitter_surface` "paving", world_cover entries.
- data/regions/uk/road_types.json: `b_road_foot_nearside`, `b_road_foot_offside`.
- data/regions/uk/roundabout_traces/bloxham_a361.json: `corner_fit` per arm.
- sim_core: region_pack.*, lanes.cpp, markings.cpp, junction.cpp and junction.h (`KerbProfileOverride`), junction_roundabout.*, tools/scene_fixture.* (traced kerb tables, asymmetric splitter outlines), junction_geometry.cpp (outer point offset, eased arc, per-arm widths, mitre).
- sim_core/src/render_mesh.cpp: `refine` (`on_seam`, `only`), `build_junction_mesh` adaptive refine, `build_roundabout_mesh` (apron, mound, bollard, crossing slabs).
- tests: test_roundabout_traces.cpp (restored bounds, kink and sunk-mark tests, real assertions), test_render_mesh.cpp (paving-area test allows the crossing slabs: area >= 95 % of the splitter polygons and <= 105 % plus 2 x 1.2 x 2 m^2 per splitter; source: the slab size in render_mesh.cpp), test_region_pack, test_markings, test_junction_round3, test_roundabout_markings.
- SHARED-FILE EDITS (overlap with agent/tjunction5 and 6 likely): sim_core/src/junction_geometry.cpp, sim_core/src/render_mesh.cpp, sim_core/src/junction.cpp, sim_core/include/cp/junction.h, markings.cpp, lanes.cpp, region.json, road_types.json, tests/test_render_mesh.cpp. The main session merges one branch at a time and runs the suite on both compilers after.

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| whole shape and kerbs | docs/progress/roundabout5/after/C1_whole.png; composite C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/_compare/roundabout5/P1_whole_render_photo64_before.png |
| N arm island | after/A_N.png; P2_armN_render_photo68_before.png |
| W arm island | after/A_W.png; P3_armW_render_photo69_before.png |
| driver's eye deflection, splitter, bollard | after/E_S_27m.png, E_S_37m.png; P4_eye27_render_street91_before.png, P5_eye37_render_street90_before.png |

## Suite and checks

gcc 16 (final code, commit 7720e75 plus the local-refine commit, build -j4): full suite 464/464 test cases passed, 1 skipped; assertions 6971277, 2 failed (the known should_fail interchange bridge pier case, as expected).
MSVC (cl, Release, build 90/90 OK): the FULL suite did NOT finish within the 900 s limit (two runs under machine load; not hung in my subset, the slow world cases are the cost), so full-suite MSVC is UNVERIFIED. The subset render mesh*, trace*, markings*, junction*, region*, roundabout* (118 cases, 6319954 assertions) passed 118/118 on MSVC, 0 failed.
Scene check: 20/21 (no_bare_steps fails, prototype terrain, untouched by this round).

## Next step

Class 2 two-lane ring (aerial 65, 66, 70-73: kerb traces, chevron central kerb, ghost box), then classes 1 and 4 (fetch a photo each), then central island tone and slab tone.
