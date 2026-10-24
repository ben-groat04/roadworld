# STATUS gates16 (hook and gate tooling, no renders)

## Skipped, refused or failed
HANDIN: no-visual
References opened: 10 of 10 listed. Opened: gates9 AUDIT.md and STATUS.md (heads), the gates15 AUDIT.md (read in full: it holds the 4 faults of this round), tools/make_brief.mjs and tools/check_handin.mjs (the parts this round touches), every file of tools/hooks (listing; read state_guard_impl, delete_guard_impl, git_guard_impl, time_guard_impl, lib, audit_lib, handin_gate_impl in the touched parts), .claude/settings.json, docs/AGENT_CONTRACT.md items 17 and 20 to 29, the 6 files of docs/templates (listing, STATUS.md template read), CLAUDE.md sections "Hooks enforce", "Two gates", "Main session", and the live gate.log of the main checkout (read only: tail, line count).

- NOT RUN LIVE: the Unreal side. `unreal/tools/Run-Playtest.ps1` and `unreal/tools/py/screenshot_views.py` now call `tools/unreal_frame_record.mjs`, but there is no editor or build in this worktree, so neither script was run. The writer itself, the picture gate and the CLI are tested on fixture frames (guards16 E). `screenshot_views.py` was not syntax-checked (python is not installed here). Run-Playtest cannot know the camera or the mask: it writes `camera_unavailable` and `no mask: ...` with the reason, which the gate accepts for Unreal frames; a later Unreal round with a custom-depth mask or the camera from the editor will give stronger records.
- NOT RUN against the real state: `tools/hooks/record_recovery.mjs` (migrate and audits) was only run on scratch state folders and fixture gate.log files. The main session runs it after the merge (usage below). I never touched the main checkout's `.claude/state` or the signing secret.
- Item 4b (gates15 audit fault 2, gate.log read by `node -e` with an absolute path) could NOT be reproduced: every relative and absolute form is allowed by the real state_guard hook and its reads are allowed, while writes are refused (guards16 B, 30 rows). No code change; recorded below as reason b (the audit's reading is doubtful) with the evidence. The audit's refusal probably came from a different part of the command (a `.claude/state` path combined with another word), which I could not identify from the audit text alone.
- One thing this round changed that the brief did not name: `tools/hooks/lib.mjs ensureSecret` now REFUSES to create a new random key while a legacy `<state>/ack_secret` exists but cannot be read or is empty (coordinator message 24 Oct, nine old audit records on main). The old code generated a new key in that case.
- Existing tests edited (not loosened): `test_hooks.mjs` copy lists (the temp main checkouts now also copy `tools/ref_rules.mjs`, which `check_handin.mjs` and `audit_lib.mjs` import), and one fixture row whose "not opened" reason was "file could not be decoded": it now says "does not exist", the only accepted reason besides "duplicate of". Nothing else in an old suite changed; all suites pass (counts below).
- Observed, not changed: the delete_guard refuses my own shell edit scripts and `sed` lines that hold recursive-delete text (this is the real behaviour item 4a leaves in place for REAL calls); I used the Edit and Write tools for those files.

## Items

| # | Decision (main-session ROUND NOTE, 24 Oct) | What changed | Proving tests |
|---|---|---|---|
| 1 | Released hand-ins keep a builder record; one-time recovery of three audits | The release path already writes a signed released builder record (gates13, `released/` folder, `readBuilderOrReleased`). NEW `tools/hooks/record_recovery.mjs audits [--apply]`: finds `gate=audit` lines with `audit_failed_written` and "no record of who built this folder", needs a handin release line for the folder naming a different builder, a SubagentStart (inject) line for the auditor, an AUDIT.md whose `Auditor agent:` equals the auditor and that passes `checkAuditFile`; then writes the released record and the audit record through the normal writers (recordReleased, recordAudit) with the log times, and logs RECOVERED. Dry run by default; refuses NODE_OPTIONS and preloads. Nothing is hand-signed. | guards16 F (26 rows: dry run writes nothing, apply, idempotent, 7 not-recovered cases, CLI), test_hooks release rows (gates13 D6) |
| 2 | Migrate old-key records to the new key | `record_recovery.mjs migrate [--apply] [--legacy-secret <file>]`: verifies each record under builders/, audits/, released/ with the current key, else with the legacy key (old location `<state>/ack_secret`), re-signs once (only `sig` changes), logs one MIGRATED line per record, lists the ones that verify with neither as UNMIGRATED. SAFE ORDER (coordinator, 24 Oct): when the legacy key is still in place and no home key exists yet, every record is first verified with the LEGACY key, then the key is moved by `ensureSecret` (copies the legacy value, never generates a new one), a KEY_MOVED line records how many verified. `ensureSecret` itself: never generates while a legacy file is present; unreadable or empty legacy file stops the signing with an error; the old file is removed only after the new file reads back equal. | guards16 F (migrate: dry run, apply, MIGRATED lines, idempotent, neither-key records, no legacy), guards16 G (10 rows: legacy present + no home secret + a signing event first keeps the legacy key; 9 legacy-signed records all verify; unreadable and empty legacy refuse; first install makes a new key; migrate dry run, apply, KEY_MOVED, second run) |
| 3 | Unreal render-record writer; picture gate accepts it | NEW `tools/unreal_frame_record.mjs` (`writeRecord`, CLI `--frame` or `--dir`, `--map`, `--fov`, `--camera x,y,z,pitch,yaw,roll` or `--camera-unavailable "<20+ chars>"`, `--mask <png>` or `--no-mask "<reason>"`): writes `<frame>.stats.json` with source "unreal", written_by, map, fov, camera, resolution, png_sha1 and frame_hash, and mask hash and road_px or `no_mask`. `gates_lib.unrealRecordProblems` (called from `pictureProblems` for `source:"unreal"`): frame present, over 10 KB, decodable, hash and size match, at least 320x180, map, fov 1 to 170, camera or reason, at least 16 colours, then a mask (hash, plain PNG, same size, stray at most 5 percent, road_px agrees, road at least 1 percent) or `no mask: <reason 10+ chars>`. `Run-Playtest.ps1` (new `-Fov`, writes records for every frame of the run) and `screenshot_views.py` (per frame, camera from look_at) call the writer. The old `[unreal]` COMPARE row exemption is unchanged. | guards16 E (29 rows: good with mask, no mask, camera unavailable; 17 bad forms; CLI; script wiring) |
| 4a | delete_guard false positive on heredocs | A heredoc that only WRITES a script is text until a later part of the same command runs it. When run: delete text inside a string literal or a comment is text; a REAL recursive-delete call with a non-literal path keeps the old rule (refused near the main checkout or a worktree; guards11 G still passes unchanged); a body that names roadworld, the main checkout, a worktree or docs/reference with a delete call is refused. A `.md` note with a nested heredoc (other tag), `rm -rf` prose and `rmtree` text is allowed. Interpreter-fed heredocs unchanged. | guards16 A (10 rows), guards11 G |
| 4b | state_guard: gate.log by `node -e` both path forms | Not reproducible, tests pin the behaviour (see the skipped section) | guards16 B (30 rows) |
| 4c | git_guard: settings.json from another revision | New rule G3 in the main checkout for EVERY agent (no HANDIN_DIR needed): `git checkout`, `restore`, `reset`, `rm`, `mv`, `read-tree` whose path arguments resolve to `.claude`, `.claude/settings.json` or `settings.local.json` (relative, absolute, `:/` top path, `-C <main>`) are refused. Other paths, other repos and worktree checkouts unchanged. | guards16 C (36 rows: 20 REFUSE, 14 ALLOW, real hook rows) |
| 5 | "not opened" reasons | NEW `tools/ref_rules.mjs`: a "not opened" line is accepted only with the reason "does not exist" (also "doesn't exist", "is missing from disk") or "duplicate of <entry>"; reason = the last parenthesis (or the outer one when nested) or the text after the file name. Used by `check_handin.mjs` (STATUS.md) and `audit_lib.parseAudit` (AUDIT.md, which the auditor's finish gate runs). | guards16 D (23 rows: 10 refused reasons incl. "economy", 5 accepted, the tjunction7 form, STATUS through the real check_handin, AUDIT through parseAudit) |
| 6 | Tests for each item, suites one at a time, fail-first | All of the above; `fail_first_test_guards16.txt` | see Suite counts |
| 7 | time_guard second-copy check must not depend on a slow process listing (coordinator) | `run_suite.mjs` writes a run marker `<state>/running/<pid>-<ts>.json` {pid, child_pid, name, worktree, started, secs, round} when the test program starts and removes it when the run ends. `time_guard_impl.liveMarkers` checks markers first: a live pid (process.kill signal 0; EPERM counts as alive), the same program name and worktree, and inside its own time limit plus 60 s, refuses the second copy at once with no process listing. Without a marker the old path runs, now with ONE retry at a 3000 ms bound before the FAIL-OPEN line (which names both bounds and the missing marker). | guards16 H (18 rows: live marker refuses with a hung listing command and no FAIL-OPEN in under 3 s; dead pid, stale, other worktree, other program, junk file allowed; run_suite writes and removes the marker in a real run), guards11 A |

## Prior audit items (docs/progress/gates15/AUDIT.md "For the next builder", and its faults)

| Audit item | Status | Proof |
|---|---|---|
| 1 LOW delete_guard false positive: heredoc writing a script with recursive-delete text, then running it; and a .md note with a nested heredoc plus `rm -rf` prose | fixed | guards16 A rows "writing a script that holds fs.rmSync, not run", "written and run on a scratch path", ".md note with a nested heredoc (other tag)"; real calls still refused (guards11 G, guards16 A) |
| 2 LOW state_guard: `node -e` read of gate.log refused with an absolute path | open for reason b (the audit's reading is doubtful): could not reproduce | guards16 B: relative, absolute, forward and back slash, quoted, `process.cwd()` joined forms all ALLOWED through the real hook, and writes refused for each; the live hook run on the same forms exits 0. If the auditor has the exact command, the next builder needs it. |
| 3 LOW git_guard allows `git -C <main> checkout <rev> -- .claude/settings.json` for agents with no HANDIN_DIR | fixed | guards16 C |
| 4 INFO test_record_lib prints no count line | fixed | `node tools/hooks/test_record_lib.mjs` now self-checks and prints `test_record_lib: 4 passed, 0 failed` (suite_test_record_lib.log) |
| ROUND NOTE items 1 to 7 | fixed, see Items | guards16 A to H |

## Good and bad hand-in per new gate (made-up inputs, run in guards16)

| Gate | Good input (passes) | Bad input (refused) | Test |
|---|---|---|---|
| not-opened rule (STATUS and AUDIT) | `not opened: docs/reference/a.jpg (does not exist)`, `(duplicate of street/b.jpg)` | a reason such as cost-saving, clock, token budget or file size; an empty reason | guards16 D |
| Unreal frame record | 330x190 noise frame + record with mask and road_px, or `no mask: custom depth is not enabled in this level`, or camera_unavailable with a reason | frame edited after the record, wrong frame_hash, no map, fov 400, camera with 2 numbers, no camera and no reason, no mask field, 200x100 frame, a few-hundred-byte frame, one-colour frame, mask swapped, wrong road_px, empty mask, mask equal to the frame, frame deleted | guards16 E |
| record_recovery audits | release line + inject line + AUDIT.md of the logged auditor | no inject line, no release line, auditor equals builder, no AUDIT.md, AUDIT.md of another agent, AUDIT.md with an "economy" not-opened line | guards16 F |
| ensureSecret / migrate | legacy key present, home empty, a signing event first | legacy file unreadable or empty | guards16 G |
| time_guard markers | a marker of this worktree with a live pid | (allowed:) dead pid, stale start, another worktree, another program | guards16 H |
| git_guard G3 | `git checkout -- docs/x`, `git -C other checkout ...` | `git checkout <rev> -- .claude/settings.json` and restore, reset, rm, mv, read-tree forms, absolute and `:/` paths | guards16 C |
| delete_guard heredoc | script written holding delete text in a string or comment | a real delete call with a computed path run near main; a body naming the protected folder | guards16 A |

## Reference files opened

Case: gates16 brief (tooling, no photos) | Opened: C:/Users/bgbg0/Documents/Programming/roadworld-wt/gates10/docs/progress/gates9/AUDIT.md, C:/Users/bgbg0/Documents/Programming/roadworld-wt/gates10/docs/progress/gates9/STATUS.md, C:/Users/bgbg0/Documents/Programming/roadworld-wt/gates16/docs/progress/gates15/AUDIT.md, C:/Users/bgbg0/Documents/Programming/roadworld-wt/gates16/tools/make_brief.mjs, C:/Users/bgbg0/Documents/Programming/roadworld-wt/gates16/tools/check_handin.mjs, C:/Users/bgbg0/Documents/Programming/roadworld-wt/gates16/tools/hooks, C:/Users/bgbg0/Documents/Programming/roadworld-wt/gates16/.claude/settings.json, C:/Users/bgbg0/Documents/Programming/roadworld-wt/gates16/docs/AGENT_CONTRACT.md, C:/Users/bgbg0/Documents/Programming/roadworld-wt/gates16/docs/templates, C:/Users/bgbg0/Documents/Programming/roadworld/.claude/state/gate.log

## Own fault list and residual

Full passes in FAULTS.md. Residual: item 4b not reproduced (reason b); the Unreal scripts and `record_recovery` were not run against the real editor or the real state.

## Changes (file:function)

- `tools/hooks/record_recovery.mjs` (new): `migrate`, `recoverAudits`, CLI.
- `tools/hooks/lib.mjs`: `ensureSecret` (legacy key rules).
- `tools/unreal_frame_record.mjs` (new): `writeRecord`, CLI. `tools/gates_lib.mjs`: `UNREAL_MASK_CLASSES`, `unrealRecordProblems`, `pictureProblems` (unreal branch). `unreal/tools/Run-Playtest.ps1`, `unreal/tools/py/screenshot_views.py` (`write_frame_record`).
- `tools/ref_rules.mjs` (new), `tools/check_handin.mjs`, `tools/hooks/audit_lib.mjs: parseAudit`.
- `tools/hooks/delete_guard_impl.mjs: codeText, analyse (stripText, script bodies)`; `tools/hooks/git_guard_impl.mjs: analyse (G3)`.
- `tools/hooks/time_guard_impl.mjs: liveMarkers, pidAlive, runningDir, processRunning retry, main`; `tools/run_suite.mjs` (marker).
- `tools/hooks/test_guards16.mjs` (new, 182 rows), `tools/hooks/test_hooks.mjs` (copy lists, one fixture), `tools/hooks/test_record_lib.mjs` (self-check count line).

## Images that carry each claim

No-visual round: none. The evidence is the suite logs (`suite_*.log`) and `fail_first_test_guards16.txt` in this folder.

## Suite and checks

All 16 test programs ran one at a time under `timeout 600` with CP_GATE_STATE_DIR in scratch (live gate.log not written; guards16 ends with a "no line of this run reached the real gate.log" check), after the last code commit. They were not run through run_suite.mjs because this round changes the suites and run_suite. Logs: `suite_*.log` here.

guards6 32, guards7 28, guards8 56, guards9 54, guards10 107, guards11 170, guards12 95, guards13 139, guards14 97, guards15 162, guards16 182, test_hooks 419, test_gates 514, test_worktree_tools 27, test_backup_reference 56, test_record_lib 4; all 0 failed.

Fail-first: `fail_first_test_guards16.txt`: guards16 against the code of b9e2427: 62 ok, 45 FAIL (sections D to H crash as one FAIL row each; A to C row by row). The 62 ok rows are the ALLOW rows and the section B read rows (B pins behaviour that was already correct).

## Usage for the main session after the merge (run in the main checkout, dry run first; I did not run these)

1. `node tools/hooks/record_recovery.mjs migrate` then `node tools/hooks/record_recovery.mjs migrate --apply`. With the legacy key still in `.claude/state/ack_secret` and no home key, the dry run prints "key move pending": the nine old audit records verify with the legacy key; `--apply` moves the same key to `<home>/.roadworld-gate/ack_secret` (KEY_MOVED line) and deletes the old file only after the new one reads back equal. Records listed UNMIGRATED verify with neither key: tell me which and why.
2. `node tools/hooks/record_recovery.mjs audits` then `... audits --apply` for tjunction7, pvetrees1 (aa02618ec7e1cd8fe) and m3ui-r3 (ae44cdf2302367034). A not-recovered audit prints the missing evidence (for example an AUDIT.md that no longer passes the new not-opened rule: an "economy" line in tjunction7 would block it; the auditor would then re-state that line with a real reason, or the main session accepts that audit by hand).
3. Unreal rounds: pass `-Fov` to Run-Playtest if the camera differs from 50 degrees; add `--mask` when a custom-depth or ID mask exists.

## Merge text for main

1. docs/AGENT_CONTRACT.md, new item 30: "A hand-in released after 3 refusals keeps a signed released builder record, so the auditor's independence is checked. `node tools/hooks/record_recovery.mjs migrate|audits [--apply]` (main session, dry run first) re-signs old-key records and records audits that were refused only for a missing builder record, from gate.log evidence; nothing is signed by hand. ensureSecret never creates a new key while a legacy key file is present."
2. Item 31: "Unreal frames carry a record written by `tools/unreal_frame_record.mjs` (source unreal, map, FOV, camera or a reason it is unavailable, size, frame hash, and a mask or `no mask: <reason>`). The picture gate counts it for Unreal frames; Run-Playtest.ps1 and screenshot_views.py write it."
3. Item 32: "In STATUS.md and AUDIT.md a `not opened` line is accepted only with the reason `does not exist` or `duplicate of <entry>`. Economy, time, context, size and `already saw the others` are not reasons."
4. CLAUDE.md hooks paragraph: add "git_guard refuses `git checkout|restore|reset <rev> -- .claude/settings.json` in the main checkout for every agent; time_guard decides the second-copy check from run markers (`<state>/running`, written by run_suite.mjs) before any process listing."
5. docs/QUEUE.md: add "gates16 reported" and two follow-ups for the next Unreal round (real masks and camera in the Unreal frame records) and for the auditor of item 4b (the exact failing command).
