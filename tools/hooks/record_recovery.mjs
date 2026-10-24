#!/usr/bin/env node
// One-time record repair for the MAIN SESSION (gates16 decisions 1 and 2). Nothing here is hand-signed: every record is made by the same writers the hooks use
// (audit_lib recordReleased / recordAudit, lib signRecord) and only from evidence that is already in gate.log or in a record that verified with the old key.
//   node tools/hooks/record_recovery.mjs migrate [--apply] [--legacy-secret <file>]   records signed with the OLD secret (<state>/ack_secret) are re-signed once with the current one
//   node tools/hooks/record_recovery.mjs audits  [--apply]                            audits the finish gate refused only for "no record of who built this folder" are recorded from their gate.log lines
// Without --apply both print what they would do and change nothing. CP_GATE_STATE_DIR redirects the state folder (tests).
// MIGRATE: for each .json under builders/, audits/, released/ of the state folder: verifies with the current key = already fine; verifies with the legacy key = re-signed (the sig is the only
//   field that changes) and a `{gate:"migrate", decision:"MIGRATED"}` line is logged per record; verifies with neither = listed as UNMIGRATED and left alone.
// AUDITS: evidence = a gate=audit line with audit_failed_written whose failures say "no record of who built this folder", naming the auditor's agent_id and the folder;
//   a gate=handin release line ("check still failing after 3 blocks", allow) for that folder naming the BUILDER's agent_id (the last one); an AUDIT.md in the folder
//   whose "Auditor agent:" line equals the auditor id and that passes the structural check against the builder id; a SubagentStart (inject) line for the auditor id. All must hold, else the audit is
//   listed as NOT RECOVERED with the missing evidence. Then the builder is written as a released builder record (recordReleased) and the audit through recordAudit with recorded_at = the auditor's
//   own finish-gate line time. A RECOVERED line is logged per audit.
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath } from 'node:url';
import crypto from 'node:crypto';
import { STATE_DIR, log, parseJson, readSecret, signRecord, ensureSecret, secretDirFor } from './lib.mjs';
import { recordReleased, readReleased, readBuilder, recordAudit, readAudit, launchSeen, checkAuditFile, parseAudit, auditFiles, AUDIT_FILE, sanitizeId } from './audit_lib.mjs';

const NL = String.fromCharCode(10);
const canon = (o) => JSON.stringify(Object.keys(o).filter((k) => k !== 'sig').sort().map((k) => [k, o[k]]));
const verifyWith = (rec, secret) => {
  if (!rec || !secret || typeof rec.sig !== 'string') return false;
  const want = crypto.createHmac('sha256', secret).update(canon(rec)).digest('hex');
  return want.length === rec.sig.length && crypto.timingSafeEqual(Buffer.from(want), Buffer.from(rec.sig));
};
const readLines = (stateDir) => { try { return fs.readFileSync(path.join(stateDir, 'gate.log'), 'utf8').split(NL).filter(Boolean).map(parseJson).filter(Boolean); } catch { return []; } };
const emit = (stateDir, entry) => {
  if (path.resolve(stateDir) === path.resolve(STATE_DIR)) return log(entry);
  fs.appendFileSync(path.join(stateDir, 'gate.log'), JSON.stringify({ ts: new Date().toISOString(), ...entry }) + NL);
};

// ---- decision 2: migrate old-key records
export function migrate(stateDir = STATE_DIR, { apply = false, legacySecretFile = null } = {}) {
  let legacy = null;
  const lf = legacySecretFile || path.join(stateDir, 'ack_secret');
  try { legacy = fs.readFileSync(lf, 'utf8').trim() || null; } catch { /* none */ }
  let current = readSecret(stateDir);
  // The safe ORDER (coordinator, 24 Oct): the legacy key is still in <state>/ack_secret and no current key exists yet (ensureSecret runs only at the first signing). Every record is checked with the LEGACY
  // key first; the key is then moved to the new place BY ensureSecret (which copies the legacy value, never generates a new one while a legacy file is present). Same key, so nothing is orphaned.
  const inPlace = path.resolve(lf) === path.resolve(path.join(stateDir, 'ack_secret'));
  const keyMovePending = !current && !!legacy && inPlace && secretDirFor(stateDir) !== path.resolve(stateDir);
  if (keyMovePending) current = legacy;
  const out = { migrated: [], fine: [], unmigrated: [], legacy_found: !!legacy, key_move_pending: keyMovePending };
  for (const sub of ['builders', 'audits', 'released']) {
    const dir = path.join(stateDir, sub);
    let names = [];
    try { names = fs.readdirSync(dir).filter((n) => n.endsWith('.json')); } catch { continue; }
    for (const n of names) {
      const file = path.join(dir, n);
      const rec = parseJson(fs.readFileSync(file, 'utf8'));
      const id = sub + '/' + n;
      if (!rec) { out.unmigrated.push({ id, why: 'not JSON' }); continue; }
      if (verifyWith(rec, current)) { out.fine.push(id); continue; }
      if (legacy && current !== legacy && verifyWith(rec, legacy)) {
        out.migrated.push(id);
        if (apply) {
          const { sig, ...body } = rec;
          const fresh = signRecord(body, stateDir);
          fs.writeFileSync(file, JSON.stringify(fresh));
          emit(stateDir, { gate: 'migrate', decision: 'MIGRATED', record: id, handin_dir: rec.handin_dir || null });
        }
        continue;
      }
      out.unmigrated.push({ id, why: legacy ? 'verifies with neither the current nor the legacy key' : 'no legacy secret found at ' + lf });
    }
  }
  if (apply && keyMovePending) {
    const k = ensureSecret(stateDir);   // copies the legacy value to the new place; removes the old file only after it reads back equal
    if (k !== legacy || readSecret(stateDir) !== legacy) throw new Error('record_recovery: the moved key differs from the legacy key; stopping (nothing was re-signed)');
    out.key_moved = true;
    emit(stateDir, { gate: 'migrate', decision: 'KEY_MOVED', verified_with_legacy_key: out.fine.length, unverified: out.unmigrated.length });
  }
  return out;
}

// ---- decision 1: audits refused only because the released builder had no record
const key = (p) => path.resolve(p).split(path.sep).join('/').replace(/\/+$/, '').toLowerCase();
export function recoverAudits(stateDir = STATE_DIR, { apply = false, root = null } = {}) {
  const lines = readLines(stateDir);
  const wanted = new Map();
  for (const e of lines) {
    if (e.gate === 'audit' && e.audit_failed_written && e.handin_dir && e.agent_id && /no record of who built this folder/.test(String(e.failures || ''))) wanted.set(key(e.handin_dir) + '|' + e.agent_id, e);
  }
  const out = { recovered: [], not_recovered: [] };
  for (const e of wanted.values()) {
    const dir = e.handin_dir, aid = sanitizeId(e.agent_id);
    const why = [];
    if (readAudit(dir, stateDir)) { out.recovered.push({ handin_dir: dir, auditor: aid, note: 'already has a valid audit record' }); continue; }
    let rel = null;
    for (const x of lines) if (x.gate === 'handin' && x.decision === 'allow' && /still failing after 3 blocks/.test(String(x.reason || '')) && x.handin_dir && key(x.handin_dir) === key(dir) && x.agent_id && x.agent_id !== aid) rel = x;
    const prior = readBuilder(dir, stateDir) || readReleased(dir, stateDir);
    const builderId = prior ? prior.agent_id : rel && rel.agent_id;
    if (!builderId) why.push('no release line for a builder of this folder in gate.log');
    if (builderId && sanitizeId(builderId) === aid) why.push('the auditor id equals the builder id');
    if (!launchSeen(aid, stateDir)) why.push('no SubagentStart (inject) line for the auditor id');
    let file = null;
    for (const f of auditFiles(dir, root || undefined)) if (fs.existsSync(f)) { file = f; break; }
    let text = '';
    if (!file) why.push(AUDIT_FILE + ' not found in the folder');
    else {
      text = fs.readFileSync(file, 'utf8');
      const p = checkAuditFile(file, { builderId, actualId: aid });
      if (p.length) why.push(...p);
    }
    if (why.length) { out.not_recovered.push({ handin_dir: dir, auditor: aid, why }); continue; }
    out.recovered.push({ handin_dir: dir, auditor: aid, builder: builderId, recorded_at: e.ts });
    if (apply) {
      if (!prior) recordReleased(dir, builderId, rel ? rel.agent_type : '', stateDir, Date.parse(rel.ts));
      recordAudit(dir, { auditorId: aid, builderId, verdict: parseAudit(text).verdict, text }, stateDir, Date.parse(e.ts));
      emit(stateDir, { gate: 'migrate', decision: 'RECOVERED', handin_dir: dir, auditor_id: aid, builder_id: builderId, evidence: 'gate.log audit_failed_written line ' + e.ts });
    }
  }
  return out;
}

if (process.argv[1] && path.resolve(process.argv[1]) === path.resolve(fileURLToPath(import.meta.url))) {
  const PRELOAD = /(?:^|\s)(?:--import|--require|--loader|--experimental-loader|-r)(?:[=\s]|$)/;
  if (process.env.NODE_OPTIONS || process.env.NODE_PATH || process.execArgv.some((a) => PRELOAD.test(a + ' '))) { console.error('record_recovery: refusing to run under NODE_OPTIONS, NODE_PATH or a preload'); process.exit(2); }
  const argv = process.argv.slice(2);
  const sub = argv.find((a) => !a.startsWith('--'));
  const apply = argv.includes('--apply');
  const li = argv.indexOf('--legacy-secret');
  if (sub === 'migrate') {
    const r = migrate(STATE_DIR, { apply, legacySecretFile: li >= 0 ? argv[li + 1] : null });
    console.log(`${apply ? 'APPLIED' : 'DRY RUN'}: legacy secret ${r.legacy_found ? 'found' : 'NOT found'}; already fine ${r.fine.length}; migrated ${r.migrated.length}; unmigrated ${r.unmigrated.length}; legacy key still in the old place, move to the home folder ${r.key_moved ? "DONE" : r.key_move_pending ? "pending (--apply moves it with the same key)" : "not needed"}`);
    for (const m of r.migrated) console.log('  MIGRATED ' + m);
    for (const u of r.unmigrated) console.log(`  UNMIGRATED ${u.id}: ${u.why}`);
  } else if (sub === 'audits') {
    const r = recoverAudits(STATE_DIR, { apply });
    console.log(`${apply ? 'APPLIED' : 'DRY RUN'}: recovered ${r.recovered.length}; not recovered ${r.not_recovered.length}`);
    for (const m of r.recovered) console.log(`  RECOVERED ${m.handin_dir} (auditor ${m.auditor}${m.builder ? ', builder ' + m.builder : ''}${m.note ? ', ' + m.note : ''})`);
    for (const u of r.not_recovered) console.log(`  NOT RECOVERED ${u.handin_dir} (auditor ${u.auditor}): ${u.why.join('; ')}`);
  } else { console.error('usage: node tools/hooks/record_recovery.mjs migrate|audits [--apply] [--legacy-secret <file>]'); process.exit(1); }
}
