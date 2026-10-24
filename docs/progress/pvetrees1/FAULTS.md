# FAULTS (self-audit)

## Pass 1 (first Case A renders vs photos 66, 67, 68, 80)
1. Trees looked like large flat triangles. Cause: SM5 run, no Nanite. Fixed: SM6/DX12 project (renders/sheet_turn.jpg).
2. Road box hidden under the floor and wrongly scaled; trees cropped at the top. Fixed: scale, z, tree scale 1.9 x 1.9 x 1.2 and 1.5 x 1.5 x 1.0, camera target.
3. Crown shape: the PVE deciduous tree is upright and ovoid with a clear trunk; the oaks in 66 and 67 are wide and domed with massive low limbs. Scaling widens it only a little. Residual.
4. Leaf size: leaves are large and glossy, several times the oak leaf size seen in 66. Residual (mesh/material change out of scope).
5. Foliage colour: dark green, little of the yellow-green spring leaf seen in 66 and 67. Residual (no tint applied: evaluation).

## Pass 2 (after reframing)
6. A80 first camera looked at the sky. Fixed: eye (900,-200,150), target z 170; the new composite shows shrub tops.
7. The hedge is a row of separate shrubs scaled 0.55-0.7 x 0.35-0.45 x 0.55-0.65 every 1.5 m with gaps at the base; the photos show a continuous clipped hedge with a grass verge. Residual unless a hedge generator is added.
8. Ground and road are flat colours, with no verge grass, no white edge line. The road is a box, outside this evaluation, but the composites look flatter than a real placement. Residual.
9. A80 is a hedge interior with bramble, dead grass, post and rail; the render shows shrub tops only. Subject mismatch stated in COMPARE.md. Residual.

## Pass 3 (numbers)
10. First perf run implausible (20 ms near cap vs 71 ms warm-up). Fixed: throttling off, 300 frame warm-up, mean of 120 frames. Numbers still include editor overhead.
11. First wind diff inconclusive. Fixed: off/off/on/on shots; on/on differs more than off/off, so motion is real but small.
12. Presets and species not rendered (BLOCKED in STATUS.md).

## Residual
Open: 3, 4, 5, 7, 8, 9, 12. Items 3, 4, 5 need a different species or preset or a re-tint (material change, outside this evaluation). Item 12 is blocked by the UI-only exporter. Items 7, 8 are scene dressing, not properties of the trees.
