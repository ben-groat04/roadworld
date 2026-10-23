#!/bin/bash
# rr.sh <scene> <name> [views json]  : export_mesh + render into r/<name>/
. /c/Users/bgbg0/Documents/Programming/roadworld-scratch/roundabout5/env.sh
export NODE_PATH=/c/Users/bgbg0/Documents/Programming/roadworld-wt/tjunction6/prototypes/road-draw/node_modules
W=/c/Users/bgbg0/Documents/Programming/roadworld-wt/roundabout5
S=/c/Users/bgbg0/Documents/Programming/roadworld-scratch/roundabout5
rm -rf $S/r/$2; mkdir -p $S/r/$2/png
$W/build/sim_core/tools/export_mesh.exe --out $S/r/$2 $1 > $S/r/$2/export.log 2>&1 || { cat $S/r/$2/export.log; exit 1; }
node $W/prototypes/mesh-view/render.mjs --in $S/r/$2 --out $S/r/$2/png --views ${3:-$S/views_top.json} 2>&1 | grep -v "404\|^markings\|obj ->"
