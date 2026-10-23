# FAULTS: roundabout round 3 (own fault list, written before and after each render)

Photos used: aerial 64, 65, 66 (re-fetched from the Oxfordshire 12.5 cm service on 23 Oct because the restored files were zero-filled; saved in docs/reference/aerial/refetch_rb3/), the 50 m arm photos 68-73 cut from them with the boxes in MATCHED.md, MATCHED.md. Street 90-93 and gsv/street 28 were zero-filled and unreadable all round (BLOCKED, see STATUS.md). Composites: docs/reference/_compare/roundabout3/ (private).

## Pass 1 (first render of the new approach shape against aerial 64 north arm and 66)

Faults the render and the new tests showed, not in the brief list:

1. The widened mouth (entry 7 m + island + exit 6.5 m = about 20 m) could not be solved on the default R 18 ring: the corner solver never looks behind the node plane, but the ring circle curves back toward the centre there, so every corner failed "kerb intersection lies beyond the trim line" and the builder fell back to 60 % widths (entry 5.5 m, not 7 m). Fixed: `arm_point` continues a widening roundabout arm straight back (kMouthBehindNode 4 m), the solver may use s < 0; the widths now fit (`mouth_scale` 1.0) and the corners keep their radii on the R 20 ring (test "corner fillets ... photo radii").
2. Kerb profile bug found by my own convexity test: past the island nose the kerb jumped out by 1.5 m (the taper was measured from the wrong station). Fixed in `flare_kerb_spread`.
3. The approach's centre line vanished between the wedge and the arm's own markings: the arm's markings start at the trim, which the widening kerb pushed out to 38 m. Fixed: the warning centre line is carried from the wedge to the trim (generate_splitter_markings).
4. The photo (aerial 64 north) has a dashed lane line down the middle of the two-lane entry (4 m marks, 2 m gaps, about 15 m long); the render had one lane's worth of line and a blank second lane. Added `splitter.entry_lane_style` (warning_low at 40 mph or less), test "the two-lane entry has a dashed lane line".
5. Marks along the kerb side beyond the wedge sank up to 0.86 m (168 triangles) after the trim moved out: they took the arm's surface where the junction mesh still applies. Fixed (z follows the junction up to the arm's trim); the surface test caught it.
6. The kerb of the central island and the splitter islands is a hairline from above; photos 64/65/66 read the island by its pale kerb line. Added a 0.15 m kerb-stone top strip (`island_kerb_top`).
7. A white circle ran round the central island's kerb; photos 64 and 66 show none. Removed. The island base had no line; photo 64 north shows a solid line along the base joining the give-way dashes. Added.
8. The 2-lane ring type had a 2 m footway on the island side (the "grey apron" of audit item 5); aerial 65/66 show the island kerb against the carriageway. Removed from road_types.json.
9. The entry lane path (connector) kinked at 0.22 rad/m round the island swerve once the island got short and straight: the lane shift now runs over `lane_shift_factor` (2) times the island length, smoothly, while the drawn kerb and island keep their straight sides.
10. A dense small ring (many arms) cannot hold 20 m mouths: `build_roundabout` scales the widening back until no ring node is degraded (`mouth_scale`), instead of a broken kerb.
11. The audit read the island of aerial 64 north as 9.2 m long; the 3x crop shows 15 m tip to ring edge (11 m of triangle, then a 2.4 m refuge strip with tactile paving). The round-2 value (about 13-14 m) was right; the test comment citing 9.2 m is corrected.

## Pass 2 (composites K1/K2 after fixes 1-11, with aerial 64, 66, 65 and the arm crops 68-73 opened)

12. The photographed islands differ by arm: 64 north 7.7 m x 15 m (main A361 arm), 64 west about 6 m x 9 m, 66 arms 2-3 m wide x 5-8 m, 65 arms very small with hatched wedges. Our class 2 is the main-arm size. Residual R1 (a width by arm class would need new region data and a photo set per class).
13. The photographed arms are curved and offset (64 north bends left, 69 and 73 bellmouths); our fixture arms are radial and straight. That is the player's road shape, not the junction generator's; the generator handles curved arms in the corner solver (curved kerb tangent). Not changed.
14. Hatching in the photos is diagonal bars or chevron boxes (65, 66, 70, 71) beside the pale island; ours is two bars across the wedge. Residual R2: diagonal hatch (a new marking type, out of scope).
15. Direction arrows in the entry lanes (72, 66 NE and S arms) are not drawn (brief: not this round).
16. Footway colour: photos show a pale grey-buff footway and a grass verge beyond; ours a mid grey band and olive ground. Look/data of the ground cover, shared.

## Pass 3 (final render, tests, both compilers)

17. After the lane-line change the entry dashes end with the widening (about 16 m): matches the photo (14-15 m); checked in `after/C2_arm_N_topdown.png`.
18. Sink tolerance: the interchange fixture still has 8 edge-line triangles (steep slip ramps near (-161, 17)) up to 3.07 cm under a mesh that exceeds its own 2 cm chord tolerance there; pinned at the measured value, open (see STATUS.md).
19. The street furniture the street photos show (chevron boards, bollards, keep-left signs, lamp columns on the island) is not built: it needs new models (owner decision, see report).

## Residual

R1 island width by arm class (12). R2 diagonal hatch and arrows (14, 15). R3 street-level look (grass bank, furniture): street photos unreadable, furniture needs assets. R4 interchange ramp mesh vs marks (18). R5 curved/offset arms (13): player geometry.
