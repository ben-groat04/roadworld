# Faults (round 12), own self-audit

Method: three passes. Every composite (12), every render named in INDEX and all nine sheets were opened; photos 46, 05, 03, 55, 53, 04, 98, 94, 50, 51, 28, 38, 29, 26 and the technical drawings 01 to 06 opened as images. The viewer (prototypes/mesh-view) changed in pass 3, so the renders and composites were regenerated after it.

## Pass 1 (before the rail, channel, hard-strip, rock-face and sheet fixes)
1. Walls and rails ran past the end plane (r11 audit 1): fixed in sim_core (decay window shortened, wall runs end at the plane plus a headwall); the new test "grading case 3: no wall, headwall or wing runs past a free road end plane ..." measures the along-road distance of every wall point past each end plane.
2. Case 1 walls 3.1 to 5.9 m (r11 audit 4): fixed: wall_max_height 3 m, wall_batter 1.75 soil bank above, sheet s4b shows 2.9 to 3.0 m.
3. Rock face 23 to 29 m behind a catchment shelf and parapet (r11 audit 3): face now 10 to 18 m (s4 profile sheet), springing from the roadside strip, no shelf.
4. No rail, no channel (r11 audit 9): rail on every wall top over a drop of 2 m or more and on every shared wall; foot channel on the road side of a shared wall (photos 94, 50).
5. Tarmac beyond the edge lines (r11 audit 11): hard strip 1.0 m to 0.5 m (drawing 04, photos), formation 14.3 m to 13.3 m.
6. Sheet labels contradicted the raster (r11 audit 15): labels read the raster, rock-face crest and toe on the profile sheet.

## Pass 2 (after those fixes, on the new composites)
1. Wall and rock facing read as brown mud (case1_street_vs46, case2_street_vs04). Fixed in pass 3 (viewer).
2. Case 2 road end stops on a square edge with a flat pad (case2_end_vs94) and the case 3 roads the same (case3_end_vs55). NOT fixed: see Residual 2.
3. Case 3 lower road wall ends in a short fin / stub at the end plane (case3_end_vs55, a wing shared by both roads). NOT fixed; bounded by the end-plane test.
4. Case 2 downhill wall 5.2 to 9.4 m (s4 profile sheet, right side): taller than any photo. Cause: the road is at grade on a cut shelf and no viaduct is chosen while a wall up to wall_cap 12 m can carry it (the main-session ruling). Not changed.
5. Free-end fill 1161 and 1144 m3 (adjacent_levels, embankment_end) is still large: it is the ground the end window carries to the natural slope on a 0.4 hill, not a wall wedge.
6. Crease: tight_curve_high_fill ridge was fixed in geometry (limit 0.3 for every case, no per-case limit).

## Pass 3 (final, on the regenerated renders)
1. Wall facing is now a coursed gabion tile (1.0 m x 0.5 m cages, dark stone) and rock is a dark jointed grey tile with fissures and lichen: both read as stone in the street composites, no longer brown mud. Procedural, viewer side only; the Unreal wall_facing mapping is still open (no Unreal build this round).
2. Rock crest line steps at every 2 m station (s4 aerial): the staircase edge is in the crest geometry (plan ribbon per station), not a viewer artefact. Not fixed.
3. Rock face has no netting, no vegetation, no overburden bench above; photos 04/98 show netting and growth. Not fixed (bench: BLOCKED).
4. Hillside and road are one olive plane (world_cover, queued in QUEUE.md).
5. Composite labels print "render (after)" twice (label text only).

## Residual
1. Overburden bench (TDOT 05, at least 3 m): NOT built. BLOCKED in STATUS: a section topology change between 2 m stations cannot be blended without creases of 0.4 to 1.5 against the 0.3 limit.
2. Free road ends: square stop with a flat formation pad past the last tarmac; stub fin at the case 3 end. Tried: decay window, end taper; not replaced by a designed end (cap, kerb return): no photo of a road ending exists, and a designed cap needs a junction-type object.
3. Wall ends are smooth rakes at 0.5 m per m (not stepped courses as in photo 03).
4. Viaduct: no scene chooses one (a cut shelf or a wall up to 12 m always carries the road), so fault 8 (fascia depth, spans) is unchanged and untested in pictures.
5. Case 2 downhill wall 9.4 m, above every photo (the decision above).
6. Rock crest stairs (Pass 3 item 2); rock face without netting.
7. Tunables: 6 added, 7 deleted, 12 needed by the two-per-added rule; shortfall 5 (STATUS).
8. End-plane test was not shown to fail on r11 geometry (no r11 build was made); median_flat checks 0 samples on these scenes.
9. Unreal side not built or mapped (brief: no Unreal build).
