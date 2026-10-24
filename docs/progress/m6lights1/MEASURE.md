# MEASURE: case 1 residential street lighting columns (m6lights1, phase 1)

Builder agent for phase 1, 24 Oct 2026. All five case photos opened one by one at full size in this run; measurements are pixel measurements on the opened files, converted with the scales stated below. Photos are not calibrated, so every number carries its scale source and an honest error. "H" = column height.

Files opened (all in `C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\street\`):
- `101_lights-residential-kingston-road-oxford-1760579.jpg` (1500 x 1000)
- `102_lights-residential-overton-avenue-4478491.jpg` (1920 x 1274)
- `103_lights-residential-northfield-road-quarrington-row.jpg` (1920 x 1441)
- `104_lights-residential-stray-park-road-camborne-4792200.jpg` (1920 x 1265)
- `113_lights-junction-knowsley-tarbock-island-1.jpg` (1920 x 1232)

Method for spacing without a calibrated camera: for a row of equal columns, 1/(pixel height of the column) grows linearly with distance from the camera. A straight-line fit of 1/height against column index gives the spacing as slope x f, with f the focal length in pixels. f is not known; I took a 65 degree horizontal field of view (a 28 mm-equivalent compact camera, the usual geograph / Commons photo), so f = (image width / 2) / tan(32.5 deg): 1507 px for the 1920 wide files, 1177 px for the 1500 wide file. A field of view of 55 to 75 degrees moves every spacing below by about -15 % / +20 %. The same relation gives a metre-free spacing / H ratio, which is what the region data uses.

## Summary table (what the data must reproduce)

| Photo | Road | Column arrangement seen | H (m) | Bracket / outreach | Position | Spacing between consecutive columns | Spacing / H |
|---|---|---|---|---|---|---|---|
| 101 | Kingston Road, Oxford, 20 mph, terraced, parking both sides, speed table | staggered: near column left (rear of footway before a boundary wall), next further on the left, another on the right | about 8.3 (door 2.0 m = 100 px; column 450 px; 8 % nearer than the facade) | long raked arm over the road, outreach about 1.5-2 m (arm 70 px against a 54 px/m column scale about 1.3 m horizontal) | back edge of a footway about 2 m wide, against the wall | about 35-40 m along the left side (6-7 house bays of about 5.5 m, camera fit 43 m) | 4.2 to 5.2 |
| 102 | Overton Avenue, Hull-area estate, 30 mph | single column on the grass strip at the corner of a side road, second one far down the same side | 5.4 to 6.0 (against a 4.7 m car at similar depth: 590 px column, 85-110 px/m) | curved arm / pole top bending toward the junction, lantern about 0.7 m out | at the back of the corner grass strip, about 1.8-2.5 m behind the kerb, 3 m beyond the corner radius onto the arm | across the side road mouth about 35 m (not a pattern sample) | about 6 across a junction |
| 103 | Northfield Road, Quarrington, new estate, 30 mph | long single row, one side only: 10+ columns visible, same side as the footway (behind it, in front of a hedge) | 6.0 (assumed; carriageway comes out 6.7 m, a 6-6.7 m two lane estate road, consistent with 5.5-6.5 m) | short: lantern directly over a post top / arm under 0.7 m | back of a footway about 1.9 m wide (kerb to column centre about 1.9-2.2 m) | 22.9 m from the fit of columns 1-4 (1/height 0.0211, 0.0323, 0.0455, 0.0674), range 19-26 m for 5-6 m columns; foreground column to column 1 about 23 m | 3.8 (3.2 to 4.3) |
| 104 | Stray Park Road, Camborne, terraced, 20-30 mph, parking | near column at the back of the left footway, second column down the same side; poles of other utilities in between | 7.5 to 8 (about 1.4 x the terrace eaves) | long single arm, about 1.8-2.4 m over the road (230 px arm at 95-100 px/m) | back edge of a narrow (1.2-1.5 m) footway against a boundary wall | about 34 m (second column 3.3 times further away, f = 1507) | 4.4 to 4.6 |
| 113 | Knowsley Expressway at Tarbock island, 40-50 mph, junction (secondary view) | two columns at the corner of the junction mouth, in the verge behind the tactile paving, beside the signs | about 10 (plain tall column, class 10 m; signs 2.5-3 m for scale) | short arm, lantern 0.6-0.8 m out | in the verge about 2-3 m behind the kerb line, on the arm beyond the corner radius, not in the radius | not measured | not measured |

## Per photo notes

### 101 Kingston Road, Oxford
- Items measured: column height (450 px) against the door beside it (100 px = 2.0 m, so 54 px/m at the facade; the column stands in front of the facade, about 8 % nearer), giving 8.3 m. Eaves of the adjoining house about 4.7 m, so the column is 1.7-1.9 x the eaves height. This is an older bracket column of the 8 m class on a 20 mph terraced street, taller than the 6 m the BS gives for estate roads.
- Arrangement: a column at x = 740 on the left footway, the next left-side column at x = 1080 (150 px high: 3 x further), a third on the right side at x = 1390: alternate sides over the length, i.e. staggered, on a carriageway about 9-10 m wide with parking on both sides.
- Bracket direction: toward the carriageway on both sides (arm over the road).
- Set-back: the column foot is at the back of the footway, against the garden wall; footway about 2.0 m (door scale), kerb to column centre about 2.2 m.
- Spacing: counted bays from column 1 to column 2: 6 to 7 terraced bays; at about 5.5 m a bay that is 33-39 m; camera fit 43 m.

### 102 Overton Avenue
- A column on the grass strip inside the corner radius of a side road, at the back of the strip against the footway; the pole leans slightly; arm bends toward the side-road mouth (the junction), lantern about 0.7 m from the pole. A second, thin column is visible far down the main road (175 px against 590 px: 3.4 x further, about 52 m from the camera and about 37 m past the first, a gap that spans the side road mouth).
- Height: 5.4 to 6.0 m (car length 4.7 m, 85-110 px/m).
- Position at the mouth: 1 column for the visible corner; the opposite corner (right, houses and hedge) shows none in the frame. The column stands about 3 m beyond the end of the kerb radius along the main road arm side (the sim's corner column rule: arm_clear = trim + 3 m).
- Set-back: grass strip about 2 m wide between kerb and footway at the corner; column about 2 m from the kerb.

### 103 Northfield Road, Quarrington
- Single-sided row on the footway side only. Columns counted (base y in px / height in px): column 1 (637: 1290 / 285), 2 (500: 1253 / 185), 3 (432: 1235 / 133), 4 (360: 1222 / 89), then 340, 322, 308, 290, 205 (about 10 columns plus the foreground one at x = 1770).
- Horizon at y about 1215 (road vanishing). Fit gives: foreground column about 5 m from the camera, column 1 about 28 m, then +23 m per column: spacing 23 m with f = 1507; with 5 m columns the same photo gives 19 m. Chosen data value: 22 m, 3.7 x H.
- Carriageway width at column 1: 320 px at 47.5 px/m = 6.7 m (so a two-lane estate road about 6 m: the single-row case).
- Set-back: the column stands at the back of a footway about 90 px / 47.5 = 1.9 m wide, in front of a hedge: kerb to column centre about 2.0 m; hence `footway_inset` about 0.1-0.3 m is right.
- Bracket: no real arm: the lantern is on the pole top, tilted out over the road (outreach under 0.7 m).

### 104 Stray Park Road, Camborne
- The near column (base x = 375, y = 850; top y = 92; 758 px) has a long single arm (lantern end at x = 600, about 230 px) over the carriageway; the second column on the left is 228 px high (3.3 x further).
- Terrace eaves about 5.5 m: column about 1.4 x eaves = 7.5 to 8 m.
- Footway 1.2-1.5 m (145 px at 101 px/m) and the column at its back edge against a drystone wall.
- Further columns on the opposite side are not resolvable at this size, so staggering is not shown here beyond 101.

### 113 Knowsley Expressway at Tarbock island
- Two plain tall columns (the left one at x = 1340 is 805 px high) stand at the junction corner in the verge behind the tactile paving, beside the direction signs, clear of the kerb radius and the crossing. Bracket short, lantern 0.6-0.8 m from the pole. Not a residential road; used only to confirm "corner column on the arm, behind the corner, clear of the kerb radius".

## Decisions taken from the measurements (region data)

1. Height 6 m for `residential` (BS 6.2.1 Note 2; photos 102 and 103 measure 5.4-6.0 m). 101 and 104 show 8 m class bracket columns on older terraced streets. That is a different kit style, not modelled this round; recorded as FAULTS item 3 for the main session.
2. Spacing 22 m (photo 103: 3.7 to 3.8 H, 19-26 m). Not the earlier 30 m; the Irish 30 +/- 5 m figure in the task file is a different road class.
3. Arrangement by carriageway width: single row when the carriageway including parking is under 8 m (photo 103, 6.7 m; the one-way residential type is 7.25 m), staggered when 8 m or more (photo 101, about 9-10 m; the two-way residential type is 10 m). `staggered_min_width_m` 8 is the midpoint of 7.25-9; photos 102 and 104 are consistent (one column row at the corner / near row).
4. Back of footway: `footway_inset_m` 0.3 stays. 101: column centre about 0.3 m in from the back; 103 and 104 the same.
5. Outreach 0.6 m (cap 0.7 m for 6 m, BRK 4.9) from 102 and 103 (lantern near pole top). The long arms in 101 and 104 belong to the 8 m class.
6. Set-back for roads without a footway comes from the speed table (BS 6.1.3 Table 1: 0.8 / 1.0 / 1.5 m face clearance by 30 / 40-50 / 60-70 mph, plus half a shaft base 0.075 m). Case 1 columns are at the back of the footway so the table does not move them (all four case photos).
7. Corner column (102, 113): one column on an arm just past the kerb radius, behind the corner; the sim does this already (`junction_lights`). New rule from the 101-104 spacing: no two same-side columns of an edge closer than half the spacing, so a corner column and the first pattern column of the same arm are never about 10 m apart (`corner_pattern_gap`).
8. Lit by default for speed limits of 30 mph and under (decision 8): residential, main street, roundabout ring come out lit; 40 mph and above unlit unless the road type says lit.
