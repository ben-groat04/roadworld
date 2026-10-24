#!/bin/bash
cd /c/Users/bgbg0/Documents/Programming/roadworld-scratch/pvetrees1
cp PVE1/Config/DefaultEngine.ini out/DefaultEngine.ini.foliage1
rm -rf shots/perf_on; cp -r shots/perf shots/perf_on; cp out/full_perf.log out/full_perf_foliage1.log
sed -i 's/r.Nanite.Foliage=1/r.Nanite.Foliage=0/' PVE1/Config/DefaultEngine.ini
trap 'cp out/DefaultEngine.ini.foliage1 PVE1/Config/DefaultEngine.ini' EXIT
./chain.sh perf
rm -rf shots/perf_foliage0; cp -r shots/perf shots/perf_foliage0; cp out/full_perf.log out/full_perf_foliage0.log
