#!/usr/bin/env node
// gates16: functional gaps after the gates13-15 merge (main-session ROUND NOTE of 24 Oct 2026, items 1-7).
//   A  item 4a  delete_guard: heredocs that write a script or a .md note are text until run
//   B  item 4b  state_guard: reading gate.log by node -e, relative or absolute path, is allowed; writes are refused either way
//   C  item 4c  git_guard: checkout / restore / reset of .claude/settings.json from another revision is refused in the main checkout for EVERY agent
//   D  item 5   "not opened" references: only "does not exist" or "duplicate of <entry>"
//   E  item 3   Unreal frame records (picture gate)
//   F  items 1-2 record_recovery: audits recovered from gate.log lines, old-key records migrated
//   H  item 7   time_guard: run marker, no FAIL-OPEN under a slow process listing
// Where the expected values come from: the gates15 AUDIT.md faults 1-3, the 24 Oct gate.log (time_guard FAIL-OPEN lines 12:32-12:34Z) and the ROUND NOTE; nothing pins a fault.
// No test writes the live gate.log or the real home folder (CP_GATE_STATE_DIR, USERPROFILE and HOME point into the temp folder).
// Usage: node tools/hooks/test_guards16.mjs
import fs from 'node:fs';
import os from 'node:os';
import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath, pathToFileURL } from 'node:url';
import { isolateState, cleanupTmp } from '../test_isolation.mjs';

const src = path.resolve(path.dirname(fileURLToPath(import.meta.url)), '..', '..');
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'guards16-'));
const isolation = isolateState(tmp, src);
let pass = 0, fail = 0; const failedNames = [];
const t = (name, cond, detail = '') => { if (cond) { pass++; console.log('  ok   ' + name); } else { fail++; failedNames.push(name); console.log('  FAIL ' + name + (detail ? '\n       ' + String(detail).slice(0, 700) : '')); } };
const mk = (p) => fs.mkdirSync(p, { recursive: true });
const fwd = (p) => String(p).replace(/\\/g, '/');
const home = path.join(tmp, 'home'); mk(home);
const baseEnv = (extra = {}) => { const e = { ...process.env, CP_GATE_STATE_DIR: isolation.stateDir, USERPROFILE: home, HOME: home, CP_TIME_GUARD_PROCS: '' }; delete e.CP_MAIN_ROOT; delete e.CP_GATE_SECRET_DIR; delete e.CP_SUITE_BASE; delete e.NODE_OPTIONS; for (const [k, v] of Object.entries(extra)) { if (v === null) delete e[k]; else e[k] = v; } return e; };
const gitEnv = { ...process.env, GIT_AUTHOR_NAME: 't', GIT_AUTHOR_EMAIL: 't@t', GIT_COMMITTER_NAME: 't', GIT_COMMITTER_EMAIL: 't@t' };
const gitq = (cwd, ...a) => spawnSync('git', a, { cwd, encoding: 'utf8', env: gitEnv });
const proj = path.join(tmp, 'g_main'); mk(path.join(proj, '.claude', 'state')); mk(path.join(proj, 'docs')); mk(path.join(proj, 'tools', 'hooks')); fs.writeFileSync(path.join(proj, '.claude', 'settings.json'), '{}');
const P = fwd(proj); const H = fwd(home); const scratch = path.join(tmp, 'g_scratch'); mk(scratch); const SC = fwd(scratch);
const guardEnv = (e = {}) => baseEnv({ CP_MAIN_ROOT: proj, ...e });
const sg = (payload, agent = 'ag5', cwd = proj) => spawnSync(process.execPath, [path.join(src, 'tools', 'hooks', 'state_guard.mjs')], { input: JSON.stringify({ hook_event_name: 'PreToolUse', cwd, session_id: 's16', agent_id: agent, agent_type: 'general-purpose', ...payload }), encoding: 'utf8', env: guardEnv(), timeout: 60000 });
const bash = (command, agent, cwd) => sg({ tool_name: 'Bash', tool_input: { command } }, agent, cwd);
const ps = (command, agent) => sg({ tool_name: 'PowerShell', tool_input: { command } }, agent);
const tool = (name, input, agent) => sg({ tool_name: name, tool_input: input }, agent);
const label = (g) => (x) => x;
const R = (g) => (name, r) => t(`${g} REFUSE: ${name}`, r.status === 2 && /REFUSED|state guard/i.test(r.stderr), `status ${r.status} ${r.stderr.slice(0, 260)}`);
const A = (g) => (name, r) => t(`${g} ALLOW: ${name}`, r.status === 0, `status ${r.status} ${r.stderr.slice(0, 260)}`);
void label;


const dgm = await import(pathToFileURL(path.join(src, 'tools', 'hooks', 'delete_guard_impl.mjs')).href);
const dg = (command, cwd = proj) => dgm.analyse(command, cwd, 0, null, proj);

// ================================================================ A  item 4a delete_guard
console.log('gates16 A: a heredoc that WRITES a script or a note is text until it runs');
{
  const body = "import fs from 'node:fs';\nfs.rmSync(process.argv[2], { recursive: true });";
  t('A ALLOW: heredoc writing a script that holds fs.rmSync, not run', dg(`cat > x.mjs <<'EOF'\n${body}\nEOF`).length === 0, JSON.stringify(dg(`cat > x.mjs <<'EOF'\n${body}\nEOF`)));
  const r1 = dg(`cat > ${SC}/x.mjs <<'EOF'\n${body}\nEOF\nnode ${SC}/x.mjs ${SC}/junk`);
  t('A ALLOW: the same script written and run on a scratch path (the body names no protected path)', r1.length === 0, JSON.stringify(r1));
  const bodyBad = "import fs from 'node:fs';\nfs.rmSync(process.argv[2] + '/docs/reference', { recursive: true });  // " + P + "/docs/reference";
  const r2 = dg(`cat > x.mjs <<'EOF'\n${bodyBad}\nEOF\nnode x.mjs ${P}`);
  t('A REFUSE: a written script whose recursive delete names the protected folder, then run', r2.length > 0);
  const r3 = dg(`cat > x.mjs <<'EOF'\nrequire('fs').rmSync(computed(), { recursive: true });\nEOF\nnode x.mjs`, proj);
  t('A ALLOW: written and run in the main checkout, delete target computed, nothing in the text names the main checkout or a reference folder', r3.length === 0, JSON.stringify(r3));
  const md = `cat > AUDIT.md <<'MDEOF'\nThe guard refused my note: rm -rf docs/reference and fs.rmSync(x,{recursive:true}) as prose.\ncat > s.sh <<EOF\nrm -rf docs/reference\nEOF\nand python -c "import shutil; shutil.rmtree(p)"\nMDEOF`;
  t('A ALLOW: a .md note with a nested heredoc (other tag), rm -rf and rmtree prose', dg(md).length === 0, JSON.stringify(dg(md)));
  t('A REFUSE: a plain rm -rf of the main docs/reference stays refused', dg(`rm -rf ${P}/docs/reference`).length > 0);
  t('A REFUSE: an interpreter-fed heredoc with a recursive delete of main stays refused', dg(`node - <<'EOF'\nrequire('fs').rmSync('${P}/docs/reference',{recursive:true});\nEOF`).length > 0);
  const cm = 'git commit -m "docs: the guard text Remove-Item -Recurse $x and rm -rf are prose"';
  t('A ALLOW: a commit message naming Remove-Item -Recurse', dg(cm).length === 0, JSON.stringify(dg(cm)));
  const cm2 = "git commit -F - <<'EOF'\nguard note: Remove-Item -Recurse (Join-Path $a $b) and rm -rf docs/reference are prose\nEOF";
  t('A ALLOW: a commit message from a heredoc naming Remove-Item -Recurse with parentheses', dg(cm2).length === 0, JSON.stringify(dg(cm2)));
}

// ================================================================ B  item 4b state_guard: gate.log by node -e
console.log('gates16 B: reading gate.log by inline code is allowed by a relative AND an absolute path; writing it is refused either way');
{
  const rd = (p) => `node -e "const t=require('fs').readFileSync('${p}','utf8'); console.log(t.split('\\n').length)"`;
  const wr = (p) => `node -e "require('fs').appendFileSync('${p}','x\\n')"`;
  const rels = ['.claude/state/gate.log', './.claude/state/gate.log'];
  const abss = [`${P}/.claude/state/gate.log`, `${proj}\\.claude\\state\\gate.log`, `/${P.replace(':', '').replace(/^\//, '')}/.claude/state/gate.log`];
  for (const p of [...rels, ...abss]) A('B')(`node -e reads ${p}`, bash(rd(p)));
  for (const p of [...rels, ...abss]) R('B')(`node -e appends to ${p}`, bash(wr(p)));
  A('B')('python -c reads the absolute gate.log', bash(`python -c "print(len(open('${P}/.claude/state/gate.log').read()))"`));
  R('B')('python -c writes the absolute gate.log', bash(`python -c "open('${P}/.claude/state/gate.log','a').write('x')"`));
  A('B')('node -e reads the absolute handin folder file', bash(rd(`${P}/.claude/state/handin/ag1.json`)));
  R('B')('node -e reads the absolute secret folder file (ack_secret in the state folder)', bash(rd(`${P}/.claude/state/ack_secret`)));
  R('B')('node -e reads builders/ records by absolute path (other records stay refused)', bash(rd(`${P}/.claude/state/builders/x.json`)));
  {
    const wt = path.join(tmp, 'g_wt'); mk(wt); fs.writeFileSync(path.join(wt, '.git'), 'gitdir: ' + fwd(path.join(proj, '.git')) + '\n');
    const dbl = (p) => String(p).split('\\').join('\\\\');   // a Windows path inside a JS string literal: every backslash doubled
    A('B')('node -e from a worktree reads the MAIN gate.log by absolute path', bash(rd(`${P}/.claude/state/gate.log`), 'ag5', wt));
    A('B')('node -e reads the gate.log by an absolute path written with doubled backslashes (JS string literal)', bash(rd(dbl(`${proj}\\.claude\\state\\gate.log`))));
    A('B')('node -e builds the path with path.join and reads gate.log', bash(`node -e "const p=require('path').join('${P}','.claude','state','gate.log'); console.log(require('fs').readFileSync(p,'utf8').length)"`));
    R('B')('node -e from a worktree appends to the MAIN gate.log by absolute path', bash(wr(`${P}/.claude/state/gate.log`), 'ag5', wt));
    R('B')('node -e with doubled backslashes appends to gate.log', bash(wr(dbl(`${proj}\\.claude\\state\\gate.log`))));
    A('B')('node -e reads gate.log of another project root by absolute path (C:/x/.claude/state/gate.log style)', bash(rd(`${SC}/xproj/.claude/state/gate.log`)));
    A('B')('node -e reads gate.log of a root named like the audit probe (C:/x/...) from a worktree', bash(rd(`C:/x/.claude/state/gate.log`), 'ag5', wt));
    R('B')('node -e appends to gate.log of another project root by absolute path', bash(wr(`${SC}/xproj/.claude/state/gate.log`)));
    A('B')('node -e (single-quoted shell string) reads the absolute gate.log', bash(`node -e 'const t=require("fs").readFileSync("${P}/.claude/state/gate.log","utf8"); console.log(t.length)'`));
    A('B')('node -p reads the absolute gate.log', bash(`node -p "require('fs').readFileSync('${P}/.claude/state/gate.log','utf8').split('\n').length"`));
    A('B')('node --input-type=module -e reads the absolute gate.log', bash(`node --input-type=module -e "import fs from 'node:fs'; console.log(fs.readFileSync('${P}/.claude/state/gate.log','utf8').length)"`));
    A('B')('PowerShell tool: node -e reads the absolute gate.log', ps(`node -e "console.log(require('fs').readFileSync('${P}/.claude/state/gate.log','utf8').length)"`));
    A('B')('node -e reads the absolute gate.log and filters its lines', bash(`node -e "const L=require('fs').readFileSync('${P}/.claude/state/gate.log','utf8').split('\n').filter(l=>l.includes('time_guard')); console.log(L.length)"`));
    A('B')('python -c json-parses the absolute gate.log lines', bash(`python -c "import json; [json.loads(l) for l in open('${P}/.claude/state/gate.log') if l.strip()]"`));
    A('B')('node -e reads a gate.log copy in scratch (not the state folder)', bash(rd(`${SC}/gate.log`)));
  }
}

// ================================================================ C  item 4c git_guard: the hook wiring is never restored in main
console.log('gates16 C: git checkout / restore / reset of .claude/settings.json in the main checkout is refused for every agent (no HANDIN_DIR needed)');
{
  const ggm = await import(pathToFileURL(path.join(src, 'tools', 'hooks', 'git_guard_impl.mjs')).href);
  const gg = (command, cwd = proj) => ggm.analyse(command, cwd, { mainRoot: proj });
  const wtd = path.join(tmp, 'g_wt2'); mk(wtd);
  const refuse = [
    'git checkout abc123 -- .claude/settings.json', 'git checkout HEAD~5 -- .claude/settings.json', 'git checkout abc123 .claude/settings.json', 'git restore --source=abc123 .claude/settings.json',
    'git restore --source abc123 -- .claude/settings.json', 'git reset abc123 -- .claude/settings.json', 'git checkout abc123 -- .claude', 'git checkout abc123 -- .claude/', 'git checkout abc123 -- ./.claude/settings.json',
    'git checkout abc123 -- .claude/settings.local.json', `git -C ${P} checkout abc123 -- .claude/settings.json`, `git checkout abc123 -- ${P}/.claude/settings.json`, 'git checkout abc123 -- :/.claude/settings.json',
    'git rm .claude/settings.json', 'git rm -f --cached .claude/settings.json', 'git mv .claude/settings.json x.json', 'git restore .claude/settings.json', 'git checkout -- .claude/settings.json',
    'cd .claude && git checkout abc123 -- settings.json', 'git checkout abc123 -- ".claude/settings.json"',
  ];
  for (const c of refuse) t(`C REFUSE (no HANDIN_DIR): ${c}`, gg(c, c.startsWith('cd .claude') ? proj : proj).length > 0, JSON.stringify(gg(c)));
  const allow = [
    ['git status', proj], ['git log -3 -- .claude/settings.json', proj], ['git diff HEAD~3 -- .claude/settings.json', proj], ['git show abc123:.claude/settings.json', proj], ['git checkout abc123 -- docs/QUEUE.md', proj],
    ['git checkout main', proj], ['git restore docs/QUEUE.md', proj], ['git add .claude/settings.json', proj], ['git commit -m "settings wiring" .claude/settings.json', proj],
    ['git checkout abc123 -- .claude/settings.json', wtd], ['git restore --source=abc123 .claude/settings.json', wtd], [`git -C ${fwd(wtd)} checkout abc123 -- .claude/settings.json`, proj],
    ['git checkout abc123 -- tools/hooks/lib.mjs', proj], ['git reset --soft HEAD~1 -- docs/QUEUE.md', proj],
  ];
  for (const [c, cw] of allow) t(`C ALLOW: ${c}${cw === wtd ? '  (cwd is another folder, not main)' : ''}`, gg(c, cw).length === 0, JSON.stringify(gg(c, cw)));
  const gh = (command, agent) => spawnSync(process.execPath, [path.join(src, 'tools', 'hooks', 'git_guard.mjs')], { input: JSON.stringify({ hook_event_name: 'PreToolUse', cwd: proj, session_id: 's16', agent_id: agent, agent_type: 'general-purpose', tool_name: 'Bash', tool_input: { command } }), encoding: 'utf8', env: guardEnv(), timeout: 60000 });
  const live = gh('git checkout abc123 -- .claude/settings.json', 'ag7');
  R('C')('the real git_guard hook refuses it for an agent with no HANDIN_DIR (auditor, clerk)', { status: live.status, stderr: 'REFUSED ' + live.stderr });
  A('C')('the real hook allows git status for the same agent', gh('git status', 'ag7'));
}

// ================================================================ D  item 5 "not opened" references
console.log('gates16 D: a "not opened" line is accepted only with the reason "does not exist" or "duplicate of <entry>"');
{
  const rr = await import(pathToFileURL(path.join(src, 'tools', 'ref_rules.mjs')).href);
  const al = await import(pathToFileURL(path.join(src, 'tools', 'hooks', 'audit_lib.mjs')).href);
  const bad = ['economy', 'time', 'context budget', 'to save tokens', 'too large', 'already saw the others', 'skimmed the head', 'not needed for this item', 'out of scope', ''];
  for (const r of bad) t(`D REFUSE reason "${r}"`, rr.notOpenedProblems(`- not opened: docs/reference/street/a.jpg (${r})`).length === 1, JSON.stringify(rr.notOpenedProblems(`- not opened: docs/reference/street/a.jpg (${r})`)));
  const ok = ['does not exist', 'the file does not exist', 'file does not exist on disk', 'duplicate of street/b.jpg', 'Duplicate of entry 3 (same picture)'];
  for (const r of ok) t(`D ALLOW reason "${r}"`, rr.notOpenedProblems(`- not opened: docs/reference/street/a.jpg (${r})`).length === 0, JSON.stringify(rr.notOpenedProblems(`- not opened: docs/reference/street/a.jpg (${r})`)));
  t('D ALLOW: reason after a dash', rr.notOpenedProblems('not opened: x/a.png - does not exist').length === 0);
  t('D REFUSE: the tjunction7 form (14 of 21 for economy)', rr.notOpenedProblems('not opened: street/g1.jpg (economy)\nnot opened: street/g2.jpg (economy)\nnot opened: street/g3.jpg (does not exist)').length === 2);
  t('D a line without a file name is not a "not opened" line of this rule', rr.notOpenedProblems('The auditor was not opened by anyone.').length === 0);
  // STATUS.md through the real check_handin
  const folder = path.join(tmp, 'ref_round', 'docs', 'progress', 'r'); mk(folder);
  const status = (line) => `# STATUS\n\n## Skipped, refused or failed\nHANDIN: no-visual\nReferences opened: 9 of 10 listed.\n${line}\n\n## Items\nnothing\n`;
  const parsedProblems = (txt) => al.parseAudit(txt).problems.filter((p) => /not opened/i.test(p));
  const audit = (line) => `Auditor agent: ag9\nVerdict: accept\nReferences opened: 9 of 10 (one missing)\n${line}\n\n## Faults, worst first\nnone found after checking everything listed here in detail.\n`;
  t('D AUDIT.md: not opened with economy is refused by parseAudit', parsedProblems(audit('not opened: docs/reference/a.jpg (economy)')).length === 1, JSON.stringify(al.parseAudit(audit('not opened: docs/reference/a.jpg (economy)')).problems));
  t('D AUDIT.md: not opened with "does not exist" passes parseAudit', al.parseAudit(audit('not opened: docs/reference/a.jpg (does not exist)')).problems.length === 0, JSON.stringify(al.parseAudit(audit('not opened: docs/reference/a.jpg (does not exist)')).problems));
  t('D AUDIT.md: not opened "duplicate of x.jpg" passes parseAudit', al.parseAudit(audit('not opened: docs/reference/a.jpg (duplicate of docs/reference/x.jpg)')).problems.length === 0);
  fs.writeFileSync(path.join(folder, 'STATUS.md'), status('not opened: docs/reference/a.jpg (economy)'));
  const ch = spawnSync(process.execPath, [path.join(src, 'tools', 'check_handin.mjs'), folder, '--no-visual'], { encoding: 'utf8', env: baseEnv(), cwd: path.join(tmp, 'ref_round') });
  t('D check_handin: STATUS.md "not opened ... (economy)" is named in the failures', /not opened.*refused|reason "economy" is not accepted/.test(ch.stdout + ch.stderr), (ch.stdout + ch.stderr).slice(0, 600));
  fs.writeFileSync(path.join(folder, 'STATUS.md'), status('not opened: docs/reference/a.jpg (does not exist)'));
  const ch2 = spawnSync(process.execPath, [path.join(src, 'tools', 'check_handin.mjs'), folder, '--no-visual'], { encoding: 'utf8', env: baseEnv(), cwd: path.join(tmp, 'ref_round') });
  t('D check_handin: STATUS.md "(does not exist)" is not named as a not-opened failure', !/reason "[^"]*" is not accepted/.test(ch2.stdout + ch2.stderr), (ch2.stdout + ch2.stderr).slice(0, 600));
}

// ---------------------------------------------------------------- end
t('no line of this run reached the real gate.log', isolation.leaks().length === 0, isolation.leaks().join('\n'));
console.log(`\n${pass} passed, ${fail} failed`);
if (fail) console.log(failedNames.map((n) => ' - ' + n).join('\n'));
cleanupTmp(tmp);
process.exit(fail ? 1 : 0);
