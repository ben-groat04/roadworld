# FAULTS (own fault list, tjunction round)

Cameras: B1 top-down at photo scale (aerial/77, aerial/81), B1b oblique (aerial/15 framing), B2 at the line (street/26), B2c (gsv 180653), B2d (gsv 180248); L1/L2 = same with a single-track lane as the minor road (no centre line: street/26, aerial/77); D = the old interchange fixture's urban T (the previous round's camera D). Composites are in docs/reference/_compare/tjunction/ (render AFTER | photo | BEFORE, same camera).

## Pass 1 (first renders after the first implementation; composites B1_top_vs_aerial77, B2_vs_street26, B2c_vs_gsv180653)
Brief's list, what I found:
1. Give-way line a 3-dash stub at the trim: confirmed (before/B1_top_down.png). Cause: line placed at trim + setback, 16 m out for a 12 m fillet, and only the inbound lane wide. Fixed: the line is now at the major road's driving edge + 0.3 m (data `at_major_edge`), a double row, and runs out to the corner kerb.
2. "Perpendicular ticks on both edges of the minor road": NOT present in the plain rural T (none in before/ or after/). In the old interchange fixture (D) they are parking-bay dividers on a residential minor road with parking lanes (urban_single set, `bay_divider`, 6 m bays, stopping 10 m short of the junction): right for a street with parked cars. Left alone; a test now asserts that no longitudinal marking on a minor arm is wider than long (tests/test_tjunction_mouth.cpp).
3. Major road markings through the mouth: the broken edge line (1 m / 1 m, diagram 1010) already crossed the mouth and the centre line already changed to the warning pattern on the approach (before/B1_top_down.png shows both); aerial/77 and gsv 180248 agree. A test now pins this (mouth dashes, no solid edge line in the mouth). The minor road's centre line stopped at the trim, 8-9 m short of the triangle: fixed (centre stub on to the triangle, aerial/15, gsv 180248).
4. Low camera E showed sky and grass: replaced by B2/B2c/B2d, placed inside the bellmouth like the photos (the arm's trim is 16 m out, so a camera 14 m back stands in the mouth).
Not in the brief:
5. Triangle jammed against the line (gap 1.0 m in data): aerial/15, 77, 81 put it about 6.5 m (2 lane widths) back. Data `gap_from_line_m` 6.5.
6. The line was one row; street/26 and gsv 180653 show two aligned rows (two strands in data).
7. Line marks 1.0 m / gaps 0.5 m (high-speed style) are longer than every photo (0.5-0.6 m marks): changed to 0.6 / 0.3.
8. Arrows would sit on the triangle now it is further out: arrows start beyond it (found by the random-junction overlap test).
9. Line dashes lay outside the wear wheel tracks (the wear test failed): the bellmouth is swept by turning vehicles and counts as wheel path (gsv 180653 shows tyre streaks across the whole mouth).
10. Random junctions: lines of two give-way arms overlapped when flared, and stubs overlapped zebra give-way lines. Fixed: flare only on corners shared with a priority arm, no stub on a zebra arm, no major-edge placement beside acute arms or a bent through road (test: marks of different edges never overlap, random junctions).

## Pass 2 (after the fixes; composites B1_top_vs_aerial81, B1b_oblique_vs_aerial15, B2c_vs_gsv180653, B2d_vs_gsv180248, L1_top_lane_vs_aerial77, L2_vs_street26, D_interchange_tee)
The marking pattern now matches gsv 180653 item by item (double dashed row at the major edge across the bellmouth, the thin broken edge row beside it, warning-pattern centre line, minor centre stub, triangle two lane widths back). What a driver or engineer would still say:
11. The single-track lane variant (L1, L2) gets the line across its whole width, kerb to kerb, as street/26 and aerial/77 do; the 6.4 m minor road with a centre line keeps the line on the inbound side only (gsv 180248 and gsv 180653 have a centre line). Rule in code: no centre-line marking on the arm means whole width; covered by a test.
12. The triangle in aerial/77 and 81 has a narrower apex than ours (1.8 x 3.0 m, 0.2 m outline); unchanged, I had no measurement to justify a change.
13. Dash length varies and wears unevenly in the photos; ours are regular. Look, out of scope.
14. In B2c/B2d the mouth is narrower than in the photos (12 m fillet; gsv 180248 text says 15 to 20 m). Region corner-radius data, not markings: left.

## Pass 3 (fresh look at the same composites, plus the interchange fixture D)
15. Urban T (D): the line sits at the major road's driving-lane edge (b_road, 3.25 m) and spans to the kerb, triangle two lane widths back; bay dividers still run along the residential minor road (legit, see 2).
16. The mouth edge line is drawn between the two through arms' trim points (a straight chord): on a bent through road the chord is not the edge, which is why `at_major_edge` only applies beside a through road within 10 degrees of straight; elsewhere the old trim placement stays.

## Residual (what I cannot fix inside the allowed functions, and why)
- R1 The junction fill is a rectangular apron: for roads with no kerb lane (a_road_rural, b_road_rural) the fillet tangent lies on the full cross-section half width (7.15 m), so the asphalt polygon pokes out beyond the carriageway at the mouth (visible in every B1/B1b top-down). Photos show the bellmouth springing straight from the carriageway edge. Cause is junction geometry (junction_geometry.cpp, kerb_left = half width), shared with other branches, so not touched. The line spans out over this apron: right against the photos, but the apron is not.
- R2 Ground and surface look (flat olive plane, no verge, no wear patches): out of scope for markings.
- R3 Skewed junctions (street/26 and aerial/77 are 40-60 degree skews on a bend): not tested or rendered; the line placement uses half-width / sin(angle), but only the perpendicular T and the bent-through guard are covered.
- R4 B3 ghost-island right-turn lane: not attempted. Reason: the generator is off in the UK pack (`junction.turn_pockets.enabled = false`) and has no command (docs/junctions.md section 9), and B1/B2 match for layout only, not look yet. Photos exist (aerial/82-85, gsv 180306).
- R5 Unreal wiring of the new region keys (`give_way.at_major_edge`, `span_to_kerb`, `centre_stub`): not touched (brief).
