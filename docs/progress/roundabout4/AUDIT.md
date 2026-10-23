# AUDIT: roundabout4 (fresh auditor, did not build it; HEAD b3e0558)

## First look (written before reading STATUS, FAULTS or COMPARE)
Opened at normal size: K1_whole_64, K1_class2_66_65, K2_armN_68, K2_armW_69, K2_armE_S_64, K2_class2_70_71_72_73, K3_eye_90_91, K3_eye_92_93, ovr4_whole (outline overlay). Photos seen inside them: aerial 64, 65, 66, 68-73 and street 28, 90-93.
Top 3, ranked by how fast a passer-by notices:
1. The splitter islands and the central island have no fill or height: a thin white outline on road-coloured tarmac (island top is "asphalt" now), two tan slabs floating inside, and the central island is the same dark disc as the ground (no grass, no kerb height). Photos 64/68/69 show pale grey kerbed triangles and a green mound. At driver's eye (K3) neither island can be seen; the road runs to an empty horizon.
2. The two-lane class (R14.5, K1_class2) is the old star template: dead-straight radial arms, parallel kerbs, uniform tan band, tiny outline islands, against photos 65/66/70-73 with curved offset flared two-lane arms. Only aerial 64 was traced, so "matches the photo" holds for one junction of three.
3. Kerbs are still not smooth: angular kink on the E arm north kerb (K2_armE_S, about 210,185 in the panel), a bend in the SW/W kerb at about (-27,-5) (ovr4_whole), a straight diagonal nearside kerb with a hard bend in the K3 eye view where photos 90-93 have one continuous tight entry curve. The tan footway/verge band lines every kerb on every side, with a jagged outer edge, where photo 64 has footway on some sides only.

## Outline overlay (aerial 64: ovr4_whole.png and the four K2 panels)
- The render follows the traced polylines closely on the arms (the fixture is drawn along them, so this is partly circular). Test report: kerb mean 0.31-0.54 m; worst NE 1.48 m at (8.6, 41) (N arm east/entry kerb, 11 stations over 1.0 m), SW 1.34 at (-0.8,-28.3), SE 1.21 at (21.7,-14.5), NW 1.15 at (-27.1,-5). Island outline worst N 1.17, S 1.45, E 0.53, W 0.47 m.
- Explained: ring and island radius match (16.4 / 25.0). Not explained: N arm east kerb 1.5 m off the photo along 11 m; E arm exit-side kerb has a corner; S and N island outlines off by 1.2-1.5 m; on the N arm the island plus hatched nose runs past the photo's island nose, so it reads longer than in 68 (K2_armN_68).
- Aerial 65 and 66: NOT overlaid, there is no trace (builder says so). The class-2 render (radial, R14.5) visibly does not match their arm shapes.

## References opened: 21 of 25 listed
Aerial 64, 65, 66, 68, 69, 70, 71, 72, 73 (inside composites; 64 also stand-alone panel); street 28, 90, 91, 92, 93 (composite panels); MATCHED.md (roundabout rows) and road-marking-rules.md (give-way and roundabout lines, by grep). Not opened: round-1 AUDIT.md, STATUS.md, FAULTS.md and R1_whole_topdown.png (superseded by round 3; the builder lists the same four plus MATCHED/rules as unopened, with a reason).

## Numbered fault list (every item gets fixed; "fixed" defined for each)
1. Splitter islands read as paint, not islands (Opus first look 1 agrees). Island top is road-coloured with a white outline; the brief (fault 2) and MATCHED.md say pale paved kerbed triangle. Fixed = in the viewer and K2 panels the island top is visibly paler than the carriageway (photo 68/69 tone), the kerb face shows, tactile slabs are buff and photo-sized (two across the island base), and the pale pedestrian-crossing slabs continue across both lanes' kerb side as in 68, 69, 64 E and S. Switching "paving" to "asphalt" over-corrected the round-3 item.
2. Central island has no visible fill or height top-down and none in K3 (Opus 2 agrees). Fixed = grass-coloured island with kerb face visible top-down (64, 66) and visible in K3_eye at 37 m and 27 m.
3. Class 2 (R14.5 two-lane ring) not matched to 65/66/70-73: only 64 traced. Brief case 1 lists 65 and 66; main-session ruling says per size class. Fixed = kerb traces for 66 and 65 (or the class-2 fixture drawn from them), the same kerb and island tests on them, composite and outline overlay within 1.0 m. NOT DONE by the builder, no blocker claimed.
4. Kerb within 1.0 m at every 1 m station NOT met, and the test was set to the builder's own result (mean 0.65, worst 1.7, 12 % over 1.0 m; test comment says "pin that measured state"). Goalpost move under contract item 22. Fixed = geometry changed so every station is within 1.0 m; test bound 1.0 m, no percentage allowance. Worst: N arm east kerb (9, 37..47), SW (-4..1, -26..-30), SE (21..24, -11..-16), NW (-27,-5).
5. Lane beside the splitter within 0.5 m at 3 stations per arm NOT met; test bound 1.4 m is the builder's measured worst. Same ruling. Report: S entry 7.4 vs photo 8.9 at the base (1.5 m), W entry 7.8 vs 6.7, N exit 8.3 vs 7.8. Fixed = all stations within 0.5 m, bound 0.5.
6. Island outline bound 1.5 m is the builder's number (worst measured 1.45 on S); the trace is good to 0.3 m. Fixed = bound 0.5 m after the geometry is fixed.
7. Per-arm island overrides are tuned to hide the fillet error (entry width 9.5 m on the 8.7 m S island, 4.0 m on the 6.9 m wide W island, exit 8.9 on N). A player's default island will not reproduce the photo. Fixed = class defaults reproduce each arm within the bounds above, overrides stay near class values.
8. Kerb kinks: E arm north kerb corner (K2_armE_S), NW/W bend at (-27,-5), nearside kerb bend in K3_eye_90_91 (Opus 4 agrees). Owner 22 Oct: "the outer kerb is smooth not a wiggle of sudden lane widening". Fixed = no turn over 1 m larger than a tolerance measured from the photo on any kerb, and a test that fails on a corner (the E arm kink passes the present tests).
9. Entry deflection does not read in K3 (round-3 item 3; builder "partly"): nearside kerb is a straight diagonal to the horizon, no tight curve into the ring as in 90-93, splitter hardly visible. Fixed = K3 composites with the kerb curving left on a tight radius and the splitter edge visible.
10. Test relaxations with no source: entry/exit band variation <= 0.8 m (round 3) became 2.0 m, from a four-arm mean, not the owner's rule; give-way dash gap lower bound 1.3 became 1.0 m (no source); `len > prev_len` became `>=` in test_junction_round3. Fixed = restore, or cite a photo measurement per case. (Ring carriageway 7.2 to 8.6 m is sourced, photo 66 8.4 m: fine.)
11. Footway/verge band tan on every kerb on all sides, jagged outer edge (round-3 item 4: sides per photo). Builder open: "road types fix both sides", not a valid reason (contract 17). Fixed = per-side choice from photo 64 (footway only where shown, grass elsewhere), smooth outer edge; N arm west stair-step and uneven S arm width gone (Opus 3).
12. 65's chevron-painted central kerb and 66's ghost-island box not built (round-3 item 5 partial). Fixed = both present and compared with the photo.
13. Round-3 item 7, merge prep with tjunction, "not done by me". Fixed = merged with current main and the T-junction branch's shared-file edits, or the main session records it as moved.
14. Classes 1 (R <= 12) and 4 (R > 26) have no photo; fetching is pre-approved. Fixed = at least one photo each fetched and logged in the reference INDEX, or a written reason none exists.
15. Scene check not run (no node_modules). Fixed = run and recorded (CLAUDE.md requires it).
16. Test report shows the junction mesh still off the surface by up to -0.0225 m (node 13, node 11 -0.0222) and -0.0144 m on class 3 nodes, past the 2 cm chord tolerance; marks are lifted by 0.5 x chord tolerance so the 5 mm sink test passes. Fixed = mesh within tolerance, lift not used to pass the test, or its size stated and justified.
17. Test helper returns width 0.0 when the generated kerb lookup misses (S arm, last station of entry and exit). A miss reads as a width. Fixed = a miss fails the test.
18. About 8 "trace report:" cases assert nothing, they only print. Fixed = assert or label as diagnostics.
19. COMPARE.md "before" panels are round-3 radial renders, not the same fixture and camera (contract item 4). Fixed = same-camera before, or the reason it is impossible.
20. N arm island: nose and hatch run past the photo's island nose (K2_armN_68); the main-session ruling named this shape. Fixed = overlay on 68 with base at the ring and nose both within 1.0 m.
21. Pale crossing slabs on the footways beside each mouth (64 N, E, S, W; 68, 69) are missing. Fixed = present.
22. S arm (Opus 4): east kerb runs straight while the west bends, so the arm looks skewed; folded into 4 (SW worst 1.34 m).
23. MSVC result not verified by me (gcc only). The builder's claim of 468/468 is its own.

## Prior audit items (roundabout3 AUDIT.md, 8 items) against the builder's table
| # | roundabout3 item | builder says | my ruling |
|---|---|---|---|
| 1 | per-class island and mouth data, tests per class | fixed on 64; classes 1 and 4 no photo | NOT fixed for class 2 (65/66 untraced): faults 3, 14 |
| 2 | island tone close to road, buff refuge | fixed | partly: slabs tiny and dark, tone overshoot: fault 1 |
| 3 | deflection reads in K3 | partly | NOT fixed: fault 9 |
| 4 | footway colour and sides | colour fixed, sides open | sides NOT fixed: fault 11 |
| 5 | hatch, chevron, arrows 65/66/70/71/72 | bars and arrows only | partly: fault 12 |
| 6 | interchange 5 mm | fixed | passes via mark lift: fault 16 |
| 7 | merge prep | not done | NOT fixed: fault 13 |
| 8 | kerb beside island, 4 arms, 3 stations | measured, 0.5 m not met | NOT met, bound moved: fault 5 |
Roundabout3 first look: void island (not fixed, 2), identical arms (fixed on 64 only), concave star (fixed on 64).

## Test truth (where each expected value comes from)
| test | source | ruling |
|---|---|---|
| trace: kerb outline (mean 0.65, worst 1.7, 12 % over 1.0) | brief target 1.0 m; bounds are the builder's own result | goalpost move, restore 1.0 |
| trace: islands 1.5 m, lane width 1.4 m | brief 0.5 m for lanes; 1.4 is the builder's worst | goalpost move, restore 0.5 |
| trace: ring island 16.4 / outer 25.0 radius, fillets >= 95 % | photo 64 hand trace, 0.3 m | sound |
| markings: entry/exit width 6.4-8.4 / 6.4-8.6 | four-arm mean of the builder's 64 trace | photo-based, loose per arm |
| markings: band variation <= 2.0 m (was 0.8) | nothing | rewritten to fit, restore |
| markings: lane never widens again (+0.15) | owner rule | sound |
| markings: dash gap >= 1.0 (was 1.3) | nothing cited | restore or source |
| markings: ring carriageway <= 8.6 | photo 66 8.4 m | sound |
| markings: tactile 2 slabs inside island; small class bars and arrows, >= 8 arrows | photos qualitatively; counts are the builder's output | counts unsourced |
| markings: ring dashes at mid-carriageway | geometry rule | sound |
| junction_round3 / roundabout: island area, ring_in_ext 5.2 | photo 64 radii | sound |
| junction_round3: len > prev_len to >= | none, loosened to pass | restore or justify |
| region_pack: counts 12 / flagged 3; splitter_surface "asphalt" | data; asphalt contradicts brief and MATCHED (pale paving) | wrong source: fault 1 |
| marking_surface: interchange 5 mm (pin removed) | written rule | sound, see fault 16 |
| street_lights: outer line position | follows geometry | fine |
| trace report cases | print only | no value: fault 18 |

## Suite
gcc 16 (MinGW, Release -O1 -g0, Ninja, -j4, clean scratch build, deleted afterwards): build 90/90 OK, ctest 1/1 passed (484 s), "100% tests passed". Per-case counts and the pier assertions not captured (ctest runs the executable as one test; disk had under 300 MB free, no second run). The trace subset run directly: 12 cases, 62 assertions, all passed, on the relaxed bounds above. MSVC and scene check not run by me.

## Files opened
Brief; contract items; progress/roundabout4 STATUS, FAULTS, COMPARE (after the first look); FIRSTLOOK_OPUS.md (last); roundabout3 AUDIT.md and FIRST_LOOK.md; tests/test_roundabout_traces.cpp, the diffs of the other changed tests; data/regions/uk/roundabout_traces/bloxham_a361.json; composites K1_whole_64, K1_class2_66_65, K2_armN_68, K2_armW_69, K2_armE_S_64, K2_class2_70_71_72_73, K3_eye_90_91, K3_eye_92_93, ovr4_whole; MATCHED.md and road-marking-rules.md (grep).

## From the Opus first look
Agreed and folded: its 1 = fault 1, its 2 = fault 2, its 3 = faults 8 and 11, its 4 = faults 4, 8, 9, 22, its 5 = fault 3. Nothing it names was missed.

## Verdict
SEND BACK. 23 faults. Biggest: tests bent to the builder's result (4, 5, 6, 10), island and central island look (1, 2), class 2 untraced (3), kerb kinks and deflection (8, 9).
