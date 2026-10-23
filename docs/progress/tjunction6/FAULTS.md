# FAULTS (own fault list, tjunction6; layout and markings scored apart from look)

Composites: `C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\_compare\tjunction6\c77.png` ... `c94.png` (render | photo, same camera, 8 px per metre),
`skews_sheet.png`, `u2_kerbed.png`. All regenerated at the final HEAD (command lines in INDEX.md) and opened by me. "Before" is `_compare/tjunction5/` (round 5).
Faults found by the round 5 audit are in the STATUS.md table; this list holds what I found that is NOT in that audit.

## Pass 1 (mid-round, first renders of the new leave concept, composites then)
1. The first blend between the conic kerb and the cut taper put a 13.2 degree kink in the kerb ring (the old `test_tjunction5` bound is 12 degrees): fixed with an adaptive smooth cubic blend (12 to 48 segments), bound unchanged.
2. `go.mjs` ignored the `style_*` arguments and the per-corner leave values, so my composites disagreed with `evalcase`: fixed, composites now come from the same layout as the numbers.
3. Ladder end boxes were clipped by the junction trim into 0.4 to 0.54 m stub rails (the "1." and "C" hooks the audit saw). A first version of the stub test passed on the old code because those stubs were classed as rungs: rewritten to classify marks as rails (3.0 m or longer) or whole rungs (style length within 0.1 m), and it then failed on round 5 code (`fail_first_ladder_stubs.txt`).
4. A free fit for 81 produced 90 m radii; the corner would never be built. Refit with the free set restricted (tangent lengths, taper, leave).
5. `ladder_rails` through the mouth of 80 left the mouth without rungs (audit item 7): `rural_hatched` now uses `ladder_centre` through; test pins at least two rung boxes opposite the mouth.

## Pass 2 (final HEAD composites c77 to c94, whole view, before measuring)
Top three, most obvious first:
1. 79 (and 78, weaker 77, 80): the kerb return meets the minor arm with a small convex nub, 1 to 2.5 m outside the arm's asphalt edge (c79 zoomed, upper side at the arm and lower side opposite). Cause found: for a kerbless arm `JunctionArm::kerb_left/right` is the FULL half width including the verge (`sim_core/src/junction.cpp` lines 109 to 117; `verge_left` is computed and never used), so the corner kerb line lies 1.0 m (apron types, 1 m verge) to 1.2 m (rural minor, 1.2 m verge) outside the asphalt the arm mesh builds. The typed corner fits absorb it (78, 80 to 94), the region rows do not (77, 79). Not fixed: the change moves every corner fit of every case and the roundabout corner code that shares `junction.cpp`; see Residual R1.
2. 81: no ghost-island hatching or painted diagonals in the render (the photo shows them left of the main road; owned by the ghost-island round).
3. 91: the render has no verge tracks or lay-by apron on the south side (ground cover, not road data).

Also seen:
4. 90: the render's one-sided margin strip is a plain dashed line; the photo's apron is textured (gravel), a look item.
5. 89: the lower left kerb return is a plain arc; the photo has a small gravel splay (world cover, not road).

## Pass 3 (zoomed crops of c79, c89, the ladders c80 and c94, and the u2 / skew sheets)
1. c80 crop: ladder boxes continue opposite the minor mouth, rails full width, no fragments at either end; 24.0 m give way run against 23.2 m in the photo. OK.
2. c94 crop: rails full width, no end hooks; boxes read as 6.2 m marks with 2.9 m gaps (measured on a clean crop in the photo); pale hard margin 1.3 m on both sides drawn with its dashed edge line. The two end boxes at the top and bottom of the frame are whole boxes, not clipped.
3. c89 crop: one row 5.3 m wide, centred on the lane at the stop position; the corner trace RMS is 0.15 m at the mouth.
4. skews sheet: obtuse corner sweeping, acute corner short at 60 and 45 degrees, both driving sides; the give way row and broken edge dashes follow the main edge and start and end at the kerb. No row lies inside a main lane. FAULT seen: the acute corner ends in a rounded convex bulge beside the minor arm (the same verge cause as Pass 2 item 1, default rows), at 60 and 45 degrees; Residual R1.
5. u2_kerbed: kerbed T (main_street with a residential minor): kerb return joins the minor kerb with no ledge, the far (south) kerb and edge line are unbroken; the give way row spans the lane at the stop position.

## Residual (what I cannot fix, and why)
- R1 (new, found this round): the kerbless arm kerb line includes the verge (see Pass 2 item 1). Fix location: `junction.cpp make_arm` (use the paved half width as the kerb line when the side has no kerb lane), then refit all nine cases; shared with the roundabout work, so it needs one agent and one suite run. Evidence: c79 zoom, the code lines above.
- R2 81 corners 1.38 m / 1.42 m trace RMS. Reason (b), doubtful reading: the lower trace lies in tree shadow beside the ghost island hatching, the upper is real but the shape needs a 30 m run with a 4 m set back, and the free fit gave extreme radii. Evidence: FIT.md.
- R3 90 and 94 give way / broken edge runs are not pinned by a test: the dashed edge line runs past the photo frame along the apron edge, so no end can be read (BLOCKED, written as such).
- R4 Roundabout strip test `reference roundabouts: footway strips meet the asphalt on kerbless rural arms` is marked `may_fail`: since tjunction5 the strip starts 0 m wide and no mesh vertex of either reference roundabout lies within 23 m of the trim, so the restored vacuity guard `checked > 0` fails. BLOCKED, measured; belongs to roundabout5.
- R5 The 60 and 45 degree acute / obtuse test pins the numbers of the rural class row; round 5 already built the shape (acute tight, obtuse sweeping), so the test fails on round 5 code only because of the row values (8 against 7.29 m at 60 degrees) and not because the rule was missing. It is a regression pin, not proof that the round 5 rule was broken.
- R6 Look items owned elsewhere: ghost island of 81, ground cover, gravel splays, tonal seams of junction mesh against arms (Unreal).
