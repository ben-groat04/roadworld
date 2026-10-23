## Skipped, refused or failed

NOT DONE: all 16 items of m2fix2/AUDIT.md and the FIRST_LOOK.md faults. This builder ran out of working budget after step 1 (merge main) and reading references; no code was changed, no Unreal build or playtest was run.
BLOCKED: all code items | tried: merged main (fdab956) into agent/m2fix3, read the brief, AUDIT.md, FIRST_LOOK.md, STATUS.md (m2fix2), CPGradedGround.{h,cpp}, CPSimWorld.{h,cpp}, CPTileData.h, opened all 14 prototype screenshots | blocked by: scope (about 16 coupled engine, sim_core and harness changes, each needing a single-lane Unreal build) is larger than one builder run | needs: split into fresh rounds (see Next step).

References opened: 17 of 25 listed. Opened: prototype screenshots 04, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 26, 28 (all 14); m2fix2 AUDIT.md, FIRST_LOOK.md, STATUS.md; composites s31b, n3b. NOT opened: hud_text.txt, results_m2states.json, docs/unreal-ui-parity.md, tools/README.md, KNOWN_RISKS.md, ui.js, input.js, the m2 FAULTS/COMPARE (not needed since no work was done).

## Prior audit items
| Item | Status |
|---|---|
| 1-16 | open, not attempted (reason: not a or b; builder ran out of budget) |

## Findings useful to the next builder
- Prototype 16/17 ghost over water/hill is a plain translucent pale ribbon plus two amber warning lines (grade, "fill over 12 m wall cap: becomes a bridge" / "cut over ... tunnel"); no deck or piers. So audit item 9 = add the n2 warning line, ghost style already matches.
- Prototype 26/28 road ends are flat squared cuts with kerbs flush; no end cap in the prototype. Prototype 28 shows brown fill/cut banks along the road on slopes: earthworks must show.
- Imprint is in unreal/.../CityPainterSim/Private/CPGradedGround.cpp (ImprintRoadSurfaces, TriHeight duplicate, kFormationDropM 0.03, kAsphaltReachM 2.0 may create the plateau step at road ends = suspected dark scar). Wanted tiles use road bbox (item 6): use footprint, per-road signatures, no whole-graph resample.
- Update() resamples all roads on every edit (sample_graph_for_grading, classify, prepare).
- Also noted: the HUD font/ghost items remain as in prior STATUS.

## Next step
Fresh rounds: (a) sim_core imprint + doctests, incremental regrade, graded-ground picking; (b) dark scar / blotches / batter visibility + drawn-mesh assertion (line trace); (c) harness: array ExtraArgs, undo-restores-natural, HUD extras per prototype, kerb tangent warning.

Case: HUD and ghost states (reference only, no work) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/04_midstroke.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/12_error_min_span.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/13_error_too_tight.png
Case: bridge/tunnel ghost (reference only) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/16_advisory_bridge.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/17_advisory_tunnel.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/15_advisory_grade.png
Case: refused crossing and earthworks banks (reference only) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/28_error_crossing_too_close.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/26_stroke_3pts_before_finish.png, C:/Users/bgbg0/Documents/Programming/roadworld/docs/progress/2026-10-11-prototype-ui/18_type3_dual_ghost.png
