# FAULTS: roundabout round 4 (builder's own list)

## Pass 1 (after the first photo-traced render, ovr2_whole / K1_whole_64, compared item by item with aerial 64)
1. The ring was 6.5 m kerb to kerb: the photo's is 8.4 m (island kerb R 16.4, give-way line R 25.0). Every earlier round had misread it. Fixed: ring type 8.4 m, small-ring type kept at 6.5 m below R 12.
2. Corners next to close arms squeezed to 3.5-4.4 m radius, a visible kink in the exit kerb (NW). Cause: the ring edge's trim was half the edge for both ends. Fixed: ends share the edge by need (`ring_trim_cap`); every fillet now 100 % of the radius asked.
3. Islands were one class size; photo islands are N 7.9 x 15, E 5.3 x 9, S 4.5 x 9, W 6.9 x 11 m. Fixed in the fixture by a per-arm island override (`splitter_island`, the player's resize) and a class default at the mean.
4. Lane beside the island is narrower at the nose (mean 7.9 -> 6.3 m): added entry/exit tip widths. Photo single arms differ by up to 4 m: not reproducible by a class value.
5. Ring lane line was drawn on the ring node reference line, not mid-carriageway (0.75-1 m off centre): fixed.
6. Entry lane line stopped after two dashes: the photo has three over 15 m. Fixed (1.8 lane threshold, 17 m).

## Pass 2 (all four arms of 64 and the class-2 fixture against 65, 66, 70-73)
7. Island top was pale paving, lighter than the road: now road surface with kerb-stone edge, buff tactile slabs across the refuge.
8. Small-ring class had square bars and no arrows; photos 70-72 have diagonal bars and 72/66 arrows: class data `bar_angle_deg`, `wedge_length_m`, `entry_arrows`.
9. Footway band brown after the viewer tint: lightened (0xf4ead2).

## Pass 3 (final renders, K1, K2, K3)
10. Tactile slabs are small and still darker than the photo's buff strips; arrows are narrow. Left (see residual).

## Residual (honest)
- R1 Kerb outline vs trace: mean 0.3-0.55 m, worst 1.5 m, 12 % bound of stations over 1.0 m; the brief's 1.0 m at every station is NOT met (N arm entry kerb y 38-46, S arm entry kerb near the ring, because the photo arm bends against its island axis).
- R2 Lane width beside the island: 0.5 m at 3 stations NOT met; 21 of 24 within 0.8 m, worst 1.4 m (S entry), W entry 1.2 m. The corner fillet decides that kerb near the ring.
- R3 Only aerial 64 has a kerb trace. 65/66 arms are two-lane flared roads (not one lane each way): their islands, hatch and arrows are measured, their kerbs are not traced. Classes 1 and 4 have no photo.
- R4 Footways "only where the photos show them": colour fixed, side-by-side per-arm footway choice is not done (road types fix both sides; `b_road_verge` exists).
- R5 Chevron-painted central kerb of aerial 65 and the 66 ghost-island box not built.
- R6 Street furniture (chevron boards, bollards, signs, columns): owned by the road-content round.
- R7 K3 deflection: the kerb curves into the ring and the entry runs a smooth arc (K3_eye_90_91), but no furniture, so it reads thinner than street 90-93.
