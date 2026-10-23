#!/bin/bash
# ov.sh <render png> <out name> <window> <zoom> [overlay json] [step]   (render centred (520,520) at 8 px/m)
. /c/Users/bgbg0/Documents/Programming/roadworld-scratch/roundabout4/env.sh
node /c/Users/bgbg0/Documents/Programming/roadworld-wt/roundabout4/docs/progress/roundabout4/gridcrop.mjs /c/Users/bgbg0/Documents/Programming/roadworld/docs/reference/_compare/roundabout4/$2.png $1 520 520 8 $3 $4 ${5:-t64_full.json} ${6:-5}
