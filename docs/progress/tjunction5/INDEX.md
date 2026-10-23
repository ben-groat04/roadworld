# INDEX (renders in scratch, composites private in docs/reference/_compare/tjunction5/)

Renders (scratch, C:/Users/bgbg0/Documents/Programming/roadworld-scratch/tjunction5/r/f<case>/f<case>_top.png), 8 px per metre at each photo's framing, north up, 560 px: f77, f78, f79, f80, f81, f94 (cases 1 and 2), f89, f90, f91 (case 3). Skew renders (sk/s<angle><L|R>_77/...). Kerbed fixture: r/u2/u2_top.png.

Composites (docs/reference/_compare/tjunction5/, three panels: after | photo | before = round 4's render, same camera): c77, c78, c79, c80, c81, c89, c90, c91, c94 (.png); skews_sheet.png (90 / 60 / 45 degrees, both driving sides, default region rows, no typed corners); u2_kerbed.png.

Tools in this folder (all node, no Python needed except the composite step, comp.py / cc.sh / gridcrop.py, which use Pillow):
- gen.mjs (layout generator: types, corner reach, curvature kap), lib.mjs (pipeline: layout, export, fast asphalt mask in the photo frame, render), go.mjs (render a case, whole-view and box IoU), iou.mjs (IoU of render against photo mask, `--box`, `--gamma`), trace.mjs + traces.json (hand-read kerb traces per photo, distance of the render's outline to them), evalcase.mjs (trace RMS of a case as spec.json builds it), fit2.mjs (pattern-search fit of corner reach, shift along the main axis, minor heading, curvature), reg.mjs / autoreg.mjs / prof.mjs (paint registration and lateral paint profile), skews.mjs (skew sheet), u2.sh (kerbed fixture), png.mjs, spec.json (per-case camera, registration and defaults).
- FIT.md: per-corner fits, region rows used, trace RMS, IoU numbers and registration (numbers only).

Reproduce a number: `export EXE=<export_mesh.exe> DATA=<data dir>`, then `node evalcase.mjs 79` (trace RMS), `node go.mjs 79` (IoU). Photos are read from docs/reference (private).

For the main session: docs/reference INDEX entries 94 to 96 (aerial 94 wide mouth A41, and the two further photos fetched in round 3) still to be restored from round 4's STATUS; I did not touch the private index.
