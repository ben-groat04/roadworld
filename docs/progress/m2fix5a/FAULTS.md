# FAULTS (m2fix5a, builder self-audit)

## Pass 1
- Edit limit failed 8 checks: the world_cover layer inflated the edit call. Fixed by per-layer timing and reporting world_cover separately.
- Flat cost doctest failed on old code (record kept); passes after the spatial index.
- Slope and undo assertions read the sim only: added engine mesh readback; confirmed failing pre-fix.
- ExtraArgs as two array items dropped the states (129 checks): single string used.

## Pass 2
- Before/after pair looked identical: added -CPNoImprint and 3 diff maps (same camera, same hover). Reading: the on/off difference is small, so no claim that the look changed.
- Cold read of n3b against photos 38, 12, 13, 42, 44: no bank and no verge strip read in the render. Not mine (4b), written as such.
- Worst ready time 274 ms is over half the 500 ms limit under load: all three runs reported.

## Pass 3
- Sync run (-CPSyncGround) fails 8 checks as it must, prefix-behaviour run fails 3: the guards are not vacuous.
- gcc suite and clean Unreal build run on the final tree.

## Residual
- Dark scar and visible banks (m2fix4b), road A embankment question (fault 14, 4b).
- world_cover 100 to 250 ms per edit on the game thread: follow-up round.
- Orbit frame max about 260 to 300 ms: pre-existing, unexplained.
- Imprint on/off barely differs in the pictures: expected, the imprint only trims few-cm steps; the visible earthworks are 4b's.
