#!/usr/bin/env bash
# mk_compare.sh : composites render | photo | before (same camera) and the outline overlays into docs/reference/_compare/tjunction4/
PY=C:/Users/bgbg0/AppData/Local/Programs/Python/Python314/python.exe
R=C:/Users/bgbg0/Documents/Programming/roadworld-scratch/tjunction4
A=C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial
O=C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference/_compare/tjunction4
declare -A P=( [77]=77_oxon_ortho_tjunction_rural_t15_12cm [78]=78_oxon_ortho_tjunction_triangle_t16_12cm [79]=79_oxon_ortho_tjunction_triangle_t36_12cm [80]=80_oxon_ortho_tjunction_rural_hatched_edge_t8_12cm [81]=81_oxon_ortho_tjunction_rural_t7_12cm [89]=89_oxon_ortho_lane_tjunction_single_track_c3_12cm [90]=90_oxon_ortho_lane_tjunction_single_track_c11_12cm [91]=91_oxon_ortho_lane_tjunction_single_track_c9_12cm [94]=94_oxon_ortho_tjunction_wide_mouth_a41_12cm )
for c in 77 78 79 80 81 89 90 91 94; do
  $PY $R/../../roadworld-wt/tjunction4/docs/progress/tjunction4/comp.py $O/c${c}_b.png "render=$R/r/x$c/x${c}_top.png" "photo=$A/${P[$c]}.png" "before_r3_same_camera=$R/r/o$c/o${c}_top.png"
  cp $R/m/vis_x$c.png $O/ov${c}.png
done
