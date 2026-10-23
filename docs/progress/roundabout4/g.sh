#!/bin/bash
# g.sh <photo#> <out name> <x0,y0,x1,y1> <zoom> [overlay] [step]
. /c/Users/bgbg0/Documents/Programming/roadworld-scratch/roundabout4/env.sh
R=/c/Users/bgbg0/Documents/Programming/roadworld/docs/reference
case $1 in
 64) F=$R/aerial/64_oxon_ortho_bloxham_a361_roundabout_whole_12cm.png; C="503.5 531";;
 65) F=$R/aerial/65_oxon_ortho_winterbrook_wallingford_roundabout_whole_12cm.png; C="512.5 504.5";;
 66) F=$R/aerial/66_oxon_ortho_bloxham_north_roundabout_whole_12cm.png; C="517.5 529.5";;
esac
node /c/Users/bgbg0/Documents/Programming/roadworld-wt/roundabout4/docs/progress/roundabout4/gridcrop.mjs $R/_compare/roundabout4/$2.png $F $C 8 $3 $4 ${5:--} ${6:-5}
