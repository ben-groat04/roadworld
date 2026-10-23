#!/usr/bin/env bash
# u2.sh <main> <minor> [tag]: urban / kerbed fixture top-down render at 8 px per metre (node at the centre)
S=/c/Users/bgbg0/Documents/Programming/roadworld-scratch/tjunction6; R=$(cd "$(dirname "$0")/../../.." && pwd)
T=${3:-u2}; mkdir -p $S/r
node "$(dirname "$0")/gen.mjs" $T --main $1 --minor $2 --main_dir 0 --minor_rel 90 --out $S/r > /dev/null
$R/build/sim_core/tools/export_mesh.exe --data $R/data --out $S/r/$T.mesh --layout $S/r/$T.layout.json > $S/r/$T.export.log 2>&1 || cat $S/r/$T.export.log
(cd $R/prototypes/mesh-view && node render.mjs --in $S/r/$T.mesh --out $S/r/$T --views $S/r/$T.views.json > /dev/null 2>&1)
echo $S/r/$T/${T}_top.png
