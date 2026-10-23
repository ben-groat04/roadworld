# grade-r12 first look (Opus, separate pass)

Agent id: a0fcb4560c8fa3902. NO-CONTRACT first-look pass. I wrote this before reading any builder text (STATUS, FAULTS, COMPARE, INDEX, AUDIT); I have not opened any of them.

Note given once: vegetation, ground texture, street furniture and traffic are missing in every render because a later milestone adds them. They are not counted below.

## Files opened (12 of 12)
All in `C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\_compare\grade-r12\`:
case1_street_vs46.png, case1_aerial_vs05.png, case1_end_vs03.png, case1_alongA_vs55.png, case1_alongA_vs53.png, case2_aerial_vs98.png, case2_street_vs04.png, case2_end_vs94.png, case3_between_vs50.png, case3_end_vs55.png, case3_endwest_vs51.png, case3_alongA_vs28.png.
I looked at each one at composite resolution only. I could not crop or zoom because Python is not on PATH, so small details at the wall ends are judged at about 2000 px width.

## Per composite: top 3 differences from the photo (shape and structure)

### case1_street_vs46 (gabion wall along a lane)
1. The wall stays the same height (looks about 3 m, roughly 1 lane width) for the whole visible length, out to the vanishing point. In the photo the wall is lower (about 1.5-2 m) and short, and the old masonry and earth bank take over at its near end. The render never steps its height down or ends the wall where the cut dies out.
2. The gabion face is a flat square-tile grid with no courses and no batter. The photo shows stacked baskets: a visible horizontal course line, a slight setback, and an uneven top.
3. The right side is a wide, flat, featureless verge running off as a plain. The photo shows a narrow verge with the ground rising into a hedge or bank. The road sits on an open plain, not in a valley-side cut.

### case1_aerial_vs05
1. On the far (downhill) side there is a second thin wall or strip, now textured as gabion, running parallel to the road and set back from it. Nothing like it is in the photo, and a free-standing gabion strip that far off the road edge would not be built there.
2. The uphill wall is again constant height for its whole length, and the ground above it is a smooth plane. The photo's wall runs about 1.5 courses high, the slope above it is steep and rough, and the wall ends where the bank takes over (by the sign).
3. The road is a dead-straight line across a flat plain. The photo has a curving road (the bend-warning sign) at the foot of a hillside.

### case1_end_vs03
1. The wall stops square at the road end, with full height right up to the end face. The photo's wall is tied into the slope, with a stepped or ramped return where it meets higher ground.
2. The road platform ends in a sharp rectangular box cut into the hill. The ground around the road end is a crisp step, and the earthworks do not blend into the terrain.
3. The downhill strip or wall runs parallel and ends abruptly too. The photo shows a kerbed footway and parking edge, not a second structure.

### case1_alongA_vs55
1. The wall is constant height, about 3 m, and dead straight to infinity. The reference is a curved, low dry-stone wall (about 1.5-2 m) that follows a bending track.
2. The wall top is a straight line with no coping and no terrain step, and the slope above it is a smooth even plane. The reference wall top follows the ground and has vegetation spilling over it.
3. The road is a 2-lane marked carriageway with a wide flat verge on the right. The reference is an unsealed track with a stream and culvert headwall on the outside. The layout is not like the photo at all; the reference choice is doubtful for this view.

### case1_alongA_vs53
1. Same constant-height straight wall. The reference wall is a concrete-framed panel wall (masonry infill between concrete ribs) that climbs or steps with the slope, and the render has neither the ribs nor the stepping.
2. In the reference the slope above the wall is much taller than the wall itself, and steep and irregular. The render's slope above the wall is a low smooth wedge.
3. There is no capping beam. The reference has a clear concrete coping that changes level along the wall.

### case2_aerial_vs98 (rock cut)
1. The rock face is a uniform-height band with a straight top edge parallel to the road for its whole length. A real rock cut's top follows the hillside contour, so its height varies with the ground. The face also looks almost vertical and smooth, with no benches and no ragged rock.
2. A thin separate line (barrier or edge strip) runs on the downhill side, set well off the road edge, partway down the fill slope. A detached barrier there would never be built; it belongs at the road edge.
3. The cut face ends in a rounded, hooded end (see case2_end). The photo shows a raw, irregular rock face that meets the platform directly, with no grass verge in between.

### case2_street_vs04
1. A wide grass verge (about half a lane or more) separates the road from the rock face. In the photo the netted rock face rises almost straight from the road edge, with cars parked against it.
2. The face is a smooth, uniform plane with a straight top. The photo's face is irregular and stepped, has a masonry wall section at its far end, and has a building and fence on top, so its height varies a lot.
3. The far side is a featureless flat verge or plain. The photo shows a street.

### case2_end_vs94
1. The cut face ends in a rounded half-dome, a hood-like shape like a tunnel portal. No rock cut ends like that. The cut should die out into the natural slope, with its height falling to zero.
2. The valley side has lost all structure this round (last round had a wall on piers). The photo shows a masonry parapet and retaining wall along the lake side of a ledge road. The render now has an open fill slope with a detached barrier line partway down it.
3. The road ends at a square platform edge in mid-slope, and the ground does not wrap around it. The photo shows a curving ledge road under an overhanging cliff with rock-fall netting.

### case3_between_vs50 (split-level carriageways)
1. On the outside of the upper carriageway there is a tall rock-faced cut wall, the full length. The photo shows a vegetated, wooded earth slope on both outer sides, and only the dividing wall between the carriageways is a wall.
2. The dividing wall reads as a gabion grid. In the photo it is a battered stone or concrete-faced wall with a drainage channel at its foot and a safety barrier along the upper edge on posts. The render's top-of-wall barrier is a thin rail but there is no foot channel. The level difference also looks larger than in the photo.
3. The carriageways are straight and the levels flat. The photo's pair curves together through the cutting. (The upper road is on the left in the render and on the right in the photo; this may only be the camera direction, but it is worth a check.)

### case3_end_vs55
1. The road ends with box-like stepped blocks where the two walls end: a small square return and a cuboid at the lower wall end. A wall end is never built like that; it should ramp down or return into the slope.
2. The upper outer cut face again ends in a rounded hood, the same shape as case 2.
3. The reference used is the same dry-stone track photo as case1_alongA_vs55. It does not show a split-level dual carriageway, so this view has no valid comparison.

### case3_endwest_vs51
1. The west end shows the same rounded hood on the upper cut face and a square box return where the dividing wall ends. The lower road also ends at a crisp step in the terrain.
2. The dividing wall stays full height right up to its end. It does not lower as the level difference closes.
3. The reference is a distant valley-side view (a motorway on a hillside behind fields). At that distance it reads as one smooth bench along the hill with no visible walls. The render's two walls and hood would stand out strongly by comparison.

### case3_alongA_vs28
1. The wall on the left is very tall (it fills the left third of the frame, so it reads 6 m or more), vertical, unbattered and constant height to the horizon. It has a handrail on top and a blue strip at its foot. The reference shows a cutting approaching twin tunnel portals with vegetated earth slopes, and no tall vertical wall.
2. The gabion grid is the same square tile for the whole height. A gabion wall that tall would be stepped back course by course; vertical stacked gabions 6 m+ high would not be built.
3. The right side is open flat ground. The photo's cutting has slopes on both sides, a central reserve with a barrier, and lighting columns.

## Overall

**Single most obvious visual error:** every wall and cut face is one constant-height band with a straight top, running the full length of the road. Each one then stops with a blunt square box or a rounded hood. None of them follows the ground: heights do not taper to zero where the cut dies out, and the cut tops do not follow the hillside. The rounded hood ends on the rock faces (case2_end, case3_end, case3_endwest) are the shape that would never be built, and a viewer sees them first.

**Did each case move against the previous round?**
- Case 1: almost no shape change. Wall height, length, ends, slope and the downhill strip all match the previous round. The change is mainly a texture swap (rubble to gabion grid), with the far-side strip now textured too. This is a material change, not a geometric one.
- Case 2: yes, real movement. The valley-side wall-on-piers is gone, replaced by a fill slope, and the cut-face material changed. But the change took away the lakeside parapet or wall the end photo shows, and added the hood end and a detached barrier line.
- Case 3: small movement. Textures changed, a top-of-wall rail and box-like end returns were added, and a hood end appeared on the upper cut. The wall heights, the full-length outer cut wall and the straight alignment are the same as before.

**Reference concerns:** case1_alongA_vs55 and case3_end_vs55 use the same dry-stone track photo (it has prayer flags in it), and it does not match either layout. The case3_endwest reference is too distant to judge wall shape.
