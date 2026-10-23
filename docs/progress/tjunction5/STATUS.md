## Skipped, refused or failed
- UNVERIFIED: MSVC suite not run (attempt failed: disk at 100%, "The system cannot find the path specified."). gcc (MinGW 16.1, Ninja Release) clean build: 459 test cases, 459 passed, 1 skipped; 3,444,686 assertions, 3,444,684 passed, 2 failed (the known should-fail pier case, reported as success).
- Not done, owned elsewhere: 81 ghost-island pocket and hatching; roundabout items.
- 90 default corner stays 1.6 m RMS from the trace (rule row, no typed override); 78 corner 1.3 m large; 79 and 91 minor look faults (FAULTS.md Residual).
- References opened: 9 of 18 listed.
- not opened: MATCHED.md (reason: earlier context compacted; superseded by round-4 hand-in numbers)
- not opened: round-1 AUDIT.md (reason: earlier context compacted; superseded by tjunction4 AUDIT.md)
- not opened: tjunction4 STATUS.md (reason: tjunction4 AUDIT.md and FIRST_LOOK.md read instead)
- not opened: tjunction4 FAULTS.md (reason: as above)
- not opened: B1_top_down.png (reason: earlier context compacted)
- not opened: auditor skew render 1 (skew_a.png) (reason: replaced by own skews_sheet.png)
- not opened: auditor skew render 2 (skew_b.png) (reason: as above)
- not opened: auditor skew render 3 (skew_c.png) (reason: as above)
- not opened: road-marking-rules.md (reason: earlier context compacted; rules edited via marking_rules.json source notes)

References opened: 9 of 18 listed.

## Reference files opened
Case: 1 plain rural T, skewed | Opened: aerial/77_oxon_ortho_tjunction_rural_t15_12cm.png, aerial/81_oxon_ortho_tjunction_rural_t7_12cm.png, aerial/80_oxon_ortho_tjunction_rural_hatched_edge_t8_12cm.png
Case: 2 wide mouth | Opened: aerial/78_oxon_ortho_tjunction_triangle_t16_12cm.png, aerial/79_oxon_ortho_tjunction_triangle_t36_12cm.png, aerial/94_oxon_ortho_tjunction_wide_mouth_a41_12cm.png
Case: 3 lane joining a road | Opened: aerial/89_oxon_ortho_lane_tjunction_single_track_c3_12cm.png, aerial/90_oxon_ortho_lane_tjunction_single_track_c11_12cm.png, aerial/91_oxon_ortho_lane_tjunction_single_track_c9_12cm.png

## Prior audit items (tjunction4 AUDIT.md 1-14, FIRST_LOOK.md)
| item | state | evidence |
|---|---|---|
| 1 90 lower corner | fixed | lane row sweeps turn-in corner; dashes end at island; RMS 1.61 default; c90 |
| 2 centre patterns (94 ladder through, 80 rails, 81 pair, 90 bold solid + one arrow) | fixed | c94, c80, c81, c90; test_tjunction5 |
| 3 side-road marks 78, 90, 80 stub | fixed | c78, c90; 80 stub 4.9 m (photo 4.5) |
| 4 89 worn row, 91 triangle | fixed | unmarked-set test rewritten; c89, c91 |
| 5 89 gap | fixed | centre dashes continuous through the mouth |
| 6 default corner shape | fixed by rows | per-class tangent rows; override only 89 (reason in FIT.md); 16/16 test row replaced |
| 7 81 lower corner | open, reason (b) | IoU 0.501 plain / 0.849 gamma, traced corners 0.641; trace doubtful; ghost pocket owned elsewhere |
| 8 registration claims | fixed | 80 re-registered; offsets in FIT.md |
| 9 u2 kerb ends | fixed | taper in u2_kerbed.png, test_tjunction5 |
| 10 90 one-sided margin | fixed | half_backward |
| 11 curvature | measured | FIT.md table |
| 12 tests without a photo | fixed | removed or re-based (FIT.md source cited) |
| 13 Unreal wiring | listed below | |
| 14 owned elsewhere | open | roundabout rounds, ghost-island round |
| FIRST_LOOK skews comment (acute should get larger radius) | rejected, reason (b) | main-session rule and photo fits: acute tight, obtuse sweeping; FIT.md |
| new: 94 and 80 ladder widths | fixed | ladder_narrow 0.8 m, ladder_centre 1.5 m |

## Own fault list
See FAULTS.md (Pass 1-3, Residual).

## Changes
Conic bellmouth corners with per-class tangent-length rows (turn-in pair), kerb strips taper, asymmetric cross-section `half_backward`, marking `through` rule, ladder styles, worn/unmarked sets, spec.json per-case registration, tools. Tests: test_tjunction5.cpp (9 cases) plus re-based tjunction tests.

## Images
Composites (private) docs/reference/_compare/tjunction5/: c77 c78 c79 c80 c81 c89 c90 c91 c94, skews_sheet, u2_kerbed (.png). See COMPARE.md, INDEX.md.

## Unreal wiring (for QUEUE)
- New region keys: run_out_m, set_back_m, turn_in_run_out_m, turn_in_set_back_m in corner_radius_by_class.
- Road-type half_backward; marking BoundaryRule through.
- New styles: ladder_rails, ladder_narrow, centre_solid_bold.
- New marking sets: rural_hatched, rural_hatched_through, lane_unmarked, rural_plain_centre, rural_solid_centre, rural_warning_centre, lane_triangle, rural_lane_dashed.
- New road types: rural_access_9m, rural_lane_5m_dashed, a_road_rural_wide_dashed, b_road_rural_hatched.
- Layout JSON corner taper; conic corner geometry.
- Owner's gripe: "why is the workflow so bad at doing realistic roundabouts?" (11 Oct) goes with these.
