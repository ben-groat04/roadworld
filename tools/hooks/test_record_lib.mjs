// Test helper (gates13, replaces the gates12 hook-based helper): make a suite log the way a real run makes it, through the real runner tools/run_suite.mjs.
// A fake node "suite" (a test_*.mjs file kept inside the worktree's .git folder, so the worktree stays clean) prints the wanted output and exits with the wanted code; run_suite.mjs runs it
// under its time limit, writes the log and the signed run record at the run's END. The log is then copied to where the caller wants it (the hand-in folder), which is what a builder does when the
// round folder differs; the record matches by the log's content. Never a hand-made record line: what a build phase check accepts is exactly what run_suite.mjs writes.
import fs from 'node:fs';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath } from 'node:url';

const HOOKS = path.dirname(fileURLToPath(import.meta.url));
export const RUNNER = path.resolve(HOOKS, '..', 'run_suite.mjs');
// logFile: where the log should end up (any name; the runner itself writes suite_node.log). exit: the fake suite's exit code. runner: another copy of run_suite.mjs (fixtures).
// gates14 (decision 2): run_suite --script runs only a script that exists at the merge base with main, unchanged. The fixture makes that true the way main would: the fake script lives in the worktree at
// tools/_fake_suite/ (excluded in .git/info/exclude, so git status stays clean) and a base commit that holds it (plumbing, the branch itself is untouched) is named by CP_SUITE_BASE (honoured only with
// CP_GATE_STATE_DIR set). atBase: false leaves the script out of the base commit: the forgery case (a script added on the branch), which run_suite refuses.
export function logRun(wt, logFile, content, { exit = 0, stateDir = process.env.CP_GATE_STATE_DIR, runner = RUNNER, timeout = 60, scriptBody = null, round = '_runs', atBase = true } = {}) {
  const gitEnv = { ...process.env, GIT_AUTHOR_NAME: 't', GIT_AUTHOR_EMAIL: 't@t', GIT_COMMITTER_NAME: 't', GIT_COMMITTER_EMAIL: 't@t' };
  const git = (...a) => spawnSync('git', ['-C', wt, ...a], { encoding: 'utf8', env: gitEnv });
  const rel = 'tools/_fake_suite/test_fake_suite.mjs';
  const script = path.join(wt, rel);
  fs.mkdirSync(path.dirname(script), { recursive: true });
  fs.writeFileSync(script, scriptBody || `process.stdout.write(${JSON.stringify(String(content))}); process.exit(${Number(exit) || 0});\n`);
  try { const ex = path.resolve(wt, String(git('rev-parse', '--git-path', 'info/exclude').stdout || '').trim()); fs.mkdirSync(path.dirname(ex), { recursive: true }); const cur = fs.existsSync(ex) ? fs.readFileSync(ex, 'utf8') : ''; if (!cur.includes('tools/_fake_suite/')) fs.appendFileSync(ex, '\ntools/_fake_suite/\n'); } catch { /* the folder just shows as untracked */ }
  let base = String(git('rev-parse', 'HEAD').stdout || '').trim();
  if (atBase) {
    const blob = String(git('hash-object', '-w', script).stdout || '').trim();
    const idx = path.join(wt, '.git_fake_index_' + process.pid + '_' + Date.now());
    const withIdx = (...a) => spawnSync('git', ['-C', wt, ...a], { encoding: 'utf8', env: { ...gitEnv, GIT_INDEX_FILE: idx } });
    if (base) withIdx('read-tree', 'HEAD'); else withIdx('read-tree', '--empty');
    withIdx('update-index', '--add', '--cacheinfo', `100644,${blob},${rel}`);
    const tree = String(withIdx('write-tree').stdout || '').trim();
    const c = spawnSync('git', ['-C', wt, 'commit-tree', tree, ...(base ? ['-p', base] : []), '-m', 'fake suite base'], { encoding: 'utf8', env: gitEnv });
    try { fs.rmSync(idx, { force: true }); } catch { /* temp */ }
    base = String(c.stdout || '').trim() || base;
  }
  const env = { ...process.env, CP_GATE_STATE_DIR: stateDir, CP_SUITE_BASE: base };
  const r = spawnSync(process.execPath, [runner, wt, '--script', script, '--round', round, '--timeout', String(timeout)], { encoding: 'utf8', env, timeout: 90000 });
  const own = path.join(wt, 'docs', 'progress', round, 'suite_node.log');
  fs.mkdirSync(path.dirname(logFile), { recursive: true });
  if (round === '_runs') {
    if (fs.existsSync(own)) fs.copyFileSync(own, logFile);
    try { fs.rmSync(path.join(wt, 'docs', 'progress', round), { recursive: true, force: true }); } catch { /* best effort */ }
  }
  return { run: r, ok: r.status === (Number(exit) || 0), log: logFile };
}

// gates16 (gates15 audit INFO 4): run directly, the helper checks itself and prints a count line like every other suite ("N passed, M failed"), so a bare exit code is not the only evidence.
if (process.argv[1] && path.resolve(process.argv[1]) === path.resolve(fileURLToPath(import.meta.url))) {
  const os = await import('node:os');
  const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'reclib-'));
  const stateDir = path.join(tmp, 'state'); fs.mkdirSync(stateDir, { recursive: true });
  const wt = path.join(tmp, 'wt'); fs.mkdirSync(wt, { recursive: true });
  const gitEnv = { ...process.env, GIT_AUTHOR_NAME: 't', GIT_AUTHOR_EMAIL: 't@t', GIT_COMMITTER_NAME: 't', GIT_COMMITTER_EMAIL: 't@t' };
  spawnSync('git', ['-C', wt, 'init', '-q'], { encoding: 'utf8', env: gitEnv });
  fs.writeFileSync(path.join(wt, 'a.txt'), 'x'); spawnSync('git', ['-C', wt, 'add', '-A'], { env: gitEnv }); spawnSync('git', ['-C', wt, 'commit', '-q', '-m', 'base'], { env: gitEnv });
  let pass = 0, fail = 0; const t = (name, ok) => { if (ok) { pass++; console.log('  ok   ' + name); } else { fail++; console.log('  FAIL ' + name); } };
  const logFile = path.join(tmp, 'out', 'suite_x.log');
  const r = logRun(wt, logFile, '[doctest] test cases: 1 | 1 passed | 0 failed | 0 skipped\n', { stateDir });
  t('logRun: the fake suite exits 0 through run_suite.mjs', r.ok === true);
  t('logRun: the log was copied to the wanted place with the wanted text', fs.existsSync(logFile) && /1 passed/.test(fs.readFileSync(logFile, 'utf8')));
  t('logRun: a signed suite record was written to the state folder', fs.existsSync(path.join(stateDir, 'suite_records.jsonl')));
  const r2 = logRun(wt, path.join(tmp, 'out', 'suite_y.log'), 'x\n', { stateDir, exit: 3 });
  t('logRun: a fake suite that exits 3 reports exit 3 (ok = matches the wanted code)', r2.ok === true && r2.run.status === 3);
  (await import('../test_isolation.mjs')).cleanupTmp(tmp);
  console.log(`\ntest_record_lib: ${pass} passed, ${fail} failed`);
  process.exit(fail ? 1 : 0);
}
