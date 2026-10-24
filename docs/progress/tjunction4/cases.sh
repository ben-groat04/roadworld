# cases.sh <tag>  : render every case at the photo framing into r/<tag><case>
TAG=${1:-a}
R=/c/Users/bgbg0/Documents/Programming/roadworld-wt/tjunction4/docs/progress/tjunction4/run.sh
bash $R ${TAG}77 --main_dir -50 --minor_rel 96 --node_px 279,288 --rf 7.7 --rb 8.3 >/dev/null
bash $R ${TAG}81 --main_dir 52 --minor_rel 118 --node_px 287,228 --rf 10 --rb 3 >/dev/null
bash $R ${TAG}80 --main_dir -42 --minor_rel -93 --main a_road_rural_hatched --node_px 239,307 --rf 7.5 --rb 9 >/dev/null
bash $R ${TAG}78 --main_dir 51 --minor_rel 92 --node_px 283,279 --rf 8.5 --rb 8.5 >/dev/null
bash $R ${TAG}79 --main_dir 47 --minor_rel 90 --node_px 293,264 --rf 11 --rb 16 >/dev/null
# case 3 (single-track lane minor road)
bash $R ${TAG}89 --main b_road_rural --minor country_lane --main_dir 0 --minor_rel 90 --node_px 305,262 --rf 7 --rb 7 >/dev/null
bash $R ${TAG}90 --minor country_lane --main_dir -56 --minor_rel 43 --node_px 292,335 --rf 14 --rb 10 >/dev/null
bash $R ${TAG}91 --main b_road_rural --minor country_lane --main_dir 90 --minor_rel 90 --node_px 258,262 --rf 9 --rb 9 >/dev/null
# case 2 extra photo: aerial 94 (rural T, wide mouth about 33 m, hatched ladder centre; corners about 20 m and 4 m)
bash $R ${TAG}94 --main a_road_rural_hatched --main_dir 62.6 --minor_rel 117.4 --node_px 222,262 --rf 4 --rb 20 >/dev/null
