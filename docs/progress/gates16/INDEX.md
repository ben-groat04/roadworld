# Index, round gates16 (tooling: no renders)

HANDIN: no-visual. The evidence of this round is runs and tests, not pictures.

| File | What it holds |
|---|---|
| STATUS.md | skipped or unverified, items table (ROUND NOTE items 1 to 7), prior audit items (gates15 AUDIT.md), good/bad table per new gate, suite counts, usage of record_recovery for the main session, merge text |
| FAULTS.md | own fault passes and Residual |
| COMPARE.md | no-visual note |
| fail_first_test_guards16.txt | `test_guards16.mjs` against the code of b9e2427: 45 FAIL / 62 ok |
| suite_*.log | one log per test program (16), run one at a time under `timeout 600` with CP_GATE_STATE_DIR in scratch |
| INDEX.md | this list |
