# AUDIT: roundabout round 3 (fresh auditor, 23 Oct 2026)

Skipped or limited (first lines): road-marking-rules.md and the task file roundabout2.md were NOT opened (only a grep of MATCHED.md); aerial 65, 66, 68-73 and street 90-93 were seen only as panels inside the builder's composites, not stand-alone (aerial 64 refetch was opened stand-alone in the overlay); Unreal wrapper coverage of the new public header API (junction.h ArmFlare, region_pack.h size-class keys) was not checked. Lane widths on the render were scanned by pixel (edge lines); photo widths are eyeballed on the 8 px/m crop (+-0.5 m).

## First look (written before STATUS/FAULTS/COMPARE and before the Opus FIRST_LOOK.md)

Top 3 by how fast a passer-by notices (whole junction beside photo 64 in K1; arms beside 68, 69/73, 72/70/71; driver's eye beside 90-93):
1. The surround and the central island are an empty dark void, and every arm is the same straight radial arm outlined by a flat mid-grey footway band: it reads as a diagram of four identical arms, not a place. Photos: curved, offset arms, different island sizes per arm, grass island, buff footways. (Partly the road-only rule, partly R1/R5.)
2. Splitter islands are one identical flat pale-grey triangle on every arm (about 13 m x 7.4 m, matches only 64 north; 69 west is about 9 x 6 m, 66 arms 5-8 x 2-3 m, 65 arms tiny), much lighter than the road. Photos show paving close in tone to the asphalt with a buff tactile strip at the base.
3. Driver's eye (K3): a flat grey sheet, the island a faint pale triangle; no raised island, bollards, chevrons, signs, columns (owned by the road-content round, not a fault of this round); the entry does not visibly curve left round the island as in 90-93.

## Outline overlay (aerial 64 refetch at 8 px/m under render C1 at 50 %, ring centres aligned, shift -17/+7 px): docs/reference/_compare/roundabout3-audit/ov64.png

- Central island radius, ring width and outer ring kerb coincide with the photo within a few px (island r about 15.6 m, ring about 6.4 m).
- N arm: island tip, base and give-way arc fall within about 1 m of the photo island (tip y 230 vs 240, base 350 vs 345; width 7.5 vs 7 m). E arm island coincides with the photo's E island.
- Mouth width at the ring (N): about 28 m kerb to kerb in render, about 26 m in photo. Flare length: the W/E render kerbs start to widen 25-30 m from the ring; the photo E arm does so over about 30-37 m. So on 64 the arms are not longer or wider than the photo. I do not agree with the "trumpet, 3-4 lane widths" reading for 64; it fits 65/66/70/71 (tighter mouths) and is fault 3.
- Remaining differences: (a) the render's concave corner fillets are one shape on all four sides, the photo's differ per side, and 65/66 show a nearly circular outer kerb with short tight returns; (b) the render's band along both kerbs is a uniform 3-4 m mid-grey, the photo has pale narrow footways on some sides and grass/hedge directly beside the kerb on others; (c) the render's N arm is straight, the photo's bends left (player geometry, R5).

## Fault list (ranked)

1. Whole-junction impression: identical arms, empty void island and surround, flat grey footway band; no per-arm variation.
2. Island tone and detail: flat pale triangle much lighter than the road; no tactile/refuge strip at the base (64 N has a 2.4 m refuge strip with buff paving), no crossing paving.
3. Mouth and island size are one class for every arm. 65/66 (R 16-21 rings) and 69 W have shorter tighter returns and smaller islands (66: 2-3 m wide, 5-8 m long; 69: about 6 x 9 m). A ring of that size built with the class-2 arm gives a star shape. (R1; strict rule: fix.)
4. Entry deflection does not read in the driver's view (K3_eye_90, 91_92): in 90-93 the kerb curves into the ring on a tight radius; the render runs straight with a faint island. The test passes (>= 2.5 m) but the view does not show it.
5. Footway band: uniform mid-grey 3-4 m on both sides of every arm. Photos 64 N/68 and 73 show pale buff footways on both sides (reason b for round-2 item 14 holds for those), but 69 W top side, 70, 71 show grass/hedge beside the kerb. Colour pale buff; sides by photo.
6. Hatching: two bars on the N arm matches 68. Diagonal hatch / chevron boxes (65, 66, 70, 71, 72) and entry arrows (72, 66) are not built (R2); not excluded under (a) or (b).
7. Marking-surface test pinned at 3.2 cm on the interchange: a waiver of a mesh defect (render_mesh.cpp slip-ramp triangles exceed their own 2 cm chord tolerance by 1 cm). Fix the mesh or the marks; do not pin.
8. Merge prep (round-2 item 15) not done: only a trial merge. Conflicts in junction_geometry.cpp, markings.cpp, marking_rules.json remain (merger, after tjunction3).
9. Street furniture (chevron boards, bollards, signs, lamp columns): owned by the road-content round (main session decision), not a fault of this round.

## Owner item: lane width beside the island

Pixel scan of after/C2_arm_N_topdown.png (16 px/m), white-line x positions at rows 320 / 460 / 500: left lane (edge line to island) 91 / 94 / 100 px = 5.7 / 5.9 / 6.3 m; right lane 99 / 103 / 103 px = 6.2 / 6.4 / 6.4 m. Variation under 0.7 m along the island: steady, kerb smooth and convex. On this measurement the "wiggle of sudden widening" is fixed beside the island on the N arm; the carriageway opens into the ring past the island base, as in 64 N. Caveat: I measured the inset edge line, not the kerb, and only on the N arm (next builder item 8).

## Prior audit items check (round 2 list 1-15 + owner item)

1 widths: fixed (overlay mouth 28 vs 26 m). 2 radii: fixed (fillets match the overlay on 64 N). 3 deflection: partly (test yes; view K3 does not read: fault 4). 4 3-arm teeth: fixed per variants.png and test (not opened stand-alone). 5 apron: fixed per variants.png. 6 marking sink 5 mm: partly, interchange pinned (fault 7). 7 hatching: fixed for 64 N/68. 8 island length: builder's 15 m tip-to-ring is consistent with my overlay (13 m island plus refuge). 9 ring type: fixed (tests). 10 comments: not read. 11 table/MSVC/scene: fixed (own runs below). 12 driver's eye: grass bank seen, no stray triangle; furniture owned by the content round. 13 island base line: fixed. 14 footways: open (b), accepted for 64 N/73 only (fault 5). 15 merge prep: NOT fixed (fault 8). Owner item: fixed on my measurement.

## For the next builder (every fault an item)

1. Per-size-class island and mouth data for 65/66/69/70/71/73 as well as 64 (faults 1, 3), with a test per class from photo measurements.
2. Island surface tone close to the road with a buff tactile refuge strip at the base; pale kerb top; measured against 64/68 (fault 2).
3. Make the entry deflection read in the K3 driver's view (kerb curving left on a tight radius); add a 90-93 composite (fault 4).
4. Footway colour pale buff; sides per photo; none where photos show grass/hedge (fault 5).
5. Build diagonal hatch / chevron box and entry arrows for 65/66/70/71/72 (fault 6).
6. Fix the slip-ramp mesh so the interchange passes at 5 mm; remove the 3.2 cm pin (fault 7).
7. Merge prep with tjunction3 (fault 8). Street furniture: road-content round.
8. Measure the kerb itself (not the edge line) beside the island on all 4 arms at 3 stations; put the numbers in the test comment.

## Suite and checks

- gcc 16 clean Release Ninja build in scratch: ctest 1/1 passed (396 s), 3 compiler warnings. MSVC 19.51 clean VS18 Release: ctest 1/1 passed (299 s), 3 warnings. Per-case counts not captured (the known 2 failed assertions are the expected pier case). Build dirs deleted.
- Scene check `node tools/scene.mjs --check`: 20/21 (baseline no_bare_steps); git status clean afterwards.
- Wrappers: every one of the 35 sim_core/src/*.cpp has Unreal .../SimCore/Wrap_<name>.cpp; the branch adds no new .cpp.

## Test sources

- Island size/width band, give-way width, hatching bars, entry/exit width (6.4-7.6 / 5.5-7.2) and band variation <= 0.8 m: builder's photo 64 N/68 measurements (my overlay agrees for island and mouth; my scan gives 0.6 m). Only 64 N is the source: other classes unsourced.
- Smooth kerb (convex profile, no turn reversal): written owner rule, photos 64/68 qualitative. Corner fillets 14-19 / 22-28: builder's 64 N arcs and the round-2 audit's 25 m. Deflection >= 2.5 m: threshold from street 90-92 by the builder, not measured by me; it does not pin a fault but the view does not read.
- Region/ring-type tests: data and photo 64/65/66 radii. Marking surface: written rule; the 3.2 cm interchange pin is a waiver (fault 7).

## References opened: 13 of 13 photos (aerial 64 stand-alone; 65, 66, 68, 69, 70, 71, 72, 73 and street 90, 91, 92, 93 as composite panels), MATCHED.md by grep only. Not opened: road-marking-rules.md, roundabout2.md.

## Opus FIRST_LOOK.md (read after the list above)

Agreed: oversized islands on 65/66/69 (fault 3); entry deflection not reading in K3 (fault 4); empty driver's view (content round). Not agreed, with evidence: "concave star / trumpet 3-4 lane widths" on 64 (overlay: mouth 28 vs 26 m, flare 25-30 vs 30-37 m); "lane still widens beside the splitter" (pixel scan 5.7-6.4 m, reason b: measurement is of the edge line on one arm); "one entry lane in 68" (a dashed line about 2 m from the island in a 5-6 m entry suggests two lanes; reading doubtful, reason b).
