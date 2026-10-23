# FAULTS (m2fix2)

Asked of every picture: what would a driver, engineer or reviewer say is wrong, or would never be built?

## Pass 1 (first graded run, pictures opened: s27, s27b, n3b, n2, s18)
1. Graded terrain tiles were INVISIBLE after the 2nd edit (black ground in s27 and n2): a new tile component reused the name of the one it replaced and the old one's Clear destroyed it. Fixed with unique component names. Re-rendered: s27c, n2 fine.
2. The centreline gap passed (2.8 to 3.1 cm) but a T junction failed (-3.8 cm to +34 cm): the junction mesh differs from the edge profiles. Fixed by imprinting the road mesh (3).
3. Across the width the asphalt sank up to 10 cm (crossfall and the kerb step against a 1 m terrain mesh); the centreline check hid it. Added the all-vertices check and rewrote the imprint (terrain within 2 m of asphalt takes the nearest asphalt plane minus 3 cm; other road surfaces only where covered). Gaps now 2.1 to 4.6 cm.
4. The 28 degree case missed its target difference (the preview is not recomputed when the session changes): pointer nudge and two tuning passes.
5. -CPNoGrade runs lost their flag (ExtraArgs form) and the rerun kept the test hook: fixed in the script.
6. Pictures right after a sun change were dark (sky light recapture): longer wait when restoring.

## Pass 2 (pictures and composites opened: s27c, s31, s31b, s14, s28)
1. A gap in the white lines in s27b is the parking-bay marking rule (bays have breaks), checked on a zoomed crop: not a fault.
2. The raking sun makes n1b and n2 dark overall but the relief reads (ridge and valley shadows). Kept: review pictures only.
3. The ghost is opaque light grey over green where the prototype's is more translucent (material alpha 0.55 at EV 14): look, not an item of this job.
4. The HUD font is wider than the prototype's system font: accepted, the glyphs matter more.

## Pass 3 (final run numbers)
Nothing new that I can fix: 231/0 twice on the final binary, gap 2.1 to 4.6 cm, no black or missing tiles in the 41 pictures of INDEX.md.

## Residual
- Ground picking and the tool session read the natural heightfield (a click beside a road reads natural height).
- Terrain is 3 cm below the asphalt by design.
- Retaining-wall, bridge and tunnel meshes are not drawn: graded steps on steep ground are visible (n3b).
- Synchronous re-grade, 300 to 900 ms per edit.
- The shallow junction (s30b) is sim_core's mesh, the arms meet in a wedge; not touched.
- Owner decision: bottom-left coordinate block and bottom cue bar vs the prototype.
