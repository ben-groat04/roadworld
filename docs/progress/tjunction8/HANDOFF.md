# HANDOFF phase 1 to phase 2 (tjunction8)

State: branch agent/tjunction8, worktree roadworld-wt/tjunction8. All code, tests and data are committed.

Suites (final state): gcc (MinGW, Release, build/): 475 cases, 475 passed, 1 skipped; 3441668 assertions, 4 failed (2 pier in test_structure_mesh.cpp, 2 roundabout strip in test_kerb_edge.cpp: the known ones). MSVC (Visual Studio 18 2026, Release, clean configure and build, run directly): the same 475/475 and the same 4. Scene check 20/21.

Tools (docs/progress/tjunction8): `node outline.mjs <case> [--out <dir>]` scores a case against traces_photo.json; `node hill.mjs <case> --params ...` fits spec.json parameters (it does not write); `node setspec.mjs <case> key=json`, then `node makelayouts.mjs` writes data/layouts/photo_cases/aerial_<n>.layout.json; `node hardstrip.mjs <cases>`.

Phase 2 should: render all cases (lib.mjs render, cc.sh composites), cold-read them, fix the 94 tail (needs a tapering-apron corner model, see STATUS BLOCKED), decide the 90 ghost island question (photo shows none), fit 81 with the give-way run pinned, and write the full FAULTS/COMPARE. Do not refit 78/79 without keeping their photo give-way run lengths (20.8 m, 21.8 m).

Disk: object files in build/ and the MSVC dir (roadworld-scratch/tjunction8/bm) were deleted at the end to save space; rebuild with `cmake --build build`.
