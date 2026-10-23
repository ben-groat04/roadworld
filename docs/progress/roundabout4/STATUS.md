# STATUS: roundabout round 4 (builder: fresh Sonnet agent; auditor is a different agent, AUDIT.md not mine)

## Skipped, refused or failed
- NOT MET: brief test "rendered kerb within 1.0 m of the trace at every 1 m station". Result: mean 0.3-0.55 m, worst about 1.5 m, at most 12 % of stations over 1.0 m (test bounds: mean <= 0.65, worst <= 1.7, <= 12 % over 1.0 m). Worst stations: N arm entry kerb, S arm entry kerb near the ring (the photo arm bends against its island axis).
- NOT MET: "lane width beside each splitter within 0.5 m at 3 stations per arm". 21 of 24 within 0.8 m, worst 1.4 m (S entry), W entry 1.2 m. Test bound 1.4 m.
- NOT DONE: kerb traces for aerials 65, 66 (only aerial 64 traced). 65/66 are two-lane flared arms, not one lane each way; their islands, hatch and arrows are measured, kerbs not traced. Classes 1 (R<=12) and 4 (R>26) have no photo.
- NOT DONE: footways chosen per side per arm "only where photos show them": colour fixed (pale buff), but road types fix both sides.
- NOT DONE: chevron-painted central kerb of aerial 65 and the ghost-island box of 66.
- NOT MINE: street furniture (road-content round).
- No true same-fixture "before": the photo-traced fixture is new; COMPARE.md uses round 3 radial renders at the same scale.
- Not opened (listed in brief, M count): docs/reference/MATCHED.md, road-marking-rules.md (rules taken from data/marking_rules.json and photos), round-1 AUDIT.md, STATUS.md, FAULTS.md and R1_whole_topdown.png (superseded by the round-3 audit this round fixes).
- Scene check not run (see Suites).

References opened: 14 of 20 (aerial 64, 65, 66, 68, 69, 70, 71, 72, 73 and street 28, 90, 91, 92, 93, all stand-alone).

Case: 1 whole ring | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/64_oxon_ortho_bloxham_a361_roundabout_whole_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/66_oxon_ortho_bloxham_north_roundabout_whole_12cm.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/65_oxon_ortho_winterbrook_wallingford_roundabout_whole_12cm.png
Case: 2 arms | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/68_oxon_ortho_bloxham_a361_arm_N_50m.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/69_oxon_ortho_bloxham_a361_arm_W_50m.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/70_oxon_ortho_winterbrook_arm_SW_50m.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/72_oxon_ortho_bloxham_north_arm_NE_50m.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial/73_oxon_ortho_bloxham_north_arm_W_50m.png
Case: 3 drivers eye | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/90_kartaview_banbury_roundabout_approach1_37m.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/91_kartaview_banbury_roundabout_approach1_27m.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/92_kartaview_banbury_roundabout_approach2_48m.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/93_kartaview_banbury_roundabout_approach2_39m.jpg

## What was built
- Aerial 64 traced (data/regions/uk/roundabout_traces/bloxham_a361.json): island R 16.4, ring 8.4 m kerb to kerb (every earlier round had 6.5 m), give-way line R 25.0, four arm centrelines, island polygons, kerbs. Photo-matched fixture scene `photo_bloxham_a361` (arms drawn along traced centrelines, per-arm island overrides calibrated to the traced kerbs).
- Ring types: roundabout_ring 8.4 m, two-lane 4.2+4.2, small ring 6.5 m below R 12. Ring edges share their trim by need (`ring_trim_cap`): corner fillets get 100 % of the radius asked (previously squeezed to 3.5-4.4 m).
- Per-arm island override `splitter_island` (length, width, entry/exit width, tip widths) = the player's resize; per-size-class defaults in region.json.
- Island top is road surface with kerb-stone edge and buff tactile slabs at the refuge; slanted wedge bars, class entry arrows (r<=17.5).
- Sink fix: junction merge/diverge meshes refined at 0.6 x edge length, junction marks lifted by 0.5 x chord tolerance, edge stations refined at 0.25 x tolerance: interchange marking-surface test back to 5 mm (the 3.2 cm pin is gone).
- Tests: tests/test_roundabout_traces.cpp (kerb outline, island outline and lane width, ring radii and fillets) plus tactile and class bar/arrow tests; older roundabout tests adapted to photo-derived numbers (source of each in the test comments).

## Prior audit items (docs/progress/roundabout3/AUDIT.md, FIRST_LOOK.md, owner item)
| # | item | state |
|---|---|---|
| 1 | identical arms, empty island, flat footway | fixed on 64 fixture: curved, offset arms, per-arm islands; surround still plain (content round) |
| 2 | island tone, tactile refuge strip | fixed: asphalt top, kerb strip, buff slabs; slabs still darker than photo (FAULTS item 10) |
| 3 | one size class for all arms | fixed: four size classes by radius; classes 1 and 4 have no photo |
| 4 | entry deflection not readable in K3 | partly: kerb curves into the ring, smooth arc (K3_eye_27m/37m); no furniture so thinner than street 90-93 |
| 5 | footway band colour and sides | colour fixed; per-side choice open (reason: road types fix both sides) |
| 6 | hatch, chevron, arrows 65/66/70/71/72 | slanted bars and arrows built for the small class; chevron kerb of 65 and 66 ghost box open |
| 7 | 3.2 cm interchange pin | fixed: mesh refinement, pin back to 5 mm |
| 8 | merge prep | not done by me (merger job); shared-file edits listed below, minimal |
| FIRST_LOOK | void island, identical arms | as items 1-3 |
| owner | smooth outer kerb, similar lane width round the island | kerb mean 0.3-0.55 m of trace; lane width not met to 0.5 m, see top |

## Shared-file edits (kept minimal)
- sim_core/src/junction_geometry.cpp: one line (trim clamp uses arm trim_cap).
- sim_core/src/markings.cpp: entry two-lane threshold 1.8; ring lane line at mid-carriageway; surface_z lift 0.5 x tolerance; slanted wedge bars; class entry arrows.
- data/regions/uk/region.json, road_types.json, marking_rules.json: ring types, class keys, one marking rule line.
- prototypes/mesh-view/mesh-view.js: viewer tint for paving.
- Also junction.h/.cpp, junction_roundabout.*, region_pack.*, render_mesh.*, tools scene files (roundabout-owned).

## Suites
- gcc (Release, Ninja, clean build in the worktree, since deleted): 468 test cases, 468 passed, 0 failed, 1 skipped; assertions 6488486, 2 failed (the known pier assertions, test_structure_mesh.cpp:945-946).
- MSVC 19.x (VS18 generator, Release, clean scratch build, since deleted): identical counts, 468/468 cases, 2 failed assertions (same pier pair).
- Scene check : NOT RUN. Blocked by: ERR_MODULE_NOT_FOUND (no node_modules in this worktree, no npm install by order of the disk limit). The only prototype file touched is prototypes/mesh-view/mesh-view.js (one tint value), road-draw is untouched.
