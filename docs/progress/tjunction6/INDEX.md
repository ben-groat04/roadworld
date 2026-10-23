# INDEX (tjunction6 renders)

Regenerated at the final HEAD (commit of this hand-in), MSVC Release build, env EXE=<wt>/build/sim_core/tools/export_mesh.exe DATA=<wt>/data, SCR=<scratch>/tjunction6. Scratch is roadworld-scratch/tjunction6 (not committed); composites in docs/reference/_compare/tjunction6/ (private).

| file | command line |
|---|---|
| render_<n>.png (raw render, copied from scratch r/x<n>/x<n>_top.png), c77, c78, c79, c80, c81, c89, c90, c91, c94 .png | cd docs/progress/tjunction6; for c in 77 78 79 80 81 89 90 91 94: node go.mjs $c tag="x"; bash cc.sh $c; then copy scratch c_$c.png to _compare/tjunction6/c$c.png |
| skews_sheet.png | node docs/progress/tjunction6/skews.mjs (writes sk/s<angle><L or R>_77/..._top.png), then comp.py with the six renders labelled 90L 60L 45L 90R 60R 45R |
| u2_kerbed.png | bash docs/progress/tjunction6/u2.sh main_street residential u2 (90 degree T, main_street main, residential minor, node at the centre), then comp.py with that render |
| numbers (FIT.md) | node evalcase.mjs 77 78 79 80 81 89 90 91 94 ; sim_core_tests -tc="tjunction6 probe*" |
| fail_first_*.txt | each new test run against round 5 code (round 5 sources and data, new tests kept), doctest output saved |
| layouts | node makelayouts.mjs writes data/layouts/photo_cases/aerial_<n>.layout.json from spec.json |
