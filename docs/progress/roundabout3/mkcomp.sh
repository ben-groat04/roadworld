#!/usr/bin/env bash
# Builds the composites (render | photo | before, same camera) into the private _compare folder.
# Photos 64, 65, 66 are the re-fetched Oxfordshire 12.5 cm images (docs/reference/aerial/refetch_rb3/, the restored originals were
# zero-filled); the 50 m arm photos 68-73 are cut from them with the boxes listed in MATCHED.md.
set -e
HERE="$(cd "$(dirname "$0")" && pwd -W)"
REF=C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference
RF=$REF/aerial/refetch_rb3
OUT=$REF/_compare/roundabout3
mkdir -p "$OUT"
export PATH="/c/Program Files/nodejs:$PATH"
cd "$HERE"
H=700
node compose.mjs $OUT/K1_whole_64.png $H "after (round 3)|after/C1_whole_topdown.png|" "aerial 64 Bloxham A361|$RF/64_refetch.png|" "before (round 2 geometry)|before/C1_whole_topdown.png|"
node compose.mjs $OUT/K1_whole_66_65.png $H "after (round 3)|after/C1_whole_topdown.png|" "aerial 66 Bloxham north|$RF/66_refetch.png|" "aerial 65 Winterbrook|$RF/65_refetch.png|"
node compose.mjs $OUT/K2_armN_68.png $H "after (round 3)|after/C2_arm_N_topdown.png|" "aerial 68 N arm (crop of 64)|$RF/64_refetch.png|320,100,400,400" "before (round 2 geometry)|before/C2_arm_N_topdown.png|"
node compose.mjs $OUT/K2_armW_69_73.png $H "after (round 3)|after/C2_arm_W_topdown.png|" "aerial 69 W arm (crop of 64)|$RF/64_refetch.png|90,450,400,400" "aerial 73 W arm (crop of 66)|$RF/66_refetch.png|130,230,400,400" "before (round 2 geometry)|before/C2_arm_W_topdown.png|"
node compose.mjs $OUT/K2_arm_72_70_71.png $H "after N arm|after/C2_arm_N_topdown.png|" "aerial 72 NE arm (crop of 66)|$RF/66_refetch.png|460,240,400,400" "aerial 70 SW arm (crop of 65)|$RF/65_refetch.png|130,450,400,400" "aerial 71 SE arm (crop of 65)|$RF/65_refetch.png|480,440,400,400"
