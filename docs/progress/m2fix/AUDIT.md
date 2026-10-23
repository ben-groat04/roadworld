Auditor: fresh agent, not the builder (Sonnet 5.5). Round: m2fix, branch agent/m2fix tip 9ba187b.
Verdict: ACCEPT the tool mechanics and the harness (186/0 twice by me; undo design reasonable; refused-crossing ghost works). DO NOT accept "the road looks right": the finished roads in the builder's own pictures are still torn or missing, two M2 audit items are not fully fixed (U+26A0 glyph, shallow-angle crossing), and no queue row carries the earthworks cause. Send a small fix round to a fresh builder (list at the end).

## SKIPPED, REFUSED OR FAILED (mine)
- Not run: a separate baseline run on main 802fe53 to re-count "51". I checked instead that the 186 include the old M1/M2 checks and that results_prefix_build.json is honest (below).
- Not opened as originals: the 14 prototype screenshots were seen only as the right third of the builder's composites (docs/reference/_compare/m2fix/*.jpg). KNOWN_RISKS.md, ui.js, input.js not read (I read the Unreal code diff instead).
- Not done: a manual drive of Ctrl+Z in a stroke; I relied on the playtest and the diff.

## First look (before STATUS/FAULTS/COMPARE), ranked
1. The finished roads are still broken: in every picture that contains a finished road (renders s28b, n1, s26 background; my own run r1 20_st_s27_finished_road_idle.png and 20_st_s27b_finished_topdown.png) the asphalt is torn: two kerb strips with a short dark patch, asphalt gone over half the length, loose white slivers floating in the field (the old R0 road, visible as scattered white dashes in nearly every render). This happens even on the "flat valley floor" the builder moved the states to. A passer-by sees "the road is not there". The builder files it as "earthworks, not mine"; placing states on flat ground does not cure it (a 0.5 m ground wobble buries the asphalt).
2. The ground shows no relief, so the headline pictures n1 (valley) and n2 (hill) look like flat ground: a pale grey ribbon on a dark green carpet. "Ghost visible through the hill" cannot be seen (no hill is visible; the ghost is opaque). Prototype 16/17 show a real lake, valley, hill shading.
3. Amber warning lines use a black triangle and the cross is a tiny x; the prototype's warning sign and cross are different. The free font that fixes it (DejaVu Sans, an approved free asset) was not fetched.
Also visible at once: no profile panel and no G2 tick (M3, accepted gaps); extra bottom-left coordinate block and bottom cue bar not in the prototype.

## What I ran
Unreal lane lock taken and removed. Build-Editor.ps1 -MaxParallelActions 1 from the m2fix worktree: succeeded, 0 errors, 0 warning lines (11 s, up to date). Run-Playtest.ps1 -ExtraArgs -CPPlaytestStates, twice, output roadworld-scratch\audit_m2fix\r1 and r2:
- Run 1: 186 checks, 0 failed, exit 0. Run 2: 186 checks, 0 failed, exit 0. No mouse loss in either (the old rate was 2 of 9 lost; with the builder's 3 clean runs that is 5 clean, plausible but not proven).
- Mouse parking: both logs show "mouse probe: pointer sent (480,540), controller reads (480,540) OK ... windowPos=(20000,20000)" and a later "park window" step. This supports the builder's finding (window at (0,0), controller read the real cursor; a parked window removes the dependency).
- results_prefix_build.json counted by me: 186 checks, 13 failed: glyph checks (s12, s14, s28), header (s18, s20), refusal printed twice (s28b), 7 stroke-undo checks. The claim "13 failed on the pre-fix build" is real and the observed values (e.g. "2 points", "redo stack empty") show a genuine revert. Weakness: the glyph checks pin the stopgap triangle U+25B2 as the expected value (CPPlaytestRoadStates.cpp line 25), not the prototype's U+26A0; they must be edited when the real glyph lands.

## State by state vs prototype
- s04, s10, s11, s13, s14, s19-s22: HUD wording, order, colours (white / amber / red), rings, gold dots, dashed centre line match in form. Ground differs (not this job). Max grade now sane (0.0-0.5% on flat; chord checks in grades.txt).
- s12: red cross line, no ghost: matches. s13: red ghost: matches in kind.
- s15/s16/s17: text matches; the pictures are NOT the prototype situation (s15: flat ground raised 10 m vs a 33% hillside by a lake; n1/n2 are natural terrain but unreadable, first look 2).
- s18: header "A road / dual c'way" correct. In my view of 20_st_s18_type3_dual_ghost.png the ghost is one wide grey band with a dashed centre line; the prototype shows two ribbons with a gap. COMPARE says "two ribbons with a gap": I could not see a gap at normal size (not pixel-measured: doubtful, listed as a check).
- s26: readouts present, ring, dashed centre: matches in content. Items 1/2 moot: I confirmed no "click again here" text anywhere in the run.
- s28: red ghost across the road, text once; after the refused click the ghost stays red and the text appears once (s28b opened). Fixed. The road it crosses is the torn road of first look 1.
- Glyphs: cross works (small); warning sign replaced by triangle. Not the prototype.
- Undo: prototype Ctrl+Z removes the last finished road even in an open stroke; the game removes the stroke's last point, Ctrl+Y says "finish or cancel the stroke first" (docs/unreal-ui-parity.md I.1, a declared difference). The reason (stale first-point reference, a real hazard found in the M2 audit) is one the owner would accept. Accepted, but the owner should be told it is a deliberate departure.

## Tests and where expected values come from
- AssertHud (snap words, refusal texts, advisory words, header): prototype screenshots 12-22, 28 and the parity doc; can fail (13 failed pre-fix). Exception: the warning glyph value comes from nothing (stopgap).
- AssertHudCount (refusal once): parity doc I.3; can fail (failed pre-fix).
- AssertCue: prototype cue text; can fail.
- AssertGhost (present, red): overlay state; expected from prototypes 12, 13, 28; can fail.
- AssertGhostDepthTestOff: reads a material flag; expected from M2 audit item 7. Proves the flag, not the picture (n2 shows no hill).
- Vertex counts (surface and markings after finish, zero after undo): written rule "greater than zero / zero", no photo. Weak: they pass on the torn roads (mesh exists, it is under or beside the ground). They cannot detect asphalt under terrain; the vertical-gap number from the M2 audit (earthworks item 5) was not built.
- Edge ends within 0.5 m of the clicks, exact undo depth, stroke-undo checks, PointCount()==0 after Esc: written rules (undo design, parity doc); can fail (shown pre-fix).
- "HUD hover-segment grade equals the hand chord grade": expected = chord from clicked points and ground heights (hand computation, grades.txt): an independent number; can fail.
- Shallow-angle crossing: not built.

## Prior audit items (M2 AUDIT "Belongs to milestone 2")
| # | Item | Check |
|---|---|---|
| 1 | readouts on last point | MOOT shown (finish_pick_px=0, readouts in s26, AssertHud). G2 deferred to m3ui by the fence. Accepted. |
| 2 | cue "click again here" | Fixed (BuildCue, AssertCue). Accepted. |
| 3 | refused-crossing red ghost | Fixed; images and checks opened. Accepted. |
| 4 | open-stroke undo | Fixed and decided in docs I.1; 7 checks fail pre-fix. Accepted. |
| 5 | glyphs | NOT FIXED. Cross done; warning sign replaced by a triangle. The builder says a download needs the owner's yes, but free asset downloads are approved (owner memory "Free asset downloads approved"; my brief names DejaVu Sans as approved). Re-opened. |
| 6 | max grade on flat ground | Explained with numbers (old states stood on the 30-40% scarp) and states moved to flat floor. Accepted. |
| 7 | harness: AssertHud, Esc PointCount, mesh vertices, ends 0.5 m, undo depth | Fixed (186/0, 13 fail pre-fix). Accepted (vertex counts weak, item 7 below). |
| 7 | scenarios: undo in stroke, one-point Enter/click, road over slope, ghost over hill | Built. Accepted. |
| 7 | shallow-angle crossing | NOT BUILT. Builder's reason (b) "rule lives in sim_core with unit tests" is weak: the task asked for the Unreal path (refusal text, ghost, graph unchanged) at a shallow angle; s28 covers 90 degrees only. Re-opened. |
| 8 | mouse lost | Fixed as briefed (one line + auto rerun, cause found, window parking); 2 of 2 clean in my runs. The "MOUSE INPUT LOST" path never fired, so it is untested. Accepted with item 8 below. |
| 9 | ghost through hills + over-water refusal picture | Partly. Pictures exist but show no relief, so they do not demonstrate "through the hill". No water in the sandbox: builder's reason is true; accepted as a gap. Picture quality re-opened. |
Belongs to earthworks (M2 AUDIT): all five still open. The builder lists asphalt-under-terrain as "not mine"; I found no row in docs/QUEUE.md that names the visible fault (road floats and sinks in the game) or an owner; the task file says "waits for grade-r10". Not the m2fix code's fault (the brief fenced it), but nobody carries the headline "I drew a road and it is there".

## For the next builder (every item; exclusions said)
1. Torn finished road (first look 1): decide with main whether to wire earthworks or add an interim clearance; queue it explicitly with picture 20_st_s27b_finished_topdown.png. Add a check that reads the vertical gap between road surface and ground along every committed road (min and max, metres) so the fault becomes a number (M2 audit earthworks 5).
2. Loose white slivers floating in the field in nearly every render (R0 remnant at the top centre): find what they are, fix or remove them from the state scenes; they spoil all composites.
3. Warning glyph: fetch DejaVu Sans (free, approved), import it as a Slate font for the HUD, use U+26A0 and the proper cross, change the asserted Warn string from U+25B2 to U+26A0, verify with a screenshot of s14, log the download.
4. Shallow-angle crossing scenario (15-30 degrees, same height and 1-2 m difference): HUD text, ghost colour, graph unchanged, plus one picture.
5. n1/n2/n3 pictures must show terrain relief (review-picture shading only, no design change), or add a numeric check of ghost vertex heights against ground heights (ghost both above and below the ground). Currently the through-the-hill claim has no picture.
6. s18/s19 dual ghost: confirm two ribbons with a gap at normal size beside prototype 18/19; fix if the gap is not visible (my reading doubtful: check first).
7. Replace or relabel the vertex-count assertions (they pass on the torn roads): use the gap check from item 1.
8. Prove the "MOUSE INPUT LOST" path once (a forced-loss flag) so the one-line message and the rerun are tested.
9. Window parked at (20000,20000): note in unreal/tools/README.md and confirm screenshots are unaffected (low).
10. Extra bottom-left coordinate block and bottom cue bar differ from the prototype: put the decision to the owner (UI parity), not mine to drop.
11. Ctrl+Y status line during a stroke: visibility on screen not tested (my reading only; excluded unless seen).
Excluded as too pedantic: the cross glyph being a few pixels smaller (item 3 fixes it anyway).

## References opened: 21 of 40
Listed 14 prototype screenshots + 11 documents = 25, plus the hand-in (renders 22, before 18). Opened: prototype 04, 12-22, 26, 28 only inside the composites (14, not the originals); M2 AUDIT, m2fix.md, STATUS, FAULTS, COMPARE, INDEX, grades.txt, unreal-ui-parity.md section I (7 documents); renders as single files s15, s18, s26, s28b, n1, n2, n3 (7... n3 opened); composites s04, n2, s15, s12, n1, s18; my own r1 s27 and s27b. Parsed: results_prefix_build.json, results_final_full.json. NOT opened: remaining renders and the before/ set, original prototype PNGs, KNOWN_RISKS.md, ui.js, input.js, hud_text.txt (not in full).
Run output (not committed): C:\Users\bgbg0\Documents\Programming\roadworld-scratch\audit_m2fix\r1 and r2.
