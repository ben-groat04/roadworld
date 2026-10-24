# FAULTS (m2fix5c phase 1b)

Pass 1

Own list (mechanics only; no render exists):
1. The worker limit is load sensitive: passes with 2 other test processes, fails with a compiler and an editor running. Needs a quiet run in phase 2 and an auditor clock check.
2. Dirty boxes use GradingRoad::reach (end_ext included) plus 24 m: an effect reaching further would leave a stale seam. The bit-for-bit test covers lattice, node move, corner move, join and undo, not tunnels or bridges.
3. The unchanged-edge skip compares only station inputs (s, x, y, z, h, br, tu, type, width); any new input must be added to same_input_road.
4. prepare is now the largest worker stage (about 100-140 ms at 932 roads): not reduced further.

Pass 2

Not run (no renders in this phase).

Residual

Items 1 to 4 stay open for phase 2 and the auditor.
