#!/usr/bin/env bash
# cc.sh <case> [tag] : composite render | photo (same camera) into $S/c_<case>.png
PY=C:/Users/bgbg0/AppData/Local/Programs/Python/Python314/python.exe
S=/c/Users/bgbg0/Documents/Programming/roadworld-scratch/tjunction6
A=/c/Users/bgbg0/Documents/Programming/roadworld/docs/reference/aerial
TAG=${2:-x}
P=$(node -e "const s=require('$(dirname "$0")/spec.json')['$1'];console.log(s.photo)")
$PY "$(dirname "$0")/comp.py" $S/c_$1.png "render=$S/r/$TAG$1/${TAG}$1_top.png" "photo=$A/${P#aerial/}" > /dev/null
echo $S/c_$1.png
