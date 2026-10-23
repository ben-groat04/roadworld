#!/usr/bin/env bash
# Usage: regen.sh <export_mesh.exe> <scene> <out subfolder> <views json>
set -e
HERE="$(cd "$(dirname "$0")" && pwd -W)"
EXE="$1"; SCENE="$2"; NAME="$3"; VIEWS="${4:-views.json}"
TMP="${TMPDIR:-/tmp}/roundabout2-$NAME"
export PATH="/c/Program Files/nodejs:$PATH"
"$EXE" --out "$TMP" "$SCENE" > /dev/null
cd "$HERE/../../../prototypes/mesh-view"
node render.mjs --in "$TMP" --out "$HERE/$NAME" --views "$HERE/$VIEWS"
