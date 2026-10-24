First look: Opus, 23 Oct 2026, before reading any report

Owner (22 Oct 2026): "I'm more concerned the auditor didn't pick up on what id say is the most obvious visual error".

Opened (13 composites + 9 overlays + 9 photos), all in the main checkout `docs/reference/`:
`_compare/tjunction4/` c77_b, c78_b, c79_b, c79_default, c80_b, c81_b, c89_b, c90_b, c91_b, c94_b, c94_default, skews_sheet, ov77, ov78, ov79, ov80, ov81, ov89, ov90, ov91, ov94;
`aerial/` 77_oxon_ortho_tjunction_rural_t15_12cm, 78_..._triangle_t16, 79_..._triangle_t36, 80_..._rural_hatched_edge_t8, 81_..._rural_t7, 89_..._single_track_c3, 90_..._single_track_c11, 91_..._single_track_c9, 94_..._wide_mouth_a41.
No STATUS, FAULTS, COMPARE or AUDIT read. Top-down only (no driver's-eye view was in the set).

## Overall top 5 (how fast a passer-by notices)
1. **Main-road markings past the mouth are reduced to plain dashes.** 94: the photo's hatched centre (ladder boxes) runs straight through the junction, the render stops it far up the frame and draws two plain dashed lines past the mouth. 80: hatched-edge boxes in the photo run right up to the give-way line (and appear opposite the mouth); the render stops them about 2-3 box lengths short each side. 90: photo centre line is solid north of the mouth, then dashes; render is plain dashes. 81: photo carries paired centre lines and lane arrows close to the mouth; render has one centre line there and arrows far away.
2. **Side-road markings missing.** 78 and 90: the photo side road has centre dashes plus a short solid approach line; the render side road has none (78 has a triangle only, 90 has nothing). 89 and 91: the previous round had a triangle (and in 89 a give-way line); this round dropped them, and 91's photo shows a faint triangle and 89's a worn give-way.
3. **Corners drawn as compass-circle bites.** Where the photo kerb is a flat taper or near-straight flare (79 top corner, 81 lower corner, 90 lower corner), the render corner is one big circle. That makes the mouth too wide on that side and runs the give-way/edge dashes too far along the main road (90 most clearly: double give-way runs well past the photo's grass island).
4. **89: main-road centre line deleted across the mouth.** The photo's centre dashes run continuously past the lane; the render leaves a gap about one mouth wide. The render side road is also visibly bowed where the photo's is straight.
5. **80: solid approach line on the side road is 2-3x the photo length** (it reaches well back past the triangle; the photo's is a short stub just in front of it).

Clearly right: the main-road alignment, carriageway widths, skew angles and most corner positions fit the photos (cyan traces sit on the kerbs in 77, 78, 80, 91 and 94), and the give-way split (double across the approach half, single dashes across the exit half/flare) matches 77, 80 and 91.

## Per case (render vs photo, most obvious first)
**77** (near-perpendicular rural T, edge lines)
1. Lower/acute corner: photo kerb drops almost straight to the main road; render is a big round sweep (the trace still lands close).
2. Render side-road centre dashes stop with a gap before the solid approach stub; photo runs dashes into the stub.
3. Close overall: mouth, give-way split, triangle and edge-line breaks all read right.

**78** (wide forecourt-like side road, triangle)
1. Render side road has no centre dashes and no solid approach line; photo has both.
2. Photo mouth/side road is a wide grey apron; render reads as a narrow standard road with a tidy bellmouth.
3. Render upper corner is a small neat radius; photo upper kerb runs almost straight into the main road.

**79** (big bellmouth, triangle)
1. Render upper corner is a large circle reaching too far up the field edge; photo top kerb is nearly straight, so the mouth is too tall on that side.
2. Render double give-way runs a long way up the main road; in the photo the marking is short (largely under shadow) and single dashes run down the flare.
3. Render corners read as two symmetric circular bites (hourglass); photo is lopsided (big lower flare, flat top). c79_default shows the same.

**80** (hatched edge)
1. Hatched-edge boxes stop well short of the mouth on both sides; photo runs them up to it and has hatching opposite the mouth.
2. Side-road solid approach line about 2-3x the photo length.
3. Mouth and corners match the trace well.

**81** (skewed side road from the left)
1. Photo main road has paired centre lines and turn/lane arrows near the mouth; render has one centre line through the mouth and arrows far off.
2. Render lower corner is a big circle set too low; photo side road lower edge is higher and tapers into the main road (white diagonal lines in the photo's lower mouth are not drawn).
3. Photo side-road centre line is long dashes; render's short dashes and gap look different.

**89** (single-track lane)
1. Main-road centre line gap across the mouth; photo is continuous.
2. Give-way line and triangle dropped (previous round had them; photo shows a worn give-way).
3. Side road bowed in the render, straight in the photo.

**90** (trumpet mouth from the right)
1. Photo centre line solid north of the mouth, dashed south; render plain dashes plus lane arrows at the top that the photo lacks.
2. Side road has no centre line or markings; photo has centre markings and an approach stub.
3. Lower corner too far down and right: double give-way runs past the photo's grass island.

**91** (single-track, wide lower flare)
1. Triangle dropped (photo shows a faint one; previous round had it).
2. Otherwise close: give-way split and both corners fit the trace.
3. Side road meets slightly steeper than the photo's (small).

**94** (wide mouth, A41 hatched centre)
1. Hatched centre missing through the junction (photo continuous); render shows two plain dashed lines.
2. Render hatching starts only near the top of the frame; c94_default also stops it short both ways.
3. Mouth shape and widths match the trace well.

**skews_sheet**: consistent, give-way split mirrors correctly left/right. Check against design guidance: the obtuse corner gets the larger radius and the acute corner the smaller one. I would expect the acute corner (the sharper turn) to need the larger radius.
