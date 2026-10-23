// node composite.mjs <out.png> <label=file> <label=file> ...   side-by-side, scaled to a common height, via headless Chromium.
// The output contains copyrighted photos: write it only under docs/reference/_compare/ (gitignored).
import { createRequire } from 'node:module';
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
import { dirname, resolve } from 'node:path';
import { fileURLToPath } from 'node:url';
const here = dirname(fileURLToPath(import.meta.url));
const require = createRequire(import.meta.url);
const { chromium } = require(resolve(here, '..', '..', '..', 'prototypes', 'road-draw', 'node_modules', 'playwright-core'));
const [out, ...items] = process.argv.slice(2);
const H = 560;
const imgs = items.map(s => { const i = s.indexOf('='); const f = s.slice(i + 1); const ext = f.toLowerCase().endsWith('png') ? 'png' : 'jpeg'; return { label: s.slice(0, i), src: `data:image/${ext};base64,` + readFileSync(f).toString('base64') }; });
const exe = ['C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe', 'C:/Program Files/Google/Chrome/Application/chrome.exe'].find(p => { try { readFileSync(p, { flag: 'r' }); return true; } catch { return false; } });
let browser; for (const o of [{ channel: 'msedge' }, { channel: 'chrome' }, {}]) { try { browser = await chromium.launch({ ...o, headless: true }); break; } catch {} }
const page = await browser.newPage({ viewport: { width: 3000, height: H + 30 } });
await page.setContent(`<body style="margin:0;background:#222;color:#fff;font:16px sans-serif"><div id=r style="display:flex;gap:6px">${imgs.map(i => `<div><div style="height:26px;padding:2px 6px">${i.label}</div><img style="height:${H}px;display:block" src="${i.src}"></div>`).join('')}</div></body>`);
await page.waitForFunction(() => [...document.images].every(i => i.complete));
const box = await page.locator('#r').boundingBox();
mkdirSync(dirname(resolve(out)), { recursive: true });
await page.screenshot({ path: out, clip: { x: 0, y: 0, width: Math.ceil(box.width), height: box.height } });
await browser.close();
