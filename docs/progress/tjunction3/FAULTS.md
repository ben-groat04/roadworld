# FAULTS (own fault list, tjunction3 round)

Cameras: each case at the framing of its photo (8 px per metre, 560 px, main road at the photo's angle, node placed by eye: gen.mjs `--node_px`); skews at 12 px/m. Composites in docs/reference/_compare/tjunction3/ (render | photo | before = tjunction2 build, same camera).

## Pass 1 (first renders after the fault 1, hard strip and per-corner fixes: composites c77, c78, c79, c80, c81, c89, c90, c91)
Faults I found that are NOT in the brief or the audit lists:
1. 80: the photo's "hatched" marking is the CENTRE of the main road (two broken lines 1.9 m apart with three diagonal bars per 7.3 m mark), not an edge strip as the audit and MATCHED.md say (rectified crops c80_a/c80_b in the scratch folder: the boxes sit at 55 % of the road width from the edge, between the lane edge lines). Built as a centre style (see Pass 2).
2. 89 and 91: the main roads in those photos have no edge lines and (91) no centre line; I rendered them with a_road_rural, so my own render added edge lines the photo does not have. Fixed in the case script: b_road_rural.
3. 79 render: radii 16/11 were the wrong way round (the big sweep is on the lower-left, the -main side).
4. The lane-onto-A corner default (7 m) rested on aerial/89 alone; photos 91 and 90 give mouths of about 22 and 31 m, mean 24 m (render gave 17.5). Default now 10 m.
5. The minor-road centre line stub at 60/45 degrees: one 10.8 m solid mark after a 3 m gap (z60 render), where photos 77/80 show the 6 m / 3 m rhythm running on to the line.
6. Audit fault 1 reproduced first: rural arms of watton/brynich carried kerb strips floating 2.5 m off the asphalt (rb_watton.png right panel).
7. aerial files: 229 of 361 restored reference files were zero-filled; the 8 photos of this brief were re-downloaded/re-copied and decode fully (no blank rows).

## Pass 2 (after the fixes; composites c80, c89, c91, c94, rb_watton, rb_brynich, skews_sheet)
Fixed: 1 (ladder: new `rungs` line-style field, `ladder_centre` style, `rural_hatched` set, `a_road_rural_hatched` road type; plain dashes within 8 m of the mouth as in the photo), 2, 3, 4, 5 (stub marks fitted to the stub, 3.9 m marks at 3 m gaps for a 10.8 m stub: the rhythm is continuous), 6 (pavement bands, render_mesh snapping, splitter kerb lateral use the paved edge).
New faults found on the Pass 2 composites:
8. The give-way line on 91 runs 22 m along the main road in the photo, ours spans the 18 m mouth: the photo's mouth is larger (skewed 60 degree join). Mouth radius override only; not a rule fault.
9. Photo 90 is not a single-track lane: main road about 12 m wide with a solid centre line, minor about 8 m. Our country_lane (3.5 m) and a_road_rural (7.3 m) cannot match it; marks (full-mouth double dotted line, triangle) do.
10. Photo 81 main road has a third lane with arrows and a ghost pocket at the approach.
11. Urban render u1 (main_street + residential): give-way line 28 m wide over the parking zone and bay dividers (6 m bays, estimate): photos 86 and 87 (re-fetched, urban Oxford) show kerbside parking with no painted bays.

## Pass 3 (final code, composites c77 to c94, skews_sheet)
- Skews 90/60/45, both driving sides: line on the near edge from tangent to tangent, far edge unbroken, stub marks run to the line, no point inside a lane (skews_sheet.png).
- Nothing new that a passer-by would notice except the residual list below.

## Residual (cannot be fixed inside this round, and why)
R1 Photo 90's wide A road with solid centre line, and photo 81's third lane with arrows and ghost pocket: a different road layout (turn pocket / ghost island: the brief puts ghost islands out of this round). The arrows and the solid line in those photos follow from that lane layout, not from a plain T (audit items 11/12 read as "plain arrows", the photos show them only beside an extra lane).
R2 Minor roads in the photos curve and are 5 to 8 m wide; gen.mjs exports straight 6.4 m roads. Mouths are compared, not the curved approaches.
R3 Urban bay dividers (u1): estimate in region data (no photo; photos 86, 87 show none). Not touched: urban markings are outside this round, flagged for the owner.
R4 Wide mouths (79, 94, 96) need per-corner overrides; the default is the ordinary 22 to 24 m mouth of 77, 78, 80, 89, 91.
