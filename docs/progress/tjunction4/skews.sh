# skews.sh <tag> : 90/60/45 degree T, both driving sides, 12 px/m, node centred (main road along +x, minor on the +y side)
TAG=${1:-s}
R=/c/Users/bgbg0/Documents/Programming/roadworld-wt/tjunction4/docs/progress/tjunction4/run.sh
for ang in 90 60 45; do
  bash $R ${TAG}${ang}L --main_dir 0 --minor_rel $ang --mpp 12 --px 600 >/dev/null
  bash $R ${TAG}${ang}R --main_dir 0 --minor_rel $ang --mpp 12 --px 600 --hand right >/dev/null
done
