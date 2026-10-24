# FAULTS m3ui-r3b
## Pass 1
No render exists, so no cold read of frames was possible. Faults known from code and the audit: structure surfaces use the MI_Kerb stand-in, so bridges, tunnels and walls would look like kerbs. The c28 road reads luminance 104 against about 34 in prototype 27.
## Pass 2
The checker slab cause is unconfirmed, the black comb beside the S road is not found, and the water slider does not rebuild the water plane or ground. World_cover vegetation is registered but not rendered, so ground look comes from region data only.
## Pass 3
Edit tool, junction pads (c43/c44) and structures have never been seen in a game frame. The playtest has no scripted states for cases 31-44 and its road tests are weak (no luminance or edge-line pixel check).
## Residual
Everything above is fixable once the lane is free. Residual only unfixable: none of the items, since each needs only an Unreal run that the held lane prevented, not a design change.
