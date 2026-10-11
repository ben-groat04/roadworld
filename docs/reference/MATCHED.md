# Matched reference set for junction work (11 Oct 2026)

Private, gitignored (docs/reference). Built after the owner's "it isn't even getting relevant ref images!!!".
Relevant = UK or Ireland, same junction type and size class as our render case, markings legible, viewpoint reproducible by a render camera.

## Read this first: gaps and limits

- FEWER THAN 3 relevant photos: **B3 driver's-eye (ghost island): 1** (gsv 180306, and it is a dual-carriageway gap, not a minor-road ghost island). **C2 merge taper, top-down: 0 verified** (see C). **C1 diverge: 2 verified + 1 whose direction is unverified.** **D (parking bays beside a junction), top-down: 0 with painted bays legible** (3 files show kerbside parked cars at a junction mouth, no bay markings visible); **D street level: 0**.
- Where the A3 driver's-eye shots (street/90-93, KartaView dashcam) are worn paint with no hatching; the one with hatching is gsv 175143 (Google Street View screenshot that was already in the folder, not a new download).
- Ground scale of the 12.5 cm orthophotos: image requested as a British National Grid box at 0.125 m/px, so 8 px per metre; a UK lane is about 3.2 to 3.65 m = 26 to 29 px. Measurements below are by eye from the images (+/- 15 %), not surveyed.
- Centre coordinates are WGS84 to OSGB36 by Helmert + transverse Mercator (about 5 m accuracy), taken from OpenStreetMap geometry (Overpass). Imagery date: the service gives none (leaf-on, long shadows: summer, flown 2021 to 2025 per the service name "Current"); no licence text in the service, so private reference use only.
- Not opened as full-resolution single images: the existing aerial 01-59 and street 01-89 and gsv files in table 2 were opened as contact-sheet thumbnails (400 px); that is enough to classify type/country/scale but not to measure. Street 83-89 are not in street/INDEX.md (added by someone else); classified by thumbnail only. The existing street files 41-82 are earthworks, walls and vegetation; I looked at them on sheets and none shows a junction.
- KartaView licence (CC BY-SA 4.0) is the site's stated licence for all images; the API gives no per-image licence field. Source: KartaView API `https://api.openstreetcam.org/1.0/list/nearby-photos/`, user `leoaye`.
- Not fetched/finished: KartaView driver's-eye for T-junctions, ghost islands and slips (the API timed out repeatedly after the first batches; the Geograph and Commons keyword searches returned almost nothing usable: Geograph search is behind Cloudflare and its feed returns 15 loosely-matching hits per query, Commons search is AND-only). Those cases rely on the existing Google Street View screenshots.

## Table 1: new files (all opened and looked at)

Camera notes assume a 60 degree vertical FOV for a vertical (nadir) camera: height = footprint x 0.87. Lane = 3.2 m.

### Case A: 4-arm single-lane roundabout, kerbed splitter islands

| file | case/view | location | scale / view | what is legible | render camera to match |
|---|---|---|---|---|---|
| aerial/64_oxon_ortho_bloxham_a361_roundabout_whole_12cm.png | A2 whole roundabout | A361 Bloxham Road roundabout, Banbury (52.04518, -1.35642) | 130 m square, 8 px/m | Four arms; central grass island about 33 m across (ring outer about 44 m, nearly our 40 m); one-lane ring about 2 lanes wide; pale kerbed triangular splitters about 14 m long (about 4.4 lanes) x 8 m base with hatched/pale paving ends; give-way dashes (about 1 m dash, 1 m gap, 2 per entry); edge lines continuous; white dashes across entries. Clean new paint, little traffic | nadir camera 113 m up (130 m footprint), island centred |
| aerial/65_oxon_ortho_winterbrook_wallingford_roundabout_whole_12cm.png | A2 | Winterbrook, Wallingford (51.58823, -1.13079) | 130 m, 8 px/m | Four arms plus a short fifth stub top; central island about 23 m with chevron-painted white/black kerb ring (circulating carriageway about 5 m = 1.5 lanes, outer about 33 m: smaller than ours); entry give-way dashes; hatched wedges SW and SE; lane lines on ring | nadir 113 m |
| aerial/66_oxon_ortho_bloxham_north_roundabout_whole_12cm.png | A2 | A361 Bloxham Road, Banbury, 280 m north of 64 (52.04766, -1.35417) | 130 m | Island about 21 m, outer about 37.5 m (close to ours); ring dashes (lane lines in ring), 4 arms, hatched splitters with arrows on NE and S arms, give-way dashes; construction site on one side and one lorry on S arm (drop S arm from use) | nadir 113 m |
| aerial/67_oxon_ortho_bicester_catalyst_roundabout_whole_12cm.png | A2 (weakest) | Catalyst Bicester (51.88554, -1.16777) | 130 m | Four arms, island about 22 m, outer about 36 m; hazy, low contrast: markings (dashes, hatching at SW and SE) readable but faint | nadir 113 m; use only for layout |
| aerial/68_oxon_ortho_bloxham_a361_arm_N_50m.png | A1 one arm | crop of 64, box (320,100)-(720,500) | 50 m, 8 px/m | North arm: kerbed triangle splitter about 14 m x 8 m with pale-paved tip, centre line stopping at island, give-way dash line (about 1 m dash, 1 m gap) at the ring, no hatching | nadir 43 m, arm axis vertical, frame 50 m |
| aerial/69_oxon_ortho_bloxham_a361_arm_W_50m.png | A1 | crop of 64, box (90,450)-(490,850) | 50 m | West arm: same triangle splitter, double-dash give-way, centre dashes, edge lines, a kerbed bellmouth on the outside | nadir 43 m |
| aerial/70_oxon_ortho_winterbrook_arm_SW_50m.png | A1 | crop of 65, box (130,450)-(530,850) | 50 m | SW arm: hatched wedge (diagonal bars about 2 m apart) between the lanes, white give-way dashes, kerbed splitter | nadir 43 m |
| aerial/71_oxon_ortho_winterbrook_arm_SE_50m.png | A1 | crop of 65, box (480,440)-(880,840) | 50 m | SE arm: hatched triangle (about 15 m long), centre/edge lines, give-way dashes, island kerb | nadir 43 m |
| aerial/72_oxon_ortho_bloxham_north_arm_NE_50m.png | A1 (best) | crop of 66, box (460,240)-(860,640) | 50 m | NE arm: kerbed splitter island with hatching (bar spacing about 2 m), direction arrows, double give-way dashes, ring dashes (about 1 m on 3 m cycle) | nadir 43 m |
| aerial/73_oxon_ortho_bloxham_north_arm_W_50m.png | A1 | crop of 66, box (130,230)-(530,630) | 50 m | W arm: smaller kerbed island, give-way dashes, ring dashes | nadir 43 m |
| street/90_kartaview_banbury_roundabout_approach1_37m.jpg | A3 driver's eye | roundabout at 52.0798, -1.3469 (Banbury), photo 2021-04-14 | dashcam, about 1.2 m eye height, about 37 m from the island, windscreen reflections at the bottom | kerbed splitter island with dark kerb, give-way dash line faint, left-hand kerb and chevron sign; worn paint, no hatching | eye camera 1.2 m high, 70 degree FOV, 37 m before the give-way line, looking at the island centre, horizon at 40 % from top |
| street/91_kartaview_banbury_roundabout_approach1_27m.jpg | A3 | same, 27 m | same | island closer, hatching absent, dashes faint | same camera at 27 m |
| street/92_kartaview_banbury_roundabout_approach2_48m.jpg | A3 | same roundabout, other approach, 2021-04-07 | same | long kerbed island (about 10 m), pedestrian posts, bollards | camera 48 m back |
| street/93_kartaview_banbury_roundabout_approach2_39m.jpg | A3 | same | same | same as 92 closer | 39 m back |
| gsv/Screenshot 2026-10-10 175143.png (existing) | A3 best | Thetford Road roundabout, Watton, Norfolk (A1075), Apr 2026 | street level, GSV | kerbed splitter, painted hatched area with two chevrons-in-border bars, give-way line, chevron signs on the island | eye camera 1.6 m, 80 degree FOV |
| gsv/Screenshot 2026-10-10 180326.png (existing) | A3 | A40 Wales, roundabout approach | street | splitter island, hatching boundary, give-way line | eye camera |

Count: A1 6, A2 4 (one weak), A3 4 dashcam + 2 GSV (hatching only in the GSV ones).

### Case B: plain priority T-junction, two-lane main road, minor road with give-way

| file | case/view | location | scale | what is legible | render camera |
|---|---|---|---|---|---|
| aerial/77_oxon_ortho_tjunction_rural_t15_12cm.png | B1 | B4100 / unclassified lane, near Chesterton (51.9531, -1.1917) | 70 m, 8 px/m | Main road about 6.5 to 7 m (2 lanes), dashed centre, solid-edge lines, small kerbless minor, give-way triangle about 2 m past the dashed line, give-way double dashes about 1.5 m, no island | nadir 61 m or oblique 45 m up looking along the main road |
| aerial/78_oxon_ortho_tjunction_triangle_t16_12cm.png | B1 | A4095 at Avonbury, Bicester (51.90997, -1.17112) | 70 m | Wide splayed mouth, give-way triangle legible, dashed line across mouth, no island | same |
| aerial/79_oxon_ortho_tjunction_triangle_t36_12cm.png | B1 | A4095, Bicester (51.90897, -1.17250) | 70 m | Same type, triangle and line, minor with field entrance | same |
| aerial/80_oxon_ortho_tjunction_rural_hatched_edge_t8_12cm.png | B1 | B4100 (51.93083, -1.16673) | 70 m | Rural T, white-bar boundary hatching along main edge (box marks), give-way line and triangle | same |
| aerial/81_oxon_ortho_tjunction_rural_t7_12cm.png | B1 | A361 (52.01002, -1.38567) | 70 m | Rural T, give-way line with triangle, hatched centre ahead of the junction (ghost-like) on the main road, shadow at the right | same |
| aerial/82_oxon_ortho_tjunction_ghost_hatch_t17_12cm.png | B3 top-down | B4100 / Mill Lane (52.00332, -1.27616) | 70 m | Ghost-island right-turn: hatched island with edge lines, turn pocket, give-way triangle | nadir 61 m |
| aerial/83_oxon_ortho_tjunction_ghost_hatch_t18_12cm.png | B3 | B430 (51.92601, -1.21927) | 70 m | Hatched island with edge lines on the main road at the junction, minor joins left, give-way marked | nadir 61 m |
| aerial/84_oxon_ortho_tjunction_ghost_hatch_t19_12cm.png | B3 (best) | B4100 (51.95838, -1.20356) | 70 m | Long hatched ghost island (about 20 m) at a wide junction with a lay-by, hatch bar spacing about 1.5 m, 45 degree bars | nadir 61 m |
| aerial/85_oxon_ortho_tjunction_ghost_hatch_t23_12cm.png | B3 | B4100 The Hill (51.97739, -1.23509) | 70 m | Hatched central island and turn lane, minor on left, triangle | nadir 61 m |
| street/26_junction-t-minor-double-dash-give-way.jpg (existing) | B2 driver's eye | UK minor road T | street | double-dash give-way, centre dashes (relevant) | eye 1.6 m |
| gsv/Screenshot 2026-10-10 180248.png (existing) | B2 | A40 Wales, minor road approach, Aug 2024 | street | give-way triangle, dashed line, hatched edge | eye 1.6 m |
| gsv/Screenshot 2026-10-10 180653.png (existing) | B2 | A803 Auchenreoch Scotland, May 2026 | street | double dash give-way across mouth | eye 1.6 m |
| gsv/Screenshot 2026-10-10 180306.png (existing) | B3 driver's eye (weak) | A40 Wales, hatched wedge at a junction gap, Aug 2024 | street | hatched wedge with solid boundary, centre line, give-way | eye 1.6 m |

Count: B1 5, B2 3 (all existing files), B3 top-down 4, B3 driver's eye 1 (weak: it is a dual-carriageway gap).

### Case C: dual carriageway or motorway slips

| file | case/view | location | scale | what is legible | render camera |
|---|---|---|---|---|---|
| aerial/74_oxon_ortho_a34_hinksey_slip_diverge_nose_12cm.png | C1 diverge nose | A34 Hinksey Hill, northbound left slip (51.7541, -1.2969) | 80 m, 8 px/m | Nose with chevron gore (chevron spacing about 3 m, bars about 0.5 m wide), solid boundary lines both sides, slip lane about 1 lane, direction arrows on the slip; direction verified by OSM one-way geometry and arrows | nadir 70 m, nose in lower third, road axis vertical |
| aerial/75_oxon_ortho_a34_botley_slip_diverge_taper_12cm.png | C1 | A34 Botley, link start (about 51.7915, -1.2886) | 100 m | Lane drop with dashed line and a solid hatched diagonal strip along the slip edge (UK pre-diverge hatching), no chevron nose in frame; verified: OSM link starts here | nadir 87 m |
| aerial/76_oxon_ortho_m40_j8_chevron_gore_12cm.png | C1 (direction unverified) | M40 near Waterstock (51.73859, -1.09387) | 120 m | Two chevron gores (about 25 m long, 3.5 m wide), dark resurfaced strip, 3 + 3 lane motorway: larger than our 2-lane case | nadir 104 m |
| street/33_dual-slip-road-ladder-chevron.jpg (existing) | C3 | UK dual carriageway slip, from bridge | elevated | ladder hatching and chevrons visible, whole nose | eye 6 m high |
| gsv/Screenshot 2026-10-10 175749.png (existing) | C3 diverge | M25 Iver (Jul 2025) | street | diverge with ladder hatching right of the lane, solid edge line | eye 1.6 m |
| gsv/Screenshot 2026-10-10 175655.png (existing) | C3 | Epping, M25 Oct 2022 | street | slip diverge with hatching | eye 1.6 m |

C2 (merge taper, top-down): NONE verified. I looked at M40 J11 end (a slip merging at about 52.0711, -1.3116) and the A34 Botley link end: the first has a plain slip alongside with no legible merge marking, the second is mixed with a roundabout. Count: C1 2 verified plus 1; C2 0; C3 3 (diverge-type only, 2 are existing GSV screenshots and 1 is the existing street photo).

### Case D: on-street parking beside a junction

| file | case/view | location | what is legible | verdict |
|---|---|---|---|---|
| aerial/86_oxon_ortho_oxford_kerb_parking_junction_p14_12cm.png | D1 top-down | St Andrew's Road, Headington, Oxford (51.7644, -1.2113), 80 m | cars parked along both kerbs up to a junction mouth, double yellow stops visible at the corner | shows where parked cars end at the junction; no painted bays |
| aerial/87_oxon_ortho_oxford_kerb_parking_junction_p17_12cm.png | D1 | Nelson Street, Jericho, Oxford (51.7570, -1.2677) | terrace street, parked cars along kerb, T junction | same |
| aerial/88_oxon_ortho_oxford_kerb_parking_junction_p15_12cm.png | D1 | Osney Lane, Oxford (51.7506, -1.2704) | parked cars near a junction | same |

D: 3 top-down files, none with legible painted bays (UK kerbside parking is mostly unmarked); D street level: nothing matching found. Say plainly: not met.

## Table 2: existing files, classified (opened as 400 px contact-sheet thumbnails unless noted)

### aerial 01-63

| file | use |
|---|---|
| 01-08 | not usable for junction comparison: airliner/light-aircraft obliques over motorways and interchanges (04, 05, 07 show roundabouts, markings illegible at 150 m+) |
| 09 | A2 only as an oblique layout (single-lane 4-arm roundabout, island and hatched approaches visible but small); markings too small for A1 |
| 10-14 | not usable: oblique, altitude 150 m+, markings illegible (12, 13 hazy) |
| 15 | B1 weak: T-junction with triangular island in a leafy suburb, oblique, markings thin; layout only |
| 16, 17 | not usable: village streets at 250 to 300 m, no readable markings |
| 18-25 | not usable: dual carriageway/countryside/bridge/haze wide views |
| 26-31 | not usable: earthworks, tunnels, walls (26-28 UK, 29, 30 Austria/NL) |
| 32-34 | not usable: Canada, right-hand traffic |
| 35 | C-layout only: Habrough A160/A180 UK slip/merge tapers from 100 m oblique portrait; chevrons not legible |
| 36-39 | not usable: Netherlands, Czechia, Japan, Germany (RHT or non-UK markings); 39 chevron gore is German |
| 40, 41, 42, 43, 44 | not usable: Iceland, Poland, France, Canada, Finland (RHT) |
| 45 | not usable: Finland (arrows and double yellow, RHT) |
| 46-59 | not usable: 1 m/px countryside orthophotos, no junction detail |
| 60 | A2 (large): Wolvercote A34/A40 oval multi-lane roundabout, 200 m at 8 px/m; wrong size and lane count for our 1-lane 40 m roundabout; usable for ring spiral marking only |
| 61 | A2 (suburban single-lane, painted ring island, ladder/chevron hatching, 4 arms): relevant (opened earlier by the previous round; not re-measured here) |
| 62 | not usable for our cases: A34 slip arms at Marcham, big, mixed |
| 63 | A1: Cutteslowe south arm, 64 m at native res, splitter island + hatched wedge + give-way dashes: relevant |

I did not open 60-63 at full resolution this time (looked at 60 on the contact sheet; 61-63 classified from the INDEX text and the earlier compare images).

### street 01-89

| file | use |
|---|---|
| 01-25 | not usable for junction comparison: walls, cuttings, bridges, tunnels, surface wear, zebra crossings (24, 25: crossings, not junction mouths) |
| 26 | B2: relevant (T minor road, double-dash give-way) |
| 27 | not usable: mini-roundabout in a village, wrong type |
| 28 | A3 weak: roundabout splitter island from an elevated view with kerbed island and hatching; elevated, not driver's eye |
| 29 | not usable: signalised crossroads with box junction |
| 30 | A3 weak: roundabout approach with zigzag/arrows, approach is signalised/town; hatched markings visible |
| 31, 32 | not usable: dual carriageway central reservation, lighting |
| 33 | C3: relevant (slip road with ladder chevron) |
| 34 | not usable: wet urban signalised junction |
| 35-37 | not usable: rural lanes, B-road, single-track |
| 38-82 | not usable: chalk cuttings, embankments, walls, hedges, verges; 62 shows kerb-parked cars beside a hedge (not a junction) |
| 83-86 | not usable: dual carriageway verges and barrier views, no junction markings |
| 87-89 | not usable: roundabout central island trees seen from the ring edge, no marking legible (89 shows give-way + footway only) |
| 90-93 | new, see table 1 |

### gsv screenshots (12 files, all opened)

| file | use |
|---|---|
| 174828 | not usable: A20 Dover straight road, no junction |
| 175023 | not usable: Stow Bedon Road lane |
| 175143 | A3: relevant (Watton roundabout approach) |
| 175655 | C3: Epping slip diverge with hatching |
| 175749 | C3: Iver M25 slip diverge ladder hatching, relevant |
| 175937 | not usable: A49 straight rural road |
| 180248 | B2: A40 minor road T approach, relevant |
| 180306 | B3 driver's eye (weak): hatched wedge and solid boundary at a dual-carriageway gap |
| 180326 | A3: A40 roundabout approach with hatching and give-way, relevant |
| 180402 | not usable: Wymondham bypass dual carriageway, no junction |
| 180456 | not usable: Glasgow M8 from above, wrong scale |
| 180653 | B2: A803 Scotland T, relevant |

Note: GSV screenshots are the owner's earlier saves; I did not download any Google imagery.
