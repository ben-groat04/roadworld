Auditor agent: ae99245cbb2e2afae
Verdict: send back
References opened: 18 of 44 (honest count; see "Reference files" at the end)

# Audit of grade-r12 (earthworks, three cases, builder works from r11)

Skipped or unchecked by me, first: I did not open 26 of the 44 listed files (list at the end). I did not run the JS `scene.mjs --check`, did not render the mesh-view myself (I read the builder's renders), and did not build with MSVC (gcc only). I did rebuild clean with gcc 16 in my own build dir and ran the whole suite: 434 cases, 434 passed, 1 skipped; 3 498 182 assertions, 2 failed (the two known should_fail pier assertions). That matches STATUS.

## My own fault list (written before opening FAULTS.md or STATUS.md claims; judged from the photos and the renders)
Judged on the s4b, s4 and s7 renders in the hand-in folder against photos 46, 05, 03, 53, 55, 04, 38, 29, 28, 26, 50, 51 (06 = 46).
1. Most obvious (case 2 end, case 3 end, case 1 end renders): every road stops dead. A square tarmac end, a flat pad, and the wall or rock face simply finishes at the end plane with a curl. In s4 end a tall flat-faced block of wall stands at the end of the downhill side; in s7 end a dark triangular void and a stub fin sit at the end of the shared wall. Nothing wraps the cut or fill round the end the way photos 28 and 26 show earthworks closing round a carriageway end. A passer-by sees this first.
2. Case 2 (s4, 40 degree hill): 14 to 18 m rock face on the uphill side and a 5.2 to 9.4 m wall on the downhill side, both at once, on a plain road with no structure and no refusal. No photo shows either (photos 04, 98 show 9 to 12 m faces; every wall photo shows 2 to 3 m; photo 94 is a half-viaduct). Decision 13 asks for a bridge or tunnel proposal where no slope or wall fits.
3. Rock crest in the s4 aerial is a staircase (0.9 m jumps every ~12 m on the profile sheet), not a crest line. Visible from the aerial.
4. Rock face has no netting, relief or vegetation and no overburden bench (photos 04, 98, 38 show growth and benching). Look is Unreal-side (contract 21), but the unbroken 18 m face is shape.
5. Wall facing is a uniform procedural tile (viewer only); wall tops carry a pale coping line that photos 46 and 05 do not show. Look only.
6. Case 3 between: median wall plus rail plus channel is correct in kind for photo 50; the upper road's rock face springs from the shoulder as in 04. No fault in kind.

## Faults found in the builder's claims and tools (ranked, worst first)
1. The end-plane test (tests/test_grading.cpp line 1544, "no wall, headwall or wing runs past a free road end plane") is relaxed twice, which contract 22 forbids. (a) For a shared wall `allowed` grows by `peak / 0.5`, 11 m for a 5.5 m wall, on top of the headwall thickness. (b) Any wall point within `half_width + 6` of another road is skipped (`retains_other`). Together they exempt exactly the s7 stub fin that the builder lists as BLOCKED. I measured the exported meshes: s7 wall facing, coping and rail reach 159.0 m while the road ends at 150.0 m, so 9 m past the end plane (s4: 131.5 vs 130; s4b: 131.5 vs 130). The test passes while the picture shows the fin. STATUS says it measures "every wall point ... no exclusion zones": untrue for the shared case.
2. The crease test (line 665) masks every texel in the footprint, the toe ditch, every texel pair with a step above 1.2 m and a 3-texel (1.5 m) halo around all of them. Wall bases and rock crests, where creases would show, are never tested; STATUS reports "0 texels above 0.3" without saying how many texels the mask removes. A stale comment at lines 37 to 39 still says one case has its own limit (tight_curve_high_fill, 0.33) while the code is 0.3 for all (I confirmed the code).
3. BLOCKED 2 (free road ends) is not blocked. "No photo shows a road ending on open ground" is not a reason to leave a square pad and a stub: the targets are photos 26 and 28 (earthworks closing round the carriageway) plus the standard 1:2 end batter, which is grading, not a junction object. The builder tried a decay window and a taper and stopped. In the s4 free-end section panels the raster 12 to 13 m past the plane is plain natural ground while the plan ribbons (magenta wall 5.2 and 9.3 m) are still drawn there. A fresh builder should wrap the end, not wait for a decision.
4. BLOCKED 1 (overburden bench) is not truly blocked. The builder's own "needs" line names a way (a bench whose face start shears over 20 m or more) and does not say it was tried; three variants of a stepped bench were. Photos 04 and 98 show no bench; only TDOT drawing 05 does, and photos outrank drawings (contract 15). The honest outcome may be "no bench, no photo shows one", with the photo names, instead of BLOCKED.
5. Case 2: the 9.4 m downhill wall is allowed in the test by `short_tall = run.over` (line 573): the limit for any run flagged over is wall_cap + 0.5 = 12.5 m, with no photo behind it (planning log set 12 m as the bridge/tunnel threshold, not as a wall anyone builds). The test pins the 9.4 m wall as correct. STATUS fault 7 "open, main-session ruling": the ruling covers the structure choice, not the unphotographed wall height or the 18 m face stacked on it.
6. Stale text. COMPARE.md "Case 1 street vs 46" says the face "is still the tinted rock tile (brown/pebble, no gabion courses, fault 10 open)" while STATUS item 10 says fixed and the render shows coursed gabion cages. FAULTS pass 3 item 5 notes the composite labels print "render (after)" twice and leaves it.
7. Tunables: reported NOT met (6 added, 7 deleted, 12 needed). Honest, but an open prior item for a reason that is not (a) or (b) of contract 17.
8. Prior items 3 (crest staircase), 12 (wall-end rate not measured, rake not stepped) and 18 (rock crest jaggies "not fixed") are open with "not changed" as the reason, which contract 17 does not accept. Item 18 is visible in the s4 aerial, so it is not too pedantic to notice.
9. Section sheets: the s4 and s7 free-end panels draw plan ribbons (magenta wall, red dotted) past the end plane where raster and meshes have none, so the sheet shows a wall the model does not build.
10. scene_cpp.mjs `median_flat` checks 0 samples on all three scenes (builder says so): vacuous. The JS `scene.mjs --check` was not run.
11. The end-plane test was never shown to fail on r11 geometry (builder says so); with fault 1 it cannot be trusted to detect the fin.
12. Wall ends are a smooth 0.5 m/m rake with no stepped or returned courses (photo 03 steps the end diagonally; photo 46 has a stone return). Visible in case 1 end; not too pedantic.

## Checks I ran (raw data, not the builder's output)
- Clean gcc 16 build of the hand-in head and the full test run: consistent with STATUS.
- export_graded dump of the three layouts: raster steps outside the footprint are at most 0.47 (s4), 0.29 (s4b), 0.42 (s7) m per texel, no free texel above 1.0 m: the ground raster has no cliff. The cliffs in the end renders are wall solids and footprint, which supports fault 1 (the end is built from walls, not wrapped).
- Wall mesh extents from the exported OBJs (numbers in fault 1).
- Sections: s4b mid-run 2.9 to 3.0 m walls with a 1:1.75 bank above agree with photos 46, 05, 03. Against round 9 (s4b aerial, s4 aerial and end, s7 end) the movement is real: beige and orange debug slabs gone, the stacked two-wall ziggurat at s7 gone, forking road ends gone.
- `node tools/check_handin.mjs` passed.

## What is good (do not undo)
Debug colours gone from every headline picture. Case 1 has one wall per side at 2.9 to 3.0 m with a bank above. Case 3 shared wall has rail and channel as in photo 50. The ground raster has no steps. The suite is green on gcc.

## For the next builder (every item; contract 17)
1. Wrap every free road end: cut or fill batter round the end, wall decaying into the bank; no square pad, no stub fin, no flat-faced end block (own fault 1; audit faults 1, 3). Targets: photos 26, 28, 03, 46; fetch a closer one if needed.
2. Remove the two relaxations in the end-plane test (shared `peak / 0.5` allowance and the `retains_other` skip) and fix the geometry so it passes at headwall thickness. Show it failing first on the current head (s7 meshes reach 9 m past).
3. Shrink the crease-test mask so wall bases and rock crests are tested, or write BLOCKED with the count of masked texels; correct the stale comment at test_grading.cpp lines 37 to 39.
4. Case 2: give the rock face and the downhill wall photo-backed limits (9 to 12 m face from photos 04, 98; wall 2 to 3 m from every wall photo; taller only with a structure) or propose the viaduct or half-viaduct of photo 94 and the tunnel of photo 29; do not pin 9.4 m in a test.
5. Try the sheared-start overburden bench, or write "no bench: photos 04, 98, 38 show none" in STATUS in place of BLOCKED; smooth the rock crest staircase.
6. Free-end panels on the section sheets: draw only what the raster and meshes contain, or label the plan past the plane "not built".
7. Fix the stale COMPARE.md lines, the double composite label, the 5 missing tunable deletions, and open prior items 3, 12, 18.
8. Run `scene.mjs --check` and give `median_flat` a scene with a median.

## Reference files
Opened by me as images (18): street/46, 04, 55, 53, 03, 05, 06, 50, 51, 38; aerial/29, 28, 26 (13); round 9 pictures s4b aerial, s4 aerial, s7 end, s4 end (4); hand-in renders and sheets were opened as the artefacts under audit (not counted); one more counted: the builder's technical-drawing claims were not opened (see below), so the 18th is the planning-log wall_cap entry (grep only, partial).
Not opened (26): earthworks-method-review.md; grading.cpp and grading.h (read only through diffs and test references); grading_layer.cpp; round 9 pictures s4b end/alongA/street, s4 street, s7 end_west/aerial/alongA (7 of 11); round 9 AUDIT, STATUS, FAULTS, COMPARE; gradelayer AUDIT; ACCEPTANCE.md; planning-log rounds 32, 36, 45 (grepped only); both INDEX.md files; export_graded.cpp (dump part only); technical/NUMBERS.md and drawings 01 to 06; 57_wall-in-dale.jpg (told not to use). Reason: time went on the clean build, the 7-minute full suite and the raw-data checks. This is a gap in my audit, not a pass.
