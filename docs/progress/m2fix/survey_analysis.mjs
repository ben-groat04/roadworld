import fs from 'fs';
const L=fs.readFileSync('survey/game.log','utf8').split('\n').filter(l=>l.includes('SURVEY n='));
const g={};let zs=[];
for(const l of L){const m=l.match(/SURVEY n=(-?\d+): (.*)/);const n=+m[1];const v=m[2].trim().split(' ').map(Number);g[n]=v;zs.push(...v);}
console.log('z range (m)',Math.min(...zs)/10,Math.max(...zs)/10);
const H=(e,n)=>{const i=Math.round((e+1000)/25);return g[Math.round(n/25)*25][i]/10;};
// print coarse map every 100m
for(let n=1000;n>=-1000;n-=100){let r='';for(let e=-1000;e<=1000;e+=100){r+=String(Math.round(H(e,n))).padStart(4);}console.log(String(n).padStart(5),r);}
// candidate bridge: chord across with ends similar, sag below chord >14
let best=[];
for(let e0=-600;e0<=600;e0+=50)for(let n0=-600;n0<=600;n0+=50)for(const [de,dn] of [[160,0],[0,160],[120,120],[120,-120],[200,0],[0,200]]){
 const e1=e0+de,n1=n0+dn;if(Math.abs(e1)>900||Math.abs(n1)>900)continue;
 const z0=H(e0,n0),z1=H(e1,n1);let mn=1e9,mx=-1e9;
 for(let t=0;t<=1;t+=0.05){const z=H(e0+de*t,n0+dn*t);const ch=z0+(z1-z0)*t;mn=Math.min(mn,z-ch);mx=Math.max(mx,z-ch);}
 const len=Math.hypot(de,dn);const gr=Math.abs(z1-z0)/len*100;
 best.push({e0,n0,e1,n1,sag:-mn,hump:mx,gr,z0,z1});}
console.log('bridge (sag>14, grade<12):');best.filter(b=>b.sag>14&&b.gr<12).sort((a,b)=>b.sag-a.sag).slice(0,6).forEach(b=>console.log(JSON.stringify(b)));
console.log('tunnel (hump>14, grade<12):');best.filter(b=>b.hump>14&&b.gr<12).sort((a,b)=>b.hump-a.hump).slice(0,6).forEach(b=>console.log(JSON.stringify(b)));
// near-centre info
console.log('centre z',H(0,0),H(-100,0),H(100,0),H(0,-100),H(-100,-150),H(-30,-140));
