import { DISPLAY_PRESETS } from '../src/display_presets';
import { chromium } from 'playwright-core';
import { resolve, sep } from 'node:path';
import type { MachineProfile } from '@smoothie-control/contracts';
if (!process.env.NI_BUILD_REMOTE_JOB) throw new Error('Run through ni-build.');
const root=resolve('web/dist-redesign');let state='Idle';const commands:string[]=[];let onCommand:((text:string)=>void)|undefined;
function waitCommand(test:(text:string)=>boolean):Promise<void>{return new Promise((resolve,reject)=>{const timeout=setTimeout(()=>{onCommand=undefined;reject(new Error('Synthetic command not received'));},15000);onCommand=text=>{if(test(text)){clearTimeout(timeout);onCommand=undefined;resolve();}};});}
const server=Bun.serve({hostname:'127.0.0.1',port:0,websocket:{message(socket,data){const text=typeof data==='string'?data:new TextDecoder().decode(data);commands.push(text);onCommand?.(text);socket.send(text.startsWith('cat ')?'ui.machine_type printer\n\x1a':text.startsWith('get status')?`${state}|WPos:0,0,0\nok\n`:text.startsWith('M114')?'X:0 Y:0 Z:0\nok\n':text.startsWith('$G')?'[GC:G21]\nok\n':'ok\n');}},async fetch(request,server){const url=new URL(request.url);if(url.pathname==='/command'&&server.upgrade(request))return undefined;if(url.pathname==='/favicon.ico')return new Response(null,{status:204});const path=resolve(root,`.${url.pathname==='/'?'/scripts/interface-redesign-harness/index.html':decodeURIComponent(url.pathname)}`);if(!path.startsWith(root+sep))return new Response('Forbidden',{status:403});const file=Bun.file(path);return await file.exists()?new Response(file):new Response('Missing',{status:404});}});
const browser=await chromium.launch({executablePath:'/snap/bin/chromium',headless:true,env:{...process.env,HOME:'/home/arthur'},args:['--disable-dev-shm-usage','--use-gl=angle','--use-angle=vulkan','--enable-features=Vulkan','--ozone-platform=headless']});
const errors:string[]=[];let stage='startup';let page:import('playwright-core').Page|undefined;
try {
 const context=await browser.newContext({viewport:{width:1440,height:1000}});page=await context.newPage();page.setDefaultTimeout(45000);page.on('pageerror',e=>errors.push(e.message));page.on('console',m=>{if(m.type()==='error')errors.push(m.text());});
 const origin="http://127.0.0.1:"+server.port;
 await page.route("**/*",route=>{
  const url=route.request().url();
  if(url.startsWith(origin+"/")||url.startsWith("blob:"))return route.continue();
  errors.push(url);return route.abort();
 });
 page.on("response",response=>{if(response.status()>=400)errors.push(response.status()+" "+response.url());});
 await page.goto(`http://127.0.0.1:${server.port}/`);await page.waitForFunction(()=>!!window.interface_qualification?.snapshot());await page.locator('#interface-family').waitFor();await page.locator('#interface-family').selectOption('printer');
 const profile:MachineProfile={id:'synthetic-alarm',family:'smoothieware',firmware_generation:'v2',transport:{kind:'websocket',url:`ws://127.0.0.1:${server.port}/command`},axis_map:{x:'X'},units:{x:'mm'},capabilities:{home:true,console:true,'protocol.grbl_mode':false,'query.status':true,'query.position':true,'query.modal_state':true}};
 const result=await page.evaluate(p=>(window.interface_qualification as unknown as {alarm_connect(profile:MachineProfile):Promise<{ok:boolean}>}).alarm_connect(p),profile);if(!result.ok)throw new Error('Synthetic connection failed');await page.waitForFunction(()=>{const machine=window.interface_qualification.snapshot()?.machine;return machine?.connection_state==='connected'&&machine.interface_profile?.status==='ready'&&machine.machine_state==='Idle';});
 for(const {id:size,width,height,shape} of DISPLAY_PRESETS){
  stage=size+':resize';
  await page.getByLabel('Display size',{exact:true}).selectOption(size);
  await page.waitForFunction(expected=>{
   const viewport=window.interface_qualification.frame()?.viewport;
   return viewport?.shape===expected.shape&&viewport.width===expected.width&&viewport.height===expected.height;
  },{width,height,shape});
  const first_command=commands.length;
  state='Alarm';
  await page.waitForFunction(()=>window.interface_qualification.frame()?.nodes.some(n=>n.id==='~alarm.panel'));
  const reason=await page.evaluate(()=>window.interface_qualification.frame()?.nodes.find(n=>n.id==='~alarm.reason')?.text);if(!reason||!reason.includes('Alarm · cause unknown\nController halted. Check before unlocking.'))throw new Error('Unknown alarm explanation missing');
  const title=page.locator('[data-node-id="~alarm.title"]');const titleFit=await title.evaluate(element=>{const range=document.createRange();range.selectNodeContents(element);const text=range.getBoundingClientRect(),box=element.getBoundingClientRect();return {text:element.textContent,width:text.width,height:text.height,boxWidth:box.width,boxHeight:box.height};});if(titleFit.text!=='ALARM'||titleFit.width>titleFit.boxWidth+0.5||titleFit.height>titleFit.boxHeight+0.5)throw new Error(`Alarm title clipped: ${JSON.stringify(titleFit)}`);
  await page.screenshot({path:`alarm-${size}.png`,fullPage:true});
  if(size==='4k'){
   await page.getByRole('button',{name:'100%',exact:true}).click();
   const panel=page.locator('[data-node-id="~alarm.panel"]');
   await panel.scrollIntoViewIfNeeded();
   await page.waitForFunction(()=>{
    const box=document.querySelector('[data-node-id="~alarm.panel"]')?.getBoundingClientRect();
    const bounds=window.interface_qualification.frame()?.nodes.find(node=>node.id==='~alarm.panel')?.bounds;
    return !!box&&!!bounds&&Math.abs(box.width-bounds.width)<1&&Math.abs(box.height-bounds.height)<1;
   });
   await panel.screenshot({path:'alarm-4k-native.png'});
   await page.getByRole('button',{name:'Fit',exact:true}).click();
  }
  const unlock=page.locator('[data-node-id="~alarm.unlock"]');await unlock.click();await page.waitForFunction(()=>window.interface_qualification.frame()?.nodes.find(n=>n.id==='~alarm.unlock')?.text==='Confirm unlock');await page.screenshot({path:`alarm-${size}-confirm.png`,fullPage:true});
  stage=`${size}:unlock`;const unlocked=waitCommand(c=>c.trim()==='M999');await unlock.click();await unlocked;await page.waitForFunction(()=>window.interface_qualification.snapshot()?.runtime.pending_count===0);const connection=await page.evaluate(()=>window.interface_qualification.snapshot()?.machine?.connection_state);if(connection!=='connected')throw new Error(`Unlock retired the controller connection (${connection}); home sequence cannot continue`);stage=`${size}:home-confirm`;const homeCount=commands.filter(c=>c.startsWith('G28')).length;const home=page.locator('[data-node-id="~alarm.home"]');await home.click();await page.waitForFunction(()=>window.interface_qualification.frame()?.nodes.find(n=>n.id==='~alarm.home')?.text==='Confirm unlock to select axes');await page.screenshot({path:`alarm-${size}-axes.png`,fullPage:true});const homeUnlock=waitCommand(c=>c.trim()==='M999');await home.click();await homeUnlock;await page.waitForFunction(()=>window.interface_qualification.snapshot()?.runtime.pending_count===0);state='Idle';await page.waitForFunction(()=>window.interface_qualification.snapshot()?.machine?.machine_state==='Idle'&&window.interface_qualification.frame()?.nodes.some(n=>n.id==='~home.axis.X'));if(commands.filter(c=>c.startsWith('G28')).length!==homeCount)throw new Error('Home moved before axis selection');const homed=waitCommand(c=>c.startsWith('G28'));await page.locator('[data-node-id="~home.axis.X"]').click();await homed;
  await page.waitForFunction(()=>!window.interface_qualification.frame()?.nodes.some(n=>n.id==='~home.axis.X'));
  const actions=commands.slice(first_command).map(command=>command.trim()).filter(command=>/^(M999|G28)/.test(command));
  if(actions.join('|')!=='M999|M999|G28 X0')throw new Error('Unexpected alarm actions '+JSON.stringify(actions));
  console.log(JSON.stringify({type:'result',size,width,height,actions}));
  await page.screenshot({path:`alarm-${size}-restored.png`,fullPage:true});
 }
 if(errors.length)throw new Error(errors.join('; '));console.log(JSON.stringify({type:'summary',result:'passed',commands,notes:'Synthetic loopback only; Home unlocks after confirmation and opens system axis selection after Idle.'}));await context.close();
}catch(error){if(page)await page.screenshot({path:'alarm-failure.png',fullPage:true}).catch(()=>undefined);console.error(JSON.stringify({type:'error',message:String(error),stage,commands,errors}));process.exitCode=1;}
finally{await browser.close();await server.stop(true);}
