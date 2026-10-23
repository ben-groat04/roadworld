# COMPARE: roundabout round 3

Composites (render | photo | before at the same camera) are private, in docs/reference/_compare/roundabout3/ (gitignored); this file lists names and verdicts only. "before" = round 2 geometry (commit 18f9289) rendered through the same camera on the same fixture (`roundabout_r20`: ring node radius 20 m, outer kerb diameter 44.5 m like aerial 64). Aerial 64, 65, 66 are the Oxfordshire 12.5 cm images re-fetched on 23 Oct (the restored files were zero-filled); 68-73 are cut from them with the boxes of MATCHED.md. Type / scale / view match: all rows are 4-arm single-lane roundabouts with kerbed splitters, nadir at 8 px/m, same orientation (arm axis up or left).

| case | render | reference | composite | before (same camera) | verdict |
|---|---|---|---|---|---|
| 1 whole | after/C1_whole_topdown.png | aerial 64 (whole) | roundabout3/K1_whole_64.png | before/C1_whole_topdown.png | single-lane ring with no dashes and no line round the central kerb, blunt paved islands with a pale kerb top, wide two-lane mouths with the kerb curving smoothly into the ring (no bell), give-way dashes across the whole entry. Differences: photo arms are curved and offset, hatching is diagonal, ring has a footway outside only |
| 1 whole | after/C1_whole_topdown.png | aerial 66, 65 | roundabout3/K1_whole_66_65.png | - | 66 and 65 have lane lines on the ring (R 21 and R 16); ours has them only on the two-lane type (default from R 25) |
| 2 arm N | after/C2_arm_N_topdown.png | aerial 68 (crop of 64) | roundabout3/K2_armN_68.png | before/C2_arm_N_topdown.png | island base 7.5 m x 13 m (photo 7.7 x 15), entry 7.0 m kept along the island (photo 7.2 / 7.1 / 6.4), dashed lane line down the entry (4 m / 2 m), solid line along the island base, entry kerb arc and diverging kerb like the photo; the round-2 bell and 5-bar ladder are gone |
| 2 arm W | after/C2_arm_W_topdown.png | aerial 69 (crop of 64), 73 (crop of 66) | roundabout3/K2_armW_69_73.png | before/C2_arm_W_topdown.png | same; photo islands on these arms are smaller (about 6 x 9 m and 3 x 6 m): residual R1 |
| 2 arm | after/C2_arm_N_topdown.png | aerial 72 (crop of 66), 70, 71 (crops of 65) | roundabout3/K2_arm_72_70_71.png | - | two-lane entries with 4 m dashes confirmed; islands small, hatching diagonal: residual R1, R2 |
| 3 driver's eye | after/C3_drivers_eye_37m.png, C3_drivers_eye_27m.png | street 90, 91, 92, gsv Watton | none | before/C3_drivers_eye_37m.png | BLOCKED: street photos zero-filled, unreadable; no pair made. Render only |

Variants (no photo pair): after/variants.png (R18 default, 3 arms, 5 arms, small R 8, R 30, two-lane type), var_*/V_whole.png.
