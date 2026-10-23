// Side-by-side composite: node compose.mjs <out.png> <height px> <label>|<image>|<x,y,w,h or ''> ...
// Each panel is cropped (source pixels), scaled to the common height and labelled. Composites contain private reference
// photos: write them only under docs/reference/_compare/ (gitignored).
import { createRequire } from 'node:module';
import { readFileSync, writeFileSync } from 'node:fs';
import { resolve, dirname } from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';
const here = dirname(fileURLToPath(import.meta.url));
const require = createRequire(import.meta.url);
const { chromium } = require('C:/Users/bgbg0/Documents/Programming/roadworld/prototypes/road-draw/node_modules/playwright-core');
const [out, hs, ...panels] = process.argv.slice(2);
const H = Number(hs);
const specs = panels.map(p => { const [label, img, crop] = p.split('|'); return { label, img: resolve(img), crop: crop ? crop.split(',').map(Number) : null }; });
const browser = await chromium.launch({ channel: 'msedge' }).catch(() => chromium.launch({ channel: 'chrome' }));
const page = await browser.newPage({ viewport: { width: 800, height: 600 } });
const data = specs.map(s => ({ label: s.label, crop: s.crop, src: 'data:image/' + (s.img.endsWith('.png') ? 'png' : 'jpeg') + ';base64,' + readFileSync(s.img).toString('base64') }));
const png = await page.evaluate(async ({ data, H }) => {
  const imgs = await Promise.all(data.map(d => new Promise(r => { const i = new Image(); i.onload = () => r(i); i.src = d.src; })));
  const gap = 8, bar = 26;
  const widths = imgs.map((im, k) => { const c = data[k].crop || [0, 0, im.width, im.height]; return Math.round(c[2] * H / c[3]); });
  const W = widths.reduce((a, b) => a + b, 0) + gap * (imgs.length - 1);
  const cv = document.createElement('canvas'); cv.width = W; cv.height = H + bar;
  const g = cv.getContext('2d'); g.fillStyle = '#fff'; g.fillRect(0, 0, W, H + bar);
  let x = 0;
  imgs.forEach((im, k) => {
    const c = data[k].crop || [0, 0, im.width, im.height];
    g.drawImage(im, c[0], c[1], c[2], c[3], x, bar, widths[k], H);
    g.fillStyle = '#000'; g.font = '16px sans-serif'; g.fillText(data[k].label, x + 4, 18);
    x += widths[k] + gap;
  });
  return cv.toDataURL('image/png').split(',')[1];
}, { data, H });
writeFileSync(out, Buffer.from(png, 'base64'));
await browser.close();
console.log('wrote', out);
