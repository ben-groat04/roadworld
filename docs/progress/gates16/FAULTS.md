# FAULTS gates16 (own fault passes, written before any audit)

## Pass 1 (while building)

1. `tools/record_recovery.mjs` was refused by state_guard (it names signRecord outside tools/hooks). Moved to `tools/hooks/record_recovery.mjs`. Fixed.
2. delete_guard refused my own heredocs and edit scripts that contained recursive-delete text (the very item 4a). Worked with the Write and Edit tools. Fixed in code by item 4a.
3. First version of item 4a allowed a script that was written and run with a REAL recursive delete call and a computed path in the main checkout, as long as its text named no protected path. That broke guards11 G ("write the file, then run it in the same command"), which pins the old rule. I did not touch the old test: the rule was narrowed so only delete text inside a string or a comment is text; a real call keeps the old refusal. My own test rows A were rewritten to match (not the old rows).
4. The not-opened reason parser read only the LAST parenthesis, so "(Duplicate of entry 3 (same picture))" was refused. The outer parenthesis is now tried as well. Fixed (guards16 D).
5. test_hooks.mjs failed 5 rows after the item 5 change: the temp main checkouts it builds copy a fixed list of tool files and `tools/ref_rules.mjs` was not in it (ERR_MODULE_NOT_FOUND), plus one fixture used "file could not be decoded" as a not-opened reason. Copy lists and the fixture reason updated; the row still tests the same thing (a not-opened line with a legitimate reason is allowed). Fixed.
6. test_guards16 section H: the child exit event was awaited after it had already fired (unsettled top-level await), and `run_suite --script` needs a real git repo with a committed script and CP_SUITE_BASE. Fixed in the test.
7. Section E first version appended a byte to a frame to test "edited after the record"; that makes the PNG undecodable, so the decode message came first. The row now overwrites the frame with another valid picture. Fixed.
8. Item 4b could not be reproduced (see STATUS). Added 30 rows that pin the behaviour so a regression shows.

## Pass 2 (probes after the last code change, through the real hooks)

- delete_guard: 10 forms of section A plus the 68 cases of test_hooks and guards11 G pass: a `.md` note with `rm -rf docs/reference` prose and a nested heredoc is allowed; `rm -rf <main>/docs/reference`, an interpreter-fed heredoc deleting main, a written-and-run script with a real computed-path call near main are refused; a written script holding delete text only inside a string or comment is allowed.
- git_guard G3: 20 refused forms (checkout, restore, reset, rm, mv, read-tree; relative, absolute, `:/`, `-C <main>`, `--` separators) and 14 allowed forms (other paths, other repos, branch switch) through the real hook.
- ensureSecret ordering: legacy present + no home secret + a signing event first, run in a child process with the secret folder redirected: 9 legacy-signed records still verify after the first signing, the home key equals the legacy key, the old file is deleted only afterwards; unreadable (a directory in its place) and empty legacy files stop the signing with no new key created.
- time_guard: a hung listing command (30 s) with a live marker decides in under 3 s with no FAIL-OPEN; without a marker the 0.9 s listing is retried and decides; without a marker and a listing that never answers the FAIL-OPEN line still appears (bounded: 300 ms plus 3000 ms).

## Pass 3 (cold read of what a reviewer would say)

1. "The retry makes a stuck listing cost 3.3 s per hook call." True, but only when no live marker exists and a run of this program is on record; the hook timeout in settings.json is 15 s. Accepted, stated in STATUS item 7.
2. "A killed run_suite leaves a marker." A marker with a dead pid is ignored, and one past its time limit plus 60 s is ignored even if the pid was reused (guards16 H).
3. "recoverAudits writes records for audits that were refused for a real reason." It writes only when the folder has a release line for a DIFFERENT builder id, the auditor's launch line, and an AUDIT.md that passes the structural check (so an audit that breaks a rule, including the new not-opened rule, is listed as not recovered with the reason).
4. "The Unreal writer can be given any hash." It computes the hashes from the files it is given; the gate re-computes both and compares. A record cannot say more than the files hold. What no gate can show is that the frame really came from Unreal; the existing playtest-log citation rule for `[unreal]` COMPARE rows stays as the second check.
5. "Old hand-in folders may now fail check_handin." Any STATUS.md or AUDIT.md with a not-opened line and an economy-style reason fails the new check. This is the intended effect; the tjunction7 AUDIT.md is the known case (see usage step 2).

## Residual

- 4b not reproduced (reason b).
- Unreal scripts not run (no editor here); `screenshot_views.py` not syntax-checked (no python). The Run-Playtest records carry `camera_unavailable` and `no mask: <reason>` until a later Unreal round supplies a camera and a mask.
- `record_recovery` not run against the real state (main session only, by instruction).
- Same-user code can still read the signing secret (accepted residual, ruling of gates15); the ordering fix protects the records from an accidental key replacement, not from a deliberate forger.
