Auditor agent: a41aa07706f536c55
Verdict: send back
References opened: 20 of 22 (not opened: gsv/Screenshot 2026-10-10 175143.png and 180326.png as images; reason: time, I relied on MATCHED.md for them)

## Skipped, refused or failed (mine)
- I did NOT run any build or test suite: the worktree has no `build` dir and a clean build is beyond an auditor pass. Tests were judged from code and data (reasoning, not a run). The builder's 464/464 gcc result is unverified by me; the MSVC full suite did not finish for the builder either.
- Not run: `check_handin.mjs`, `scene.mjs --check`.
- Composites in `_compare/roundabout5` not opened; I compared the raw renders in `after/` against the photos by eye at matching scale (no tool-drawn overlay).
- Not viewed: `after/A_S.png`, `after/E_S_27m.png`, `before/*`.

## References opened
Images: aerial 64, 65, 66, 68, 69, 70, 71, 72, 73; street 28, 90, 91, 92, 93; round-1 `after/R1_whole_topdown.png`. Text: street/INDEX.md, MATCHED.md, round-1 AUDIT.md, STATUS.md, FAULTS.md, road-marking-rules.md (give-way, lane-line parts only). Street 90 and 91 were viewed as a pair for one approach (the same roundabout), 92 and 93 as a second approach.

## First look (before reading FAULTS.md and STATUS.md): top 3, worst first
1. Stray white strokes on the arms that are in no photo: the long curved line right of the N island (A_N, x 445 to 480, y 210 to 460) and the hook above the give-way arc on the W arm (A_W, x 440 to 500, y 265 to 300). Aerial 68 and 69 show only straight centre dashes and give-way dashes on the ring edge. Most obvious fault.
2. Entry-lane marks are short curved fragments (A_E x 230 to 410, y 440 to 510; A_W) that look like tyre marks; the photos show straight centre dashes running to the island tip. Pale crossing slabs are the same tan as the footway, so island tips read as one blob. Lines are about 1 px wide and vanish into the asphalt next to the photos' solid lines.
3. Driver's eye (E_S_37m): empty sky, a wavy S-kinked white edge line at the mouth (x 560 to 680, y 560 to 700) that does not exist in street 90/91, no give-way dashes in frame, no chevron signs, no lamp columns, the ring island a dark olive strip on the horizon. It does not read as street 90/91/92/93.

## Outline overlay (C1_whole against aerial 64, same 130 m footprint)
- Ring: island about 260 px across in both, outer kerb circle and ring width match.
- N arm: the render's left kerb bulges wider than the photo at (500 to 540, 150 to 330) and the right kerb comes close to the ring; probably inside the builder's 1.0 m bound but visible in the whole view.
- E arm: photo has a kerbed bellmouth with a dark kerb strip to the south; render has a plain fillet (look only).
- Central island: photo mid green with hedge clumps; render dark olive disc (builder admits).
- I could not show any difference over 1 m by eye.

## Faults in the render (mine), worst first
1. Stray hook and curved strokes on N, W, S arms (A_N, A_W, C1_whole). The builder lists it (STATUS unverified 3) and says it did not prove it wrong against the photo: aerial 68 and 69 prove it wrong. Left unfixed.
2. Entry-lane marks are curved fragments, not straight dashes to the island tip (A_E, A_W, A_N).
3. Eye view does not reproduce street 90 to 93 (wavy edge line, no give-way dashes, chevron signs or lamp columns). Case 3 wants at least 3 matching photos; the builder paired only 90 and 91 (same approach); 92 and 93 are opened but not paired.
4. Slab tone same as footway; central island tone off (both admitted by the builder).
5. Line weight in top-down views is about 1 px (about 12 cm at 8 px/m); lines vanish against asphalt compared with aerial 68.

## Faults in the builder's claims and tools, worst first
1. The "matches the photo" tests compare generated kerbs and islands against the builder's own hand traces, and those traces are also the fixture's input (`scene_fixture.cpp` draws arms along `centreline` in `bloxham_a361.json`, `corner_fit` per arm is fitted offline to the same polylines). That is circular: it shows the fixture reproduces its own data, not that the generator makes a roundabout like the photo from a player-drawn road. Nothing in the hand-in shows the ordinary symmetric fixture matched to aerial 64. Evidence: `data/regions/uk/roundabout_traces/bloxham_a361.json` header, `sim_core/tools/scene_fixture.cpp:580`, `tests/test_roundabout_traces.cpp:94-150`. Where the expected value came from: the builder's hand trace (photo-derived, one source), not a written rule.
2. Bounds are loose: kerb within 1.0 m at every 1 m station and island outline within 1.0 m, while the trace claims about 0.3 m accuracy. Worst island points are N 0.95 m, E 0.60 m. The reason given for leaving prior item 6 open (the trace lies 0.35 to 0.6 m outside its own 25.0 m ring radius) is the trace contradicting itself, not evidence that the audit was wrong; reason (b) is not shown.
3. Prior items 3, 12 and 14 are deferred as "next round (main-session scope split)", and 2 and 21 are "partly fixed". Contract item 17 does not accept "later round"; whether a main-session scope split overrides that is for the main session to say. Brief Case 1 names aerial 65 and 66 (class 2 ring); none of it is built.
4. STATUS says "References opened: 18 of 18 listed" but this brief lists 22 files; the count does not match the brief and street 28 and the two gsv files are not listed as opened.
5. COMPARE verdict for the eye views ("curved kerb, splitter, bollard") is generous: in E_S_37m I see no bollard I can identify, a kinked line and no signs.
6. The MSVC full suite not finishing in 900 s is a finding under contract item 26 (find the slow case with `-tc` or `--durations`), but it is written as a footnote; the slow case was not identified.
7. Shared-file edits (`junction_geometry.cpp`, `render_mesh.cpp`, `junction.cpp`, `junction.h`, `markings.cpp`, `lanes.cpp`, `region.json`, `road_types.json`) are many and not small, against the brief's "keep it small"; the builder lists them and warns of overlap with tjunction5 and 6, so merge risk is real.
8. Check that held: render cameras. C1_whole at 139 m, fov 50 (130 m footprint) pairs with aerial 64; A_N/A_W at 53.6 m, fov 50 (50 m footprint) pair with 68/69; the eye cameras (1.25 m, hfov 70) match street 90/91 in the camera, horizon about 35 % against 40 %. The sunk-mark and chord-tolerance tests sample the surface, so they look real from the code (not run).

## For the next builder
1. Remove the stray hook and curved strokes on every arm (`roundabout_entry give_way_ring` end and the `lane_line warning_low` end); lane lines run straight to the island tip as aerial 68, 69 and 73 show. Add a test: no marking other than the give-way dashes crosses the entry lane between the give-way line and the island tip.
2. Make the generator, not the fixture, produce the Bloxham shape: show the ordinary symmetric `roundabout` fixture beside aerial 64 (island sizes, kerb radii, flare), and add a test whose expected value is a photo number written in data or docs, not the same polylines the fixture is built from.
3. Tighten the island and kerb bounds to 0.5 m at the traced stations, or show with an overlay and numbers that the trace is wrong there, using a second source.
4. Eye view: remove the kinked white edge line at the mouth; make give-way dashes, chevron signs and lamp columns appear at 27 and 37 m; pair with street 90, 91, 92 and 93 (camera per approach) and one more matching photo; never a signalised arm.
5. Pale crossing slabs and island tops in the photos' pale buff (aerial 64, 68), central island mid green, line weight 12 to 15 cm solid with clear contrast.
6. Class 2 ring (aerial 65, 66, 70 to 73) and classes 1 and 4 remain open against this brief; the main session decides whether the scope split stands.
7. MSVC full suite: find the slow case and fix it, or write it first in STATUS.
8. STATUS "References opened" counts against the brief's 22 files and names them.
9. Reduce or itemise the shared-file edits per hunk.

## What I checked and found fine
Ring and island diameter against aerial 64; the framing of all builder cameras; give-way arc dash style (about 1 m on 1 m, as MATCHED.md says); no kinks in the kerbs of A_N, A_W, A_E.
