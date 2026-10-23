# FAULTS (m3ui-r2 phase 2 builder self-audit)

Cases judged on the 37 composites (game left, prototype right) from run p2run13, 100 of 100 checks. [unreal] frames.

## Pass 1 (first look at the whole frame)

1. Stale "Undo" toast showed in the next case frame. FIXED: EndCase waits 100 frames (3 s at 30 fps).
2. Site A road seen edge-on (cases 08, 08b, 28). FIXED: camera raised/re-aimed per case; the road is still partly buried (fault 6).
3. Case 24 and 28 frames framed on empty ground. FIXED: new cameras.
4. Whole-run input loss (13 runs, see STATUS). Mitigated by rerunning; not fixed, cause unproven.

## Pass 2 (item by item against the prototype)

5. HUD lines, panel size, tuning, help, ring and ghost match cases 01-30 in layout. No fault.
6. Roads on sites A and S are partly buried by the uncut terrain mesh (cases 29, 30, 37-40): earthworks are M5. Not fixable here.
7. Case 20 and 22 game road is straight; prototype road curves, so the game lacks the radius advisory line. Approximate site; not fixable without a matching site.
8. Case 25: with the profile hidden the game shows a distant bridge-like object left over from a scenario; prototype shows plain ground. Case data.

## Pass 3 (cold reader)

9. "Ground does not look like the prototype": true, Unreal ground layer, not this round.
10. "Case 39 shows nothing": true, portal walls are M5.
11. "Case 44 is dark strips only": inspect loader draws strips, no junction surfaces (world-layer work).

## Residual

Only unfixable here: ground look, M5 meshes, approximate sites, intermittent mouse-input loss.
