Auditor agent: adf79b8c550c3df52
Verdict: send back
References opened: 7 of 21 (see the end: 14 not opened, with reasons)

Audited commit: ad349c6 (branch agent/tjunction7). Last code commit 0d52503 (23 Oct 23:45); renders and composites 23:46.

## First look (before STATUS, FAULTS, WAIVERS), top 3 by how fast a passer-by would notice
1. Aerial 90 (case 3 photo): the render main road does not follow the photo road. In c90.png the photo road bends and carries a flared right-turn lane and a hatched ghost island; the render is a straight two-lane road, and the render asphalt sits about 2 m inside the traced edge on both sides. Whole-view overlap 0.755 (floor 0.85). Visible at a glance in c90.png and 90_outline.png.
2. Aerial 77 (case 1 headline): the side road in the render carries no centre line at all (my own 2.5x zoom of render_77.png); the photo has dashed centre-line marks on the side road running to the triangle. The round-6 "before" image had them, so this is a regression. Similar for 81 (photo side road has a dashed centre mark and a diagonal arrow-line near the mouth; the render has dashes only far from the mouth) and 78 (two angled dashes beside the triangle, none in the render).
3. Skew sheet 60/45 degrees: at 60L, 45L, 60R and 45R a thin straight line runs from the give-way triangle diagonally to the main edge, and the give-way row on the obtuse-corner side extends well beyond the side-road width along the main edge. In photos 77 and 80 the only such line is the mark beside the triangle, not a long diagonal. The builder tests row length at 90 degrees only.

Outline overlay: I traced nothing myself; I used the builder's overlays (89, 90, 81 _outline.png). 89: render outline sits on the traced one. 90: trace and render diverge as above. 81: the trace of corner_U follows the tree canopy, so that number is not a kerb measurement.

## Faults in the builder's claims and tools, worst first
1. Case 3 is not met on aerial 90: overlap 0.755, edges 2.0 to 2.2 m. The reason given (no generator feature for flared lane and ghost island; excluded by the brief) is not reason a or b of contract item 17: 90 is one of only three case-3 photos (89, 90, 91), and the cases say "matches the photo". Both edges being off on the same side suggests an axis, width or curvature error that the ghost island does not explain (the paved parking strip is a west-only feature). Fresh builder: build the bend (kap/kapm exist in go.mjs) and the paved strip, or write BLOCKED with what was tried.
2. Side-road centre lines absent in the 77 render (and 81, 78 versus photo): see first look 2. COMPARE.md says "no visible difference" and FAULTS.md pass 3 item 3 says "paint rhythm matches" for 77. The test "minor roads of 77, 80, 81, 78, 79 carry a centre line" passes, so it checks only that some centre-line marking exists. Needs a test that measures centre-line start and run length from the triangle outward against the photo.
3. Self-referential measuring tool. outline.mjs scores the render against a polygon the same builder traced by hand (outlines.json), and hill.mjs then fits the render to that trace, so the per-edge numbers (0.1 to 0.4 m) are fit residuals, not independent evidence. Some traces are sparse: 77 minor_SE has 6 points and minor_NW 10, so those 0.20 m numbers rest on a few pixels. The independent photo-mask tool the builder also wrote (iou.mjs, run by go.mjs) reports IoU 0.59 for 81 against 0.924 from outline.mjs; the builder never reconciles them. I re-ran `node go.mjs 81` with a new tag: PNG sha1 identical to render_81.stats.json (render reproducible). I re-ran `outline.mjs 77 89`: 0.941 and 0.967 with the COMPARE.md per-edge means reproduced. 89 trace includes the grey gravel apron in the lane mouth but excludes the south gravel splay: where the trace stops is the builder's choice.
4. 81 minor_upper 0.51 m (over the 0.5 floor) is called too small to notice but is a miss on a headline case. corner_U 1.13 m (canopy) accepted as reason b.
5. 94 apron_W_south 0.82 m and 89 south gravel splay left open as unsealed gravel. On 89 the splay is a visible large pale patch in the photo (c89.png). Accepted as reason b only if the next builder shows by picture that it is not paved; 0.82 m is over the floor.
6. COMPARE.md columns "subject/type match", "scale match", "viewpoint match" are the same sentence for every case with only numbers changed; they describe no difference (for example c79 render has no parked cars, no verge, no building). Look is judged in Unreal (item 21), so low, but the columns claim no visible difference.
7. Waiver clean-up: see next section.

## Measuring-tool checks (audit scope)
- Composites made from the final code state: yes. sim_core and data/regions have no commit after be3c9d2 (23 Oct 23:24:50); export_mesh.exe is 23:24:46 (same tree, built 4 s before that commit); layouts regenerated 23:43; composites and masks 23:46. Re-render of 81 and outline re-run of 77 and 89 reproduced (above). Not re-rendered: the other cases; MSVC was not run again after the clean-up (builder says so).
- The 23 accepted waiver keys, checked against WAIVERS.md sources (photos 77/80/81, docs/road-marking-rules.md lines 23-25):
  a. assertion_retargeted / deleted_test for the edge line across the mouth, and rfind("edge_mouth"): WAIVERS.md cites road-marking-rules.md "Edge lines" for "near edge line replaced by the give-way line". Line 25 of that file says edge lines "never replace a give way line at a priority junction, and are not carried across side road mouths", the opposite of "replaced"; line 24 separately describes a broken edge line at junction mouths (diagram 1010). The rule file contradicts itself and the waiver quotes it for a claim it does not make. The real support is photos 77, 80, 81 (far edge unbroken, dotted row on the near edge): accept the change on the photos, fix the citation and the rule file.
  b. may_fail x2 (roundabout strip): WAIVERS.md says "NO photo measurement behind it". Contract items 15 and 22 require a measurement or a written rule. The assertions stay visible and are owned by the roundabout round; the source is empty by the builder's own words.
  c. hard_strip 1.0 to 0.125 (two keys) and Approx 0.02: from asphalt-beyond-line 0.48 (77), 0.40 (80), 0.15 (81). Spread 3 to 1; 0.15 is below the 0.225 line inset in the rule file, so within one 12.5 cm pixel of noise; three samples at +-15 % by eye change a region default for all rural roads (photo specifics are not rules). Weakly supported: keep as case data or sample more photos.
  d. ParkingBay `.empty()` default: sources are aerial 86 and 87 "no painted bays"; MATCHED.md says zero photos with legible bays exist. Absence of evidence. The original assertion is kept on the opt-in set, so nothing was removed.
  e. far_pieces >= 1 replacing mouth >= 3: weaker, but the counted object (broken pieces) no longer exists; acceptable with the photos.
  f. l_max - l_min >= 2*(hi-lo) replacing l_min >= lo: only a lower bound; it would pass a 29 m line across a 3.5 m lane (round 1 fault). Covered only by the case-3 test (single-track lane carries one row as wide as the lane), which exists and passed. Acceptable.
  g. Approx(0.02) on the 0.6 m give-way envelope (widened from 1e-6): the value is exact from region data, so the widening has no reason; pixel size is irrelevant for a computed number. Restore 1e-6.
  h. test_tjunction4/5/6 Approx at 1 to 3 %: sources are the FIT.md spreads; acceptable.
- Test edit 1, tests/test_tjunction_mouth.cpp, `Approx(...).epsilon(1e-3)` to `CHECK(std::fabs(a - b) < 1e-3)`: does not weaken. The old check was relative 1e-3 (about 4 mm on a 4 m value), the new one absolute 1 mm; the other edit in that file (default Approx on `beyond == 0.35`) is tighter as well. The comment (vertices selected within 1e-3 of the trim) is true.
- Test edit 2, tests/test_tjunction4.cpp, deleted `chord == Approx(34.3).epsilon(0.15)`: numerically redundant (38 +-3 % = 36.9 to 39.1 lies inside 29.2 to 39.4), nothing passes that failed before. But it removes the only line tied to the photos: photo chords in the comment are 32.4, 37.6 and 33 m (mean 34.3); the retained line pins 38 m, larger than all three photos and 11 % above their mean, with the code's own run-out mean (2 x 14.5 + 9) as source. The surviving test is the formula checking itself. So it weakens what is checked in meaning, not in numbers. Restore a photo-anchored line or move the default.
- Same diff: the style-set check in test_tjunction4.cpp now REQUIRE(style_set == !is_default), stronger than before.

## For the next builder
1. Aerial 90: make the render match the photo (bend of the main road, paved west strip, flared lane) to overlap >= 0.85 and edges <= 0.5 m, or write BLOCKED with the tried list. "No generator feature" is not a reason.
2. Side-road centre line: draw the dashes the photos show on 77, 81, 78 (start and run from the triangle outward) and add a test that measures them against the photo.
3. Skew sheet: remove or justify the thin diagonal line at 60 and 45 degrees; check the give-way row length at skew against photos 77 and 80 and add a skew test.
4. Report the independent iou.mjs number beside outline.mjs for every case, explain the 81 gap (0.59 versus 0.924), and add trace points to 77 minor_SE and minor_NW.
5. Restore tolerance 1e-6 on the 0.6 m give-way envelope (waiver g); restore a photo-anchored mouth chord line (34.3 deletion) or move the 38 m default into the photo range.
6. Fix the citation in WAIVERS.md and the line 24 versus line 25 contradiction in docs/road-marking-rules.md.
7. Show by picture whether the 89 south splay and 94 apron_W_south patches are paved; model them if so.
8. Rewrite the COMPARE.md match columns to state what differs per case.

## Not opened
Opened (7): aerial 77, 81, 80, 78, 79 (raw); MATCHED.md and road-marking-rules.md (in part: head and grep).
not opened: roadworld-wt-tjunction/docs/progress/tjunction/AUDIT.md (reason: economy; the builder's STATUS prior-item table was used instead)
not opened: roadworld-wt-tjunction/docs/progress/tjunction/STATUS.md (reason: economy)
not opened: roadworld-wt-tjunction/docs/progress/tjunction/FAULTS.md (reason: economy)
not opened: roadworld-wt-tjunction/docs/progress/tjunction/after/B1_top_down.png (reason: economy; round-6 composites used as the before)
not opened: roadworld-scratch/audit-tjunction/r_skew60L/top.png (reason: replaced by round-7 skews_sheet.png at the same angles)
not opened: r_skew60R/top.png (same reason)
not opened: r_skew45L/top.png (same reason)
not opened: sim_core/src/junction_geometry.cpp (reason: seen only through test diffs, no code review)
not opened: markings.cpp (same reason)
not opened: data/regions/uk/region.json (same reason)
not opened: junction_roundabout.cpp (same reason; roundabout code out of scope)
not opened: region.json (duplicate short name of the region.json entry above)
not opened: junction_geometry.cpp (duplicate short name of the entry above)
not opened: FAULTS.md (duplicate short name; the builder FAULTS.md was read after my own list)
Photos 94, 89, 90, 91 were seen through the builder composites and overlays (c89, c90, 89_outline, 90_outline), not raw: this audit is thinner on case 3 than on cases 1 and 2.
Independence note: no builder record or "hand-in check passed" gate.log line was found for this folder; HANDIN_FAILED.txt shows the hand-in was released after 3 refusals.
