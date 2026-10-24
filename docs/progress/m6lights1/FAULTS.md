# FAULTS: m6lights1 (phase 1 sim self-audit, phase 2 Unreal self-audit)

Photos compared: 101, 102, 103, 104, 113 (C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/). Renders: `docs/reference/_compare/m6lights1/` (private). Plot: `columns_topdown.png`. Shape is judged from the plot and the renders; look is judged from the composites.

## Pass 1 (phase 1 sim_core output, passes 1 to 3 in one list)

1. Two same-side columns about 10.6 m apart at the junction. FIXED (`corner_pattern_gap`).
2. Spacing 30 m by eye; photo 103 gives 22 m. FIXED (data, MEASURE.md).
3. Single arrangement for narrow and wide streets. FIXED (`staggered_min_width_m`).
4. 75 m column-free stretch across the T mouth on the through street. FIXED in phase 2 (BS 5489-1 7.2): the side opposite the mouth is not split, one column opposite the mouth within half a spacing, pattern anchored on the junction columns; test "street lights case 1: a T keeps the pattern across the mouth ..." (both driving sides, both mirror cases): through gaps at most 1.2 x spacing (measured 22.0 to 22.8 m), opposite column present. Re-plotted: `columns_topdown.png` (red = opposite column).
5. Photos 101 and 104 show 8 m raked-bracket columns; the residential type has only the 6 m style. OPEN: a second style by street age is a product or data decision (the kit already has `column_8m`).
6. Photo 103 is a narrow two-way estate road; the only narrow residential type in the data is the one-way variant. OPEN: a road-type decision (width, markings).
7. Spacing 22 m rests on an assumed 65 degree field of view (range 19-26 m); 6 m height in photo 103 is assumed. Reason (b): the measurement itself is doubtful, no EXIF in the Commons downsizes.

## Pass 4 (phase 2 first renders, `docs/reference/_compare/m6lights1/comp_*.png`)

8. The lighting columns themselves: the row, the side, the 22 m rhythm, the bracket pointing at the carriageway, mounting height against the road width all read like photo 103 (comp_A_103). OK.
9. The carriageway is partly or wholly hidden by the ground in the renders (side street of C in comp_C_102 shows almost no asphalt; A and B show asphalt wedges). Cause: earthworks and the terrain cut are not in the game yet (docs/HANDOFF.md: M5 game side comes after M3), the road keeps its own straight profile between points and the terrain bumps (0.3 m) bury it. Mitigated: flattest site picked from the ground grid (CPGRID log lines, deviation under 0.35 m) and one profile point every 25-55 m. OPEN: needs the earthworks round (not this round); every render of a road in the sandbox shows it.
10. No houses, hedges, trees, verge planting: the world_cover layer and the vegetation round do not exist yet. The photos' look (brick terraces, hedges) cannot be matched in this round; only the lighting rows are compared. OPEN: later rounds (pvetrees2, world_cover).
11. Column material: the kit slots (galvanised_steel, painted_steel, lantern_glass) have no `MI_*` instances yet (the import logged "no /Game/Materials/Surfaces/galvanised_steel/MI_galvanised_steel yet"), so the columns use the default material (mid grey, black on the shaded side). Photos show light grey galvanised (103, 104, 113) and blue-painted (102). OPEN: needs the surface material library (a separate round); not a lighting rule.
12. Arm shape: the kit arm is straight with an 8 degree rise (tools/blender_kit/lights.py); photos 102 and 103 show a short hooked or curved arm, 104 and 113 show straight raked arms. Matches 104 and 113, not 102 and 103. OPEN, small: a curved-arm variant is a kit change (one style per photo type), not done this round.
13. The lantern is a thin box in the render; photo 103's lantern is a rounded cutoff head. Pedantic at the viewing distances of the photos.
14. Camera: the photo framings need eye height 1.6 m and any pitch; the player camera is an orbit rig that cannot do this. Added `ACPCameraPawn::SetFreePose/ClearFreePose` (a test and photo tool, not a player control).
15. Viewpoints are close to but not identical with the photos (photo 103 stands beside a column on the footway at about 5 m height of eye?; the render stands 7 m before the first column at 1.6 m). Composites show both.

## Pass 5 (phase 2) (what a cold viewer would say)

- "The road is missing in C": item 9, honest, flagged in STATUS first lines.
- "Where are the houses": item 10.
- "Columns look black": item 11 (shade side) and default material.
- Corner view (`render_32_lt_C_corner.png`): one corner column on each side of the stem and one opposite the mouth is visible near the camera; the columns are drawn at the right places per the plot.

## Pass 6 (phase 2) (doubts about my own checks)

- The playtest checks only the graph counts (2/1, 4/2, 8/5), not the columns. Column placement is checked by the sim test and the plot; the Unreal side logs `Layer 'street_lights': tiles +a ~r -d (N instances)` (game.log). The instance count per tile is not compared with the sim's `street_lights(tile)` in a test: not done, flagged (OPEN: small).
- The 50k instance spike ran with `-nullrhi`, so GPU upload and render-proxy creation are not in the numbers.
- The skinned pool (UInstancedSkinnedMeshComponent) is only created empty in the automation test (stub for the tree round); no real PVE mesh was drawn with it.
- Yaw: instances use yaw = -heading with `YawOffsetDeg` 0. Verified in the renders: brackets point to the carriageway in A (single row on the footway side), in the opposite-column and corner columns of C.

## Later items

- The per-road "lit" toggle on an edge (decision 8): `Edge` has no lit field; adding one changes the save format. Later round.
- A column count per tile test on the Unreal side (above).


## Residual

Open: 5, 6, 9, 10, 11, 12, the lit toggle, the per-tile count test.

Residual only unfixable: 5 and 6 are product and road-type decisions the main session owns, not measurements; 9 needs the earthworks round and 10 the world_cover and vegetation rounds, which do not exist in the game yet; 11 needs the surface material library (the MI_ instances are missing); 12 needs a kit change from photo-measured arm profiles; the lit toggle changes the save format.
