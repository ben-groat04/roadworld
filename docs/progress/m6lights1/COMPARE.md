# COMPARE: m6lights1 phase 1

Phase 1 has no Unreal render (phase 2). The comparison is photo measurement against the sim_core output, shown in `columns_topdown.png` (top-down, not a same-camera composite; none exists yet).

| Item | Photo (file, measured) | sim_core output | Match |
|---|---|---|---|
| Spacing, narrow street | 103: 22.9 m, 3.8 H | 22 m cells (golden test, 330 m gives 15 columns) | yes, within 19-26 m error |
| Arrangement, narrow one-way 7.25 m | 103: single row, one side | single row | yes |
| Arrangement, wide 10 m | 101: alternating sides | staggered | yes |
| Height | 102, 103: 5.4-6.0 m | 6 m | yes |
| Height, older streets | 101: 8.3 m, 104: 7.5-8 m | 6 m only | NO, FAULTS item 5 |
| Outreach | 102, 103: under 0.7 m | 0.6 m | yes |
| Position | 101, 103, 104: back of footway | footway_inset 0.3 m from back | yes |
| Corner column | 102, 113: one column just past kerb radius | one corner column per side, none beside it | yes |
| Opposite the T mouth | not in 102/113 frame | none, 75 m gap | unknown, FAULTS item 4 |

Reference files opened: the five photos listed in MEASURE.md.
