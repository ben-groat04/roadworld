#!/usr/bin/env node
// Writes the picture-gate record of an Unreal frame: <frame>.stats.json beside <frame>.png, read by gates_lib.unrealRecordProblems.
//   node tools/unreal_frame_record.mjs --frame <png> --map </Game/.../Map> --fov <deg> --mask <class png> (--camera x,y,z,pitch,yaw,roll | --camera-unavailable "<reason, 20+ chars>")
// The mask is mandatory (a record with no mask proves nothing): flat classes, road red (255,0,0), vegetation green, ground magenta, other grey, black = empty; the same size as the frame.
// The writer waits until the frame's size is stable before it hashes it. Callers (only when a mask exists): unreal/tools/Run-Playtest.ps1, unreal/tools/py/screenshot_views.py.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import { fileURLToPath } from 'node:url';
import { decodePng, measureMask, UNREAL_MASK_CLASSES } from './gates_lib.mjs';

const sha1 = (f) => crypto.createHash('sha1').update(fs.readFileSync(f)).digest('hex');
const sleep = (ms) => Atomics.wait(new Int32Array(new SharedArrayBuffer(4)), 0, 0, ms);
function stableSize(f, waitMs = 500, tries = 20) {
  let last = -1;
  for (let i = 0; i < tries; i++) { const s = fs.statSync(f).size; if (s > 0 && s === last) return s; last = s; sleep(waitMs); }
  throw new Error(f + ' kept changing size: not written completely');
}

export function writeRecord(frame, o) {
  if (!o.mask) throw new Error('--mask is required');
  stableSize(frame);
  const b = fs.readFileSync(frame);
  if (b.length < 33 || b.toString('latin1', 1, 4) !== 'PNG') throw new Error(frame + ' is not a PNG');
  const w = b.readUInt32BE(16), h = b.readUInt32BE(20);
  const rec = { source: 'unreal', written_by: 'tools/unreal_frame_record.mjs', view: path.basename(frame).replace(/\.png$/i, ''), map: o.map, fov: Number(o.fov), width: w, height: h, png_sha1: sha1(frame) };
  if (o.camera) { const n = String(o.camera).split(',').map(Number); if (n.length !== 6 || n.some((x) => !Number.isFinite(x))) throw new Error('--camera needs six numbers x,y,z,pitch,yaw,roll'); rec.camera = { location: n.slice(0, 3), rotation: n.slice(3) }; }
  else rec.camera_unavailable = o.cameraUnavailable || '';
  const mf = path.resolve(path.dirname(frame), o.mask);
  stableSize(mf);
  const m = decodePng(mf); if (!m.decoded) throw new Error('mask ' + mf + ' is not a plain 8-bit PNG');
  Object.assign(rec, { mask_png: path.basename(mf), mask_sha1: sha1(mf), road_px: measureMask(m, UNREAL_MASK_CLASSES).counts.road || 0 });
  const out = frame.replace(/\.png$/i, '.stats.json');
  fs.writeFileSync(out, JSON.stringify(rec, null, 1));
  return { out, rec };
}

if (process.argv[1] && path.resolve(process.argv[1]) === path.resolve(fileURLToPath(import.meta.url))) {
  const argv = process.argv.slice(2);
  const opt = (n) => { const i = argv.indexOf(n); return i >= 0 ? argv[i + 1] : null; };
  try {
    if (!opt('--frame') || !opt('--map') || !opt('--fov')) throw new Error('--frame, --map and --fov are required');
    console.log('wrote ' + writeRecord(path.resolve(opt('--frame')), { map: opt('--map'), fov: opt('--fov'), camera: opt('--camera'), cameraUnavailable: opt('--camera-unavailable'), mask: opt('--mask') }).out);
  } catch (e) { console.error('unreal_frame_record: ' + (e.message || e)); process.exit(1); }
}
