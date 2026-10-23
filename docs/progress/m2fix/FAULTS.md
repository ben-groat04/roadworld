# FAULTS (m2fix)

## Pass 1 (opened the pre-fix pictures in before/ and the old composites; question: what would a player who knows the prototype say?)
1. Header "A road / dual carriageway" vs "c'way" in the advisories (prototype: c'way). Fixed; asserted in s18 and s20.
2. Refusal line printed twice after a refused click, and the ghost stayed red for 5 s after leaving the bad spot. Fixed.
3. Warning sign drawn as an empty box. Fixed with a triangle (the real sign is impossible).
4. Ctrl+Z in an open stroke undid a finished road (stale reference hazard). Fixed and decided.
5. Old states sat on 30-40% slopes, so every number looked wrong though it was right; states moved to the flat valley floor, natural-terrain states added.
6. Not in the brief: the playtest window was never parked (cause of the mouse flake); a drag-based probe broke later drags. Fixed.
7. Not in the brief: the finishing tests asserted nothing about meshes, ends, stack depth: now asserted.

## Pass 2 (opened pics1 renders and the composites)
1. The cross glyph is small next to the prototype's. Not fixable with this font (too pedantic to notice).
2. Ghost width now matches the prototype's total width (sim since roadtool3).
3. The sandbox terrain has no relief shading, so n1 and n2 do not look like a valley and a hill although the numbers say 46 m and 15 m. Sandbox look: out of scope. The ghost visibly runs over the hill in n2.
4. No profile panel, G2 tick, tuning or scene bar: M3.
5. The bottom-left coordinate block and bottom cue bar are not in the prototype (kept: the playtest reads them).

## Residual
- Shallow-angle crossing scenario NOT built: a same-level crossing joins into a junction and a crossing in the band is refused; both are sim_core rules with sim tests; the Unreal refusal path is pinned by s28 (2.4 m, refused). No join picture at 15 degrees was made.
- Asphalt under terrain (renders/20_st_n3_road_on_scarp.png): earthworks.
- U+26A0 glyph: needs a font download (owner).
- Mouse flake: cause found, 3 clean runs only.
