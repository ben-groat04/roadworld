# COMPARE (gradelayer)

Engine work: no renders and no photo composites were made (the Unreal lane was taken, the brief says "no photos and no renders; hand-in check with --no-visual"). The comparison that carries this round is incremental result versus a from-scratch build, bit for bit, in `tests/test_ground_layers.cpp`. The table follows the template; the "render" is the test output, the "reference" is the rebuild, "before" is the state before the edit.

| case | render | reference | composite | before-same-camera |
|---|---|---|---|---|
| scripted edits on hills (draw, bridge, junction, move, delete, undo, redo) | test: scripted edits ... equal a rebuild (passes) | rebuild_all() of the same graph | none (engine work) | tile snapshot before the edit, held and compared |
| dirty bound | test: no texel outside the dirty set changes (0 outside on 7 edits and on the street grid) | rebuild_all() | none | ground before the edit |
| undo | test: undo restores the graded ground bit for bit | the snapshot before the edit | none | same |
| block size / order / seams | test: tile results do not depend on the block size ... | block 256 build | none | none |
| fuzz | test: fuzz ... equal a rebuild at every step (5 seeds x 16 steps) | rebuild_all() at every step | none | none |
