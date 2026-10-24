# FAULTS (own fault list, tjunction2)

Composites (render | photo | round 1 before, same camera) are in docs/reference/_compare/tjunction2/ (private).

## Pass 1 (first renders of the restarted code: z77 at 24 px/m, b77..b81 at 8 px/m)
Not in the brief's list:
1. Give-way line only drawn within a few metres of the minor axis (z77 first render): buried under the junction mesh. Cause: marks took the edge-profile callback inside the junction. Fixed (`chord_z`, junction surface blend).
2. Four failing tests inherited from the earlier builder: camber, arrow vs triangle overlap (zebra arms), the `< 18` lane cap (no photo), old T test expecting 3.025. Fixed or rewritten, each named in STATUS.
3. Lane corner radius 10 m gave a 23.5 m lane mouth; aerial/89 shows 18.7 m. Set 7 m.
4. Case 2 mis-measured by the earlier note: 78 is a normal mouth (22.5 m), only 79 is wide (35 m). Renders use default radius for 78, 13 m for 79.

## Pass 2 (after fixes; composites b77, b81, b80, b78, b79, skews)
5. Photos 89 and 91 show no give-way line or triangle on the lane, our render did (c89 first render). Added data key `skip_unmarked`; the through road's broken edge line crosses the mouth instead.
6. Minor roads in 77 and 80 have no edge lines, ours do (road type palette): residual.
7. 81's mouth is about 18 m with 3 m corners, the 8 m default gives 23 m: rendered with a 3.5 m override, noted.
8. 90 and 80 photos: worn triangle and ladder hatching on the main edge (80): hatching not built.

## Pass 3 (z77 at 24 px/m against the rectified photo, c89, c91, skews sheet)
9. 77: mouth, line length (about 22 m), two rows over the inbound half and one over the other, far edge unbroken, stub short of the line, triangle position all agree within about 0.5 m. No new fault beyond 6.
10. Skew sheet (90/60/45, both hands): line stays on the near edge line, never inside a main lane; the acute-side corner at 45 degrees has almost no arc (as in aerial 81).
11. The lane skew 91: photo's broken dashes run 24 m (a long curved lane edge); ours about 10 m. One radius per corner and a straight lane: residual.

## Residual (cannot fix inside this round, and why)
- R1 Minor road edge lines and main strip width: road-type palette, owner's data.
- R2 One radius per T corner pair: 79's 16 / 11 m shown as 13 m.
- R3 Ladder hatching on the main edge (80), worn paint, junction look: not in scope.
- R4 MSVC and scene_check not run.
