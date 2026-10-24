# COMPARE gates16

No-visual round: no renders, no reference photos. The comparison is before and after on the same tests: `fail_first_test_guards16.txt` is `test_guards16.mjs` (182 rows) run against an export of commit b9e2427 (main before this round): 45 FAIL, 62 ok. Sections D to H crash on the old code (missing module or function) and show as one FAIL row each; sections A to C run row by row. The ok rows are the ALLOW rows and the section B rows that pin behaviour that was already correct.

Where the expected values came from: the faults 1 to 4 of `docs/progress/gates15/AUDIT.md`, the 24 Oct gate.log (time_guard FAIL-OPEN lines at 12:32 to 12:34 UTC, and the three audits refused for "no record of who built this folder"), the coordinator's message about the nine old audit records, and the ROUND NOTE of the brief. No test pins a fault. Two old rows moved with the rule (test_hooks fixture reason "file could not be decoded" became "does not exist"), none was loosened.
