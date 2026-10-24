# grade-r14 FAULTS (builder, phase 1c)
## Pass 1
1. s4_retaining_wall_run: 7 m bare face at the tunnel portal x=83, y=7.5..9.5. FIXED in 1c (portal wing; scene_cpp no_bare_steps 0 bad of 365571).
2. steep_pair: 1.099 m bare step at (122.5,10.25). FIXED in 1c (a portal's neighbour footprint stops at the bore plane).
3. over_height_cliff: one texel step of 1.00166 m at (-3.0, 5.25), seen when the tolerance went back to 1.001. Open.
4. s7_adjacent_levels end render: small grass notch right of the shared gabion wall end. Not re-rendered in 1c. Open.
5. s7: 4.4 m cut face at the bridge-end floor past the plane. Open.
## Pass 2
6. s7 upper road left side is an 8 m rock face, photo shows a wooded slope. Open (1c note: phase 1d).
7. Gabion height and setback, drainage channel, photo curve, lakeside parapet, road-edge barrier, verge size, case 1 grass strip: not attempted (1c note: phase 1d).
8. No composites against the photos were made in 1c and the renders in the folder predate the portal wing; nothing judged in Unreal. Open.
9. short_run_between_bridges case: restored and failed strictly, deleted again (WAIVERS.md D1). A new premise is open.
## Residual
Residual items: 3, 4, 5, 6, 7, 8, 9 stay open and all are fixable by a next builder (HANDOFF.md list).
Residual only unfixable: item 3 (needs a 1.7 mm geometry change in grading.cpp, outside the 1c note), item 4 (needs a re-render), item 5 (needs a bridge-end run-out rule), item 6 and item 7 (listed for phase 1d by the 1c note), item 8 (needs renders and composites), item 9 (needs a new golden): none is unfixable in principle; each cannot be fixed inside phase 1c because the note limits the scope to its items 1 to 7.
