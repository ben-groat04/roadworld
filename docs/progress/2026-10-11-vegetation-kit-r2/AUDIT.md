Auditor: independent agent, not the builder
Verdict: send back
References opened: 40 of 40 listed (all opened by me; none skipped)

## Skipped, refused or failed (read first)
* Not done: no Blender re-render (none needed). Colour numbers below are read by eye from the images, not measured (no Python or image library on this machine); the builder's own colour numbers are checked against the photos by eye only.
* Not done: the manifest triangle counts were not re-measured (manifest not found at the path I tried); I used the numbers printed in the builder's INDEX.md.
* Fetched by me (pre-approved reference photos): street 83-89, logged with source URLs in `docs/reference/street/INDEX.md`. One fetch (Roundabout_with_trees 7496672) returned an error page and was deleted. Before this audit there was no matching photo for: summer dual carriageway wooded edge at driver height, roundabout island with mown grass and trees at driver height. Still no photo for: close nettles, a mature conifer plantation edge at road level in summer (81 is a young spruce edge, 82 is interior), an elevated 10 m view of a summer hedged lane.
* Composites (private, gitignored): `docs/reference/_compare/veg-r2-audit/` (7 files, listed at the end).

## References opened, with why each matches or not
Renders opened (final): scene_a eye / closeup / elevated, scene_b eye / elevated, scene_c eye / elevated, sheets trees LOD0, trees LODs, hedges LOD0, hedges LOD1/LOD2, shrubs LOD0, shrubs LODs, grass LOD0, grass LODs, canopy blocks, lod silhouettes, silhouette_iou.json. Also round 1 scene_a eye and scene_c eye (for movement).
Photos opened (street/): 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 85, 86, 87, 88, 89, plus 28, 31, 35 (the builder's pairing photos) = 35 photos plus 5 render groups.

Pairs I accept (same plant, season, distance, height):
* Trimmed hedge + mown verge, eye height, summer: 67 (left hedge ~2 m, smooth green, grass verge), 66 (right hedge, spring leaf, same view). 59 for an untrimmed lane hedge. 35 matches layout only (early spring, hedge barely in leaf).
* Overgrown hedge with oak/ivy/bramble: 68 (tall tangled hedge, long-grass verge, dark summer oak, eye height), 69 (bramble/ivy/hawthorn face; hawthorn leaf about 4 cm), 80 (bramble over a fence rail, leaf scale against a 12 cm rail).
* Cow parsley / rough verge: 63, 64, 65 (beside a lane, eye or low height; May, so spring/early summer), 68 for green rough grass.
* Mown verge: 85 (green rough-mown verge, eye height, summer), 86 (green mown verge, elevated), 76 (dry; right form, wrong colour), 66/67.
* Round/open broadleaf near: 67 (oak ~25 m), 66 (oak, spring), 68 (oak, summer, dark). 73 is a blurred hedge strip; 74 is a 300 m tree line (silhouette only).
* Trees at 50-90 m: 85 (mixed belt ~60 m), 84, 31, 86.
* Conifer: 75 (Scots pine, near), 81 (young spruce edge), 82 (interior), 83 and 86 (mixed conifer belts), 87 and 89 (cedar and pine on a roundabout island).
* Gorse: 72 (excellent: dense yellow bloom beside a road), 71 (640 px, weak), 81 (gorse beside spruce).
* Roundabout island at driver height: 88 (broadleaf group, mown island, kerb, summer), 87 (cedar group on mown island), 89 (pine on island). 28 only roughly (elevated splitter island with one sapling).
* Dual carriageway wooded edge: 84 (summer belt hard against the verge, driver view; best), 31 (summer, tall belt both sides), 86, 83 (spring cutting), 85.

The six photos the builder fetched but never opened, now opened by me: 70 (field gateway, hedge ends in leaf; relevant for hedge ends), 71 (gorse; relevant, low resolution), 74 (distant tree line; only useful for far silhouettes), 78 (weedy scrub, not a hedge; not relevant), 79 (scrub with willowherb, not a hedge despite its file name; not relevant), 80 (bramble over a fence; relevant for overgrown hedge leaf scale).

## The builder's own pairs (relevance)
* a_eye vs street/35: layout matches, but 35 is early spring with hedges barely in leaf. Acceptable for layout, wrong for colour. Better: 67, 66.
* a_closeup (summer overgrown hedge with cow parsley) vs street/62: 62 is a winter flailed hedge with no leaves. Wrong season and subject. Better: 69, 68, 80, 65.
* a_elevated (9 m up) vs aerial/21: the aerial is hundreds of metres up. Wrong height. No photo at 9 m exists; 86 is the nearest.
* b_eye vs street/31: good view match (summer tree belt); add 84.
* b_elevated vs street/82: 82 is the inside of a plantation at ground level; the render is a 12 m-up view of a belt edge. Wrong view. Better: 86, 83.
* c_eye and c_elevated vs street/28: 28 is a small sapling on a splitter island seen from a bridge; the render shows a large tree group on a round island. Wrong scale. Better: 88, 87, 89.
So 4 of the builder's 7 pairs would be rejected on subject, season or viewpoint.

## What a viewer spots in five seconds as fake (per render)
* scene_a_eye (composites hedge-trimmed-eye-height, cow-parsley-verge-eye, far-lod-tree, broadleaf-tree-near): (1) the far tree at the centre is a faceted dark rock on a stick; (2) the mown verge is a repeating scale-like pattern with black stripes, too saturated lime; (3) cow parsley is a few isolated white dots on stalks, where 63/64/65 show continuous white froth to the hedge foot; (4) the near hedge is dark and blotchy, leaf lumps about 15-20 cm against hawthorn leaves of about 4 cm; 67 shows an almost smooth bright green mass; (5) trunks are straight poles with two stick limbs and the crown is a ball of rosettes; 67 shows 5-6 heavy twisted limbs.
* scene_a_closeup: the rough strip is uniformly straw yellow like dead wheat; photos 68, 85 show green grass with tan seed tips; nettle bars evenly spaced.
* scene_a_elevated: the near hedge end is a flat dark green triangular cap (bottom right); hedge sections step in height like modules; ground is flat lime with no verge.
* scene_b_eye / elevated (composite dual-edge-tree-belt-eye): the belt is a wall of radial leaf rosettes with dark spokes (dandelion-like starbursts); 84 shows continuous fine leaf texture. Below the canopy, bare straight trunks stand on a clean flat floor; 83, 85, 86 show understory filling the base.
* scene_c_eye / elevated (composite roundabout-island-eye): the island grass reads as a heap of large green leaves or scales, not mown grass (88, 87, 89 show smooth short grass and a clean kerb). Round 1 island grass looked better. Crowns are rosettes again; the elevated view shows the radial spokes plainly, the strongest tell in the set.
* Conifers appear in no scene, so there is no scene proof for them.

## Faults ranked (worst first)
1. Leaf-card rosettes (radial spokes) in every broadleaf crown, near and from above; cards read as 0.5-1 m clusters. No photo shows this (scene_c_elevated, scene_c_eye, scene_b_eye vs 84, 87, 88, 67).
2. LOD2 trees, shrubs, conifers: faceted rock lumps with flat colour (scene_a_eye centre; sheet_trees_LODs and sheet_shrubs_LODs right-hand tiles; photo 85). The builder lists this correctly as worst but did not fix it. LOD2 hedge is a flat untextured slab with ivy stickers (sheet_hedges_LOD1_LOD2), much duller than LOD0: a visible pop. Hedges are the dominant far feature (66, 67).
3. Mown grass carpet: scale pattern, black gaps, over-saturated (scene_a eye/closeup, scene_c eye; photos 85, 88, 66).
4. Cow parsley and verge flowers: sparse dots instead of froth (63, 64, 65). Rough strip straw yellow where photos show green with tan tips (68, 85).
5. Hedge: leaf 3-5x too big, colour too dark and blue-green against 67, 66; flat gable end cap; modular stepping (scene_a_elevated). The gappy variant is trunks with floating leaf bunches (sheet_hedges_LOD0, row 2 tile 3 and last row tile 3), not the twiggy gap in 61, 70.
6. Trunks and limbs: straight pole, two limbs, no low heavy limbs (66, 67, 68). No understory under belts (83-86).
7. Conifers dark near-black tiers and not in any scene; 75, 81, 87, 89 show mid green with yellow-green growth and spiky tips. Gorse sheet is dark green with tiny yellow flecks where 72 shows a yellow mass.
8. Scene ground, sky and road are flat colours (the builder admits it); they distort every judgement of verge and canopy colour.

## Measuring tools
* silhouette_iou.json / sheet_lod_silhouettes.png: IoU is on closed single-view masks, so it ignores holes, tone and surface. LOD2 broadleaf scores 0.82-0.84 yet sheet_trees_LODs shows a different looking object (flat dark facets, no leaf mottle). A high IoU does not mean the LOD looks right. Conifer LOD2 (0.72) is honestly low. Only a front view is measured. A mean colour/brightness check of LOD vs LOD0 at reduced size is missing and would have caught the slab hedge and dark blobs.
* Grey card: 126,127,129 for an 18 percent card is a fair neutrality test of the light on a horizontal surface. It says nothing about vertical leaf faces or vegetation albedo: the rendered hedge is much darker than the lit sides in 67 and 66.
* ref_colours_r2.json: `verge_rough_green` = 156,155,153 from photo 66 is grey, i.e. tarmac, not grass (bad sample box). `cow_parsley_flowerheads` = 106,124,56 from 65 is green foliage, not white heads. `oak_crown_summer` from 67 is spring leaf. Colours tuned to those are wrong. `hedge_dark_far` and `scots_pine_crown` look plausible.
* Triangle counts: the builder says LOD0 is "slightly over" 2x: hedges 2.0-2.3x, open tree 2.1x, conifer 2.0-2.2x, roughly 2x. From the same INDEX the far LODs are far over: canopy block LOD0 1.46k vs 244 (6x), LOD1 248 vs 52 (4.8x); shrub LOD2 196 vs 24 (8x); conifer LOD1 0.5k vs 172 (about 3x), conifer LOD2 356 vs 32 (11x). The statement hides this.

## Builder's claims, held or not
* Held: the builder's FAULTS Pass 3 list is accurate and honest (LOD2 rock, hedge end gable, mown banding, cow parsley, nettle bars, dark conifers). Round 1 to round 2 movement is real in scene_a_eye (round 1 hedges were faceted rocks with scalloped leaves; round 2 hedges are leafy and mottled, crowns denser) and in scene_a_elevated.
* Not held or missed: scene_c island grass is worse than round 1 (round 1 was fine speckled turf; round 2 is a leaf heap). Rosettes with visible spokes are not listed as a fault. Missing understory not listed. The ref colours errors above. Eight sheets and scene_c_elevated were not re-opened in final form (builder admits it); they show the worst faults (rosettes, tree LOD2, hedge LOD2 slab). Conifer and gorse never appear in a scene. 4 of 7 pairs are off. The six unopened photos were never opened.
* Same camera, round 1 vs 2: real movement for hedges, verge density, leafiness. No movement on the worst item: the LOD2 blob in scene_a_eye is the same rock, now smoother.

## Composites (private)
`docs/reference/_compare/veg-r2-audit/`: hedge-trimmed-eye-height-render-vs-photo67.png; verge-mown-eye-height-render-vs-photo85.png; cow-parsley-verge-eye-render-vs-photo63.png; broadleaf-tree-near-render-vs-photo67.png; far-lod-tree-render-vs-photo85.png; roundabout-island-eye-render-vs-photo88.png; dual-edge-tree-belt-eye-render-vs-photo84.png. Each pair has the same subject, season and eye view; distance is matched as closely as cropping allows (far-lod: render tree about 50-80 m, photo trees about 60 m).

## For the next builder's brief
Photos are in `C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\street\`. Do not use 35, 62, 82, 28 or aerial/21 as scoring pairs.
1. Broadleaf crowns: replace rosette clusters with many small cards at real leaf size (oak 8-10 cm, ash and field maple 5-12 cm), no visible central spoke, random orientation; render the elevated view too. Pair: 84, 87, 88, 67, 68, 85.
2. LOD1/LOD2 for trees, shrubs, hedges: bake an albedo (mottle, sun-side lightness) onto the envelope or use billboard clusters; add a LOD-vs-LOD0 mean colour and brightness metric next to IoU; no flat slab hedge. Check trees at 50-90 m against 85, 84, 86; hedges at 30-80 m against 66 (right hedge), 67.
3. Mown verge: fine blade texture, no black gaps, less saturated, no scale pattern. Pairs 85, 86, 66, 67; island turf 88, 87, 89 (restore round-1 quality). 76 as a dry option.
4. Cow parsley: umbel mass at the verge edge, white heads covering the strip against the hedge foot (63, 64, 65); rough strip green with tan seed tips (68, 85, 63).
5. Hedge: hawthorn-scale leaves (about 4 cm), brighter yellower summer greens from the lit face of 67 and 66, continuous undulating top, closed gable end, gappy variant with thin twigs rather than poles (61, 70, 69); overgrown face with bramble and ivy sheets at the leaf scale of 80, 69, 68.
6. Trees: low heavy twisted limbs, twig structure visible through the crown (66, 67, 68); understory shrubs and clump bases under belts (84, 83, 85, 86).
7. Conifers: lighter mid-green with yellow-green growth and spiky tips, placed in a scene (belt: 86, 83; island: 87, 89; plantation edge: 81). Gorse as a dense yellow bloom mass (72, 71), placed in a scene.
8. Colour data: re-sample with correct boxes (verge grass from the grass bank on 66, cow parsley heads on 65 using white pixels only, summer oak from 68), and write the box coordinates into the json.
9. Triangle budget: report LOD1 and LOD2 counts against 2x as well and name any asset over.
10. Scene plates: textured ground, sky with cloud, road with edge wear so the greens can be judged; pair each elevated render with 86 or a newly fetched elevated summer photo.
11. Photos still to fetch: July cow parsley or hogweed verge, nettles at road level, mature conifer plantation edge at road level, 10 m-up view of a summer hedged lane.
