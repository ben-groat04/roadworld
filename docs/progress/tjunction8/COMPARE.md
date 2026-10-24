# COMPARE (phase 1)

No render or composite was made in phase 1 (phase 2 does the renders). The lines below compare the generated asphalt mask with the independent trace (outline.mjs), not a render with a photo.

| case | render | reference | composite | before-same-camera | subject/type match | scale match | viewpoint match |
|---|---|---|---|---|---|---|---|
| 77 | none yet (phase 2) | aerial/77 | none | none | mask vs trace: IoU 0.95, all edges within 0.32 m; centre line now dashed to the mouth | 8 px per m, same frame as the photo | top-down, photo orientation |
| 78 | none yet | aerial/78 | none | none | IoU 0.812; corner_U 0.71 m off | same | same |
| 79 | none yet | aerial/79 | none | none | IoU 0.897; minor_N 1.28 m off | same | same |
| 81 | none yet | aerial/81 | none | none | IoU 0.889; tree canopy corner 1.34 m off | same | same |
| 89 | none yet | aerial/89 | none | none | IoU 0.923; all edges within 0.37 m | same | same |
| 90 | none yet; overlay outline_90_phase1.png | aerial/90 | outline overlay | none | IoU 0.87; bend and west strip fitted, no ghost island exists in the photo | same | same |
| 91 | none yet | aerial/91 | none | none | IoU 0.842; main_N_top 0.99 m off | same | same |
| 94 | none yet; overlay in scratch o/94_outline.png | aerial/94 | outline overlay | none | IoU 0.86; the 25 m lower-corner tail is still there | same | same |
