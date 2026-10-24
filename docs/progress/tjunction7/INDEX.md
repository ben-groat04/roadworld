# INDEX (tjunction7 renders)

Regenerated at the final HEAD of this hand-in. gcc export_mesh (build/sim_core/tools/export_mesh.exe), data = worktree data, scratch = roadworld-scratch/tjunction7. Composites and overlays are private (docs/reference/_compare/tjunction7/, gitignored).

| file | command |
|---|---|
| render_<n>.png, .mask.png, .stats.json (n = 77 78 79 80 81 89 90 91 94) | `cd docs/progress/tjunction7; node makelayouts.mjs; for c in 77 78 79 80 81 89 90 91 94; do node go.mjs $c; done`, then copy the scratch x<n>_top files |
| c<n>.png (render, photo, round-6 before) | `bash cc.sh <n>` (comp.py) |
| <n>_outline.png, <n>_mask.png | `node outline.mjs <n> --out <abs dir>` (also prints the per-edge numbers and overlap) |
| skews_sheet.png, skews_sheet2.png | `node skews.mjs`, then comp.py with the labelled renders (90, 60, 45, left and right) |
| 90 main-edge fit log | `node hill.mjs 90 --skip corner_L,corner_U,mouth_taper --params dh,dl,ds,ml,mr,lw --rounds 2` |
| tests | `build/tests/sim_core_tests.exe` (gcc), `ctest -C Release` in build-msvc; fail-first output in fail_first_tjunction7_tests.txt |
