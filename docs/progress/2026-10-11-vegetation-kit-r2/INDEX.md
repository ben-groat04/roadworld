# Vegetation kit round 2 (11 Oct 2026)

Branch `agent/veg-kit-r2`. Round 1 is in `../2026-10-11-vegetation-kit/` (INDEX, REVIEW, renders). Reference measurements: `REFERENCE_NOTES.md`. Honest status and fault lists: `STATUS.md`.

## Regenerate (Blender 5.2, headless)
    B="C:/Program Files/Blender Foundation/Blender 5.2/blender.exe"
    "$B" --background --factory-startup --python tools/blender_kit/vegetation/build_vegetation.py --                 # textures + 74 assets, FBX, manifest (~80 s)
    "$B" --background --factory-startup --python tools/blender_kit/vegetation/render_silhouettes.py                   # LOD0/1/2 silhouette overlay + IoU json
    "$B" --background --factory-startup --python tools/blender_kit/vegetation/render_vegetation.py -- --samples 12   # sheets + scenes into this folder
    "$B" --background --factory-startup --python tools/blender_kit/vegetation/calib_light.py                         # grey-card calibration of the preview light
    "$B" --background --factory-startup --python tools/blender_kit/vegetation/sample_refs_r2.py                       # colour samples of the round-2 photos

## Preview lighting (new)
Standard view transform (display-referred, so values compare with the photos), physical sky texture desaturated (saturation 0.18, strength 0.12) lighting the scene, a pale-blue gradient shown only to camera rays, sun 45 degrees elevation, strength 1.5, colour 1.0 / 0.955 / 0.89. Calibration: an 18 percent grey horizontal card renders sRGB 126,127,129 (neutral within 2 percent). Round 1 used AgX and a blue sky.

## Scenes paired with reference photos (all opened this task)
| Render | Camera | Compare with |
|---|---|---|
| `scene_a_rural_single_carriageway_eye.png` | 1.65 m, down the lane | street/35 (trimmed hedges, mown verge), street/66, 67, 68 (oak, hedge, verge) |
| `scene_a_..._closeup.png` | 1.2 m, about 6 m from the hedge face | street/62 (flailed hedge face), 69 (bramble/ivy gap), 63-65 (cow parsley), 68 (long verge grass) |
| `scene_a_..._elevated.png` | 9 m up | aerial/21 (hedged lane with hedgerow trees); street/59 for the overgrown hedge |
| `scene_b_dual_carriageway_edge_eye/elevated.png` | 1.7 m / 12 m up | street/31 (tree belt, tall verge grass), street/82, 81 (plantation) |
| `scene_c_roundabout_island_eye/elevated.png` | 5 m up | street/28 (mown island, sapling) |

## Before / after (same camera script)
Round 1 = `../2026-10-11-vegetation-kit/<same file name>`; pass 1 = `pass1/`; pass 2 = `pass2/`; final = this folder. Scene files have identical names in every folder. Sheets keep the round-1 names (`sheet_hedges_LOD0`, `sheet_hedges_LOD1_LOD2`, `sheet_grass_LOD0`, `sheet_grass_LODs`, `sheet_shrubs_LOD0`, `sheet_shrubs_LODs`, `sheet_trees_LOD0`, `sheet_trees_LODs`, `sheet_canopy_blocks`); sheets have more tiles than round 1 (new variants), so they are not tile-for-tile pairs.

## LOD silhouette proof
`sheet_lod_silhouettes.png`: red = LOD0, green = LOD1, blue = LOD2, white = all agree (tiles in reading order: hedge trimmed front, end; hedge overgrown front, end; round M; round L; open L; open M; conifer V01; scrub V01; gorse V01; canopy block with LOD0 red and LOD1 green). `silhouette_iou.json` holds IoU of the closed masks against LOD0 (final run): hedges LOD1 0.85-0.93, LOD2 0.80-0.92; broadleaf LOD1 0.85-0.92, LOD2 0.82-0.84; conifer 0.87 / 0.72; shrubs 0.73-0.77 / 0.75-0.78; canopy block LOD1 0.83.

## Triangle counts (LOD0 / LOD1 / LOD2; round 1 LOD0 in brackets)
Hedge trimmed V00 6.2k / 0.9k / 100 (3.0k), V01 9.0k (4.0k), V03 11.8k (5.1k), E01 4.2k (2.0k), new V04 gappy 5.3k, V05 thin 6.3k; overgrown V00 8.8k (4.3k), V02 15.0k (7.0k), E01 11.5k (5.5k), new V04 gappy 7.0k. LOD0 is therefore 2.0-2.3x round 1 (slightly over the 2x budget).
Round tree L 20k / 3.8k / 630 (13-18k / 2.5-3.3k / 354), open L 19.8k / 4.2k / 654 (9.3k / 2.3k / 532), conifer 4.5-4.9k / 0.5k / 356 (2.2k / 172 / 32), scrub 0.9-1.4k / 0.3-0.5k / 196 (0.65-1.0k / 108-156 / 24), gorse 1.9-2.5k / 0.7-0.9k / 196 (1.1-1.4k), canopy block 1.46k / 248 (244 / 52), grass mown 48/12/4, rough 78/24/4, tussock 90/28/4, plant clumps 36-48 / 6-8 / 4, edge strip 80 / 10.

## Kit changes the Unreal import should know (nothing existing was renamed)
* Slots unchanged: veg_leaf, veg_grass, veg_bark, veg_core, veg_canopy_far, veg_timber. Vertex colour Wind unchanged (R wind, G phase, B shade). Textures: same names and sizes (1024 x 1024).
* New type ids: `grass_seedhead_clump`, `verge_umbellifer_clump`, `verge_nettle_clump` (3 variants, 3 LODs, grass slot, grass atlas cell 7 = three 1:6 plant strips). New variants: `hedge_trimmed` V04 (gappy, no closed core at LOD0) and V05 (thin); `hedge_overgrown` V04 (gappy).
* Behaviour changes: grass atlas cell 6 is now a grit/soil decal (alpha) instead of a green patch (edge strip look changes, same asset ids); preview colours of `veg_core` / `veg_canopy_far` are lighter and mottled by vertex colour B (preview only); hedge V00, V01, V03, E00, E01 are A-shaped and V02 box-shaped; canopy block LOD0 is 1.5k tris; shrub LOD2 is a 196-tri envelope (was 24); per-asset dims changed (see `vegetation_manifest.json`).
