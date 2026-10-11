# FAULTS: roundabout round (self-audit, 3 passes)

Question asked each pass: what would a driver, an engineer or a cold-read reviewer say is wrong or would never be built?
Cameras: R1 whole top-down (photos aerial 64, 66), R2 south arm top-down (aerial 63), R6 north arm top-down (aerial 68, 72),
R5 elevated (street 28), R3 driver's eye (street 30). Composites are in `docs/reference/_compare/roundabout/` (private).

## Pass 1 (first render of the new generator, composites C1 to C4 first versions)

Faults found by looking at render | photo | before, with the fix and the image that showed it:

1. Island 24 m long (7.4 lane widths), a cigar. Photos 63/28 give 4 to 6, Bloxham (64, 68) about 3 to 4.5. Fixed: class length 15.5 then 14 m, flare = island + 9 m wedge (data `splitter_wedge_m`). Test: `island 1.2-1.5 lane widths wide ... 4-6 long`.
2. Ladder bars on both flanks of the island. Street 28 shows bars only on the entry side, the exit lane runs straight beside the kerb. Fixed: bars on the entry side only. Seen in: C3 first version.
3. Composite C2 first version put a south-arm render beside a north-arm photo (ring at the opposite end). Not a valid pair. Fixed: new camera R6 (north arm, ring at the bottom) for aerial 68/72, R2 stays for aerial 63.
4. Edge lines began abruptly where the flare ends (R3 first render). Photos 30, 68 show the kerb-side line running well up the approach. Fixed: kerb-side lines continue 40 m past the flare. Test: `the entry and exit lanes keep their kerb-side line well up the approach`.
5. Made the island surface asphalt (photos 63/64/68 show paved islands): on a flat-shaded render the island vanished (tarmac on tarmac, C1 second version). Reverted to grass (existing test and photos 28/09); recorded as residual.
6. Several old tests asserted the old geometry (island exactly 0.75 of the gap, lengths 25 to 35 m for a b_road). Updated with the photo reason in a comment each (test_junction_round3.cpp, test_markings.cpp, two thresholds). None weakened to make a failure disappear: each new bound is a photo measurement.

## Pass 2 (after fixes; C1 to C4 second versions)

7. Wedge bars were only 1 m ticks at each end, nothing across the middle (R2/R6 top-down, not in R5 oblique). Root cause found, not tuned: `triangulate_marking` drops collinear vertices and ear-clips a non-strip polygon, so a 7 m bar across a cambered road was one flat quad that sank below the crown; only the ends showed. Fixed: bars are strips with a vertex pair every 0.5 m (strip triangulation keeps the camber). Test: `long hatch bars carry a vertex every 0.6 m`. This bug affects every long filled marking (arrows, gore chevrons are short), noted for the lane.
8. A small ticks-only start to the wedge (bars under 0.5 m long) read as dirt. Fixed: no bar shorter than 0.5 m.
9. Junction mesh sits up to a chord tolerance above the smooth surface function: splitter marks now lift by `chord_tolerance` (1 cm default).
10. Give-way line spanned the lane but test only checked centroids; it is now checked for span, side, and circle (see tests).
11. Ring: no ring lane dashes, no ring edge lines in the base render of this fixture (R1 before): ring lane dashes, continuous inner edge line, outer edge line broken at the mouths now come from the layout (`ring_markings`) and the ring edges' own lane/edge lines are suppressed when a layout is supplied, so no double paint.
12. Hazard line on the approach: already present (warning line 4 m / 2 m on the centre line); now has a test (street 30, aerial 68 show it).

## Pass 3 (final renders in `after/`, composites `C1_whole`, `C2_arm_S`, `C2b_arm_N`, `C3_elev`, `C4_driver`)

13. Matched photos disagree on island proportions: Bloxham (aerial 64, 68, MATCHED.md) islands are pale paved triangles about 14 x 8 m (1.75 : 1, 2.5 lane widths wide); Cutteslowe (63) and street 28 are long and narrow. The independent audit asked for 1.2 to 1.5 wide and 4 to 6 long. I kept the audit range (widest the tests allow, 1.48) and widened the class so the island is 4.8 m at the ring, 14 m long. A Bloxham-style stub would need a second island style.

## Residual (what I did not fix, and why)

- R-a. Island shape and look: the island is a grass teardrop, the matched Bloxham/Winterbrook islands are blunt paved triangles with a pale kerb and a hatched tip (aerial 64/65/68/70/71). Same junction type and size, different island style; needs the stub style above and a visible kerb face. Look, not layout.
- R-b. No kerb face or yellow lines on the island in these renders (street 28 has a kerb with double yellow lines): kerb mesh and yellow styles are render/data work outside this round's files.
- R-c. Ring lane dashes use the DfT lane-line 2 m / 4 m style; aerial 66/72 show about 1 m on a 3 m cycle (a ring lane line is its own diagram, not the road lane line). One data style plus a rule key would do it; I did not add a ring-specific style rule.
- R-d. No entry arrows or zig-zag on the arms: arrows are data-driven only for approaches with 2 or more inbound lanes, zig-zag is signal-related; the fixture arms have one inbound lane.
- R-e. The outer edge line stops at each mouth at an angle computed from the flare plus 2 m, not along the actual kerb fillet. Photos 64/72 show the edge line curving into the ring; ours ends square at the circle.
- R-f. One-way arms (the interchange fixture's slip arms) get no island (no opposing flow to separate; a slip pair at adjacent ring nodes gets the median splitter). The island test is `one per two-way arm` and the fixture test counts 4 of 4.
- R-g. Item 7 (stone slab, black contours): cause found, not a marking bug. B/K cameras of the interchange fixture stand on the minor road's bridge deck (export.json: bridge edge 25, s 60 to 100, `crosses_road: true`), so the abutment, coping and parapet fill the foreground and markings do run over the deck. The black curves are the vertical side faces of the elevated terminal: the fixture's ring nodes sit at z about 6.24 m (export.json nodes) over flat z = 0 terrain with no earthworks. The new flat `roundabout` fixture has neither (R1, R4). Earthworks are not in this round's files.
- R-h. Entry side bars: the exit side keeps the flank strip (the island's width allowance) but unpainted; street 28 has the exit kerb directly on the lane. Cosmetic.
