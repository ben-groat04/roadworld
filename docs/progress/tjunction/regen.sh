#!/usr/bin/env bash
# Usage: regen.sh <export_mesh.exe> <out subfolder>   (renders the plain T layout, views B1..B2c)
set -e
HERE="$(cd "$(dirname "$0")" && pwd -W)"
EXPORT_MESH="$1"; NAME="$2"
TMP="${TMPDIR:-/tmp}/tjunction-$NAME"
export PATH="/c/Program Files/nodejs:$PATH"
"$EXPORT_MESH" --out "$TMP" --layout "$HERE/../../../data/layouts/ref/uk_priority_tjunction.json" > /dev/null
cd "$HERE/../../../prototypes/mesh-view"
node render.mjs --in "$TMP" --out "$HERE/$NAME" --views "$HERE/views.json"
