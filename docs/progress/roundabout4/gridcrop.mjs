// Gridded crop of a photo (or render) in ring-centred metres: node gridcrop.mjs <out.png> <image> <cx_px> <cy_px> <pxm> <x0,y0,x1,y1 metres> <zoom px/m> [overlay.json] [step m]
// World frame: origin = ring centre, x east (image right), y north (image up). Overlay json: {"name":[[x,y],...],...} drawn as polylines.
// Private photos in, private composites out: write only under docs/reference/_compare/.
import { createRequire } from 'node:module';
import { readFileSync, writeFileSync } from 'node:fs';
import { resolve, dirname } from 'node:path';
import { fileURLToPath } from 'node:url';
const here = dirname(fileURLToPath(import.meta.url));
const require = createRequire(import.meta.url);
const { chromium } = require(process.env.PW || 'C:/Users/bgbg0/Documents/Programming/roadworld/prototypes/road-draw/node_modules/playwright-core');
const [out, img, cxs, cys, pxms, win, zooms, ovl, stepS] = process.argv.slice(2);
const [x0, y0, x1, y1] = win.split(',').map(Number);
const cx = +cxs, cy = +cys, pxm = +pxms, Z = +zooms, step = +(stepS || 5);
const overlay = ovl && ovl !== '-' ? JSON.parse(readFileSync(ovl, 'utf8')) : null;
const src = 'data:image/' + (img.endsWith('.png') ? 'png' : 'jpeg') + ';base64,' + readFileSync(resolve(img)).toString('base64');
const browser = await chromium.launch({ channel: 'msedge' }).catch(() => chromium.launch({ channel: 'chrome' }));
const page = await browser.newPage({ viewport: { width: 800, height: 600 } });
const png = await page.evaluate(async ({ src, cx, cy, pxm, x0, y0, x1, y1, Z, overlay, step }) => {
  const im = await new Promise(r => { const i = new Image(); i.onload = () => r(i); i.src = src; });
  const W = Math.round((x1 - x0) * Z), H = Math.round((y1 - y0) * Z);
  const cv = document.createElement('canvas'); cv.width = W; cv.height = H;
  const g = cv.getContext('2d'); g.imageSmoothingEnabled = true;
  // source rect in px
  const sx = cx + x0 * pxm, sy = cy - y1 * pxm, sw = (x1 - x0) * pxm, sh = (y1 - y0) * pxm;
  g.drawImage(im, sx, sy, sw, sh, 0, 0, W, H);
  const X = x => (x - x0) * Z, Y = y => (y1 - y) * Z;
  g.font = '12px sans-serif';
  for (let x = Math.ceil(x0 / step) * step; x <= x1; x += step) {
    g.strokeStyle = x % (step * 2) === 0 ? 'rgba(255,255,0,0.55)' : 'rgba(255,255,0,0.25)'; g.lineWidth = 1;
    g.beginPath(); g.moveTo(X(x), 0); g.lineTo(X(x), H); g.stroke();
    g.fillStyle = '#ff0'; g.fillText(String(x), X(x) + 2, 12);
  }
  for (let y = Math.ceil(y0 / step) * step; y <= y1; y += step) {
    g.strokeStyle = y % (step * 2) === 0 ? 'rgba(0,255,255,0.55)' : 'rgba(0,255,255,0.25)'; g.lineWidth = 1;
    g.beginPath(); g.moveTo(0, Y(y)); g.lineTo(W, Y(y)); g.stroke();
    g.fillStyle = '#0ff'; g.fillText(String(y), 2, Y(y) - 2);
  }
  if (overlay) {
    const cols = ['#f0f', '#f60', '#0f0', '#f33', '#39f', '#fa0', '#0ff', '#ff0'];
    let k = 0;
    for (const [name, pts] of Object.entries(overlay)) {
      g.strokeStyle = cols[k++ % cols.length]; g.lineWidth = 2; g.beginPath();
      pts.forEach((p, i) => i ? g.lineTo(X(p[0]), Y(p[1])) : g.moveTo(X(p[0]), Y(p[1]))); g.stroke();
      g.fillStyle = g.strokeStyle; pts.forEach(p => g.fillRect(X(p[0]) - 2, Y(p[1]) - 2, 4, 4));
      g.fillText(name, X(pts[0][0]) + 4, Y(pts[0][1]) - 4);
    }
  }
  return cv.toDataURL('image/png').split(',')[1];
}, { src, cx, cy, pxm, x0, y0, x1, y1, Z, overlay, step });
writeFileSync(out, Buffer.from(png, 'base64'));
await browser.close();
