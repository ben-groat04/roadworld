# FAULTS, vegetation kit round 2 (own audit, "what makes this read as computer-made next to the photo?")

## Pass 1 (first full render of the rebuilt kit, `pass1/`)
Compared with street/35 (lit hedge 79,83,62; mown verge 96,119,44), 66, 67, 68, 62, 69, 81.
* Sky and ground burnt white (world sky too bright for camera rays); fixed by a camera-ray sky gradient and calibrated light.
* Hedge end faces flat pale/dark core slabs (module joints and row ends had no cards); fixed by cards on joint faces.
* Tree leaf plates 0.25-0.4 m (round species used the hedge cell as well; cluster texture leaves too big); fixed (broadleaf cell 150 small leaves, round trees only use it).
* Mown grass dark with dark gaps; edge strip still green tile; seed heads read as bulrushes; umbels spilled across atlas strips (bug: strip geometry in a 1:2 cell).
* LOD2 canopy blocks and tree LOD2 faceted pale polygons; conifers near-black tiers.
* Canopy block side walls planar.

## Pass 2 (`pass2/`)
* Umbellifer clumps too white and regular, bottle-brush spikes; atlas strips bled into each other (fixed by keeping geometry inside each strip).
* Hedge end faces still flat at LOD1 (sparse cards); fixed 2.6-3x card density on end faces at LOD1.
* LOD2 trees and conifers flat faceted bags; raised resolution (broadleaf 30 x 17, conifer 14 x 24), lower noise amplitude, darker vertex shade, whorl modulation for the conifer cone.
* Hedge colour darker than photo 35; lifted leaf palette; mown-grass albedo lifted; field albedo lifted.
* Canopy blocks creased: smoothed heightfield, bulging skirt, stronger vertex mottling.

## Pass 3 (final, this folder; last pass by instruction)
Seen in the final renders (scene_a eye / closeup / elevated, scene_b elevated, scene_c eye, composites a_eye and b_eye):
* LOD2 broadleaf tree is still a flat dark faceted blob with no leaf texture; reads as a rock at 50-90 m (scene_a_eye centre-left). Worst remaining tell.
* Hedges: right size and leafy, but a single ivy-like leaf shape and darker/blockier than street/35 (fine mottled lit lumps, yellow-green young growth). Flat dark triangular end face at the near end of the overgrown row (scene_a_elevated).
* Mown verge: dark horizontal banding (self-shadowed card rows), more saturated and darker than 35; rough zone orange-yellow where street/31 and 68 show lush green; tufts evenly spaced.
* Cow parsley: sparse blobby white dots on stalks, not froth (63-65); nettles stacked green bars.
* Broadleaf crowns: clump-ball cauliflowers on a smooth trunk with 2-3 straight limbs; 66 shows 5-6 twisted limbs and twig structure.
* Conifer LOD0 sprays large flat feather cards, dark; LOD2 smooth cone.
* Scene context (field plane, plain sky, flat asphalt) is not kit but dominates the pictures.

## Residual
Not fixed, for a fresh agent (cause in brackets):
1. LOD2 tree/shrub/conifer surface: needs a baked impostor albedo (leaf mottling, sun-side lightness) not just vertex colour [no time; needs a bake step].
2. Hedge leaf variety, lit lumps and young-growth colour; leaf atlas is full (4 cells, 1024) [needs a bigger atlas or a second leaf texture, which changes the Unreal import].
3. Hedge near-end gable face at LOD1 [end-face cards sparse; try LOD1 end-face cap geometry].
4. Mown verge banding and colour; rough zone colour vs street/31, 68 [ground albedo under the grass belongs to the world_cover material; needs a real ground shader in the scenes].
5. Cow parsley froth and nettle shape [needs alpha-blended or many-card umbel mass].
6. Edge-strip tuft placement still too even; grit decal tiling visible at 1 m [needs a longer decal or decal-driven placement in the scene].
7. Tree trunks and limb structure (bark texture, twisted limbs, dead limbs) and crown transparency variation [skeleton generator limits].
8. Conifer sprays finer, lighter, leader spike, dead lower branches; mature plantation edge reference missing [spray texture and one more reference photo].
9. Canopy blocks: uniform colour, polygon silhouettes at the horizon [needs billboard/impostor treatment].
10. LOD cross-fade and wind: not built, not tested. No bare or autumn states (36, 61 are winter).
11. LOD0 hedge budget is 2.0-2.3x round 1, slightly over the brief.
12. Preview-only items: scene ground, sky and asphalt are flat colours.
