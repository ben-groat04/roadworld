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
  const body = "import fs from 'node:fs';\n// the cleanup helper used fs.rmSync(dir, { recursive: true }) before\nconst note = \"fs.rmSync(x, { recursive: true }) and shutil.rmtree(p)\";\nconsole.log(note);";
  t('A ALLOW: heredoc writing a script that holds fs.rmSync, not run', dg(`cat > x.mjs <<'EOF'\n${body}\nEOF`).length === 0, JSON.stringify(dg(`cat > x.mjs <<'EOF'\n${body}\nEOF`)));
  const r1 = dg(`cat > ${SC}/x.mjs <<'EOF'\n${body}\nEOF\nnode ${SC}/x.mjs ${SC}/junk`);
  t('A ALLOW: the same script written and run on a scratch path (the body names no protected path)', r1.length === 0, JSON.stringify(r1));
  const bodyBad = "import fs from 'node:fs';\nfs.rmSync(process.argv[2] + '/docs/reference', { recursive: true });  // " + P + "/docs/reference";
  const r2 = dg(`cat > x.mjs <<'EOF'\n${bodyBad}\nEOF\nnode x.mjs ${P}`);
  t('A REFUSE: a written script whose recursive delete names the protected folder, then run', r2.length > 0);
  const r3 = dg(`cat > x.mjs <<'EOF'\nrequire('fs').rmSync(dirx, { recursive: true });\nEOF\nnode x.mjs`, proj);
  t('A REFUSE: a REAL recursive delete call with a computed path, written and run in the main checkout (the old rule, guards11 G)', r3.length > 0, JSON.stringify(r3));
  const r4 = dg(`cat > x.mjs <<'EOF'\nrequire('fs').rmSync('build-tmp', { recursive: true });\nEOF\nnode x.mjs`, proj);
  t('A ALLOW: a written and run script whose recursive delete has a plain string literal path', r4.length === 0, JSON.stringify(r4));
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

// ================================================================ E  item 3 Unreal frame records
console.log('gates16 E: an Unreal frame needs a record written by tools/unreal_frame_record.mjs (map, camera, FOV, size, frame hash, mask or "no mask: reason")');
{
  const zlib = (await import('node:zlib')).default; const crypto = (await import('node:crypto')).default;
  const GL = await import(pathToFileURL(path.join(src, 'tools', 'gates_lib.mjs')).href);
  const UR = await import(pathToFileURL(path.join(src, 'tools', 'unreal_frame_record.mjs')).href);
  const crcT = (() => { const tb = []; for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xedb88320 ^ (c >>> 1) : c >>> 1; tb[n] = c >>> 0; } return tb; })();
  const crc32 = (buf) => { let c = 0xffffffff; for (const b of buf) c = crcT[(c ^ b) & 255] ^ (c >>> 8); return (c ^ 0xffffffff) >>> 0; };
  const chunk = (type, data) => { const len = Buffer.alloc(4); len.writeUInt32BE(data.length); const td = Buffer.concat([Buffer.from(type), data]); const crc = Buffer.alloc(4); crc.writeUInt32BE(crc32(td)); return Buffer.concat([len, td, crc]); };
  const enc = (w, h, rowFn) => { const rows = []; for (let y = 0; y < h; y++) rows.push(Buffer.concat([Buffer.from([0]), rowFn(y, w)])); const ihdr = Buffer.alloc(13); ihdr.writeUInt32BE(w, 0); ihdr.writeUInt32BE(h, 4); ihdr[8] = 8; ihdr[9] = 2;
    return Buffer.concat([Buffer.from('89504e470d0a1a0a', 'hex'), chunk('IHDR', ihdr), chunk('IDAT', zlib.deflateSync(Buffer.concat(rows), { level: 0 })), chunk('IEND', Buffer.alloc(0))]); };
  const noise = (w, h) => enc(w, h, (y, ww) => crypto.randomBytes(ww * 3));
  const flat = (w, h, f) => enc(w, h, (y, ww) => { const r = Buffer.alloc(ww * 3); for (let x = 0; x < ww; x++) { const c = f(x, y); r[x * 3] = c[0]; r[x * 3 + 1] = c[1]; r[x * 3 + 2] = c[2]; } return r; });
  const roadMask = (w, h) => flat(w, h, (x, y) => (y > h / 2 ? [255, 0, 0] : y > h / 4 ? [0, 255, 0] : [0, 0, 0]));
  const sha = (f) => crypto.createHash('sha1').update(fs.readFileSync(f)).digest('hex');
  const W = 330, H = 190;
  let n = 0;
  const fresh = (o = {}) => {
    const dir = path.join(tmp, 'ue_' + (++n)); mk(dir);
    const frame = path.join(dir, 'view.png'); fs.writeFileSync(frame, o.frameBytes || noise(W, H));
    if (o.mask) fs.writeFileSync(path.join(dir, 'view.mask.png'), o.mask === true ? roadMask(W, H) : o.mask);
    return { dir, frame };
  };
  const CAM = '100,200,300,-10,45,0';
  const make = (o = {}, ro = {}) => {
    const f = fresh(o);
    const r = UR.writeRecord(f.frame, { map: '/Game/Maps/Test', fov: 50, fovAxis: 'vertical', camera: CAM, ...(o.mask ? { mask: 'view.mask.png' } : { noMask: 'no mask: custom depth is not enabled in this level' }), ...ro });
    return { ...f, rec: r.rec, recFile: r.out };
  };
  const probs = (dir) => GL.pictureProblems(dir, '', {}).problems;
  const edit = (m, fn) => { const r = JSON.parse(fs.readFileSync(m.recFile, 'utf8')); fn(r); fs.writeFileSync(m.recFile, JSON.stringify(r)); return m; };

  // good
  { const m = make({ mask: true }); const p = probs(m.dir); t('E GOOD: frame + mask record (road counted in the mask) passes', p.length === 0, p.join('\n')); t('E the record names source, map, fov, camera, size, hash', m.rec.source === 'unreal' && m.rec.map === '/Game/Maps/Test' && m.rec.fov === 50 && !!m.rec.camera && m.rec.width === W && m.rec.height === H && m.rec.frame_hash === sha(m.frame) && m.rec.png_sha1 === sha(m.frame)); t('E record written beside the frame as <frame>.stats.json', m.recFile === m.frame.replace(/\.png$/, '.stats.json') && fs.existsSync(m.recFile)); }
  { const m = make(); const p = probs(m.dir); t('E GOOD: frame + "no mask: <reason>" record passes', p.length === 0, p.join('\n')); }
  { const m = make({}, { camera: null, cameraUnavailable: 'camera not exposed by the screenshot command here' }); t('E GOOD: camera_unavailable with a 20+ character reason passes', probs(m.dir).length === 0, probs(m.dir).join('\n')); }
  // bad
  { const m = make({ mask: true }); fs.writeFileSync(m.frame, noise(W, H)); t('E REFUSE: frame edited after the record (hash mismatch)', probs(m.dir).some((x) => /png_sha1 does not match/.test(x)), probs(m.dir).join('\n')); }
  { const m = make(); edit(m, (r) => { r.frame_hash = 'a'.repeat(40); }); t('E REFUSE: frame_hash differs from the frame', probs(m.dir).some((x) => /frame_hash/.test(x))); }
  { const m = make(); edit(m, (r) => { delete r.map; }); t('E REFUSE: no map name', probs(m.dir).some((x) => /no map name/.test(x))); }
  { const m = make(); edit(m, (r) => { r.fov = 400; }); t('E REFUSE: fov outside 1-170', probs(m.dir).some((x) => /fov must be/.test(x))); }
  { const m = make(); edit(m, (r) => { r.camera = { location: [1, 2], rotation: [0, 0, 0] }; }); t('E REFUSE: camera with two location numbers', probs(m.dir).some((x) => /camera needs/.test(x))); }
  { const m = make(); edit(m, (r) => { delete r.camera; delete r.camera_unavailable; }); t('E REFUSE: no camera and no camera_unavailable reason', probs(m.dir).some((x) => /no camera transform/.test(x))); }
  { const m = make(); edit(m, (r) => { delete r.camera; r.camera_unavailable = 'n/a'; }); t('E REFUSE: camera_unavailable "n/a" (under 20 characters)', probs(m.dir).some((x) => /camera_unavailable/.test(x))); }
  { const m = make(); edit(m, (r) => { delete r.no_mask; }); t('E REFUSE: neither mask nor no_mask field', probs(m.dir).some((x) => /no mask picture and no/.test(x))); }
  { const m = make(); edit(m, (r) => { r.no_mask = 'no mask: n/a'; }); t('E REFUSE: no_mask reason under 10 characters', probs(m.dir).some((x) => /no_mask/.test(x))); }
  { const m = make(); edit(m, (r) => { r.no_mask = 'because'; }); t('E REFUSE: no_mask without the "no mask: " prefix', probs(m.dir).some((x) => /no_mask/.test(x))); }
  { const m = make({ frameBytes: noise(200, 100) }); t('E REFUSE: a 200x100 frame is under 320x180', probs(m.dir).some((x) => /at least 320x180/.test(x)), probs(m.dir).join('\n')); }
  { const m = make({ frameBytes: Buffer.concat([noise(8, 8)]) }); t('E REFUSE: a tiny frame (a few hundred bytes) is not a real frame', probs(m.dir).some((x) => /bytes/.test(x)), probs(m.dir).join('\n')); }
  { const m = make({ frameBytes: flat(W, H, () => [10, 20, 30]) }); const p = probs(m.dir); t('E REFUSE: a flat one-colour frame is not a render', p.length > 0, p.join('\n')); }
  { const m = make({ mask: true }); fs.writeFileSync(path.join(m.dir, 'view.mask.png'), flat(W, H, () => [0, 0, 0])); t('E REFUSE: mask replaced after the record (mask hash mismatch)', probs(m.dir).some((x) => /mask_sha1/.test(x))); }
  { const m = make({ mask: true }); edit(m, (r) => { r.road_px = 5; }); t('E REFUSE: road_px that the mask does not agree with', probs(m.dir).some((x) => /the mask counted here/.test(x))); }
  { const blank = flat(W, H, () => [0, 0, 0]); const m = make({ mask: blank }); t('E REFUSE: a mask with no road in it (subject not in the frame)', probs(m.dir).some((x) => /road covers|subject is not in the frame/.test(x)), probs(m.dir).join('\n')); }
  { const m = make({ mask: true }); fs.copyFileSync(m.frame, path.join(m.dir, 'view.mask.png')); edit(m, (r) => { r.mask_sha1 = sha(m.frame); r.road_px = 100; }); t('E REFUSE: the mask is the frame itself', probs(m.dir).some((x) => /the frame itself/.test(x))); }
  { const m = make(); fs.rmSync(m.frame); t('E REFUSE: a record whose frame was deleted', probs(m.dir).some((x) => /missing beside the record/.test(x))); }
  { const f = fresh(); t('E REFUSE: an *_aerial.png style view with no record at all still fails (the old rule stands)', (() => { const a = path.join(f.dir, 'x_aerial.png'); fs.writeFileSync(a, noise(W, H)); return GL.pictureProblems(f.dir, '', {}).problems.some((x) => /has no .*stats\.json/.test(x)); })()); }
  // the writer CLI end to end
  { const f = fresh({ mask: true });
    const r = spawnSync(process.execPath, [path.join(src, 'tools', 'unreal_frame_record.mjs'), '--dir', f.dir, '--map', '/Game/Maps/Cli', '--fov', '60', '--camera', CAM], { encoding: 'utf8', env: baseEnv() });
    t('E CLI --dir: writes a record for each frame and picks view.mask.png up by name', r.status === 0 && /wrote .*view\.stats\.json/.test(r.stdout) && probs(f.dir).length === 0, r.stdout + r.stderr);
    const r2 = spawnSync(process.execPath, [path.join(src, 'tools', 'unreal_frame_record.mjs'), '--frame', f.frame, '--fov', '60'], { encoding: 'utf8', env: baseEnv() });
    t('E CLI: no --map exits non-zero with a message', r2.status !== 0 && /--map is required/.test(r2.stderr), r2.stderr);
    const f2 = fresh();
    const r3 = spawnSync(process.execPath, [path.join(src, 'tools', 'unreal_frame_record.mjs'), '--frame', f2.frame, '--map', '/Game/M', '--fov', '60', '--camera-unavailable', 'the editor did not report the camera here', '--no-mask', 'no mask: no custom depth pass enabled'], { encoding: 'utf8', env: baseEnv() });
    t('E CLI: no-mask + camera-unavailable form passes the picture gate', r3.status === 0 && probs(f2.dir).length === 0, r3.stdout + r3.stderr + probs(f2.dir).join('\n'));
  }
  // the scripts call the writer
  const ps1 = fs.readFileSync(path.join(src, 'unreal', 'tools', 'Run-Playtest.ps1'), 'utf8'), py = fs.readFileSync(path.join(src, 'unreal', 'tools', 'py', 'screenshot_views.py'), 'utf8');
  t('E Run-Playtest.ps1 calls tools\\unreal_frame_record.mjs with --map, --fov and a mask field', /unreal_frame_record\.mjs/.test(ps1) && /--map/.test(ps1) && /--fov/.test(ps1) && /--no-mask|--mask/.test(ps1));
  t('E screenshot_views.py calls unreal_frame_record.mjs per frame', /unreal_frame_record\.mjs/.test(py) && /write_frame_record\(/.test(py));
}

// ================================================================ F  items 1-2 record_recovery (audits from gate.log lines, old-key records migrated)
console.log('gates16 F: record_recovery records old releases and audits only from gate.log evidence, and re-signs old-key records');
{
  const crypto = (await import('node:crypto')).default;
  const RR = await import(pathToFileURL(path.join(src, 'tools', 'hooks', 'record_recovery.mjs')).href);
  const AL = await import(pathToFileURL(path.join(src, 'tools', 'hooks', 'audit_lib.mjs')).href);
  const LB = await import(pathToFileURL(path.join(src, 'tools', 'hooks', 'lib.mjs')).href);
  const canon = (o) => JSON.stringify(Object.keys(o).filter((k) => k !== 'sig').sort().map((k) => [k, o[k]]));
  const hsign = (rec, secret) => ({ ...rec, sig: crypto.createHmac('sha256', secret).update(canon(rec)).digest('hex') });
  const NLc = String.fromCharCode(10);
  const logLines = (st) => { try { return fs.readFileSync(path.join(st, 'gate.log'), 'utf8').split(NLc).filter(Boolean).map((l) => JSON.parse(l)); } catch { return []; } };
  const AUDIT = (id, extra = '') => `Auditor agent: ${id}\nVerdict: accept\nReferences opened: 3 of 3 listed\n${extra}\n## Faults, ranked\n\n1. The kerb line in render r3.png misses the photo by about one lane width at the junction mouth.\n`;
  let n = 0;
  // one scenario = a state folder with a fake gate.log and a hand-in folder holding AUDIT.md
  const scen = (o = {}) => {
    const st = path.join(tmp, 'rr_st' + (++n)); mk(st);
    const dir = path.join(tmp, 'rr_wt' + n, 'docs', 'progress', 'tjunc'); mk(dir);
    const a = o.auditor || 'aud1', b = o.builder || 'bld1';
    const L = [];
    const ts = (m) => new Date(Date.UTC(2026, 9, 23, 20, m)).toISOString();
    if (o.inject !== false) L.push({ ts: ts(0), gate: 'inject', decision: 'inject', agent_id: a });
    if (o.release !== false) L.push({ ts: ts(5), gate: 'handin', decision: 'allow', reason: 'check still failing after 3 blocks; stop allowed', handin_dir: dir, agent_id: o.releaseId || b, agent_type: 'general-purpose' });
    L.push({ ts: ts(30), gate: 'audit', audit_failed_written: true, failures: 'AUDIT.md was not accepted: no record of who built this folder (the builder never passed)', handin_dir: dir, agent_id: a });
    fs.writeFileSync(path.join(st, 'gate.log'), L.map((x) => JSON.stringify(x)).join(NLc) + NLc);
    if (o.audit !== false) fs.writeFileSync(path.join(dir, 'AUDIT.md'), o.audit || AUDIT(o.claim || a));
    return { st, dir, a, b };
  };
  { const s = scen(); const r = RR.recoverAudits(s.st, { apply: false });
    t('F recover DRY RUN: lists the audit as recovered and writes nothing', r.recovered.length === 1 && r.not_recovered.length === 0 && !AL.readAudit(s.dir, s.st) && !AL.readReleased(s.dir, s.st) && !logLines(s.st).some((x) => x.gate === 'migrate'), JSON.stringify(r)); }
  { const s = scen(); const r = RR.recoverAudits(s.st, { apply: true });
    const au = AL.readAudit(s.dir, s.st), rel = AL.readReleased(s.dir, s.st);
    t('F recover APPLY: a valid signed audit record and a released builder record exist', r.recovered.length === 1 && !!au && !!rel, JSON.stringify(r));
    t('F the recovered audit names the auditor, the builder and the verdict; launch_seen is true', au && au.auditor_id === 'aud1' && au.builder_id === 'bld1' && au.verdict === 'accept' && au.launch_seen === true, JSON.stringify(au));
    t('F the released record names the builder and the release time from the log line (not now)', rel && rel.agent_id === 'bld1' && rel.passed_at === '2026-10-23T20:05:00.000Z', JSON.stringify(rel));
    t('F the audit record time is the auditor finish line time (20:30), after the release', au && au.recorded_at === '2026-10-23T20:30:00.000Z', au && au.recorded_at);
    t('F a RECOVERED line is logged with the evidence', logLines(s.st).some((x) => x.gate === 'migrate' && x.decision === 'RECOVERED' && /audit_failed_written/.test(x.evidence || '')));
    t('F the records verify through the normal readers with the current key (readBuilderOrReleased)', !!AL.readBuilderOrReleased(s.dir, s.st) && LB.verifyRecord(au, s.st));
    const again = RR.recoverAudits(s.st, { apply: true });
    t('F recover is idempotent: a second apply reports "already has a valid audit record"', again.recovered.length === 1 && /already/.test(again.recovered[0].note || ''), JSON.stringify(again)); }
  { const s = scen({ inject: false }); const r = RR.recoverAudits(s.st, { apply: true });
    t('F NOT recovered: no SubagentStart (inject) line for the auditor', r.not_recovered.length === 1 && /inject/.test(r.not_recovered[0].why.join(';')) && !AL.readAudit(s.dir, s.st), JSON.stringify(r)); }
  { const s = scen({ release: false }); const r = RR.recoverAudits(s.st, { apply: true });
    t('F NOT recovered: no release line for a builder of the folder', r.not_recovered.length === 1 && /no release line/.test(r.not_recovered[0].why.join(';')) && !AL.readAudit(s.dir, s.st), JSON.stringify(r)); }
  { const s = scen({ releaseId: 'aud1' }); const r = RR.recoverAudits(s.st, { apply: true });
    t('F NOT recovered: the released builder id equals the auditor id', r.not_recovered.length === 1 && !AL.readAudit(s.dir, s.st), JSON.stringify(r)); }
  { const s = scen({ audit: false }); const r = RR.recoverAudits(s.st, { apply: true });
    t('F NOT recovered: no AUDIT.md in the folder', r.not_recovered.length === 1 && /AUDIT\.md/.test(r.not_recovered[0].why.join(';')), JSON.stringify(r)); }
  { const s = scen({ claim: 'someoneelse' }); const r = RR.recoverAudits(s.st, { apply: true });
    t('F NOT recovered: AUDIT.md "Auditor agent:" names another agent', r.not_recovered.length === 1 && /not you/.test(r.not_recovered[0].why.join(';')) && !AL.readAudit(s.dir, s.st), JSON.stringify(r)); }
  { const s = scen({ audit: AUDIT('aud1', 'not opened: docs/reference/a.jpg (economy)\n') }); const r = RR.recoverAudits(s.st, { apply: true });
    t('F NOT recovered: an AUDIT.md that fails the (new) not-opened rule is not recorded', r.not_recovered.length === 1 && /not opened/.test(r.not_recovered[0].why.join(';')) && !AL.readAudit(s.dir, s.st), JSON.stringify(r)); }
  { const s = scen(); fs.writeFileSync(path.join(s.st, 'gate.log'), fs.readFileSync(path.join(s.st, 'gate.log'), 'utf8').split(NLc).filter((l) => !/audit_failed_written/.test(l)).join(NLc) + NLc);
    const r = RR.recoverAudits(s.st, { apply: true });
    t('F no failed-audit line in gate.log: nothing is invented (0 recovered, 0 not recovered, no records)', r.recovered.length === 0 && r.not_recovered.length === 0 && !AL.readAudit(s.dir, s.st) && !AL.readReleased(s.dir, s.st), JSON.stringify(r)); }
  { // the CLI is dry run by default and refuses preloads
    const s = scen();
    const run = (args, env = {}) => spawnSync(process.execPath, [path.join(src, 'tools', 'hooks', 'record_recovery.mjs'), ...args], { encoding: 'utf8', env: baseEnv({ CP_GATE_STATE_DIR: s.st, ...env }) });
    const d = run(['audits']);
    t('F CLI audits: dry run by default (prints DRY RUN, writes nothing)', d.status === 0 && /DRY RUN: recovered 1/.test(d.stdout) && !AL.readAudit(s.dir, s.st), d.stdout + d.stderr);
    const nopt = run(['audits', '--apply'], { NODE_OPTIONS: '--max-old-space-size=512' });
    t('F CLI refuses to run under NODE_OPTIONS', nopt.status === 2 && /refusing/.test(nopt.stderr) && !AL.readAudit(s.dir, s.st), nopt.stdout + nopt.stderr);
    const ap = run(['audits', '--apply']);
    t('F CLI audits --apply: records the audit', ap.status === 0 && /APPLIED: recovered 1/.test(ap.stdout) && !!AL.readAudit(s.dir, s.st), ap.stdout + ap.stderr);
    const bad = run(['frobnicate']); t('F CLI: an unknown subcommand prints usage and exits 1', bad.status === 1 && /usage/.test(bad.stderr)); }
  // ---- migrate
  { const st = path.join(tmp, 'rr_mig'); mk(path.join(st, 'builders')); mk(path.join(st, 'audits')); mk(path.join(st, 'released'));
    const legacyFile = path.join(tmp, 'rr_legacy_secret'); fs.writeFileSync(legacyFile, 'legacy-secret-value-0123456789abcdef\n');
    const legacy = 'legacy-secret-value-0123456789abcdef';
    LB.ensureSecret(st);   // the current key (non-live state: inside the folder)
    const old1 = hsign({ v: 3, handin_dir: path.join(tmp, 'wt', 'docs', 'progress', 'gates11'), agent_id: 'b11', agent_type: '', passed_at: '2026-10-22T10:00:00.000Z' }, legacy);
    const old2 = hsign({ v: 3, launch_seen: true, handin_dir: path.join(tmp, 'wt', 'docs', 'progress', 'gates13'), auditor_id: 'a13', builder_id: 'b13', verdict: 'accept', sha1: 'x'.repeat(40), recorded_at: '2026-10-22T11:00:00.000Z' }, legacy);
    const old3 = hsign({ v: 3, released: true, handin_dir: path.join(tmp, 'wt', 'docs', 'progress', 'gates14'), agent_id: 'b14', agent_type: '', passed_at: '2026-10-22T12:00:00.000Z' }, legacy);
    const alien = hsign({ v: 3, handin_dir: path.join(tmp, 'wt', 'docs', 'progress', 'other'), agent_id: 'zz', agent_type: '', passed_at: '2026-10-22T12:00:00.000Z' }, 'some-other-key-entirely');
    fs.writeFileSync(path.join(st, 'builders', 'old1.json'), JSON.stringify(old1)); fs.writeFileSync(path.join(st, 'audits', 'old2.json'), JSON.stringify(old2)); fs.writeFileSync(path.join(st, 'released', 'old3.json'), JSON.stringify(old3));
    fs.writeFileSync(path.join(st, 'builders', 'alien.json'), JSON.stringify(alien)); fs.writeFileSync(path.join(st, 'builders', 'junk.json'), 'not json at all');
    AL.recordReleased(path.join(tmp, 'wt', 'docs', 'progress', 'newone'), 'bn', '', st);   // already current
    const dry = RR.migrate(st, { apply: false, legacySecretFile: legacyFile });
    const verifies = (sub, name) => LB.verifyRecord(JSON.parse(fs.readFileSync(path.join(st, sub, name), 'utf8')), st);
    t('F migrate DRY RUN: 3 would be migrated, 1 already fine, 2 unmigrated; nothing changed, nothing logged', dry.migrated.length === 3 && dry.fine.length === 1 && dry.unmigrated.length === 2 && !verifies('builders', 'old1.json') && !logLines(st).some((x) => x.gate === 'migrate'), JSON.stringify(dry));
    const ap = RR.migrate(st, { apply: true, legacySecretFile: legacyFile });
    t('F migrate APPLY: the three old-key records now verify with the current key', ap.migrated.length === 3 && verifies('builders', 'old1.json') && verifies('audits', 'old2.json') && verifies('released', 'old3.json'), JSON.stringify(ap));
    const mig = logLines(st).filter((x) => x.gate === 'migrate' && x.decision === 'MIGRATED');
    t('F migrate logs one MIGRATED line per record (3)', mig.length === 3 && mig.map((x) => x.record).sort().join() === 'audits/old2.json,builders/old1.json,released/old3.json', JSON.stringify(mig));
    const r1 = JSON.parse(fs.readFileSync(path.join(st, 'builders', 'old1.json'), 'utf8'));
    t('F migrate changes only the sig (every other field is the same)', Object.keys(old1).filter((k) => k !== 'sig').every((k) => JSON.stringify(r1[k]) === JSON.stringify(old1[k])) && r1.sig !== old1.sig);
    t('F a record that verifies with neither key stays unmigrated and unchanged; a non-JSON file is listed', ap.unmigrated.some((u) => u.id === 'builders/alien.json' && /neither/.test(u.why)) && ap.unmigrated.some((u) => u.id === 'builders/junk.json') && !verifies('builders', 'alien.json'));
    const again = RR.migrate(st, { apply: true, legacySecretFile: legacyFile });
    t('F migrate is idempotent: a second apply migrates nothing and logs nothing more', again.migrated.length === 0 && logLines(st).filter((x) => x.decision === 'MIGRATED').length === 3, JSON.stringify(again));
    const none = RR.migrate(st, { apply: true, legacySecretFile: path.join(tmp, 'no_such_secret') });
    t('F migrate with no legacy secret file: nothing is touched, the reason says where it looked', none.migrated.length === 0 && none.legacy_found === false && none.unmigrated.some((u) => /no legacy secret found/.test(u.why)), JSON.stringify(none));
  }
}

// ================================================================ G  item 2 key ordering: the legacy key is never replaced by a fresh one (coordinator, 24 Oct)
console.log('gates16 G: legacy key present + no home secret + a signing event first: the legacy key is kept, every old record still verifies');
{
  const crypto = (await import('node:crypto')).default;
  const canon = (o) => JSON.stringify(Object.keys(o).filter((k) => k !== 'sig').sort().map((k) => [k, o[k]]));
  const hsign = (rec, secret) => ({ ...rec, sig: crypto.createHmac('sha256', secret).update(canon(rec)).digest('hex') });
  const LEG = 'legacy-key-' + 'ab12cd34ef56'.repeat(2);
  let n = 0;
  const scen = (o = {}) => {
    const S = path.join(tmp, 'k_state' + (++n)), Hm = path.join(tmp, 'k_home' + n); mk(S); mk(Hm);
    if (o.legacy === 'dir') mk(path.join(S, 'ack_secret')); else if (o.legacy === 'empty') fs.writeFileSync(path.join(S, 'ack_secret'), ''); else if (o.legacy !== false) fs.writeFileSync(path.join(S, 'ack_secret'), LEG + '\n');
    const files = [];
    if (o.records) for (let i = 0; i < o.records; i++) { const sub = ['builders', 'audits', 'released'][i % 3]; mk(path.join(S, sub)); const rec = hsign({ v: 3, handin_dir: path.join(tmp, 'wt', 'docs', 'progress', 'r' + i), agent_id: 'b' + i, passed_at: '2026-10-2' + (i % 9) + 'T10:00:00.000Z', ...(sub === 'released' ? { released: true } : {}) }, LEG); const f = path.join(S, sub, 'rec' + i + '.json'); fs.writeFileSync(f, JSON.stringify(rec)); files.push(f); }
    return { S, Hm, files };
  };
  // run code in a child with the secret folder redirected (the way the live main works: secret in a home folder, state elsewhere) and NO CP_GATE_STATE_DIR
  const child = (s, code) => {
    const ev = baseEnv({ CP_GATE_SECRET_DIR: s.Hm }); delete ev.CP_GATE_STATE_DIR;
    const pre = `const L = await import(${JSON.stringify(pathToFileURL(path.join(src, 'tools', 'hooks', 'lib.mjs')).href)}); const A = await import(${JSON.stringify(pathToFileURL(path.join(src, 'tools', 'hooks', 'audit_lib.mjs')).href)}); const R = await import(${JSON.stringify(pathToFileURL(path.join(src, 'tools', 'hooks', 'record_recovery.mjs')).href)}); const fs = (await import('node:fs')).default; const S = ${JSON.stringify(s.S)};\n`;
    const r = spawnSync(process.execPath, ['--input-type=module', '-e', pre + code], { encoding: 'utf8', env: ev, timeout: 60000 });
    let out = null; try { out = JSON.parse(String(r.stdout).trim().split('\n').pop()); } catch { /* none */ }
    return { r, out };
  };
  const homeSecret = (s) => { try { return fs.readFileSync(path.join(s.Hm, 'ack_secret'), 'utf8').trim(); } catch { return null; } };
  const verifiesAll = (s) => `JSON.stringify(${JSON.stringify(s.files)}.map((f) => L.verifyRecord(JSON.parse(fs.readFileSync(f, 'utf8')), S)))`;
  { const s = scen({ records: 9 });
    const c = child(s, `const rel = A.recordReleased(${JSON.stringify(path.join(tmp, 'wt', 'docs', 'progress', 'new'))}, 'bx', '', S); console.log(JSON.stringify({ ok: L.verifyRecord(rel, S), all: ${verifiesAll(s)} }));`);
    t('G the FIRST signing event with the legacy key present and no home secret keeps the legacy key (home secret equals it)', homeSecret(s) === LEG, `home ${homeSecret(s)} ${c.r.stderr.slice(0, 300)}`);
    t('G ... all 9 records signed with the legacy key still verify afterwards', c.out && JSON.parse(c.out.all).length === 9 && JSON.parse(c.out.all).every(Boolean) && c.out.ok === true, JSON.stringify(c.out) + c.r.stderr.slice(0, 300));
    t('G ... the old file is removed only after the new one holds the same key', !fs.existsSync(path.join(s.S, 'ack_secret'))); }
  for (const kind of ['dir', 'empty']) {
    const s = scen({ legacy: kind, records: 3 });
    const c = child(s, `let e = null; try { L.ensureSecret(S); } catch (x) { e = String(x.message); } console.log(JSON.stringify({ e, home: fs.existsSync(${JSON.stringify(path.join(s.Hm, 'ack_secret'))}) }));`);
    t(`G a legacy secret that is present but unusable (${kind}) STOPS the signing: no new random key is created`, c.out && /legacy secret|unusable|empty/.test(c.out.e || '') && c.out.home === false && homeSecret(s) === null, JSON.stringify(c.out) + c.r.stderr.slice(0, 300));
  }
  { const s = scen({ legacy: false });
    const c = child(s, `const k = L.ensureSecret(S); console.log(JSON.stringify({ k }));`);
    t('G no legacy file and no home secret: a new random key is made (first install)', c.out && /^[0-9a-f]{24}$/.test(c.out.k) && homeSecret(s) === c.out.k, JSON.stringify(c.out) + c.r.stderr.slice(0, 200)); }
  // the migration tool in the same situation
  { const s = scen({ records: 9 });
    const d = child(s, `const r = R.migrate(S, { apply: false }); console.log(JSON.stringify({ fine: r.fine.length, migrated: r.migrated.length, un: r.unmigrated.length, pending: r.key_move_pending, moved: !!r.key_moved }));`);
    t('G migrate DRY RUN with the legacy key still in place: all 9 verify with the legacy key, the key move is pending, nothing moved', d.out && d.out.fine === 9 && d.out.migrated === 0 && d.out.un === 0 && d.out.pending === true && d.out.moved === false && homeSecret(s) === null && fs.existsSync(path.join(s.S, 'ack_secret')), JSON.stringify(d.out) + d.r.stderr.slice(0, 300));
    const a = child(s, `const r = R.migrate(S, { apply: true }); console.log(JSON.stringify({ fine: r.fine.length, un: r.unmigrated.length, moved: !!r.key_moved, all: ${verifiesAll(s)} }));`);
    t('G migrate APPLY: records verified with the legacy key FIRST, then the key moved with the same value; all 9 still verify', a.out && a.out.fine === 9 && a.out.moved === true && JSON.parse(a.out.all).every(Boolean) && homeSecret(s) === LEG && !fs.existsSync(path.join(s.S, 'ack_secret')), JSON.stringify(a.out) + a.r.stderr.slice(0, 300));
    const lg = (() => { try { return fs.readFileSync(path.join(s.S, 'gate.log'), 'utf8'); } catch { return ''; } })();
    t('G a KEY_MOVED line records how many records verified with the legacy key', /"decision":"KEY_MOVED"/.test(lg) && /"verified_with_legacy_key":9/.test(lg), lg.slice(0, 300));
    const b = child(s, `const r = R.migrate(S, { apply: true }); console.log(JSON.stringify({ migrated: r.migrated.length, pending: r.key_move_pending, fine: r.fine.length }));`);
    t('G a second migrate: nothing pending, nothing re-signed, all 9 fine', b.out && b.out.migrated === 0 && b.out.pending === false && b.out.fine === 9, JSON.stringify(b.out) + b.r.stderr.slice(0, 300)); }
}

// ================================================================ H  item 7 time_guard: run marker, no FAIL-OPEN under a slow process listing
console.log('gates16 H: the second-copy check decides from a run marker (pid liveness) and does not depend on a slow process listing');
{
  const { spawn } = await import('node:child_process');
  const wtA = path.join(tmp, 'h_wtA'); mk(path.join(wtA, '.git')); const wtB = path.join(tmp, 'h_wtB'); mk(path.join(wtB, '.git'));
  const logOf = (st) => { try { return fs.readFileSync(path.join(st, 'gate.log'), 'utf8').split(String.fromCharCode(10)).filter(Boolean).map((l) => JSON.parse(l)); } catch { return []; } };
  const HANG = JSON.stringify([process.execPath, '-e', 'setTimeout(function(){}, 30000)']);
  let n = 0;
  const mkState = () => { const st = path.join(tmp, 'h_st' + (++n)); mk(st); return st; };
  const tg = (st, command, { cwd = wtA, e = {} } = {}) => {
    const ev = baseEnv({ CP_GATE_STATE_DIR: st }); delete ev.CP_TIME_GUARD_PROC_CMD; delete ev.CP_TIME_GUARD_PATHS;
    for (const [k, v] of Object.entries(e)) { if (v === null) delete ev[k]; else ev[k] = v; }
    return spawnSync(process.execPath, [path.join(src, 'tools', 'hooks', 'time_guard.mjs')], { input: JSON.stringify({ hook_event_name: 'PreToolUse', tool_name: 'Bash', session_id: 's16', cwd, agent_id: 'a1', tool_input: { command } }), cwd: tmp, encoding: 'utf8', timeout: 60000, env: ev });
  };
  const refused = (r) => r.status === 2 && /REFUSED by the time-limit guard/.test(r.stderr) && /second copy|still running/.test(r.stderr);
  const allowed = (r) => r.status === 0 && r.stderr === '';
  const CMD = 'timeout 900 build/tests/sim_core_tests.exe > suite.log 2>&1';
  const marker = (st, o = {}) => { const d = path.join(st, 'running'); mk(d); const f = path.join(d, (o.file || 'm1') + '.json'); fs.writeFileSync(f, JSON.stringify({ pid: process.pid, child_pid: process.pid, name: 'sim_core_tests', worktree: wtA, started: new Date().toISOString(), secs: 900, round: 'x', ...o })); return f; };
  const deadPid = (() => { const r = spawnSync(process.execPath, ['-e', 'process.stdout.write(String(process.pid))'], { encoding: 'utf8' }); return Number(r.stdout); })();

  { const st = mkState(); marker(st); const t0 = Date.now();
    const r = tg(st, CMD, { e: { CP_TIME_GUARD_PROCS: null, CP_TIME_GUARD_PROC_CMD: HANG } }); const took = Date.now() - t0;
    t('H a live run marker refuses the second copy', refused(r), `status ${r.status} ${r.stderr.slice(0, 300)}`);
    t('H ... without any process listing: a hung listing command costs nothing (well under the 300 ms + 3000 ms bounds) and logs no FAIL-OPEN', took < 3000 && !logOf(st).some((l) => /FAIL-OPEN/.test(l.reason || '')), `took ${took} ms ${JSON.stringify(logOf(st).slice(-2))}`);
    t('H the refusal text names the marker (pid, start time, worktree)', /run_suite marker: pid \d+/.test(r.stderr) && /started 20\d\d-/.test(r.stderr), r.stderr.slice(0, 300));
    t('H the refusal is on record in gate.log (time_guard deny)', logOf(st).some((l) => l.gate === 'time_guard' && l.decision === 'deny'));
  }
  { const st = mkState(); marker(st, { pid: deadPid, child_pid: deadPid }); const r = tg(st, CMD, { e: { CP_TIME_GUARD_PROCS: '' } });
    t('H a marker whose pids are both dead (killed run, stale file) does not refuse', allowed(r), `status ${r.status} ${r.stderr.slice(0, 200)}`); }
  { const st = mkState(); marker(st, { pid: process.pid, child_pid: deadPid }); const r = tg(st, CMD, { e: { CP_TIME_GUARD_PROCS: '' } });
    t('H a marker whose run_suite pid is alive refuses even when the child pid is gone', refused(r), `status ${r.status} ${r.stderr.slice(0, 200)}`); }
  { const st = mkState(); marker(st, { pid: deadPid, child_pid: process.pid }); const r = tg(st, CMD, { e: { CP_TIME_GUARD_PROCS: '' } });
    t('H a marker whose child pid is alive refuses even when the run_suite pid is gone', refused(r), `status ${r.status} ${r.stderr.slice(0, 200)}`); }
  { const st = mkState(); marker(st, { started: new Date(Date.now() - 3 * 3600 * 1000).toISOString() }); const r = tg(st, CMD, { e: { CP_TIME_GUARD_PROCS: '' } });
    t('H a marker far past its own time limit (+60 s) is ignored even if the pid was reused by something else', allowed(r), `status ${r.status} ${r.stderr.slice(0, 200)}`); }
  { const st = mkState(); marker(st, { worktree: wtB }); const r = tg(st, CMD, { e: { CP_TIME_GUARD_PROCS: '' } });
    t('H a marker of ANOTHER worktree does not refuse (two worktrees may run the same suite)', allowed(r), `status ${r.status} ${r.stderr.slice(0, 200)}`); }
  { const st = mkState(); marker(st, { name: 'other_tests' }); const r = tg(st, CMD, { e: { CP_TIME_GUARD_PROCS: '' } });
    t('H a marker of a different program is not a second copy', allowed(r), `status ${r.status} ${r.stderr.slice(0, 200)}`); }
  { const st = mkState(); fs.mkdirSync(path.join(st, 'running'), { recursive: true }); fs.writeFileSync(path.join(st, 'running', 'junk.json'), 'not json'); const r = tg(st, CMD, { e: { CP_TIME_GUARD_PROCS: '' } });
    t('H an unreadable marker file is skipped (no crash, the command is allowed)', allowed(r), `status ${r.status} ${r.stderr.slice(0, 200)}`); }
  // the old path still works and now retries once before it fails open
  { const st = mkState(); const paths = { CP_TIME_GUARD_PATHS: path.join(wtA, 'build', 'tests', 'sim_core_tests.exe') };
    tg(st, CMD, { e: { CP_TIME_GUARD_PROCS: '' } });   // records an unfinished run
    const slow = JSON.stringify([process.execPath, '-e', "setTimeout(function(){console.log('sim_core_tests.exe')}, 900)"]);
    const t0 = Date.now(); const r = tg(st, CMD, { e: { CP_TIME_GUARD_PROCS: null, CP_TIME_GUARD_PROC_CMD: slow, ...paths } }); const took = Date.now() - t0;
    t('H no marker: a listing that needs 0.9 s (over the 300 ms bound) is retried with the longer bound and then DECIDES (refuses), no FAIL-OPEN', refused(r) && !logOf(st).some((l) => /FAIL-OPEN/.test(l.reason || '')), `status ${r.status} took ${took} ${r.stderr.slice(0, 200)} ${JSON.stringify(logOf(st).slice(-2))}`);
    const r2 = tg(st, CMD, { e: { CP_TIME_GUARD_PROCS: null, CP_TIME_GUARD_PROC_CMD: HANG, ...paths } });
    t('H no marker and a listing that never answers: still a bounded FAIL-OPEN line (names both bounds and the missing marker)', allowed(r2) && logOf(st).some((l) => /FAIL-OPEN/.test(l.reason || '') && /3000 ms/.test(l.reason || '') && /no live run marker/.test(l.reason || '')), `status ${r2.status} ${JSON.stringify(logOf(st).slice(-2))}`);
    const r3 = (() => { marker(st); return tg(st, CMD, { e: { CP_TIME_GUARD_PROCS: null, CP_TIME_GUARD_PROC_CMD: HANG } }); })();
    t('H the same hung listing with a live marker present refuses instead of failing open', refused(r3), `status ${r3.status} ${r3.stderr.slice(0, 200)}`); }
  // run_suite.mjs writes the marker while the program runs and removes it when the run ends
  { const wt = path.join(tmp, 'h_suite'); mk(path.join(wt, 'tests')); gitq(wt, 'init', '-q');
    const slowF = path.join(wt, 'tests', 'test_slow.mjs'); fs.writeFileSync(slowF, "setTimeout(function () { console.log('1 passed, 0 failed'); }, 2500);"); gitq(wt, 'add', 'tests/test_slow.mjs'); gitq(wt, 'commit', '-q', '-m', 'script');
    const st = mkState();
    const ev = baseEnv({ CP_GATE_STATE_DIR: st, CP_SUITE_BASE: String(gitq(wt, 'rev-parse', 'HEAD').stdout).trim() }); delete ev.NODE_OPTIONS;
    const child = spawn(process.execPath, [path.join(src, 'tools', 'run_suite.mjs'), wt, '--script', slowF, '--timeout', '30', '--round', 'h16'], { env: ev, cwd: tmp, stdio: ['ignore', 'pipe', 'pipe'] });
    const closed = new Promise((res) => child.on('close', res));
    let out = ''; child.stdout.on('data', (d) => { out += d; }); child.stderr.on('data', (d) => { out += d; });
    const rd = () => { try { return fs.readdirSync(path.join(st, 'running')).filter((x) => x.endsWith('.json')); } catch { return []; } };
    let seen = null; const t0 = Date.now();
    while (Date.now() - t0 < 2200 && !seen) { const f = rd(); if (f.length) { try { seen = JSON.parse(fs.readFileSync(path.join(st, 'running', f[0]), 'utf8')); } catch { /* being written */ } } await new Promise((r) => setTimeout(r, 50)); }
    const code = await closed;
    t('H run_suite wrote a run marker while the program ran (pid = run_suite, worktree, started, secs)', !!seen && seen.pid === child.pid && seen.worktree && Date.parse(seen.started) > 0 && seen.secs === 30, JSON.stringify(seen) + out.slice(0, 300));
    t('H the marker was a LIVE marker for the time guard while it ran', !!seen && Number(seen.pid) > 0, JSON.stringify(seen));
    t('H run_suite removed the marker when the run ended', code === 0 && rd().length === 0, `exit ${code} left ${rd().join(',')} ${out.slice(0, 300)}`);
  }
}

// ---------------------------------------------------------------- end
t('no line of this run reached the real gate.log', isolation.leaks().length === 0, isolation.leaks().join('\n'));
console.log(`\n${pass} passed, ${fail} failed`);
if (fail) console.log(failedNames.map((n) => ' - ' + n).join('\n'));
cleanupTmp(tmp);
process.exit(fail ? 1 : 0);
