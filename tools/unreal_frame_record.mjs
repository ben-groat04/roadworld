#!/usr/bin/env node
// Writes the picture-gate record of an Unreal frame (gates16 decision 3): <frame>.stats.json beside <frame>.png, read by gates_lib.unrealRecordProblems.
//   node tools/unreal_frame_record.mjs --frame <png> --map </Game/.../Map> --fov <deg> (--camera x,y,z,pitch,yaw,roll | --camera-unavailable "<reason, 20+ chars>")
//        (--mask <class png beside the frame> | --no-mask "<reason, 10+ chars>") [--out <record path>]
//   node tools/unreal_frame_record.mjs --dir <folder of frames> (same options for all frames; *.mask.png and names starting with _ are skipped; a frame with <frame>.mask.png beside it uses it)
// Mask picture: flat classes, road red (255,0,0), vegetation green (0,255,0), ground magenta (255,0,255), other grey, black = empty; the same size as the frame (from custom depth or an ID buffer).
// Callers: unreal/tools/Run-Playtest.ps1 (after results.json) and unreal/tools/py/screenshot_views.py (after each frame), so every Unreal frame of a run has a record.
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import { fileURLToPath } from 'node:url';
import { decodePng, measureMask, UNREAL_MASK_CLASSES } from './gates_lib.mjs';

const argv = process.argv.slice(2);
const opt = (n) => { const i = argv.indexOf(n); return i >= 0 ? argv[i + 1] : null; };
const die = (m) => { console.error('unreal_frame_record: ' + m); process.exit(1); };
const sha1 = (f) => crypto.createHash('sha1').update(fs.readFileSync(f)).digest('hex');

export function writeRecord(frame, o) {
  const b = fs.readFileSync(frame);
  if (b.length < 33 || b.toString('latin1', 1, 4) !== 'PNG') throw new Error(frame + ' is not a PNG');
  const rec = { source: 'unreal', written_by: 'tools/unreal_frame_record.mjs', view: path.basename(frame).replace(/\.png$/i, ''), map: o.map, fov: Number(o.fov), ...(o.fovAxis ? { fov_axis: o.fovAxis } : {}), width: b.readUInt32BE(16), height: b.readUInt32BE(20), png_sha1: sha1(frame), frame_hash: sha1(frame), resolution: `${b.readUInt32BE(16)}x${b.readUInt32BE(20)}` };
  if (o.camera) { const n = String(o.camera).split(',').map(Number); if (n.length !== 6 || n.some((x) => !Number.isFinite(x))) throw new Error('--camera needs six numbers x,y,z,pitch,yaw,roll'); rec.camera = { location: n.slice(0, 3), rotation: n.slice(3) }; }
  else rec.camera_unavailable = o.cameraUnavailable || '';
  if (o.mask) {
    const mf = path.resolve(path.dirname(frame), o.mask);
    const m = decodePng(mf); if (!m.decoded) throw new Error('mask ' + mf + ' is not a plain 8-bit PNG');
    rec.mask_png = path.basename(mf); rec.mask_sha1 = sha1(mf); rec.road_px = measureMask(m, UNREAL_MASK_CLASSES).counts.road || 0;
  } else rec.no_mask = String(o.noMask || '').startsWith('no mask: ') ? o.noMask : 'no mask: ' + (o.noMask || '');
  const out = o.out || frame.replace(/\.png$/i, '.stats.json');
  fs.writeFileSync(out, JSON.stringify(rec, null, 1));
  return { out, rec };
}

if (process.argv[1] && path.resolve(process.argv[1]) === path.resolve(new URL(import.meta.url).pathname.replace(/^\/([A-Za-z]:)/, '$1'))) {
  const o = { map: opt('--map'), fov: opt('--fov'), fovAxis: opt('--fov-axis'), camera: opt('--camera'), cameraUnavailable: opt('--camera-unavailable'), mask: opt('--mask'), noMask: opt('--no-mask'), out: opt('--out') };
  if (!o.map) die('--map is required');
  if (!o.fov) die('--fov is required');
  const frames = opt('--frame') ? [path.resolve(opt('--frame'))] : opt('--dir') ? fs.readdirSync(opt('--dir')).filter((n) => /\.png$/i.test(n) && !/\.mask\.png$/i.test(n) && !n.startsWith('_')).map((n) => path.resolve(opt('--dir'), n)) : die('--frame or --dir is required');
  for (const f of frames) {
    const m = f.replace(/\.png$/i, '.mask.png');
    try { const r = writeRecord(f, { ...o, mask: o.mask || (fs.existsSync(m) ? path.basename(m) : null), out: frames.length === 1 ? o.out : null }); console.log('wrote ' + r.out); } catch (e) { die(String(e.message || e)); }
  }
}
