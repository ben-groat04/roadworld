## Skipped, refused or failed

References opened: 8 of 8 listed
Opened (images viewed): C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\street\66_veg-hedgerow-oak-chilbrook-4942847.jpg, C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\street\67_veg-hedgerow-oak-3966899.jpg, C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\street\68_veg-hedgerow-oak-crouch-lane-3052312.jpg, C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\street\80_veg-good-easter-hedgerow-oak.jpg (all four inside the composites in docs/reference/_compare/pvetrees1/). Read in full: docs/research/free-assets-vegetation.md, unreal/tools/README.md, docs/unreal-architecture.md.
Also read in full: C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/INDEX.md (it holds only source lines for photos 66, 67, 68, 80, no description; entry 35 to 37 describe other rural lanes, hedge about 2.5 m high).

BLOCKED: render the ten PVE presets and the four species (Hazel, Beech, Aspen, Norway Maple) | tried: `grep -rn "void FPVEditor::OnExport" PVEditor.cpp` in the plugin source, and scratch py/open_pve.py (sets the preset and export folder on the graph, opens the PVE asset editor) | blocked by: `void FPVEditor::OnExport()` (export runs only from the editor UI through a dialog; no Python, commandlet or exported API exists) | see: C:/Users/bgbg0/Documents/Programming/roadworld-scratch/pvetrees1/out/blocked_evidence.log | needs: the PVE editor window operated by hand or by desktop UI automation (scripts/ui.ps1 is untested and moves the real mouse), or an Epic API for the exporter

BLOCKED: gates v3 picture check (stats.json and mask.png per view) for the Unreal renders A66-A80 | tried: `node tools/check_handin.mjs docs/progress/pvetrees1 --gates-version 3` | blocked by: `has no A66.stats.json next to the render: render it with prototypes/mesh-view/render.mjs or prototypes/road-draw/tools/scene.mjs` (the gate accepts only records written by those two web tools; these renders come from the Unreal editor, and a typed record would be a fake) | see: C:/Users/bgbg0/Documents/Programming/roadworld-scratch/pvetrees1/out/checkhandin_v3.log | needs: a main-session waiver for this evaluation round, or an Unreal-capable render-record tool

Facts about the numbers (all measured; these are limits, not skipped items):
- The Case A render is a stand-in scene (scaled shrub instances as hedge, scaled sample tree, flat green ground, box road), not a road placed in the game world. The tree is not an oak (COMPARE.md, FAULTS.md).
- Frame times come from UnrealEditor-Cmd offscreen (1920x1080, RTX 4060 laptop, Lumen, VSM, TSR), mean of the last 120 frames after a 300 frame warm up. The empty-scene first sample (41 ms and 89 ms) is warm-up and ignored. A floor of about 17 ms exists in every run.
- Dynamic Wind was verified as an image difference (off/off 7.7 percent of pixels differ by more than 7/255, on/on 17 percent, off/on 21-26 percent): motion exists; look and cost are not judged.
- Licence: no licence file ships with the plugin or its sample content (find for licen/eula in the plugin folder: none); Epic content-licence web pages return 403. Nothing to quote. The plugin descriptor says IsExperimentalVersion true, EnabledByDefault false.
- UnrealEditor-Cmd exits 139 (segfault) at shutdown on some runs after the outputs are written. Results unaffected, cause not investigated.
- No suite run: no repo code changed (evaluation only; scratch project outside git).
- AUDIT.md is written by a fresh auditor after this hand-in.

## Items

| Item | Status | Proof |
|---|---|---|
| 1 | done | Renders: renders/turn (all four exported sample meshes at 30, 10, 2 m, leaf close-ups), renders/caseA (A66, A67, A68, A80), renders/perf, renders/wind; facts table below and facts_raw.txt; verdict in VERDICT.md; composites in docs/reference/_compare/pvetrees1/. Presets and species: see the BLOCKED line. |

## Prior audit items

No prior audit.

## Reference files opened

Case: A hedgerow broadleaf from a lane | Opened: C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\street\66_veg-hedgerow-oak-chilbrook-4942847.jpg, C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\street\67_veg-hedgerow-oak-3966899.jpg, C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\street\68_veg-hedgerow-oak-crouch-lane-3052312.jpg, C:\Users\bgbg0\Documents\Programming\roadworld\docs\reference\street\80_veg-good-easter-hedgerow-oak.jpg, C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/INDEX.md, C:/Users/bgbg0/Documents/Programming/roadworld/docs/research/free-assets-vegetation.md, C:/Users/bgbg0/Documents/Programming/roadworld/docs/unreal-architecture.md, C:/Users/bgbg0/Documents/Programming/roadworld/unreal/tools/README.md

## Own fault list and residual

FAULTS.md (3 passes plus residual).

## Facts (from source or measured in the editor, 24 Oct 2026)

| Question | Answer | Where it came from |
|---|---|---|
| Export type | Skeletal mesh (Nanite skinned) per tree, plus a static-mesh twig (Leaf_Twig_01) in Instances. Nanite enabled on all, shape preservation VOXELIZE. The game must instance them with skinned-mesh instancing (the zoo uses InstancedSkinnedMeshComponent), not ISM/HISM as docs/unreal-architecture.md assumes for the vegetation layer. | facts_raw.txt (editor query); Asset_Zoo PCG volumes |
| Triangles (Nanite / fallback) | Deciduous tree 5,944,954 / 3,053; Conifer 53,031,865 / 2,266; Shrub 4,451,789 / 2,483; Plant 17,399 / 501; Leaf twig 7,688 | facts_raw.txt |
| Bones | tree 1564, conifer 938, shrub 747, plant 6 | facts_raw.txt |
| Materials per mesh | tree 3 slots (MI_PVE_Tree_01_Bark, MI_LeafTree_01_Foliage, MI_LeafTree_01_Bark); conifer 3; shrub 3 (tree materials reused); plant 1 | facts_raw.txt |
| SM5 trap | With SM5 (no Nanite) the meshes fall back to the 2-3k triangle coarse mesh and look like big flat triangles (the 11 Oct scratch run). Nanite needs SM6/DX12. | my first run, NOTES.md |
| r.Nanite.Foliage | Default 0, read only at run time, set in project settings (section Engine.RendererSettings), restart needed. With 0 the leaves do not exist: the exported trees render as bare branches (renders/perf/foliage_off_left_on_right_5000.jpg) and the log says `Shape Preservation set to "Voxelize", but voxels aren't enabled for the project. Voxelization will be disabled for the mesh. Enable Nanite Foliage in the project settings` (perf_foliage0.log). So the game project must turn it on; Assemblies and voxels read 0 at run time with it on. | cvar readback, perf_foliage0.log |
| Cost of Nanite Foliage | Same scene, 500 and 5000 trees: 28 and 30 ms with it on, 18 and 17 ms with it off (but then no leaves). Leaves cost about 10 to 13 ms at 1080p in this view; the off run sits at the 17 ms floor. | perf_foliage1.log, perf_foliage0.log |
| Dynamic Wind | Plugin DynamicWind (experimental). DynamicWind.OverrideSpeed and OverrideAmplitude change the picture (numbers above, renders/wind). | wind job |
| Seeds and variants | Seed is RandomSeed in the Grower node settings (default 7023). Species folders ship 4-5 JSON variants each (Hazel 5, Beech 4, Aspen 4, Norway Maple 4). The starter exports are one variant each. | source and file listing |
| Generating from code | Not possible: export is UI-only (FPVEditor::OnExport opens SPVExportSelectionDialog; FPVExporter has no API macro). The game cannot grow trees at run time; trees must be exported in the editor in advance (a fixed library of variants) and then placed by the game. | blocked_evidence.txt |
| Frame time, 1080p, RTX 4060 laptop (editor offscreen) | Foliage on: 1 tree 21 ms, 500 trees 28 ms, 5000 trees 30 ms (sample-tree instances over 12 to 25 km, most outside the view; the 5000 view is a dense wood, renders/perf/perf_5000.jpg). Foliage off: 17 ms, 18 ms, 17 ms. | perf_foliage1.log, perf_foliage0.log |
| Disk size | DeciduousTree_01 folder 228 MB (mesh uasset 6.9 MB), ConiferTree_01 166 MB (mesh 4.4 MB), Deciduous_Shrub_01 3.8 MB, Plant_01 6.1 MB. Sample folder about 550 MB. | facts_raw.txt |
| Licence | no licence file on disk, web 403 | find |

## Images that carry each claim

| Claim | Image file (opened by me) |
|---|---|
| Sample trees render as real Nanite foliage under SM6 | renders/sheet_turn.jpg |
| 5000 instances read as a dense wood; leaves vanish without Nanite Foliage | renders/perf/perf_5000.jpg, renders/perf/foliage_off_left_on_right_5000.jpg |
| Case A framing and faults | the four composites in docs/reference/_compare/pvetrees1/ |

## Suite and checks

None (evaluation only). check_handin run at the end.

## Next step

A fresh auditor. Then: decide whether a human or UI automation exports the presets (BLOCKED line), and whether to take Case B/C/D.
