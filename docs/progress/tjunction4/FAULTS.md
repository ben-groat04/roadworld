# FAULTS (own fault list, tjunction4)

Cameras: top-down, 8 px per metre, north up, placed from the photo's main-road axis (spec.json, go.py). Composites: docs/reference/_compare/tjunction4/ (render | photo | before = round 3 build, same camera) and ov<NN>.png (photo with the render's outline).

## Pass 1 (first renders with the new types and the first corner rule; composites c77, c78, c80, c89, c90, c94 at that stage)
Faults a driver, engineer or reviewer would name, not all in the brief:
1. Giant paved wedge on c90: my first corner rule made the acute corners big (exponent -1.8). At 90's 48 degree acute corner that is a 22 m radius with a 56 m tangent. Fix: the photos do not agree on which corner of a skewed T is swept (77 and 94 acute; 90 and 91 obtuse; 78 and 79 about square), so the rule is removed from the data (the code keeps the optional `skew` block, unused) and the wide mouth is a default of the minor road type instead. Measured: 77 best window IoU 0.941 at 10 / 12 m, symmetric default 0.932.
2. c94: the 10 m minor with R 20 produced a half disc and a mouth far wider than the photo, and the minor sat 3 m too low. Fix: 6 m concrete lane (the photo's lane is 6 m, the apron is the flare), node moved 6 m along the axis, R 20 on the swept corner only.
3. The main road of 89 had edge lines (a_road_rural); the photo has none. New type `rural_b_main_noedge`. Also 79.
4. 5.2 m minor roads got a warning-pattern centre line from the approach zone (c91 main road): the zone had no width condition. Fixed in the three rural sets: the zone needs 5.5 m like the base line; test "no centre line on a road under 5.5 m".
5. c77 and c80 minors lost their centre dashes once under 5.5 m: new type `rural_minor_5m5` (5.5 m, dashes; photo 77 and 80 minors have them).
6. Ladder boxes read as hairlines (0.12 m) against the photo's bold boxes: 0.2 m line and rung width.
7. c81 render had no arrows and a single centre line: new sets and the `arrows_min_lanes` key.
8. c89 carried a give-way line and triangle the photo does not have (also 94): `give_way_line` per marking set.
9. Wrong direction of my own lateral shift on c80 (dl): the mask-driven search kept pushing 1.75 m one way because hedge shadow counts as tarmac; settled by eye at 1.0 m and said so in STATUS (registration about 1.5 m).
10. A roads reg check showed the main axis of 91 leaning 3 deg too far: rotated 3 deg about the node.

## Pass 2 (after the fixes; composites c77, c79, c81, c90, c91, c94, c94_default, c79_default)
11. c91: the photo's upper corner is tight and its lower sweep big; fixed with 4 / 20 m overrides. The DEFAULT for that junction is 10 / 10 m. Open as the default question: no rule from the photos separates the two sides (they follow the side the minor road bends toward), a curved minor road or a player corner edit gives it.
12. c79: the photo's upper corner is tighter (6 m) than the default 16 m of the apron class: the default is a mean (11 / 16 m).
13. c94 default: the mouth is 33 m like the photo, but the obtuse corner is as wide as the acute (16 / 16 m); the photo's is tight (4 m). Overrides in c94_b.png.
14. c90: the pale hard margin is symmetric in the render, one-sided in the photo (the other side is the apron).
15. c80: the minor road's curve and the upper corner radius: a search over heading and curvature raised the window IoU only from 0.67 to 0.74 with the mask polluted by hedge shadow, so no curvature was adopted.
16. Urban u1: the give-way line at the main street's driving-lane edge ends at the fillet tangent points, two metres inside the kerb return; no photo of a kerbed T at this scale, left. u2: the kerb strips of the residential side road end flush on the main road's edge line (square end, no taper).
17. Tests: the table test for corner radii had a value (8 m rural B onto rural A) with no photo behind it; replaced by 10 m with the IoU search as its source. The bay tests pinned an estimate; they now pin "off by default" and exercise the bay code through the opt-in set. Mutation checks run: set `give_way_line` true -> "a lane of the unmarked set" test fails; remove the width condition from the centre approach zone -> "no centre line under 5.5 m" test fails.

## Pass 3 (fresh look at c77, c78, c80, c81, c89, c90, c91, c94, skews_sheet at normal size)
18. c94: the plain dashes inside the 33 m mouth against the photo's continuing ladder (aerial 80 shows dashes near the mouth, 94 does not). Not changed, see Residual.
19. c81: the render's minor road is straight and its lower edge is a long straight run; the photo's lower edge bends into the shadow. About 1.5 m. Not changed.
20. c78: the minor stub is long and straight in the render; the photo continues as a footpath. Cut short by the trim only.
21. The main road of 78 shows a faint edge line on only one side in the photo; the render has both. Pedantic (below the owner's notice): left.
22. All cases: ground is flat dark olive, no hedges at the asphalt edge, so every road reads wider than in the photo. Not a sim fault; COMPARE.md says so.

## Residual (cannot fix here, and why)
- R1 Ghost pocket and central hatching of aerial 81: the brief excludes ghost islands; turn pockets are partial and off in the UK pack.
- R2 Wide-mouth defaults are symmetric (16 / 16 m): the photos' tight side depends on which way the minor road bends, which a straight default cannot know. A curved minor (the solver follows the real kerb line) or the existing player corner override gives it; the override is not wired in Unreal (QUEUE line in STATUS).
- R3 The ladder centre inside a wide mouth follows aerial 80 (plain dashes) rather than 94 (ladder continues).
- R4 Hard margin of 90 is symmetric.
- R5 Ground cover (hedges, verges, gravel lay-by opposite 89): world cover, not road geometry.
- R6 Registration within 1 m is shown only for 77, 89 and 90; the other six cases are placed within about 1.5 m by overlay (hedge shadow, car parks and gravel pollute their masks).
- R7 Roundabout items from FIRST_LOOK and audit item 8: owned by roundabout3.
