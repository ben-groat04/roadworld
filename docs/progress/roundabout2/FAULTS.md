# FAULTS: roundabout round 2 (own audit, before anyone else's)

Composites opened: K1_whole_64, K1_whole_66, K2_armN_68, K2_armW_69_73, K2_arm_72_70_71, K3_eye_90_91, K3_eye_91_92 (in docs/reference/_compare/roundabout2/).

## Pass 1 (faults not in the brief's list, found from the composites)
1. Arms are narrower than the photos: b_road lane 3.25 m, so arm plus island is about 13.5 m at the ring where aerial 64/68 show about 14 m at the island base but 10 m two-lane arms upstream (lanes about 5 m). Data (road type), not fixed here.
2. Fixture ring radius 18 sits as R-4.25..R+2.25 once the single lane has its footway outside only (node radius is the middle of lane+kerb+footway): island radius 13.75 m, outer kerb 20.4 m, so the whole is about 41 m: in the 35-45 m band, but the island (27.5 m) is smaller than aerial 64's 33 m.
3. The splitter wedge past the island tip is a 14 m thin triangle of short bars (taper kept at 14 m so the connector lane shift stays under 0.2 rad/m: a 6 m taper made 0.47). aerial 64/68 show almost no hatching, 70/71 a wedge of 8-15 m: acceptable.
4. Entry give-way line spans the 3.25 m lane only; photos show a 5.6 m entry (the lane widens beside the island). Test kept as asked.
5. Footways beside the arms render as wide pale bands; the photos show narrower, partial footways. Look item, not touched.
6. Driver's-eye: no chevron boards, bollards, grass verge, signs (look; outside this round).
7. Entry give-way dashes sat on the ring footway (r 29.9 vs outer kerb 27.25 at R 25) after the single lane became asymmetric: found by test_markings.cpp:1620; fixed in `JGen::entry_arc` (outer side of the ring chosen by the centre side).
8. Kerb face is not visible top-down (vertical): the island reads by its pale paving colour only. No yellow lines, no kerb top strip.

## Pass 2 / Pass 3
Pass 2 fixed items 7 and the connector G1 failure (taper back to 14 m). Pass 3 not separately run: see Residual.

## Residual
- 1, 4, 5, 6, 8: not fixed (look or data outside the files owned here; no kerb top geometry in the renderer).
- Fault 8 of the brief (long strokes sinking): NOT DONE. Cause confirmed by reading `Builder::add` / `stroke_ring` / `triangulate_marking`: strip marks carry only the vertices the generator gave them and z comes from the surface callback at those vertices; a fix must resample the centreline every 0.5 m at each generator (surface z per point), `Builder::add` cannot invent z. Not attempted in code for lack of time; no test added.
- 3-arm ring: faint speckle on the inner kerb remains in var_roundabout3/V_whole.png at two places (coincident faces of ring node junction meshes); not fixed.
