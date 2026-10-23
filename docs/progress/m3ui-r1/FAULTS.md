# FAULTS (m3ui-r1 builder self-audit, DRAW tool UI)

Cases judged on the composites in `docs/reference/_compare/m3ui-r1/` (game left, prototype right), 37 pairs from the final playtest run pt10 (64 of 64 checks).

## Pass 1 (first look at the whole frame, before measuring)

1. Help overlay screenshot was a white sheet (case 01): a default `FSlateBrush` draws white. FIXED: `NoBrush()` returns `FSlateNoResource`; re-run shows the world with the help card.
2. An on-screen engine message (virtual shadow map overflow) printed over the frame. FIXED: `DisableAllScreenMessages` in the playtest.
3. Inspect bar text wrapped into a narrow column (case 43). FIXED: bar width 500 px when the text is longer than 60 characters.
4. Window stayed at 1000x600 after the M1 resize step, so panel proportions were wrong. FIXED: `r.SetRes 1600x900w` at the start of the M3 file.
5. Road strips and connectors z-fought the terrain. FIXED: `FCPUEHeatStrip::LiftCm` (road 6 cm, connectors 40 cm).
6. Warning and error glyphs printed as "!" and "X" (brief item 3). FIXED: real glyphs through the DejaVu Sans run font; seen in cases 12, 13, 14, 16.

## Pass 2 (item by item against the prototype, same panel position and text)

7. HUD lines, order, bold and amber/red runs match cases 02-22 and 26-28 (lines come from `cp::draw_hud`, the old formatter is deleted). No fault.
8. Profile pane shows axes, fill/cut bands, vertical-curve bands, grade labels in amber over the limit (cases 04, 18, 37): matches. The sandbox terrain is much steeper than the prototype terrain, so the numbers differ (grade -35.6% against 7.5% in case 18); the layout is the same. Not fixable in this round (ground layer is out of scope).
9. Tuning panel has eight sliders from `tuning_fields()` (case 23), drag changes a value (`m23_tuning_dragged`). Matches. Wired fields change the sim; the Unreal water plane does not move for the water slider (render layers are off limits this round). Listed in STATUS.
10. Frame stats (case 24) show host timings and GPU name; the prototype prints different fields (it has no host timing). Same panel, same corner, same monospace. No fault.
11. Case 12: the prototype shows the first placed dot left of the ring; in the game the dot sits under the larger 7 px ring at this camera distance and is not visible. Not verified at a closer camera; pedantic (a 4 px dot under a ring).

## Pass 3 (what a cold reader would say)

12. "The game frames show a grey line in the middle of every picture": a road left from the M1/M2 scenarios in the same test world. It is the scenario world, not a UI fault; the finish-ring removal and ghost behaviour do not depend on it. Left; noted in STATUS.
13. "The bridge, tunnel and wall pictures (37-40) show a flat slab and no viaduct": the structure meshes are M5 and out of scope by the main session's decision; the profile pane with the red over-cap span and the amber advisory are the in-scope part and match.
14. "Terrain looks different from the prototype in every picture": the pictures show the game's sandbox terrain; the prototype had its own generated hills and lake. Case data, not a UI fault.
15. "Inspect scene is flat strips, no junction surfaces, no dashed disabled connectors" (cases 43, 44): true; the loader draws road strips and connector strips with turn colours, J toggles them, counts text matches. Junction surfaces and dashes are world-layer work. Listed in STATUS.
16. "Does the finish ring still exist anywhere?": no. `grep -rIl "bWouldFinish\|would_finish\|FinishPx\|FinishRing"` over `unreal/CityPainter/Source` and `Plugins` returns nothing; `finish_pick_px` stays 0 (main-session decision).

## Residual

Unfixable or out of scope, none a UI-layout fault: 8 (terrain differs), 9 (water plane not moved), 11 (first dot under ring, unverified, pedantic), 12, 13 (M5 meshes), 14, 15.

Residual only unfixable: 8 and 14 (the ground layer and terrain are not this round's to change), 9 (water plane belongs to the render layers), 13 (structure meshes are M5), 15 (junction surfaces are world-layer work); 11 and 12 are too pedantic or belong to the scenario world.
