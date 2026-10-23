VERDICT: send back (fixable list; the roundabout kerb regression and the asphalt strip are fixed and good)

Auditor: fresh agent (not the builder, not an earlier auditor). 23 Oct 2026. Branch agent/tjunction3, tip d448ee2. Only AUDIT.md written. My composites: docs/reference/_compare/tjunction3-audit/ (private: ov77, ov79, ov80, ov81 = photo | render outlines (red = asphalt edge, cyan = white paint) over the photo; z77_edge). FIRST_LOOK.md (Opus) was NOT read before my fault list.

## Skipped, refused or failed (mine)
- gcc 16 suite: clean build, ctest 1/1 passed (452 s). The exact assertion counts were not captured (ctest output only); the MSVC run below has them. My gcc build dir was deleted to free disk: the machine disk hit 0 bytes free mid-audit (not caused by me, my dirs were about 80 MB); my first MSVC build failed with C1085 and was redone from scratch.
- Mutation check of tests/test_kerb_edge.cpp against round 2 code: NOT run (needs a source revert). The builder's claim "23 assertion failures on old code" is not reproduced by me; the renders rb_watton / rb_brynich before and after do show floating strips on the old code and attached strips now, which is the same evidence.
- My overlays are only roughly registered (the builder places the camera by eye, `--node_px`): 80 and 79 line up well, 77 is offset about 15 px, 81 about 9 m at the mouth. Overlay measures below say where this limits them.
- Aerial 82-88, 95, 96 not opened (not this round's cases).
- Unreal not touched, none run.

## FIRST LOOK (whole composites at normal size, before any claim was read), ranked
1. Aerial 81 (c81_b): the render is a much smaller, simpler junction than the photo. Photo: minor road about 85 px = 10.6 m wide at the left edge and main road three lanes wide with lane arrows and a hatched pocket at the approach; render: 6.6 m minor road (53 px), plain two-lane main road with centre dashes. Side by side it is a different junction. Same for 90 (c90_b): the photo's main road is about 12 m with a solid centre line and an arrow, the render is a bare 7 m road; the photo's mouth flares smoothly, the render's is a straight-edged wedge with a hard kink where it meets the main road edge and a circular void in the apron.
2. Wide-mouth defaults (c79_b, c94_b): the photo mouths are 33 m (94) and a big 16 m sweep (79); they only come out right with hand-typed per-corner overrides in gen.mjs. A player who draws a T gets the 22 to 24 m mouth everywhere (STATUS R4). In c94 the render also has a half-disc of bare ground cut into the apron at the lower left that the photo does not have (the photo's apron is a straight-edged slab with a smooth sweep).
3. Every render has flat dark-olive ground and no hedges, verges or trees, where all photos are green with hedge lines hard against the asphalt edge. World cover is outside this round's tools, but it makes every edge comparison harder and the roads look wider than they are (the owner's gripe), so COMPARE.md should say verdicts are paint and outline only. Not a sim fault.

## Verdict summary
Real progress, verified by me: kerb strips now start at the asphalt edge on every kerbless rural arm (rb_watton, rb_brynich: the floating strips of round 2 are gone); main-road asphalt beyond the edge line is small (z77_edge: the render's edge line sits about 3 px = 0.4 m inside the asphalt edge at 8 px/m, in line with the photo's thin strip); minor roads carry no edge lines; the hatched centre ladder of aerial 80 is built where the photo has it (ov80: render rungs land on the photo's rungs); the give-way line follows the near edge line from tangent point to tangent point (ov77, ov79, ov80); two rows then one; the corner radii in ov79 and ov80 line up with the photo corners. Suites match: MSVC 444 cases, 3,541,732 assertions, 2 failed (the known pier case). Scene check 20/21 (baseline).

Sent back because (a) items 11 and 12 of the round 2 list were left open for a reason the owner's rule does not accept, (b) wide-mouth and road-width defaults only match photos with overrides, (c) the smaller faults below.

## Fault list (most obvious first; layout scored apart from look)
1. Cases 81 and 90: road widths and lane layout do not match the photos (first look 1). Photo 81: minor road about 10.6 m, main road three lanes (extra right-turn lane with arrows) at the mouth. Photo 90: main about 12 m with a solid centre line, minor about 8 m. The builder keeps the renders at 6.4 m and two lanes and calls it "a different road layout". Round 2 audit item 11 said the plain arrows and the solid centre line are NOT excluded; item 12 said road widths. A road type with the measured width and a solid centre / arrow set is a data change, not a ghost-island feature. Open reason (b) is not shown: no measurement, only a statement.
2. Item 11 (arrows and solid centre line near the mouth of 81 and 90): not rendered. See 1.
3. Case 90 mouth shape: the minor road flares as a straight-edged wedge with a hard kink at the main edge and a circular void inside the apron (c90_b, render bottom right); the photo's flare is a smooth curve. Rebuild the flare outline from the photo's measured curve.
4. Wide-mouth defaults (R4): 79 (11/16 m), 94 (4/20 m), 96 need typed overrides; defaults give 8 m / 10 m corners. Give the junction a mouth-width rule or data key a player gets by default for a wide apron, or make the per-corner override a player edit with a test (it is not wired in Unreal, STATUS says so). The owner sees defaults.
5. c94: bare-ground half disc inside the apron at the lower left; the photo's apron is a slab with a swept corner. A 20 m radius at the obtuse corner produces a semicircle larger than the photo's curve; fit it to the photo.
6. Straight roads: renders use straight 6.4 m minors and straight mains where the photos' minors curve and are 5 to 8 m (R2). 77: the minor road leaves at 45 degrees in the render and curves to near-vertical in the photo (ov77, top right). The mouth is compared, the approach is not; say so per case in COMPARE.md or render a curved minor.
7. Urban parking-bay dividers and the give-way line over the parking zone (round 2 faults 13, 14; STATUS "open (a/b)", FAULTS R3 "estimate in region data"). Region data holds an estimate with no photo behind it and photos 86/87 show no bay paint: remove the dividers (or default them off) and end the give-way line at the carriageway edge. Fixable in data, so (a)/(b) does not hold. The kerb ends at the mouth of kerbed arms (round 2 fault 14) were not re-checked either.
8. Roundabout arms (rb_brynich after, left and bottom-left arms; rb_watton arm ends): kerb strips now attach, but each strip ends in a square cut at the arm trim instead of tapering or turning into the verge. Not a regression; a visible blunt end.
9. Beyond-edge-line asphalt: my overlay of 77 gives about 0.4 m, in agreement with the builder's 0.48 / 0.40 / 0.15 readings (+-15 %); the 0.35 m default is the mean. No fault. The 1.0 m toggle (`new_build_hard_strip`) exists but is not wired in Unreal; the owner's complaint was about the game, so wire it or write it as an open QUEUE item.
10. Minor roads (b_road_rural) and lanes: edge asphalt not measured (builder says photos show asphalt edge against verge, render does the same). No fault; stated so it is not reopened.
11. COMPARE.md "matches" verdicts are on paint and outline only (flat ground, straight roads): say so beside each verdict.

## Prior audit items (round 2 list) checked against the STATUS table
| item | my check |
|---|---|
| F1 kerb strips floating on roundabouts | FIXED (rb_watton, rb_brynich after/before; strips attach). Blunt ends: fault 8 |
| F2 2 m beyond the edge line | FIXED (z77_edge about 0.4 m; test pins it) |
| F3 minor road edge lines | FIXED (c77, c80, c81 minor roads clean) |
| F4 aerial 80 hatched strip | FIXED; the builder's correction (centre, not edge) is right: ov80 shows the rungs landing on the photo's rungs |
| F5 per-corner radii | FIXED for photos with overrides (ov79, ov80 corners line up); defaults open: fault 4 |
| F6 camber test skip | FIXED (test checks the marks against the junction surface within 2 cm) |
| F7 hand-in hygiene, MSVC, scene check | FIXED (table exists, composites exist, I reproduced MSVC and scene) |
| F8 case 3 marks | FIXED (c89/c90/c91 carry give-way marks; lane line default on) |
| F9 third wide-mouth photo | FIXED (aerial 94 fetched and rendered; decodes fully) |
| F10 stub continuity | FIXED (skews_sheet; stub runs on the dash rhythm) |
| F11 arrows and solid centre line | NOT fixed: re-opened (faults 1, 2). "Brief excludes ghost islands" does not cover plain arrows or the solid line |
| F12 case 3 road widths of 90 | NOT fixed: re-opened (fault 1) |
| F13 urban parking-zone give-way line | NOT fixed: re-opened (fault 7) |
| F14 kerb ends at the mouth of kerbed arms | NOT shown fixed: fault 7 |
| F15 straight roads | stated only: fault 6 asks for it per case |

## Tests: where the expected values come from
- tests/test_kerb_edge.cpp (new): the rule "strip starts where the asphalt ends" is in the file header and rests on aerial 77, 80, 81 by eye; no number from docs/road-marking-rules.md. It measures against the sim's own paved edge, so it pins the geometry rule, not a photo width. Sound; it has checked > 0 guards so it cannot pass empty. Would it have failed on round 2 code: renders say yes, mutation not run by me.
- tests/test_tjunction_mouth.cpp: values from the photos named in the header (77, 80 measurements by eye +-15 %); lane caps 27/40 m from the 89/90/91 mouths (18.7, about 22, about 31 m): the cap is a bound, not a measurement. The flipped lane tests (line by default) rest on 90 and 91 only; 89's thin row read as an edge-line fragment (1 px, 1 to 2 m pitch): accepted.
- tests/test_region_pack.cpp: hard strip 0.125 / 1.0 and the toggle are data; 0.35 m total is the photo mean; the "10 road types" count pins nothing visual.
- tests/test_markings.cpp surface test: tolerance 2 cm and `junction_checked > 50` guard; sound.
- Tests that pin a fault: the corner-radius defaults (8 m rural B on A, 10 m lane on A) in test_junction_round3 pin values fitted to 77/80 and 89/90/91; they are the defaults that fail on 79 and 94 (fault 4).

## Suite, scene, hand-in
- gcc 16 Ninja Release, clean: ctest 1/1 passed (counts not read). MSVC 19.51 Release, clean: 444 test cases, 444 passed, 1 skipped; 3,541,732 assertions, 2 failed (the known pier case). Matches the builder.
- prototypes/road-draw: node build.mjs; node tools/scene.mjs --check: 20/21 (gate met); index.html reverted (git status clean).
- Gate "no new test waiver / skip / should_fail": met as far as I saw (the old skip is gone).

## For the next builder (EVERY item; exclusions only (a) too pedantic or (b) my measurement doubtful, said per item)
1. Make the 81 and 90 renders match their photos in road width and lane layout: a rural single carriageway type with the measured widths (minor 10.6 m at 81, 8 m at 90; main road 12 m at 90), the third approach lane at 81 with arrows, and the solid centre line near the mouth, all from region data. Measure each on the rectified photo and put the numbers in STATUS. (Exclusion (b) only if you show by measurement that 81's minor width is not about 10.6 m.)
2. Arrows and the solid centre line near the mouth (round 2 item 11): build them.
3. Rebuild the 90 mouth flare from the photo's measured curve (no straight wedge, no circular void).
4. Wide mouths (79, 94, 96): provide a rule or data key so a player gets a wide apron where the photos have one, or make the per-corner override a player edit with a test; show the default render beside 79 and 94.
5. Fix the c94 half-disc: fit the fillet to the photo's curve.
6. Say per case whether the approach is straight or curved; render at least 77 and 81 with the minor road curved like the photo; otherwise write "mouth only" beside each "matches".
7. Remove (or default-off) the estimated urban bay dividers; end the urban give-way line at the carriageway edge; re-check the kerb ends at the mouth of kerbed arms; show u1, u2 after.
8. Taper or turn the blunt square ends of the kerb strips at the arm trims on the roundabouts (rb_brynich, rb_watton).
9. Wire `new_build_hard_strip`, `new_build_width_m`, `rungs` and `a_road_rural_hatched` in Unreal, or write each as an open QUEUE item with the owner's gripe attached.
10. Photos 94, 95, 96 are not logged in docs/reference/INDEX.md and aerial/INDEX.md (both zero-filled): main session to restore the indexes and add them (the builder rightly did not overwrite them).
11. COMPARE.md: state that renders have flat ground and verdicts are paint and outline only.

## References opened: 11 photos and 11 composites of the 12 photos and the documents the task file names (road-marking-rules.md, MATCHED.md and the round 1 files not opened)
Photos: aerial 77, 80, 81 as stand-alone files, full size; aerial 78, 79, 89, 90, 91, 94 through the builder's composite panels (560 px, the same pixels as the photo files, used as the photo side of ov79 and the first look). Composites: c77, c78, c79, c80, c81, c89, c90, c91, c94, rb_watton, rb_brynich (docs/reference/_compare/tjunction3). Documents: docs/tasks/tjunction2.md, docs/progress/tjunction2/AUDIT.md, then (after my fault list) STATUS.md and FAULTS.md of tjunction3, CLAUDE.md and AGENT_CONTRACT rules as injected. docs/road-marking-rules.md and MATCHED.md not re-read by me. Aerial 82-88, 95, 96 not opened. All photos I used decode fully.
