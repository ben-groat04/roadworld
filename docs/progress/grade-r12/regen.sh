#!/usr/bin/env bash
# Regenerates the grade-r12 pictures. Usage: regen.sh [scenario ...]   (default: all)
# Needs: BUILD dir with export_mesh + libs (cmake build of this worktree), g++ 16 for export_graded, node 24 + Edge (mesh-view).
# NORENDER=1 skips the 3D render (grading + dump only). Output: ground dumps and obj in $TMP, renders into docs/progress/grade-r12.
set -e
ROOT="$(cd "$(dirname "$0")/../../.." && pwd -W)"
BUILD="${BUILD:-$ROOT/build}"
OUT="$ROOT/docs/progress/grade-r12"
TMP="${TMPDIR:-$ROOT/../../roadworld-scratch/grade-r12/export}"
export PATH="/c/msys64/mingw64/bin:/c/Program Files/nodejs:$PATH"
mkdir -p "$TMP"
GRADED="$BUILD/export_graded.exe"
if [ ! -x "$GRADED" ] || [ "$ROOT/prototypes/mesh-view/tools/export_graded.cpp" -nt "$GRADED" ] || [ "$BUILD/sim_core/libsim_core.a" -nt "$GRADED" ]; then
  g++ -std=c++20 -O2 -DCP_DATA_DIR="\"$ROOT/data\"" -I"$ROOT/sim_core/include" -I"$ROOT/sim_core/tools" \
    "$ROOT/prototypes/mesh-view/tools/export_graded.cpp" "$BUILD/sim_core/tools/libscene_tools.a" \
    "$BUILD/sim_core/libsim_core.a" "$BUILD/clipper2/libclipper2.a" -o "$GRADED"
fi
# name | terrain | terrain mesh step (m) | margin (m)
SCEN="
s1_bridge_over_road|flat|2|40
s2_bridge_short_gap|ditch|0.5|40
s3_tunnel_portal|hill|1|120
s4_retaining_wall_run|sidehill_wavy|0.5|60
s4b_side_hill_realistic|sidehill_gentle|0.5|60
s5_cutting|ridge|0.5|70
s6_embankment|flat|1|70
s7_adjacent_levels|terrace|0.5|60
"
want=" $* "
echo "$SCEN" | while IFS='|' read -r name terrain step margin; do
  [ -z "$name" ] && continue
  [ $# -gt 0 ] && [[ "$want" != *" $name "* ]] && continue
  rm -rf "$TMP/$name"
  "$BUILD/sim_core/tools/export_mesh.exe" --out "$TMP/$name" --layout "$OUT/layouts/$name.json" > /dev/null
  "$GRADED" --auto-structures --terrain "$terrain" --step "$step" --margin "$margin" --dump "$TMP/dump/$name" --out "$TMP/$name" --layout "$OUT/layouts/$name.json"
  [ -n "$NORENDER" ] || node "$ROOT/prototypes/mesh-view/render.mjs" --in "$TMP/$name" --out "$OUT" --views "$OUT/views/$name.json"
done
