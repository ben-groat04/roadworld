# FAULTS: roundabout5 (builder's own list)

## Pass 1 (first traced-kerb render vs aerial 64, 68, 69)
1. Kerb stations over 1.0 m on N, SW, SE, NW. Fixed: traced kerb tables and offline corner fit.
2. Islands road coloured. Fixed: paving surface, kerb face, bollard.
3. Central island flat dark disc. Fixed: grass, kerb, mound (tone still off, see Residual).
4. Pavement outer edge teeth. Fixed: offset along the kerb normal.

## Pass 2 (junction mesh and marks)
5. Marks sunk up to 6.4 mm into the junction mesh. Fixed: adaptive junction refinement; the first version cost 784k triangles on the interchange, replaced by a local one (111k).
6. Seam crack after refining trim lines. Fixed: edges on trim lines never split.
7. LOD monotonicity failed. Fixed: refine target tied to the chord tolerance.
8. Crossing slabs broke the kerb-vertex test. Fixed: slabs moved to the tactile paving surface.

## Pass 3 (final renders A_N, A_W, C1_whole, E_S_27m, E_S_37m)
9. Slabs the same tan as the footway. Left.
10. Hook stroke by the give-way arc W/S. Left (identified as give_way_ring plus warning_low, not shown wrong by the photo).
11. Hairline trim seams in top-down. Left.

## Residual
- Central island tone, slab tone, hook stroke, hairline seams, island outline 0.6-0.95 m against the audit's 0.5 (reason b in STATUS).
- Class 2 ring, classes 1 and 4: next round.
