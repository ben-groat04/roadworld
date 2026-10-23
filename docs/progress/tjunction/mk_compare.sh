#!/usr/bin/env bash
# Builds the composites (render AFTER | photo | BEFORE, same camera) into docs/reference/_compare/tjunction/ (gitignored).
set -e
cd "$(dirname "$0")/../../.."
export PATH="/c/Program Files/nodejs:$PATH"
C=docs/reference/_compare/tjunction; mkdir -p $C
R=C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference; P=docs/progress/tjunction
cmp() { # name photoLabel photoFile renderName
  node $P/composite.mjs $C/$1.png "AFTER=$P/after/$4.png" "$2=$R/$3" "BEFORE (same camera)=$P/before/$4.png"; echo "$C/$1.png"; }
cmp B1_top_vs_aerial77 "aerial/77 plain rural T" aerial/77_oxon_ortho_tjunction_rural_t15_12cm.png B1_top_down
cmp B1_top_vs_aerial81 "aerial/81 plain rural T" aerial/81_oxon_ortho_tjunction_rural_t7_12cm.png B1_top_down
cmp B1b_oblique_vs_aerial15 "aerial/15 (oblique, NOT a plain T: grass triangle)" aerial/15_stockiemuir_road_t_junction_residential.jpg B1b_oblique_aerial15
cmp B2_vs_street26 "street/26 minor-road view" street/26_junction-t-minor-double-dash-give-way.jpg B2_street26_at_the_line
cmp B2c_vs_gsv180653 "gsv 180653 A803" "gsv/Screenshot 2026-10-10 180653.png" B2c_gsv180653_back
cmp B2d_vs_gsv180248 "gsv 180248 A40 Brynich" "gsv/Screenshot 2026-10-10 180248.png" B2d_gsv180248_back
