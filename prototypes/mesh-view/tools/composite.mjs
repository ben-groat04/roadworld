// Side-by-side composite for the self-audit: our render | reference photo | before render (same camera), labelled.
//   node composite.mjs <render.png> <photo.jpg> <before.png> <out.png> [label]
// The photo is private: write the output only under docs/reference/_compare/ (gitignored).
import { readFileSync, writeFileSync } from 'node:fs';
import { resolve, dirname, extname } from 'node:path';
import { fileURLToPath } from 'node:url';
import { createRequire } from 'node:module';
const here = dirname(fileURLToPath(import.meta.url));
const require = createRequire(import.meta.url);
let chromium;
try { ({ chromium } = require('playwright-core')); } catch { ({ chromium } = require(resolve(here, '..', '..', 'road-draw', 'node_modules', 'playwright-core'))); }
const [render, photo, before, out, label = ''] = process.argv.slice(2);
if (!out) { console.error('usage: composite.mjs render photo before out [label]'); process.exit(2); }
const uri = f => 'data:' + (extname(f).toLowerCase() === '.png' ? 'image/png' : 'image/jpeg') + ';base64,' + readFileSync(f).toString('base64');
let browser = null;
for (const o of [{ channel: 'msedge' }, { channel: 'chrome' }, {}]) { try { browser = await chromium.launch(o); break; } catch {} }
if (!browser) { console.error('no browser'); process.exit(4); }
const page = await browser.newPage({ viewport: { width: 1200, height: 800 } });
await page.setContent('<body style="margin:0"></body>');
const url = await page.evaluate(async ([a, b, c, label]) => {
  const load = s => new Promise((res, rej) => { const i = new Image(); i.onload = () => res(i); i.onerror = rej; i.src = s; });
  const [ia, ib, ic] = await Promise.all([load(a), load(b), load(c)]);
  const H = 640, w = i => Math.round(i.width * H / i.height), pad = 8, top = 30;
  const W = w(ia) + w(ib) + w(ic) + pad * 4;
  const cv = document.createElement('canvas'); cv.width = W; cv.height = H + top + pad; const g = cv.getContext('2d');
  g.fillStyle = '#fff'; g.fillRect(0, 0, cv.width, cv.height); g.fillStyle = '#000'; g.font = 'bold 16px sans-serif';
  let x = pad; for (const [im, t] of [[ia, 'render (after)'], [ib, 'reference photo'], [ic, 'before (same camera)']]) { g.drawImage(im, x, top, w(im), H); g.fillText(t + (t.startsWith('render') && label && !label.startsWith('render') ? ' | ' + label : ''), x, 20); x += w(im) + pad; }
  return cv.toDataURL('image/png');
}, [uri(render), uri(photo), uri(before), label]);
writeFileSync(out, Buffer.from(url.split(',')[1], 'base64'));
await browser.close();
console.log('wrote', out);
