# FAULTS (m2fix5b, builder self-audit)

## Pass 1
- A/B doctest chunked vs whole-box neighbours failed: the old rule let a far long road shape the ground inside its bounding box. Fixed by chunked pairing everywhere (classify, medians, support, nbr, tile jobs) and by limiting a neighbour's query box to the part of its reach that touches the road. The test now asserts the real property (ground far from the diagonal equals the lattice alone) instead of "chunked == boxed", which was wrong.
- Several of my runs of that test used a stale binary (the shell had no cmake on PATH and a grep hid the build failure): found because the output did not change, rebuilt, results re-read.

## Pass 2
- Edit scaling test: thread-CPU time hid the parallel mesh and cover work; switched to wall clock. First asserting runs: vegetation layer 67 ms at 20 roads on the game thread, now generated on threads, 20 ms. Far-corner worker latency 4.5 s at 932 roads (one 1900 m road classified on one thread), now per-sample plans split over threads, 1.6 s.
- A 1.5x growth check on wall-clock medians is sensitive to other builders on the machine: a 228-road far-corner series once showed a 983 ms outlier and a 179 ms median. The test uses medians but can be flaky under heavy load.

## Pass 3
- Cold read as an auditor: the engine items are not done (first in STATUS); worker latency is still 1 to 2 s per edit at 228+ roads and grows with the longest road touched; single edits touch the 100 ms limit under load (maxima 101.9 to 127 ms); chunks give 24 of 25 re-prepared roads instead of 25 in the doctest world (the reach boxes are about 100 m wide, wider than the lattice spacing), so the saving there is small; the test pins correctness and far-field behaviour more than the count.

## Residual
- All engine and picture items of the brief (D2 engine measurement, D3, D4 timing guard, D5, D6, D7 MSVC), see STATUS.
- Worker latency per edit (1 to 2 s at 228 and 932 roads) grows with the longest road touched; the fix is partial re-preparation of a long road.
- The edit-scaling doctest takes about 2 minutes (it builds 932 roads) and its medians depend on machine load.
