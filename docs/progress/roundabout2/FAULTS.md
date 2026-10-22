# FAULTS: roundabout round 2 (own audit, before anyone else's)

Question each pass: what would a driver, an engineer or a cold-read reviewer say is wrong or would never be built? Composites (private, `docs/reference/_compare/roundabout2/`): K1_whole_64, K1_whole_66, K2_armN_68, K2_armW_69_73, K2_arm_72_70_71, K3_eye_90_91, K3_eye_91_92, variants. Photos opened per view are named in STATUS.md.

## Pass 1 (restart: the earlier builder's unverified work, first render at the cameras of aerial 64/68)
1. The inherited tree did not compile (`c` undeclared in `compute_arm_layout`) and 27 assertions failed: tests still described the two-lane symmetric ring. Fixed (see STATUS).
2. Give-way line was a 3-4 m stub across one lane (K2_armN_68, before panel and the WIP render). Photos 68, 64: dashes follow the ring's outer circle from the island's corner to where the kerb fillet leaves the ring (about 10 m). Fixed in `JGen::entry_arc`. The old test "spans the entering lanes" pinned the stub; rewritten (photo 68 and 64 measurement), see STATUS.
3. Entry dashes of the inherited code sat on the ring footway (r 29.9 where the carriageway edge is 27.25): the one-lane ring is not symmetric about its node radius, the code took the larger kerb extent. Fixed (outer carriageway kerb chosen by the side away from the centre).
4. Gore chevrons and slip edge strokes sank under the road (21 cm and 58 cm on the interchange): no vertex density rule. Fixed (below); a test now samples every marking triangle.
5. Entry marks ignored the caller's surface callback after change 2 (test "marks follow a cambered surface" failed by 1.05 mm: the stroke's edges lie 0.15 m off the line). Fixed: each ring vertex takes its own height.

## Pass 2 (after the fixes; K1/K2 composites)
6. Whole view (K1_whole_64): ring, island, stub islands, no ring dashes, give-way on every entry, outer edge line curving into each mouth all read like aerial 64. Remaining differences, all outside the brief's list: the arms are narrower than photo 64 (b_road lanes 3.25 m, photo arms are about 7 m with a pale footway on one side only), the footways beside our arms are wide pale bands the photos do not show, ground is flat olive (no verges, trees, buildings: world cover, not this round), island is 27 m across where aerial 64 has 33 m (aerial 66: 21 m; fixture sits between).
7. Hatching: only the bars in the nose taper remain (K2_armN_68 after vs before: the ladder of 5-7 bars is gone). Photo 68 shows a short two-bar chevron at the tip and no taper hatching: ours is a 12-14 m tapered wedge with 5 bars (aerial 70/71 show 8-15 m wedges). Kept; flagged below.
8. The converging lane lines past the island make a long thin needle (about 14 m) that photo 68 does not have (its centre line simply stops at the island). Residual, look item.
9. Island base 7.0 m, length 12 m (class 2), blunt tip r 0.5 m, pale paving: matches 68 (7 x 10 m) within 20 %. Length is 2 m over photo 68, equal to aerial 64 north (12 m).
10. Variants (variants.png): R 8 ring island no longer longer than the ring is wide (7 m class 1); 3-arm ring shows no speckle at the inner kerb in V_whole; two-lane ring keeps its lane dashes (1 m / 3 m); 5-arm fine.

## Pass 3 (driver's eye K3)
11. K3_eye_90_91 / K3_eye_91_92 (street 90, 91, 92, gsv 175143, all unsignalised arms): after render shows island, wedge hatch, give-way and ring edge but none of the furniture the photos have (chevron boards, bollards, keep-left signs, lamp columns on the approach, grass verge with kerb). Not in this round (world cover and street furniture); the ground-level road layout (island on the left of our entry lane, give-way line, kerbed edge line) matches. Camera is not matched in height to street 92 (1.2 m dashcam vs ours 1.2 m: same), fine.
12. Photo 92 and gsv 175143 show a longer island (about 10 m at Banbury, 25 x 6 m at Watton) than ours: the roundabout class is by ring radius; the long Watton island is the 40 mph speed factor, not modelled for this 20 mph ring. Not changed.

## Residual (not fixed, why)
- R1. Arm width (lanes 3.25 m) and arm footways: data of the b_road type, shared with other junction work. Not touched.
- R2. Needle of converging lines past the tip (item 8) and the taper hatching (item 7): photo 68 has less. Attempted: hatching confined to the taper; shortening it further would break the 0.2 rad/m connector shift (min taper 14 m, see data comment).
- R3. No kerb face seen top-down (the kerb is vertical); the island reads by its pale paving. Renderer view change not attempted: the flat shader draws vertical faces as hairlines. Brief item 6's "kerb face" is only half met: the island IS paving and is visible (K2_armN_68), the kerb has no distinct colour.
- R4. Interchange fixture's raised ring (earthworks): the surface test skips marks within 70 m of its centre.
- R5. No Unreal check (out of scope).
