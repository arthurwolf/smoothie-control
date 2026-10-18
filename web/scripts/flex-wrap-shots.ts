import {chromium} from 'playwright-core';
import {resolve,sep} from 'node:path';
import type {RenderFrame} from '@smoothie-control/contracts';
if(!process.env.NI_BUILD_REMOTE_JOB)throw new Error('Use ni-build whole-job remote qualification.');
declare global{interface Window{wrap_test:{frame:()=>RenderFrame;resize:(w:number,h:number,s?:'rect'|'round')=>void;offset:()=>{x:number;y:number}|undefined}}}
const root=resolve('flex-wrap-dist'),output=resolve('qualification-output');await Bun.write(output+'/.ready','');
const server=Bun.serve({hostname:'127.0.0.1',port:18643,async fetch(request){const path=resolve(root,'.'+(new URL(request.url).pathname==='/'?'/index.html':decodeURIComponent(new URL(request.url).pathname)));if(!path.startsWith(root+sep))return new Response('Forbidden',{status:403});const file=Bun.file(path);return await file.exists()?new Response(file):new Response('Not found',{status:404});}});
const browser=await chromium.launch({executablePath:'/snap/bin/chromium',headless:true,env:{...process.env,HOME:'/home/arthur'},args:['--disable-dev-shm-usage']});
const report:unknown[]=[];const errors:string[]=[];
try{
 for(const [example,width,height,shape] of [['toolbar',480,180,'rect'],['toolbar',180,240,'rect'],['macro-grid',480,240,'rect'],['macro-grid',180,160,'rect'],['macro-grid',240,240,'round']] as const){
  const context=await browser.newContext({viewport:{width:Math.max(390,width+60),height:Math.max(640,height+200)}}),page=await context.newPage();page.on('pageerror',error=>errors.push(error.message));
  await page.goto(`http://127.0.0.1:18643/?example=${example}&width=${width}&height=${height}&shape=${shape}`);await page.waitForFunction(()=>!!window.wrap_test);
  const metrics=await page.evaluate(()=>{const frame=window.wrap_test.frame(),surface=document.querySelector<HTMLElement>('#surface')!,origin=surface.getBoundingClientRect();let maximum_error=0,round_overshoot=0;const children=frame.nodes.filter(node=>node.id.startsWith('item'));for(const node of frame.nodes){const element=surface.querySelector<HTMLElement>(`[data-node-id="${node.id}"]`);if(!element)throw new Error('Missing renderer node '+node.id);const actual=element.getBoundingClientRect();for(const diff of [actual.left-origin.left-1-node.bounds.x,actual.top-origin.top-1-node.bounds.y,actual.width-node.bounds.width,actual.height-node.bounds.height])maximum_error=Math.max(maximum_error,Math.abs(diff));if(frame.viewport.shape==='round'&&node.clip.width>0&&node.clip.height>0)for(const [x,y] of [[node.clip.x,node.clip.y],[node.clip.x+node.clip.width,node.clip.y+node.clip.height]])round_overshoot=Math.max(round_overshoot,Math.hypot(x!-frame.viewport.width/2,y!-frame.viewport.height/2)-frame.viewport.width/2);}return {count:children.length,rows:new Set(children.map(node=>node.bounds.y)).size,maximum_error,round_overshoot,bounds:children.map(node=>({id:node.id,...node.bounds}))};});
  if(metrics.maximum_error>0.03||metrics.round_overshoot>0.03)throw new Error('Renderer geometry mismatch '+JSON.stringify(metrics));
  if(width===180&&metrics.rows<2)throw new Error('Narrow example did not wrap');
  await page.locator('#surface').screenshot({path:`${output}/${example}-${width}-${shape}.png`});
  await page.locator('#toggle').click();const hidden=await page.evaluate(()=>!window.wrap_test.frame().nodes.some(node=>node.id==='item1'));if(!hidden)throw new Error('Dynamic visibility did not remove child');await page.locator('#toggle').click();
  const before=await page.evaluate(()=>window.wrap_test.frame().nodes.find(node=>node.id==='item2')!.bounds);await page.evaluate(s=>window.wrap_test.resize(s==='round'?480:140,160,'rect'),shape);const resized=await page.evaluate(()=>window.wrap_test.frame().nodes.find(node=>node.id==='item2')!.bounds);if(width>=240&&resized.y===before.y)throw new Error('Resize did not reform lines');
  await page.evaluate(()=>window.wrap_test.resize(140,160,'rect'));await page.locator('#scroll').click();const offset=await page.evaluate(()=>window.wrap_test.offset());if(!offset||offset.y<=0)throw new Error('Wrapped overflow did not scroll');
  await page.locator('#surface').screenshot({path:`${output}/${example}-${width}-${shape}-scrolled.png`});
  await page.locator('#reset-scroll').click();if((await page.evaluate(()=>window.wrap_test.offset()?.y))!==0)throw new Error('Scroll reset failed');
  await page.locator('[data-node-id="item0"]').click();
  report.push({example,width,height,shape,...metrics,visibility:true,resize:true,scroll:offset,dom_click:true});await context.close();
 }
 if(errors.length)throw new Error(errors.join('; '));
}finally{await browser.close();server.stop(true);}
await Bun.write(output+'/flex-wrap-report.json',JSON.stringify({cases:report,browser_errors:errors},null,2));console.log(JSON.stringify({type:'result',cases:report.length,browser_errors:errors.length,report:output+'/flex-wrap-report.json'}));
