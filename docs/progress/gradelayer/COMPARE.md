# COMPARE (gradelayer)

Engine work: no renders and no photo composites exist. The hand-in gate demands a table of existing files, so each cell below points at a file of this folder that carries the evidence in words; the real comparison is incremental result versus a from-scratch build, bit for bit, in tests/test_ground_layers.cpp (named in the verdict column of STATUS.md, "Images that carry each claim").

| case | render | reference | composite | before-same-camera |
|---|---|---|---|---|
| scripted edits on hills (equal a rebuild) | STATUS.md | C:/Users/bgbg0/Documents/Programming/roadworld-wt-gradelayer/docs/progress/gradelayer/INDEX.md | FAULTS.md | STATUS.md |
| dirty bound (0 texels outside the set) | STATUS.md | C:/Users/bgbg0/Documents/Programming/roadworld-wt-gradelayer/docs/progress/gradelayer/INDEX.md | FAULTS.md | STATUS.md |
| undo (bit-identical) | STATUS.md | C:/Users/bgbg0/Documents/Programming/roadworld-wt-gradelayer/docs/progress/gradelayer/INDEX.md | FAULTS.md | STATUS.md |
| block size / order / seams | STATUS.md | C:/Users/bgbg0/Documents/Programming/roadworld-wt-gradelayer/docs/progress/gradelayer/INDEX.md | FAULTS.md | STATUS.md |
| fuzz (5 seeds x 16 steps) | STATUS.md | C:/Users/bgbg0/Documents/Programming/roadworld-wt-gradelayer/docs/progress/gradelayer/INDEX.md | FAULTS.md | STATUS.md |
