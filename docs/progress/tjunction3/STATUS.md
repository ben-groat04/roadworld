## Skipped, refused or failed

BLOCKED: reference photos missing | tried: opened aerial 77, 80, 81 (File does not exist); listed roadworld/docs/reference (only _compare/roundabout2-audit, created Oct 22 21:50); searched Programming/, all roadworld-wt* worktrees and roadworld-scratch for *oxon*, MATCHED.md, aerial folders; Recycle Bin empty | blocked by: docs/reference/aerial, MATCHED.md and the aerial INDEX no longer exist (gitignored, so git cannot restore; looks like a wipe of the main checkout around 21:50) | needs: owner/main session to restore docs/reference from backup or supply the lat/lon of aerial 77-81 and 89-91 (fetch.mjs in roadworld-scratch/tjunction2 can re-fetch).

References opened: 0 of 8 listed (aerial 77-81 not opened: files missing). Only derived rot77..rot81 copies exist in roadworld-scratch/tjunction2.

No code, data or test changed. Not done: all audit items, road-type hard strip measurement, tests, MSVC, scene check.

## Prior audit items
| item | status |
|---|---|
| all 14 faults and 14 next-builder items of tjunction2 AUDIT.md | open: not started, blocked by missing photos |

## Done
Merged main into agent/tjunction3 (a943dfe); deleted tracked build-agent-rp*.log (e39eec4); clean gcc build started in build/.
Lead on fault 1: pavement bands (junction_geometry.cpp ~382-421) and roundabout kerb lines use kerb_left/right (include verge) while the fill uses paved_left/right.
