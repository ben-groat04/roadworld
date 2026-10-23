import { createRequire } from 'module';
const require = createRequire('C:/Users/bgbg0/Documents/Programming/roadworld-wt/tjunction6/prototypes/road-draw/node_modules/');
const { chromium } = require('playwright-core');
import fs from 'fs';
// node comp.mjs out.png H labelA fileA labelB fileB labelC fileC
const [,, out, H, ...rest] = process.argv;
const items=[];for(let i=0;i<rest.length;i+=2)items.push([rest[i],rest[i+1]]);
const h=+H;
const imgs=items.map(([l,f])=>[l,'data:image/'+(f.endsWith('.jpg')?'jpeg':'png')+';base64,'+fs.readFileSync(f).toString('base64')]);
const html=`<body style="margin:0;background:#222"><div id=r style="display:flex"></div><script>
const L=${JSON.stringify(imgs)};let n=0;for(const [l,s] of L){const d=document.createElement('div');d.style.cssText='position:relative;margin-right:4px';const i=new Image();i.style.height='${h}px';i.onload=()=>{if(++n==L.length)document.title='done'};i.src=s;const t=document.createElement('div');t.textContent=l;t.style.cssText='position:absolute;left:6px;top:4px;color:#fff;background:#000a;font:14px sans-serif;padding:2px 6px';d.appendChild(i);d.appendChild(t);document.getElementById('r').appendChild(d);}</script>`;
const exe=['C:/Program Files (x86)/Microsoft/Edge/Application/msedge.exe','C:/Program Files/Google/Chrome/Application/chrome.exe'].find(p=>fs.existsSync(p));
const b=await chromium.launch({executablePath:exe});const p=await b.newPage({viewport:{width:3300,height:h}});
await p.setContent(html);await p.waitForFunction(()=>document.title==='done');
const w=await p.evaluate(()=>document.getElementById('r').scrollWidth);await p.setViewportSize({width:w,height:h});
await p.screenshot({path:out});await b.close();
