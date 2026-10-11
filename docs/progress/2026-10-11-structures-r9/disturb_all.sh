#!/usr/bin/env bash
# Usage: disturb_all.sh <tag> [scene ...]   Rebuilds export_graded, regrades the scenes (no 3D render) and writes disturbance views / sections / metrics tagged <tag>.
set -e
ROOT="$(cd "$(dirname "$0")/../../.." && pwd -W)"; R="$ROOT/docs/progress/2026-10-11-structures-r9"; TAG="$1"; shift
export PATH="/c/msys64/mingw64/bin:/c/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin:/c/Program Files/Microsoft Visual Studio/18/Community/Common7/IDE/CommonExtensions/Microsoft/CMake/Ninja:/c/Program Files/nodejs:$PATH"
cmake --build "$ROOT/build-g9" -j --target export_mesh scene_tools sim_core > "$ROOT/build-g9.log" 2>&1 || { tail -30 "$ROOT/build-g9.log"; exit 1; }
rm -f "$ROOT/build-g9/export_graded.exe"
NORENDER=1 BUILD="$ROOT/build-g9" bash "$R/regen.sh" "$@" > "$R/regen_$TAG.log" 2>&1 || { tail -20 "$R/regen_$TAG.log"; exit 1; }
D="$TEMP/structures-r9-export/dump"
SC="${@:-s1_bridge_over_road s2_bridge_short_gap s3_tunnel_portal s4_retaining_wall_run s4b_side_hill_realistic s5_cutting s6_embankment s7_adjacent_levels s8_interchange}"
for s in $SC; do
  node "$ROOT/prototypes/mesh-view/tools/disturb_views.mjs" --dump "$D/$s" --name "$s" --out "$R/views_disturb" --tag "$TAG" --ref "$TEMP/structures-r9-export/dump_nb/$s" --views "$R/views/$s.json" ${NOSHEETS:+--metrics-only}
done
