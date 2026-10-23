#!/usr/bin/env bash
# before.sh : render every case with the ROUND 3 build and data (tjunction3 worktree), same layout geometry and camera, round 3's own types and corner overrides
source /c/Users/bgbg0/Documents/Programming/roadworld-scratch/tjunction4/env.sh
export OLD_EXE=/c/Users/bgbg0/Documents/Programming/roadworld-wt/tjunction3/build/sim_core/tools/export_mesh.exe
export OLD_DATA=/c/Users/bgbg0/Documents/Programming/roadworld-wt/tjunction3/data
cd "$(dirname "$0")"
PY=C:/Users/bgbg0/AppData/Local/Programs/Python/Python314/python.exe
for c in "$@"; do $PY go.py $c use_old=1 tag='"o"' > /dev/null 2>&1; done
