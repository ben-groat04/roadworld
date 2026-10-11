#!/usr/bin/env bash
# Usage: regen.sh <export_mesh.exe> <out subfolder>   (renders the roundabout fixture, views R1-R4)
set -e
HERE="$(cd "$(dirname "$0")" && pwd -W)"
EXPORT_MESH="$1"; NAME="$2"
TMP="${TMPDIR:-/tmp}/roundabout-$NAME"
export PATH="/c/Program Files/nodejs:$PATH"
"$EXPORT_MESH" --out "$TMP" roundabout > /dev/null
cd "$HERE/../../../prototypes/mesh-view"
node render.mjs --in "$TMP" --out "$HERE/$NAME" --views "$HERE/views.json"
