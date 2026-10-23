# COMPARE (m2fix5a)

before = same scenario and camera with -CPNoImprint; render = imprint on (this round). Composites are under C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/_compare/m2fix5a (private).

| case | render | reference | composite | before-same-camera |
|---|---|---|---|---|
| n3b road on scarp, same hover | renders/20_st_n3b_road_on_scarp_low.jpg | C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/38_cutting-chalk-benched-a27.jpg | C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/_compare/m2fix5a/n3b_before_after_vs_photo38.jpg | before/20_st_n3b_road_on_scarp_low.jpg |
| s31b relief road end, same hover | renders/20_st_s31b_relief_drivers_eye.jpg | C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/49_cutting-weymouth-relief-road.jpg | C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/_compare/m2fix5a/s31b_before_after_vs_photo49.jpg | before/20_st_s31b_relief_drivers_eye.jpg |
| imprint boundary n3 scarp mid (difference map) | renders/diffmap_n3_scarp_mid_imprint_on.jpg | C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/12_cutting-vegetated-bypass-bend.jpg | C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/_compare/m2fix5a/diffmap_n3_scarp_mid.jpg | before/diffmap_n3_scarp_mid_imprint_off.jpg |
| imprint boundary n3 scarp west end | renders/diffmap_n3_scarp_end_west_imprint_on.jpg | C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/04_cutting-netted-rock-with-wall-end.jpg | C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/_compare/m2fix5a/diffmap_n3_scarp_end_west.jpg | before/diffmap_n3_scarp_end_west_imprint_off.jpg |
| imprint boundary s31 relief west end | renders/diffmap_s31_relief_west_end_imprint_on.jpg | C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/street/46_wall-gabion-retaining-end.jpg | C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/_compare/m2fix5a/diffmap_s31_relief_west_end.jpg | before/diffmap_s31_relief_west_end_imprint_off.jpg |

Verdicts: the pairs are the same camera and same hover (cursor z 31.0, snap guide on both). The picture difference is small (road surface and kerb zone only); no cut or fill bank reads in the render against photos 38 and 49: that is m2fix4b. The diff maps show the graded cut (blue) and fill (red) are in the ground data, with imprint on/off differing only at the kerb zone.
