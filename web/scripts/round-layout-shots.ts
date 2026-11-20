import {chromium} from 'playwright-core';
import {resolve,sep} from 'node:path';
import {ROUND_LAYOUTS} from '../src/round_layouts';
// Captures the demo on the round ESP32 display under every round layout system and measures how far
// rendered nodes reach beyond the circle. Remote-only, like the other qualification scripts.
if(!process.env.NI_BUILD_REMOTE_JOB)throw new Error('Use the remote whole-job runner.');
const root=resolve('web/dist');
const server=Bun.serve({hostname:'127.0.0.1',port:18476,async fetch(request){const pathname=decodeURIComponent(new URL(request.url).pathname);const path=resolve(root,'.'+(pathname==='/'?'/index.html':pathname));if(!path.startsWith(root+sep))return new Response('Forbidden',{status:403});const file=Bun.file(path);return await file.exists()?new Response(file):new Response('Not found',{status:404});}});
const browser=await chromium.launch({executablePath:'/snap/bin/chromium',headless:true,env:{...process.env,HOME:'/home/arthur'},args:['--disable-dev-shm-usage']});
const report:unknown[]=[];
try{
 const page=await (await browser.newContext({viewport:{width:900,height:900}})).newPage();const errors:string[]=[];page.on('pageerror',e=>errors.push(e.message));page.on('console',m=>{if(m.type()==='error')errors.push('console: '+m.text()+' '+m.location().url);});
 await page.goto('http://127.0.0.1:18476/?display=esp-round&zoom=actual');await page.getByRole('button',{name:'Printer demo',exact:true}).click();
 await page.waitForFunction(()=>document.querySelector('.runtime-surface [data-node-id=n2]')?.textContent==='Printer status');
 for(const [step,label] of [[0,'home'],[1,'child'],[2,'grandchild']] as const){
  if(step>0){const buttons=page.locator('.runtime-surface button:visible');const count=await buttons.count();if(!count)break;await buttons.nth(Math.min(1,count-1)).click();await page.waitForTimeout(300);}
  for(const option of ROUND_LAYOUTS){
   await page.locator('#round-layout').selectOption(option.id);await page.waitForFunction(id=>new URL(location.href).searchParams.get('round')===id,option.id);await page.waitForTimeout(250);
   for(const floats of [false,true]){
    const pressed=await page.getByRole('button',{name:'Floats'}).getAttribute('aria-pressed')==='true';
    if(pressed!==floats&&!(await page.getByRole('button',{name:'Floats'}).isDisabled()))await page.getByRole('button',{name:'Floats'}).click();
    await page.locator('.device-frame').screenshot({path:`round-${label}-${option.id}${floats?'-floats':''}.png`});
   }
   const metrics=await page.evaluate(()=>{const scene=document.querySelector<HTMLElement>('.runtime-scene')!;const box=scene.getBoundingClientRect();const r=box.width/2;let overshoot=0,nodes=0;for(const el of scene.querySelectorAll<HTMLElement>('[data-node-id]')){const b=el.getBoundingClientRect();if(b.width===0||b.height===0||b.width>=box.width*0.95)continue;nodes++;for(const [x,y] of [[b.left,b.top],[b.right,b.top],[b.left,b.bottom],[b.right,b.bottom]] as [number,number][])overshoot=Math.max(overshoot,Math.hypot(x-box.left-r,y-box.top-r)-r);}return {nodes,overshoot:Math.round(overshoot*10)/10};});
   report.push({screen:label,layout:option.id,...metrics});
  }
 }
 if(errors.length)throw new Error(errors.join('; '));
}finally{await browser.close();server.stop(true);}
await Bun.write('round-layout-report.json',JSON.stringify(report,null,1));
console.log(JSON.stringify(report));
