// Builder / auditor split, made mechanical. Shared by brief_gate (launch), handin_gate (finish), notice_lib (audit-owed
// notice) and check_handin --accept. Rule (owner, 11 Oct): the agent that builds a round never audits it.
//
// WHO WRITES THE RECORDS (gates3 audit faults 2 and 4): only hooks. handin_gate runs outside the agent, on SubagentStop / SubagentHandback, with the agent_id the HARNESS
// reports; it is the only writer of builder and audit records. An agent's own route to the state folder is closed by tools/hooks/state_guard.mjs (PreToolUse: no write
// under .claude/state, no read of ack_secret, no command that names the record writers or gate_ack). The HMAC (lib.mjs signRecord) is KEPT AS TAMPER EVIDENCE ONLY: a record
// edited by hand does not verify. It is not the trust: an agent that could read the secret could sign, which is why the guard exists. An audit record also carries
// launch_seen: the auditor's agent id must have a SubagentStart ("inject") line in gate.log, which only the launch hook writes, so a made-up id ("fake9") never clears a debt.
//
// State: .claude/state/builders/<key>.json = { handin_dir, agent_id, agent_type, passed_at }, written by handin_gate when a
// builder's hand-in passes check_handin. An audit is OWED for every record that has no valid AUDIT.md (by a different
// agent, written after the hand-in passed). Nothing but that file clears it.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import { ROOT, STATE_DIR, parseJson, signRecord, verifyRecord } from './lib.mjs';
import { notOpenedProblems } from '../ref_rules.mjs';

export const AUDIT_FILE = 'AUDIT.md';
export const sanitizeId = (s) => String(s || '').replace(/[^\w.-]/g, '_');

// "AUDIT-OF: <absolute progress folder>" at the start of a line (the contract text only mentions it mid-line).
export function auditOfIn(text) {
  const m = String(text || '').match(/^AUDIT-OF:[ \t]*(.+?)[ \t]*$/m);
  return m ? m[1].replace(/^`|`$/g, '') : null;
}

export const builderKey = (dir) => crypto.createHash('sha1')
  .update(path.resolve(dir).replace(/\\/g, '/').replace(/\/+$/, '').toLowerCase()).digest('hex').slice(0, 16);
const buildersDir = (stateDir) => path.join(stateDir, 'builders');

// Records are HMAC-signed (lib.mjs signRecord, v:3). An unsigned or edited record reads as null, so typing one by hand achieves nothing.
export function readBuilder(handinDir, stateDir = STATE_DIR) {
  try { const r = parseJson(fs.readFileSync(path.join(buildersDir(stateDir), builderKey(handinDir) + '.json'), 'utf8')); return r && verifyRecord(r, stateDir) ? r : null; } catch { return null; }
}
// Every PASSED hand-in renews passed_at (audit fault 3: a builder resumed after "send back" keeps its agent id, so a new pass
// must invalidate the audit of the old work). changed = a new record, another agent id, or an audit was recorded after the previous pass
// (the hand-in hook runs twice back to back at one finish: the second pass is not a new hand-in, so it logs nothing). v:2 marks records made by this
// code: only those need an audit record (see recordAudit) so that audits made under the older gate are not owed again.
export function recordBuilder(handinDir, agentId, agentType, stateDir = STATE_DIR, now = Date.now()) {
  const prev = readBuilder(handinDir, stateDir);
  const ar = prev && readAudit(handinDir, stateDir);
  const changed = !prev || prev.agent_id !== agentId || !!(ar && Date.parse(ar.recorded_at) >= Date.parse(prev.passed_at));
  const rec = signRecord({ v: 3, handin_dir: path.resolve(handinDir), agent_id: agentId, agent_type: agentType || '', passed_at: new Date(now).toISOString() }, stateDir);
  fs.mkdirSync(buildersDir(stateDir), { recursive: true });
  fs.writeFileSync(path.join(buildersDir(stateDir), builderKey(handinDir) + '.json'), JSON.stringify(rec));
  return { changed, rec };
}

// gates13 (main-session decision 6): when the hand-in gate lets a builder go after 3 refusals (the check still failed) it writes a RELEASED builder record, signed, flagged released:true, in its own
// folder (<state>/released/<key>.json). It is not a passed hand-in (no "audit owed" notice, the builders/ record stays absent), but the auditor's finish gate and `check_handin --accept` read it
// through readBuilderOrReleased(), so the auditor's independence is checked (before this, 4 rounds ended with "no record of who built this folder" and an AUDIT.md that was never recorded).
// `--accept` still fails until the hand-in itself passes: the full check runs first.
const releasedDir = (stateDir) => path.join(stateDir, 'released');
export function recordReleased(handinDir, agentId, agentType, stateDir = STATE_DIR, now = Date.now()) {
  const rec = signRecord({ v: 3, released: true, handin_dir: path.resolve(handinDir), agent_id: agentId, agent_type: agentType || '', passed_at: new Date(now).toISOString() }, stateDir);
  fs.mkdirSync(releasedDir(stateDir), { recursive: true });
  fs.writeFileSync(path.join(releasedDir(stateDir), builderKey(handinDir) + '.json'), JSON.stringify(rec));
  return rec;
}
export function readReleased(handinDir, stateDir = STATE_DIR) {
  try { const r = parseJson(fs.readFileSync(path.join(releasedDir(stateDir), builderKey(handinDir) + '.json'), 'utf8')); return r && r.released === true && verifyRecord(r, stateDir) ? r : null; } catch { return null; }
}
export const readBuilderOrReleased = (handinDir, stateDir = STATE_DIR) => readBuilder(handinDir, stateDir) || readReleased(handinDir, stateDir);

// Audit records (audit faults 1, 2, 4): written by the finish gate (handin_gate) when a real agent id passes as auditor of a folder.
// .claude/state/audits/<key>.json = { v:2, handin_dir, auditor_id, builder_id, verdict, sha1 (of AUDIT.md, line endings normalised), recorded_at }.
// An AUDIT.md clears the owed audit only with such a record whose auditor_id equals the file's "Auditor agent:" line, whose sha1
// matches the file now and whose recorded_at is after the builder's latest passed hand-in. Typing an AUDIT.md by hand records nothing.
const auditsDir = (stateDir) => path.join(stateDir, 'audits');
export const auditSha = (text) => crypto.createHash('sha1').update(String(text).split(String.fromCharCode(13) + String.fromCharCode(10)).join(String.fromCharCode(10))).digest('hex');
// Did the SubagentStart hook (contract_inject) log a launch for this agent id? Only that hook writes "inject" lines.
export function launchSeen(id, stateDir = STATE_DIR) {
  try {
    const want = '"agent_id":"' + sanitizeId(id) + '"';
    return fs.readFileSync(path.join(stateDir, 'gate.log'), 'utf8').split(String.fromCharCode(10)).some((l) => l.includes('"gate":"inject"') && l.includes('"decision":"inject"') && l.includes(want));
  } catch { return false; }
}
export function recordAudit(handinDir, { auditorId, builderId, verdict, text }, stateDir = STATE_DIR, now = Date.now()) {
  const rec = signRecord({ v: 3, launch_seen: launchSeen(auditorId, stateDir), handin_dir: path.resolve(handinDir), auditor_id: sanitizeId(auditorId), builder_id: builderId ? sanitizeId(builderId) : null, verdict, sha1: auditSha(text), recorded_at: new Date(now).toISOString() }, stateDir);
  fs.mkdirSync(auditsDir(stateDir), { recursive: true });
  fs.writeFileSync(path.join(auditsDir(stateDir), builderKey(handinDir) + '.json'), JSON.stringify(rec));
  return rec;
}
export function readAudit(handinDir, stateDir = STATE_DIR) {
  try { const r = parseJson(fs.readFileSync(path.join(auditsDir(stateDir), builderKey(handinDir) + '.json'), 'utf8')); return r && verifyRecord(r, stateDir) ? r : null; } catch { return null; }
}
// Audit fault 4: no builder record. Recover the builder id from the gate log (a "hand-in check passed" line for this folder).
export function findBuilderInLog(handinDir, stateDir = STATE_DIR) {
  const norm = (p) => path.resolve(p).split(path.sep).join('/').replace(/\/+$/, '').toLowerCase();
  const want = norm(handinDir);
  let lines = [];
  try { lines = fs.readFileSync(path.join(stateDir, 'gate.log'), 'utf8').split(String.fromCharCode(10)); } catch { return null; }
  for (let i = lines.length - 1; i >= 0; i--) {
    const e = lines[i] && parseJson(lines[i]);
    if (e && e.gate === 'handin' && e.reason === 'hand-in check passed' && e.agent_id && e.handin_dir && norm(e.handin_dir) === want) return { agent_id: e.agent_id, agent_type: e.agent_type || '', passed_at: e.ts, from_log: true };
  }
  return null;
}
export function allBuilders(stateDir = STATE_DIR) {
  let names = [];
  try { names = fs.readdirSync(buildersDir(stateDir)); } catch { return []; }
  return names.filter((n) => n.endsWith('.json'))
    .map((n) => parseJson(fs.readFileSync(path.join(buildersDir(stateDir), n), 'utf8')))
    .filter((r) => r && r.handin_dir && r.agent_id && verifyRecord(r, stateDir));
}

// Structural check of AUDIT.md text. Returns { problems, auditor, verdict, opened, total }.
export function parseAudit(raw, legacy = false) {   // legacy: an audit written before the fixed NOT OPENED line existed (record_recovery only)
  const t = String(raw || '').replace(/\r\n/g, '\n').replace(/<!--[\s\S]*?-->/g, '');
  const problems = [];
  const head = t.split('\n').filter((l) => l.trim()).slice(0, 12).join('\n');
  const a = head.match(/^Auditor agent:[ \t]*(\S+)[ \t]*$/m);
  const auditor = a ? sanitizeId(a[1]) : null;
  if (!a || !/^[\w.-]+$/.test(a[1])) problems.push('first lines must hold "Auditor agent: <your agent id>" (your id is given at the top of your context)');
  const v = head.match(/^Verdict:[ \t]*(accept|send back)[ \t]*$/mi);
  if (!v) problems.push('first lines must hold "Verdict: accept" or "Verdict: send back"');
  const ro = head.match(/^References opened:[ \t]*(\d+)[ \t]+of[ \t]+(\d+)\b/m);
  if (!ro) problems.push('first lines must hold "References opened: N of M" (integers)');
  else if (!legacy) problems.push(...notOpenedProblems(t, +ro[1], +ro[2], 'AUDIT.md'));
  const heads = [...t.matchAll(/^##[ \t]+(.*)$/gm)];
  const rankedAt = heads.map((h) => /ranked/i.test(h[1])).lastIndexOf(true);
  const fi = rankedAt >= 0 ? rankedAt : heads.map((h) => /fault/i.test(h[1])).lastIndexOf(true);
  if (fi < 0) problems.push('no "## ... faults ..." section (faults ranked, worst first; write "none found" with what you checked if true)');
  else {
    const start = heads[fi].index + heads[fi][0].length;
    const end = heads[fi + 1] ? heads[fi + 1].index : t.length;
    if (t.slice(start, end).trim().length < 40) problems.push('the faults section is empty or under 40 characters');
  }
  return { problems, auditor, verdict: v ? v[1].toLowerCase() : null, opened: ro ? +ro[1] : null, total: ro ? +ro[2] : null };
}

// Problems with one AUDIT.md file. builderId: the recorded builder (must differ); actualId: the finishing agent (must match the claim).
export function checkAuditFile(file, { builderId = null, actualId = null, notBefore = 0, legacy = false } = {}) {
  let raw;
  try { raw = fs.readFileSync(file, 'utf8'); } catch { return [`${AUDIT_FILE} is missing (${file})`]; }
  const parsed = parseAudit(raw, legacy);
  const p = parsed.problems.slice();
  const a = parsed.auditor;
  if (a && builderId && a === sanitizeId(builderId)) p.push(`the auditor id "${a}" is the builder's id: builder and auditor are never the same agent`);
  if (a && actualId && a !== sanitizeId(actualId)) p.push(`"Auditor agent: ${a}" is not you (your agent id is ${sanitizeId(actualId)})`);
  if (notBefore) {
    try { if (fs.statSync(file).mtimeMs < notBefore) p.push('AUDIT.md is older than the builder\'s latest passed hand-in (a fresh audit is owed)'); } catch { /* handled above */ }
  }
  return p;
}

// Where an AUDIT.md for a hand-in folder may live: the folder itself, or the same round folder in the main checkout (after merge).
export function auditFiles(handinDir, root = ROOT) {
  return [...new Set([path.join(handinDir, AUDIT_FILE), path.join(root, 'docs', 'progress', path.basename(handinDir), AUDIT_FILE)])];
}
// Problems for a hand-in folder across its candidate files: [] = a valid independent audit exists.
// opts: { stateDir, requireRecord (default TRUE in every path: a typed AUDIT.md never clears an audit; only check_handin --legacy turns it off, logged), requireAccept }.
export function auditProblems(handinDir, rec, root = ROOT, actualId = null, opts = {}) {
  const stateDir = opts.stateDir || STATE_DIR;
  const notBefore = rec && rec.passed_at ? Date.parse(rec.passed_at) - 2000 : 0;
  const needRecord = opts.requireRecord ?? true;
  let best = null;
  for (const f of auditFiles(handinDir, root)) {
    const p = checkAuditFile(f, { builderId: rec && rec.agent_id, actualId, notBefore });
    if (!p.length) {
      let text = ''; try { text = fs.readFileSync(f, 'utf8'); } catch { /* checked above */ }
      const parsed = parseAudit(text);
      if (opts.requireAccept && parsed.verdict !== 'accept') { best = [`the audit's verdict is "${parsed.verdict}", not "accept": a send-back audit never accepts a round`]; continue; }
      if (needRecord) {
        const ar = readAudit(handinDir, stateDir);
        const q = [];
        if (!ar) q.push('no audit record: this AUDIT.md was not written by an auditor that passed the finish gate (a typed file does not count); start a real auditor with make_brief --audit');
        else {
          if (ar.auditor_id !== parsed.auditor) q.push(`the audit record says auditor "${ar.auditor_id}", the file says "${parsed.auditor}"`);
          if (ar.launch_seen !== true) q.push(`the auditor id "${ar.auditor_id}" was never seen launching (no SubagentStart line for it in gate.log): an id that no launch hook saw does not clear an audit`);
          if (ar.sha1 !== auditSha(text)) q.push('AUDIT.md was edited after the auditor finished (its hash differs from the audit record)');
          if (rec && rec.passed_at && Date.parse(ar.recorded_at) < Date.parse(rec.passed_at)) q.push('the audit record is older than the builder\'s latest passed hand-in (a fresh audit is owed)');
          if (rec && ar.auditor_id === sanitizeId(rec.agent_id)) q.push('the recorded auditor is the builder');
          if (rec && ar.builder_id && ar.builder_id !== sanitizeId(rec.agent_id)) q.push(`the audit record is of builder ${ar.builder_id}'s hand-in, the current builder is ${sanitizeId(rec.agent_id)}: a fresh audit is owed`);
        }
        if (q.length) { best = q; continue; }
      }
      return [];
    }
    if (!best || best.some((x) => /is missing/.test(x))) best = p;
  }
  return best || [`${AUDIT_FILE} is missing`];
}

// Every recorded hand-in with no valid AUDIT.md. Records whose folder is gone everywhere are dropped (nothing left to audit).
// The gate log keeps an "audit owed" line for every hand-in that passed. A builder record that was DELETED (or never verifies, e.g. its signature was lost) does not
// cancel the debt while the progress folder still exists: the newest owed line per folder stands in for the record (auditgate audit fault 6). The log is only
// trusted to ADD a debt (a forged line makes a nuisance, never a clearance); a clearance still needs the signed audit record.
export function owedInLog(stateDir = STATE_DIR) {
  const NL = String.fromCharCode(10), byDir = new Map();
  let lines = [];
  try { lines = fs.readFileSync(path.join(stateDir, 'gate.log'), 'utf8').split(NL); } catch { return []; }
  for (const l of lines) {
    if (!l.includes('"decision":"owed"')) continue;
    const e = parseJson(l);
    if (e && e.gate === 'audit' && e.decision === 'owed' && e.handin_dir && e.builder_id) byDir.set(path.resolve(e.handin_dir).split(path.sep).join('/').toLowerCase(), { v: 3, handin_dir: e.handin_dir, agent_id: e.builder_id, agent_type: e.builder_type || '', passed_at: e.ts, from_log: true });
  }
  return [...byDir.values()];
}
// The finish gate logs "audit written" (audit_of, builder_id) when an auditor passes. The NOTICE reads those lines, so a round that was audited stops being listed even when its signed record is
// missing or unreadable (the notice is a reminder; --accept still needs the signed record).
function auditedInLog(stateDir) {
  const out = new Map();
  let lines = []; try { lines = fs.readFileSync(path.join(stateDir, 'gate.log'), 'utf8').split('\n'); } catch { return out; }
  for (const l of lines) {
    if (!l.includes('"audit written"')) continue;
    const e = parseJson(l);
    if (e && e.reason === 'audit written' && e.audit_of && e.builder_id) out.set(path.resolve(e.audit_of).split(path.sep).join('/').toLowerCase() + '|' + e.builder_id, Date.parse(e.ts));
  }
  return out;
}
export function auditOwed(stateDir = STATE_DIR, root = ROOT) {
  const out = [];
  const have = allBuilders(stateDir);
  const key = (d) => path.resolve(d).split(path.sep).join('/').toLowerCase();
  const audited = auditedInLog(stateDir);
  const seen = new Set(have.map((r) => key(r.handin_dir)));
  for (const rec of [...have, ...owedInLog(stateDir).filter((r) => !seen.has(key(r.handin_dir)))]) {
    if ((audited.get(key(rec.handin_dir) + '|' + rec.agent_id) || 0) >= Date.parse(rec.passed_at) - 2000) continue;   // audited, per the log
    const folders = auditFiles(rec.handin_dir, root).map((f) => path.dirname(f));
    if (!folders.some((d) => fs.existsSync(d))) continue;
    const problems = auditProblems(rec.handin_dir, rec, root, null, { stateDir });
    if (problems.length) out.push({ handin_dir: rec.handin_dir, builder_id: rec.agent_id, builder_type: rec.agent_type, passed_at: rec.passed_at, problems });
  }
  return out.sort((a, b) => String(a.passed_at).localeCompare(String(b.passed_at)));
}

// Did a launch prompt paste the builder's fault list? Returns a reason string or null.
export function pastedFaultList(prompt, folder, root = ROOT) {
  const p = String(prompt || '').replace(/\r\n/g, '\n');
  if (/^##[ \t]+(Pass[ \t]+\d+|Residual)\b/im.test(p)) return 'it has a "## Pass N" or "## Residual" heading (the structure of the builder\'s FAULTS.md)';
  for (const f of [path.join(folder, 'FAULTS.md'), path.join(root, 'docs', 'progress', path.basename(folder), 'FAULTS.md')]) {
    let txt;
    try { txt = fs.readFileSync(f, 'utf8'); } catch { continue; }
    const hits = [...new Set(txt.replace(/\r\n/g, '\n').split('\n').map((l) => l.trim()).filter((l) => l.length >= 60))].filter((l) => p.includes(l));
    if (hits.length >= 2) return `it repeats ${hits.length} long lines of ${f}`;
  }
  return null;
}
