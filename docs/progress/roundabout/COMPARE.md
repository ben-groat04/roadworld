# COMPARE: roundabout round

Composites are private (they contain reference photos) and live in `docs/reference/_compare/roundabout/` of the main checkout; this table gives names and verdicts only. Every render is the `roundabout` fixture (four two-way b_road arms, ring radius 15 m, outer kerb diameter 37 m). Before = branch base e0c0d4b rendered with the same camera and the same fixture (`before/`).

| case | render | reference | composite | before (same camera) |
|---|---|---|---|---|
| A2 whole ring, top-down | after/R1_whole_topdown.png | aerial/64_oxon_ortho_bloxham_a361_roundabout_whole_12cm.png | roundabout/C1_whole.png | before/R1_whole_topdown.png |
| A2 whole ring, 2-lane ring dashes | after/R1_whole_topdown.png | aerial/66_oxon_ortho_bloxham_north_roundabout_whole_12cm.png | roundabout/C1_whole.png | before/R1_whole_topdown.png |
| A1 south arm, top-down (ring at top) | after/R2_south_arm_topdown.png | aerial/63_oxon_ortho_cutteslowe_south_arm_splitter_12cm.png | roundabout/C2_arm_S.png | before/R2_south_arm_topdown.png |
| A1 north arm, top-down (ring at bottom) | after/R6_north_arm_topdown.png | aerial/68_oxon_ortho_bloxham_a361_arm_N_50m.png | roundabout/C2b_arm_N.png | before/R6_north_arm_topdown.png |
| A1 north arm, hatched splitter and arrows | after/R6_north_arm_topdown.png | aerial/72_oxon_ortho_bloxham_north_arm_NE_50m.png | roundabout/C2b_arm_N.png | before/R6_north_arm_topdown.png |
| A3 elevated approach to the splitter | after/R5_south_arm_elevated.png | street/28_junction-roundabout-splitter-island-elevated.jpg | roundabout/C3_elev.png | before/R5_south_arm_elevated.png |
| A3 driver's eye, approach and hazard line | after/R3_south_arm_drivers_eye.png | street/30_junction-roundabout-approach-zigzag.jpg | roundabout/C4_driver.png | before/R3_south_arm_drivers_eye.png |

## Verdicts (from the final composites, opened by me)

- C1 (aerial 64, 66): layout now matches in kind: every arm has an island, give-way dashes curve with the ring at every entry, ring lane dashes close round the whole circle (66 has them), inner edge line continuous, outer edge line stops at the mouths. Differences left: island shape and surface (R-a, R-b), ring dash style (R-c), arrows (R-d). Before: two islands read as slots with closed outlines, no ring dashes.
- C2_arm_S (aerial 63): island, flank ladder on the entry side, hatched wedge across the full width converging to the centre line, curved give-way line across the whole entry, kerb-side lines both sides. Close in layout; photo 63 is a busier four-lane arm (several arrows), ours one lane each way.
- C2b_arm_N (aerial 68, 72): orientation matched (ring at the bottom). Photo islands are stubbier and paved; ours longer and grass (R-a). Give-way dash length close (1 m dash).
- C3_elev (street 28): bars on the entry side only, line beside the kerb, no closed outline, wedge bars. Missing: kerb face and yellow lines (R-b).
- C4_driver (street 30): warning-line centre dashes and kerb-side lines run up the approach as in the photo; island visible ahead. Missing: arrow and zig-zag (R-d), kerbed footway.

Same-camera before/after movement is real in every pair (island count, outline, ring marks, give-way line, bars, wedge).
