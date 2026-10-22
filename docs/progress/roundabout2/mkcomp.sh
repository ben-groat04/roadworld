#!/usr/bin/env bash
# Builds the composites (render | photo | before, same camera) into the private _compare folder.
set -e
HERE="$(cd "$(dirname "$0")" && pwd -W)"
REF=C:/Users/bgbg0/Documents/Programming/roadworld/docs/reference
OUT=$REF/_compare/roundabout2
export PATH="/c/Program Files/nodejs:$PATH"
cd "$HERE"
H=700
node compose.mjs $OUT/K1_whole_64.png $H "after (round 2)|after/C1_whole_topdown.png|" "aerial 64 Bloxham A361|$REF/aerial/64_oxon_ortho_bloxham_a361_roundabout_whole_12cm.png|" "before (round 1 geometry)|before/C1_whole_topdown.png|"
node compose.mjs $OUT/K1_whole_66.png $H "after (round 2)|after/C1_whole_topdown.png|" "aerial 66 Bloxham north|$REF/aerial/66_oxon_ortho_bloxham_north_roundabout_whole_12cm.png|" "aerial 65 Winterbrook|$REF/aerial/65_oxon_ortho_winterbrook_wallingford_roundabout_whole_12cm.png|"
node compose.mjs $OUT/K2_armN_68.png $H "after (round 2)|after/C2_arm_N_topdown.png|" "aerial 68 N arm|$REF/aerial/68_oxon_ortho_bloxham_a361_arm_N_50m.png|" "before (round 1 geometry)|before/C2_arm_N_topdown.png|"
node compose.mjs $OUT/K2_armW_69_73.png $H "after (round 2)|after/C2_arm_W_topdown.png|" "aerial 69 W arm|$REF/aerial/69_oxon_ortho_bloxham_a361_arm_W_50m.png|" "aerial 73 W arm|$REF/aerial/73_oxon_ortho_bloxham_north_arm_W_50m.png|" "before (round 1 geometry)|before/C2_arm_W_topdown.png|"
node compose.mjs $OUT/K2_arm_72_70_71.png $H "after N arm|after/C2_arm_N_topdown.png|" "aerial 72 NE arm|$REF/aerial/72_oxon_ortho_bloxham_north_arm_NE_50m.png|" "aerial 70 SW arm|$REF/aerial/70_oxon_ortho_winterbrook_arm_SW_50m.png|" "aerial 71 SE arm|$REF/aerial/71_oxon_ortho_winterbrook_arm_SE_50m.png|"
node compose.mjs $OUT/K3_eye_90_91.png $H "after 37 m|after/C3_drivers_eye_37m.png|" "street 90 (37 m)|$REF/street/90_kartaview_banbury_roundabout_approach1_37m.jpg|" "before 37 m|before/C3_drivers_eye_37m.png|"
node compose.mjs $OUT/K3_eye_91_92.png $H "after 27 m|after/C3_drivers_eye_27m.png|" "street 91 (27 m)|$REF/street/91_kartaview_banbury_roundabout_approach1_27m.jpg|" "street 92 (48 m)|$REF/street/92_kartaview_banbury_roundabout_approach2_48m.jpg|" "gsv 175143 Watton|$REF/gsv/Screenshot 2026-10-10 175143.png|"
