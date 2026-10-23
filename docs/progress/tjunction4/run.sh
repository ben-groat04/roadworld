#!/usr/bin/env bash
# run.sh <name> <gen args...>   (exports + renders one case; hand=right uses a scratch data copy)
set -e
source /c/Users/bgbg0/Documents/Programming/roadworld-scratch/tjunction4/env.sh
HERE="$(cd "$(dirname "$0")" && pwd)"; ROOT="$HERE/../../.."
NAME="$1"; shift
OUT="${OUT:-$ROOT/../../roadworld-scratch/tjunction4/r}"; mkdir -p "$OUT"
node "$HERE/gen.mjs" "$NAME" --out "$OUT" "$@" > /dev/null
DATA="${OLD_DATA:-$ROOT/data}"
if [[ " $* " == *" --hand right "* ]]; then
  DATA="$OUT/data_right"; rm -rf "$DATA"; cp -r "${OLD_DATA:-$ROOT/data}" "$DATA"
  sed -i 's/"driving_side": "left"/"driving_side": "right"/' "$DATA/regions/uk/region.json"
fi
if [[ -n "$DATA_PATCH" ]]; then
  P="$OUT/data_p_$NAME"; rm -rf "$P"; cp -r "$DATA" "$P"; DATA="$P"; node "$DATA_PATCH" "$DATA/regions/uk/region.json"
fi
"${OLD_EXE:-$ROOT/build/sim_core/tools/export_mesh.exe}" --data "$DATA" --out "$OUT/$NAME.mesh" --layout "$OUT/$NAME.layout.json" > "$OUT/$NAME.export.log" 2>&1 || { cat "$OUT/$NAME.export.log"; exit 1; }
cd "$ROOT/prototypes/mesh-view"
node render.mjs --in "$OUT/$NAME.mesh" --out "$OUT/$NAME" --views "$OUT/$NAME.views.json" > "$OUT/$NAME.render.log" 2>&1 || { cat "$OUT/$NAME.render.log"; exit 1; }
ls "$OUT/$NAME"
