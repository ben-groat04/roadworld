# INDEX (tjunction2)

Renders (scratch, roadworld-scratch/tjunction2/r/<name>/<name>_top.png; regenerate with `bash docs/progress/tjunction2/run.sh <name> <gen.mjs args>`):
- b77, b80, b81, b78, b79: cases 1 and 2 at the photos' framing (8 px/m, 560 px); z77, z80: 24 px/m.
- k90left, k60left, k45left, k90right, k60right, k45right: synthetic skews, both driving sides.
- c89, c90, c91: case 3 (country_lane minor).
- r/before/*: round 1 binary, same layouts and cameras.

Composites: docs/reference/_compare/tjunction2/ (not committed).
Tools: gen.mjs, run.sh, comp.py. Tests: tests/test_tjunction_mouth.cpp. Suite: 407/407 test cases, 2 known baseline assertion failures.
