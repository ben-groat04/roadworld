# FAULTS, m3ui-r3 phase 1b (own cold read of composites and frames)

## Pass 1

1. Ground showed a fine lattice and dark dots (px_c27 of phase 1). Fixed with CPSoftGroundMaterial; the run30b frame c27 shows soft blotches only.
2. c06 (z 76.7 vs 78.4) and c12 (z 72.3 vs 71.6) failed in run30b. Refitted (pointer x=195; second point (108,-725.5)); runs 31 to 33 pass.
3. Playtest tolerances were loose; tightened, 119 checks.

## Pass 2

4. composite_c15_grade.png: the prototype shows the lake bank and a bright saturated green slope; the game frame has no water in view and a grey-green ground. Not fixed in 1b (ground look is a separate case).
5. composite_c04_midstroke.png: the game HUD wraps "R at cursor inf m" onto the next line; the prototype keeps it on one line. Cosmetic, not fixed.
6. Finished road is dark grey, not black (owner decision 3). Not fixed.

## Pass 3

7. composite_c23_tuning.png: tuning panel, HUD text, profile and ghost agree with the prototype; the sky band at the top of the prototype frame is absent in the game frame (camera framing differs slightly).
8. Hover z for c13 is 0.5 m off the prototype; documented in FITS.md.

## Residual

- Ground colour and lake bank (4), HUD line wrap (5), black road (6), horizon band (7), c13 0.5 m (8): unfixed in this phase, handed to the next builder. None is unfixable.
- c37-c40 meshes: BLOCKED on M5. Edit tool: round r4.
