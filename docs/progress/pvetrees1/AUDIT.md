Auditor agent: aa02618ec7e1cd8fe
Verdict: send back
References opened: 11 of 11 (photos 66, 67, 68, 80 opened as the photo half of the builder's four composites, not as separate files; street/INDEX.md, free-assets-vegetation.md, unreal-architecture.md, unreal/tools/README.md read; the lock dir, owner.txt and STATUS.md in the brief's file list are not references: STATUS.md read at step 3, lock and owner.txt do not exist to open)
Not run: the Unreal editor (per brief). unreal-mcp was down (ECONNREFUSED) for this session.

## My own fault list (written from composites, sheets and renders before reading FAULTS/STATUS/VERDICT)
1. MOST OBVIOUS (A66, A67, A68): the render is a dark, near-black-green lollipop tree (single straight trunk, ovoid crown, large glossy leaves) against photos of a wide, domed, light yellow-green oak with massive low limbs and fine twig structure. Colour, silhouette and leaf scale all differ at first glance; it does not read as an English oak.
2. Hedges (A66, A67, A68): rows of separate scaled-down shrubs with visible stems, gaps at the base and a spiky top line. Photos show a continuous clipped hedge (66, 67) or a rough tall grassy bank (68). Reads as a row of pot plants.
3. Ground and road: flat saturated green plane, lilac-grey box road, no verge grass, no edge line, no bend; hard blue band at the horizon. The composites are far flatter than the photos, so the tree is hard to judge fairly.
4. A80: render is the top of a smooth shrub against sky; photo is a bramble/hawthorn hedge face with post and rail. Subject mismatch (the builder admits it); not a valid pair.
5. A68: tree too large in frame and young/tidy; photo is an old ragged oak with a dead limb.
6. The brief asked for every preset and species. Only four exported meshes were judged (deciduous tree, conifer, shrub, plant). Ten presets and four species (Hazel, Beech, Aspen, Norway Maple) were not rendered, so the verdict rows for hazel and beech are empty.
7. No licence text quoted (brief item 3).

## Faults in the builder's claims and tools, worst first
1. The BLOCKED export claim is right about the API but the conclusion was not fully tried. Checked in source: FPVExporter (PVExporter.h:77) has no API macro and sits in Private/; FPVEditor::OnExport (PVEditor.cpp:802) builds UPVExportEntry items from graph nodes, shows SPVExportSelectionDialog modally, then runs FPVExporter; the only UFUNCTION in the editor module is in Tests/ScenarioTests/PVTestScenario.h; no commandlet, no BlueprintCallable. So "no Python, commandlet or API route" holds. But unreal/tools/README.md lines 59-60 document the unreal-mcp SlateInspectorToolset (snapshot, click, key press on widget refs), which can open the PVE editor, press Export and confirm the dialog without touching the real mouse. STATUS names only the untested mouse-moving scripts/ui.ps1. Contract item 5 (never mark not done without trying) is not met for the ten presets and four species. This is the main reason for send back.
2. COMPARE.md lists A66 twice (identical rows, one with mixed path slashes). That causes two of the six HANDIN_FAILED reasons and is a real, trivial fault. The other four (no stats.json from mesh-view/scene.mjs) cannot be met by Unreal renders; the BLOCKED line for that is fair and needs a main-session waiver.
3. Frame times: the numbers match the logs exactly (perf_foliage1.log: 21.1, 28.0, 30.2 ms for 1, 500, 5000; perf_foliage0.log: 17.4, 18.0, 16.8 ms; the first samples 41.3 and 88.9 ms are warm-up). Weaknesses: (a) the log has one "ms=" value per shot computed in the script, not per-frame values, so it cannot be re-derived; (b) the editor-throttle disable failed in both logs ("module 'unreal' has no attribute 'EditorPerformanceSettings'") while FAULTS item 10 says throttling was turned off; (c) the 5000 instances are spread over 25 km and most are outside the view (STATUS admits it), so "5000 in view" was not met, and the 500 case (12 km span) has few trees in view; perf_5000.jpg does show a dense wood, so the cost at that density is plausible; (d) editor offscreen, not game; the foliage-off run has no leaves, so the 10-13 ms leaf cost mixes Nanite foliage with leaf shading.
4. r.Nanite.Foliage: confirmed in Engine/Source/Runtime/Engine/Private/Rendering/NaniteResources.cpp:118-122: default 0, ECVF_RenderThreadSafe | ECVF_ReadOnly. Claim correct.
5. Skinned export and InstancedSkinnedMeshComponent: confirmed by PVDataVisualization.cpp:331 ("required for InstancedSkinnedMeshComponent"). Claim correct. The consequence for docs/unreal-architecture.md (ISM/HISM vegetation layer) is not recorded as a follow-up.
6. Triangle counts match facts_raw.txt (5,944,954 deciduous; 53,031,865 conifer; 4,451,789 shrub). No conifer perf run, so "heaviest by far" is by triangle count only.
7. Wind percentages (7.7, 17, 21-26 percent) are quoted but I did not find the script that computes them; unverified.
8. Variant claim "4-5 JSON variants each" matches the file listing (Hazel 5, Beech 4, Aspen 4, Maple 4), but they are growth data, not meshes; hazel "might cover" the hedge role is a guess, not a measurement.
9. The tree in A66-A68 is scaled non-uniformly (1.9 x 1.9 x 1.2), which distorts leaf and trunk; the game would not do this. Not stated as a limit on the composites.
10. The COMPARE "before" column uses older composites with a different camera; honestly labelled, but adds nothing.
11. What holds up: sheet_turn.jpg bark and leaf close-ups at 2 m and the 10/30 m views look like real trees; perf_5000.jpg reads as a wood. The "bare branches without Nanite Foliage" claim is consistent with the voxel warning in perf_foliage0.log.

## For the next builder (every item fixed, or shown doubtful with evidence)
1. Export the ten presets and the four species by driving the PVE editor through unreal-mcp SlateInspectorToolset (if it is down, say so and try another automated UI route in the Unreal lane). Then add turnaround sheets (30 m, 10 m, 2 m, figure) for each and fill the verdict rows. Priority: Hazel, Beech, Norway Maple, Leaf_Tree_01-04, Shrub_01, Pine_01, Spruce_01-02.
2. Try the presets and species for the oak role (wide dome) and as a hedge (shrub, hazel) with uniform scale; re-render A66-A68 for each; keep only pairs that match kind, distance and angle.
3. Replace the stand-in scene: verge grass, road with edge line and bend, a continuous hedge (overlapping instances), so the tree is judged on its own.
4. Show one test with the leaf material tinted yellow-green (spring) since colour is the first thing seen.
5. Perf: put 500 and 5000 instances inside the frustum, turn off editor throttling in a way that works (EditorPerformanceSettings call fails), log per-frame times, add a conifer run.
6. Remove the duplicate A66 row in COMPARE.md; ask the main session for a written waiver of the stats.json gate for Unreal renders.
7. Quote the licence text if it can be found by any route; otherwise state "none found" with the paths searched.
8. Name the script behind the wind percentages and re-run the check.
9. Record the follow-up in docs/unreal-architecture.md (vegetation needs skinned-mesh instancing, r.Nanite.Foliage=1 in project ini, SM6).
