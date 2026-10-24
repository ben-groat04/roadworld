# FAULTS: m6lights1 phase 1 (self-audit of the sim_core output; the Unreal look is phase 2)

Image used for every pass: `docs/progress/m6lights1/columns_topdown.png` (top-down plot of the generated columns for the narrow one-way street, the wide two-way street and the T junction, made with `build\sim_core\tools\dump_lights.exe`). Photos compared: 101, 102, 103, 104, 113 (see MEASURE.md). Shape is judged here; look is phase 2.

## Pass 1 (what a driver, engineer or reviewer would say about the first plot)

Brief's list: (a) street/31 caption wrong, (b) main_street outreach 1.2 m on an 8 m column, (c) set-back a per-type constant, (d) lit flag per type not per speed limit. All four were fixed this round (STATUS.md).

New faults found by looking at the plot:
1. Two columns about 10.6 m apart on the same side of the stem right at the junction (a corner column then the first pattern column of the arm). No photo shows two same-side columns closer than about a spacing. FIXED in pass 1 (`corner_pattern_gap`, test in "residential T junction and the driving-side mirror").
2. The spacing was 30 m by eye; photo 103 gives 22 m for a 6 m column. FIXED (data, MEASURE.md).
3. The residential type was single sided on a 10 m road with parking on both sides; photo 101 (staggered on a wide street) and 103 (single row on a narrow one) disagree with one fixed arrangement. FIXED with `staggered_min_width_m`.
4. A 75 m column-free stretch on the straight side of the T across the mouth (the south side of the main street): two arms, each lit from past the junction clearance, and corner columns only on the stem side. Not in any photo (102 and 113 show the near corner only). OPEN: this is the BS 5489-1 7.2 "column opposite the T mouth" rule (decision 6, not in round 1 unless the photos show it; they do not). Evidence: photos 102/113 show one corner column, no opposite column in frame.
5. Photos 101 and 104 show 8 m raked-bracket columns (measured 8.3 m and 7.5-8 m, arm 1.5-2.4 m), 102 and 103 show 5.4-6 m columns with a short arm. The data has only the 6 m style for the residential type. OPEN: needs a product/data decision (a second residential style by street age, or a second road type), not a measurement; written up in STATUS.md for the main session.
6. Photo 103's road is a narrow TWO-way estate road (about 6.7 m, no parking, single row). The only 6-7 m residential type in the data is the one-way variant (7.25 m). OPEN: there is no narrow two-way residential road type; adding one is a road-type decision (width, markings, junction radii), not a lighting one.

## Pass 2 (after the fixes; re-plotted)

- Re-rendered `columns_topdown.png`: the stem has one red corner column and the first pattern column is no longer beside it (checked in the image: the west side of the stem goes corner column, then 48 m on the other side, then back); narrow street one row at 22 m, wide street alternating at 22 m consecutive.
- New: the corner column on the main street east arm sits 16.5 m from the node and the next north-side pattern column is 44 m further (the stagger puts the next one on the south side). Plausible against 101 (columns alternate sides).
- New: the first column of each arm starts 10.6 to 27 m past the junction (junction clearance 16.5 m + half a cell): wider than 102 (corner column about 3 m beyond the radius) only for the pattern; the corner column itself matches 102.
- No further fault found in shape. Heights, outreach and set-back are asserted by tests against BS 6.1.3 and the Bracknell Forest caps.

## Pass 3 (doubts about my own measurements)

- Spacing rests on an assumed 65 degree field of view (+20 % / -15 %): 22 m could be 19-26 m. Re-check done from a second angle: the photo-103 fit gives 3.2 to 4.3 H for the first four columns; and 101 and 104 give larger ratios on taller columns. Cannot be calibrated further without EXIF (the files are Commons downsizes). Reason (b): the measurement itself is the doubtful part and the data keeps the central value and says so.
- Height 6 m in 103 is assumed; the carriageway width then comes out 6.7 m, consistent with a two-lane estate road, which is an independent check but not a measurement.
- A tool check: `dump_lights` positions equal the test goldens (the narrow street has 15 columns on 330 m = 22 m cells, the golden test has 27 on 600 m).

## Residual

Open: items 4 (BS 7.2 opposite-the-mouth column), 5 (8 m raked-bracket style for old terraced streets), 6 (no narrow two-way residential road type). Each needs a decision outside lighting (a rule the main session has parked for the junction round, a kit style, a road type); each is written in STATUS.md first section.
Residual only unfixable: 4, 5, 6 (decision 6 defers 4; 5 and 6 need an owner-level data/product choice that the photos cannot make, they only show both exist).
