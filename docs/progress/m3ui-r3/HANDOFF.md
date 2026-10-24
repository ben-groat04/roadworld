# m3ui-r3 phase 1 hand-off (builder a8ff759177a65727a)
## Skipped, refused or failed
- NOT DONE: fits and playtest updates for c12, c13, c15, c16, c17, the curved c18-c23 stroke, c29/c30 S road on the lake bank, and c37-c40 at the A road design level. Site B uses bearing 61 and a straight two-click stroke, not 64 and the curved one.
- BLOCKED c37-c40 meshes: bridge, portal and wall meshes are M5; only the road reads are checked.
- Not in this round (r4): edit-tool cases 31-36, 41, 42.
- Fit tools (locate, refine) were lost in the scratch wipe incident (see FITS.md); not rebuilt. refine.exe run timed out earlier.
- No composites (phase 1 rule). References opened: not counted, screenshots 01-03, 08b, 09, 24, 25, 31-44 and the 6 named documents were NOT opened by me this session; no claim is made about them.
- Ground layer (CPGroundLayer, CPSimWorld graded display ground) touched, which is another builder's area.
- Final MSVC build of the sim_core tests not run (sim_core unchanged apart from none; Unreal editor build is MSVC and succeeds).
## Done
- Graded display ground so roads are no longer buried (90856fe); ghost translucent film brightness 9000.
- Mouse-input loss root cause (window sits at 0,0) fixed by parking; 3 consecutive 114/114 full runs (run22-24) on the final build.
- Playtest rewrite: fitted clicks c03/c04/c10/c11/c14/c28, frame/ghost/colour/road assertions on rendered pixels (saved PNG readback).
## Next
Remaining fits above; round-trip with fresh builder; auditor.
