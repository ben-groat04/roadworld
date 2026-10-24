#!/usr/bin/env node
// ONE-TIME repair for the main session, run once after the merge, then DELETE this file (the same round's follow-up).
//   node tools/hooks/record_recovery.mjs [--apply]     (CP_GATE_STATE_DIR redirects the state folder; dry run without --apply)
// Records the audits the finish gate refused ONLY for "no record of who built this folder", from gate.log evidence, through the normal writers (recordReleased, recordAudit); nothing is hand-signed.
// Needed for each: the audit line (auditor id + folder), a hand-in release line for that folder naming a different builder, a SubagentStart line for the auditor, and an AUDIT.md in the folder that
// the auditor wrote (judged by the rules of its time: legacy = no NOT OPENED line rule). Otherwise it is printed as NOT RECOVERED with the missing piece.
import fs from 'node:fs';
import path from 'node:path';
import { STATE_DIR, log, parseJson } from './lib.mjs';
import { recordReleased, readReleased, readBuilder, recordAudit, readAudit, launchSeen, checkAuditFile, parseAudit, auditFiles, sanitizeId } from './audit_lib.mjs';

const key = (p) => path.resolve(p).split(path.sep).join('/').replace(/\/+$/, '').toLowerCase();
export function recoverAudits(stateDir = STATE_DIR, { apply = false, root = null } = {}) {
  let lines = []; try { lines = fs.readFileSync(path.join(stateDir, 'gate.log'), 'utf8').split('\n').filter(Boolean).map(parseJson).filter(Boolean); } catch { /* none */ }
  const out = { recovered: [], not_recovered: [] };
  const wanted = new Map();
  for (const e of lines) if (e.gate === 'audit' && e.audit_failed_written && e.handin_dir && e.agent_id && /no record of who built this folder/.test(String(e.failures || ''))) wanted.set(key(e.handin_dir) + '|' + e.agent_id, e);
  for (const e of wanted.values()) {
    const dir = e.handin_dir, aid = sanitizeId(e.agent_id), why = [];
    if (readAudit(dir, stateDir)) { out.recovered.push({ handin_dir: dir, auditor: aid, note: 'already recorded' }); continue; }
    const rel = lines.filter((x) => x.gate === 'handin' && x.decision === 'allow' && /still failing after 3 blocks/.test(String(x.reason || '')) && x.handin_dir && key(x.handin_dir) === key(dir) && x.agent_id && x.agent_id !== aid).pop();
    const prior = readBuilder(dir, stateDir) || readReleased(dir, stateDir);
    const builderId = prior ? prior.agent_id : rel && rel.agent_id;
    if (!builderId) why.push('no release line naming a builder of this folder');
    if (!launchSeen(aid, stateDir)) why.push('no SubagentStart line for the auditor');
    const file = auditFiles(dir, root || undefined).find((f) => fs.existsSync(f));
    let text = '';
    if (!file) why.push('AUDIT.md not found in the folder');
    else { text = fs.readFileSync(file, 'utf8'); why.push(...checkAuditFile(file, { builderId, actualId: aid, legacy: true })); }
    if (why.length) { out.not_recovered.push({ handin_dir: dir, auditor: aid, why }); continue; }
    out.recovered.push({ handin_dir: dir, auditor: aid, builder: builderId });
    if (apply) {
      if (!prior) recordReleased(dir, builderId, rel.agent_type || '', stateDir, Date.parse(rel.ts));
      recordAudit(dir, { auditorId: aid, builderId, verdict: parseAudit(text, true).verdict, text }, stateDir, Date.parse(e.ts));
      log({ gate: 'migrate', decision: 'RECOVERED', handin_dir: dir, auditor_id: aid, builder_id: builderId });
    }
  }
  return out;
}

if (process.argv[1] && path.resolve(process.argv[1]) === path.resolve(new URL(import.meta.url).pathname.replace(/^\/([A-Za-z]:)/, '$1'))) {
  const apply = process.argv.includes('--apply');
  const r = recoverAudits(STATE_DIR, { apply });
  console.log(`${apply ? 'APPLIED' : 'DRY RUN'}: recovered ${r.recovered.length}; not recovered ${r.not_recovered.length}`);
  for (const m of r.recovered) console.log(`  RECOVERED ${m.handin_dir} (auditor ${m.auditor}${m.builder ? ', builder ' + m.builder : ''}${m.note ? ', ' + m.note : ''})`);
  for (const u of r.not_recovered) console.log(`  NOT RECOVERED ${u.handin_dir} (auditor ${u.auditor}): ${u.why.join('; ')}`);
}
