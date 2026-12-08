import {chromium,type Browser,type Locator,type Page} from 'playwright-core';
import {resolve,sep} from 'node:path';
import {mkdir} from 'node:fs/promises';
import {DISPLAY_PRESETS} from '../src/display_presets';

/** This entry point serves only the compiled snapshot supplied by the remote whole-job runner. */
if(!process.env.NI_BUILD_REMOTE_JOB)throw new Error('Run shared-screen browser qualification through ni-build; local execution is prohibited.');
const root=resolve('web/dist');
const output=resolve(process.env.SHARED_SCREEN_OUTPUT_DIR??'shared-screen-qualification');
await mkdir(output,{recursive:true});
const smallest=DISPLAY_PRESETS.reduce((candidate,preset)=>preset.width*preset.height<candidate.width*candidate.height?preset:candidate);
const geometries=[
 {id:'desktop',viewport:{width:1600,height:1100},preset:'720p'},
 {id:'mobile-390',viewport:{width:390,height:844},preset:'esp-round'},
 {id:'round-360',viewport:{width:1100,height:900},preset:'esp-round'},
 {id:'smallest-supported',viewport:{width:1100,height:900},preset:smallest.id},
];
const catalogue_paths = [...new Bun.Glob('*/interface.yaml').scanSync('examples/interface-sets')]
 .map(path=>path.split('/')[0]!).sort().map(id=>id+'/interface.yaml');
const chooser = new Map<string,string>();
for (const path of ['demos/3d-printer/interface.yaml', ...catalogue_paths.map(path=>'examples/interface-sets/'+path)]) {
 const metadata = Bun.YAML.parse(await Bun.file(path).text()) as {id:string;title:string};
 chooser.set(metadata.id,metadata.title);
}
interface Capture {readonly family:string;readonly geometry:string;readonly screen:string;readonly path:string;readonly logical_preset:string;readonly width:number;readonly height:number;readonly shape:string;}
const captures:Capture[]=[];
const errors:string[]=[];
const cases:{family:string;geometry:string;result:'passed'}[]=[];
const activations:{family:string;geometry:string;requested:string;elapsed_ms:number;requests:number;decoded_bytes:number;transferred_bytes:number;state:unknown}[]=[];
let active_stage='initialization';
let checks=0;
let browser:Browser|undefined;
let active_page:Page|undefined;
/** Fail loudly while preserving the precise acceptance condition in the result. */
function check(condition:boolean,message:string):void{checks++;if(!condition)throw new Error(message);}
const server=Bun.serve({hostname:'127.0.0.1',port:0,async fetch(request){
 try{
  const pathname=decodeURIComponent(new URL(request.url).pathname);
  if(pathname==='/favicon.ico')return new Response(null,{status:204});
  const path=resolve(root,'.'+(pathname==='/'?'/index.html':pathname));
  if(!path.startsWith(root+sep))return new Response('Forbidden',{status:403});
  const file=Bun.file(path);return await file.exists()?new Response(file):new Response('Missing',{status:404});
 }catch{return new Response('Invalid request',{status:400});}
}});
try{
 browser=await chromium.launch({executablePath:process.env.CHROMIUM_PATH??'/snap/bin/chromium',headless:true,env:{...process.env,HOME:'/home/arthur'},args:['--disable-dev-shm-usage']});
 for(const geometry of geometries)for(const family of ['printer','cnc']){
  const context=await browser.newContext({viewport:geometry.viewport});
  const page=await context.newPage();active_page=page;
  page.on('pageerror',error=>errors.push(`${family}/${geometry.id} page: ${error.message}`));
  page.on('console',message=>{if(message.type()==='error')errors.push(`${family}/${geometry.id} console: ${message.text()}`);});
  const surface=page.locator('.runtime-surface');
  const scene=page.locator('.runtime-scene');
  /** Wait for the generated common-screen title, rather than a shell status message. */
  async function shared_title(expected:string):Promise<void>{await page.waitForFunction(title=>document.querySelector('.runtime-surface [data-node-id="shared_title"]')?.textContent===title,expected);check(await surface.locator('[data-node-id="shared_title"]').textContent()===expected,`Wrong common title: ${expected}`);}
  /** Reach controls through the runtime's wheel input; native DOM scrolling cannot substitute for core scroll state. */
  async function reach(control:Locator):Promise<void>{
   await surface.scrollIntoViewIfNeeded();await control.waitFor();
   for(let attempt=0;attempt<12;attempt++){
    const reachable=await control.evaluate(element=>{const r=element.getBoundingClientRect();return r.width>0&&r.height>0&&element.contains(document.elementFromPoint(r.x+r.width/2,r.y+r.height/2));});
    if(reachable){check(await control.isEnabled(),'A required shared control is disabled');return;}
    const target=await control.boundingBox(),bounds=await scene.boundingBox();
    if(!target||!bounds)throw new Error('Required control has no layout');
    const delta=target.y+target.height/2-bounds.y-bounds.height/2;
    const before=target.y;
    await page.mouse.move(bounds.x+bounds.width/2,bounds.y+bounds.height/2);
    await page.mouse.wheel(0,delta===0?80:delta);
    await page.waitForFunction(({id,before})=>{const node=document.querySelector<HTMLElement>('.runtime-surface [data-node-id="'+id+'"]');return !!node&&Math.abs(node.getBoundingClientRect().y-before)>0.1;},{id:await control.getAttribute('data-node-id'),before},{timeout:3000});
   }
   throw new Error(`Control remains unreachable: ${await control.getAttribute('data-node-id')}`);
  }
  /** Pointer activation proves the target participates in browser hit testing. */
  async function click(control:Locator):Promise<void>{await reach(control);await control.click();}
  /** Header and Back must fit the visible rectangle and the round mask, including their corners. */
  async function assert_chrome():Promise<void>{
   for(const id of ['shared_title','shared_back']){
    const result=await surface.locator(`[data-node-id="${id}"]`).evaluate(element=>{
     const parent=element.closest<HTMLElement>('.runtime-scene')!;const a=element.getBoundingClientRect(),b=parent.getBoundingClientRect();
     const points=[[a.left+1,a.top+1],[a.right-1,a.top+1],[a.left+1,a.bottom-1],[a.right-1,a.bottom-1]];
     const within_rect=a.width>0&&a.height>0&&a.left>=b.left-1&&a.top>=b.top-1&&a.right<=b.right+1&&a.bottom<=b.bottom+1;
     const within_shape=parent.dataset.shape!=='round'||points.every(([x,y])=>Math.hypot(x!-b.left-b.width/2,y!-b.top-b.height/2)<=Math.min(b.width,b.height)/2+1);
     return {within_rect,within_shape,text_fits:element.scrollWidth<=element.clientWidth+1&&element.scrollHeight<=element.clientHeight+1};
    });
    check(result.within_rect&&result.within_shape&&result.text_fits,`${family}/${geometry.id}: clipped shared ${id}: ${JSON.stringify(result)}`);
   }
  }
  /** Save exact rendered common surfaces; these captures still require human or independent pixel review. */
  async function capture(screen:string):Promise<void>{
   await assert_chrome();
   const path=resolve(output,`${geometry.id}-${family}-${screen}.png`);
   await scene.screenshot({path});
   const preset=DISPLAY_PRESETS.find(item=>item.id===geometry.preset)!;
   captures.push({family,geometry:geometry.id,screen,path,logical_preset:preset.id,width:preset.width,height:preset.height,shape:preset.shape});
   console.log(JSON.stringify({type:'artifact',kind:'screenshot',family,geometry:geometry.id,screen,path,pixel_review:'unverified'}));
  }
  /** Check every enabled rendered common control without activating unrelated settings or interface choices. */
  async function all_controls_reachable():Promise<void>{
   const controls=surface.locator('button:not(:disabled),input:not(:disabled),select:not(:disabled)');
   const count=await controls.count();check(count>0,'No shared controls rendered');
   for(let index=0;index<count;index++)await reach(controls.nth(index));
  }
  await page.goto(`http://127.0.0.1:${server.port}/`);
  await page.getByLabel('Display size',{exact:true}).selectOption(geometry.preset);
  const preset=DISPLAY_PRESETS.find(item=>item.id===geometry.preset)!;
  await page.waitForFunction(({width,height,shape})=>{const node=document.querySelector<HTMLElement>('.runtime-scene');return node?.style.width===width+'px'&&node.style.height===height+'px'&&node.dataset.shape===shape;},preset);
  active_stage=`initial-activation:${geometry.id}/${family}`;
  await page.locator('#interface-family').selectOption(family);
  const initial_activation=await page.waitForFunction(expected=>{
   const select=document.querySelector<HTMLSelectElement>('#interface-family');
   const errors=[...document.querySelectorAll<HTMLElement>('[role="alert"].error')].filter(node=>node.getClientRects().length>0).map(node=>node.textContent?.trim());
   const importing=[...document.querySelectorAll('[role="status"]')].some(node=>node.textContent?.includes('validating package'));
   const home=[...document.querySelectorAll('.runtime-surface button')].some(node=>node.getAttribute('aria-label')==='Interface settings and machine health');
   return errors.length?{errors}:select?.value===expected&&!select.disabled&&!importing&&home?{errors:[]}:false;
  },family,{timeout:180000});
  const initial_state=await initial_activation.jsonValue();await initial_activation.dispose();
  check(!!initial_state&&initial_state.errors.length===0,`Initial interface activation failed: ${JSON.stringify(initial_state)}`);
  active_stage=`shared-navigation:${geometry.id}/${family}`;
  await click(surface.getByRole('button',{name:'Interface settings and machine health',exact:true}));
  await surface.getByRole('button',{name:'Wi-Fi setup',exact:true}).waitFor();
  await click(surface.getByRole('button',{name:'Wi-Fi setup',exact:true}));await shared_title('Wi-Fi');
  await capture('wifi');await all_controls_reachable();
  await click(surface.locator('[data-node-id="wifi_scan"]'));await shared_title('Wi-Fi networks');
  await page.waitForFunction(()=>document.querySelector('.runtime-surface [data-node-id="network_slot_0"]')?.textContent?.includes('Workshop WiFi')===true);
  await capture('wifi-networks');await all_controls_reachable();
  await click(surface.locator('[data-node-id="shared_back"]'));await shared_title('Wi-Fi');
  await click(surface.locator('[data-node-id="shared_back"]'));
  await surface.getByRole('button',{name:'Choose interface',exact:true}).waitFor();
  check(await surface.locator('[data-node-id="shared_title"]').count()===0,'Back did not restore the family settings caller');
  await click(surface.getByRole('button',{name:'Choose interface',exact:true}));await shared_title('Interfaces');
  const rows=surface.locator('button[data-node-id^="shared_interface_"]');
  const titles=await rows.evaluateAll(nodes=>nodes.map(node=>node.getAttribute('aria-label')));
  const expected_titles=[...chooser].map(([id,title])=>id===family?`Active: ${title}`:title);
  check(JSON.stringify(titles)===JSON.stringify(expected_titles),'The scrollable interface chooser differs from the built-in catalogue');
  await capture('interfaces');
  // Reach the opposite family using authored scroll input and perform a real package activation.
  const next_family=family==='printer'?'cnc':'printer';
  active_stage=`activate:${geometry.id}/${family}->${next_family}`;
  const option=surface.getByRole('button',{name:chooser.get(next_family)!,exact:true});
  await reach(option);
  await page.evaluate(()=>{performance.setResourceTimingBufferSize(2048);performance.clearResourceTimings();});
  const activation_started=performance.now();
  await option.click();
  // Package admission validates every authored file. Its total duration is not the
  // 30-second source-lookup deadline or Playwright's default locator timeout.
  // Observe the production shell's terminal state; an application error fails
  // immediately, while a completed import must also expose the new home screen.
  const terminal=await page.waitForFunction(expected=>{
   const select=document.querySelector<HTMLSelectElement>('#interface-family');
   const errors=[...document.querySelectorAll<HTMLElement>('[role="alert"].error')].filter(node=>node.getClientRects().length>0).map(node=>node.textContent?.trim());
   const importing=[...document.querySelectorAll('[role="status"]')].some(node=>node.textContent?.includes('validating package'));
   const home=[...document.querySelectorAll('.runtime-surface button')].some(node=>node.getAttribute('aria-label')==='Interface settings and machine health');
   const state={selected:select?.value,disabled:select?.disabled,importing,home,errors};
   return errors.length||select?.value===expected&&!select.disabled&&!importing&&home?state:false;
  },next_family,{timeout:180000});
  const state=await terminal.jsonValue();await terminal.dispose();
  if(!state)throw new Error('Activation waiter resolved without a terminal state');
  const elapsed_ms=Math.round(performance.now()-activation_started);
  const network=await page.evaluate(()=>{
   const fetches=(performance.getEntriesByType('resource') as PerformanceResourceTiming[]).filter(entry=>entry.initiatorType==='fetch'&&new URL(entry.name).origin===location.origin);
   return {requests:fetches.length,decoded_bytes:fetches.reduce((sum,entry)=>sum+entry.decodedBodySize,0),transferred_bytes:fetches.reduce((sum,entry)=>sum+entry.transferSize,0)};
  });
  activations.push({family,geometry:geometry.id,requested:next_family,elapsed_ms,...network,state});
  console.log(JSON.stringify({type:'progress',message:'Shared chooser interface activation reached a terminal state',...activations.at(-1)}));
  check(state.errors.length===0,`Interface activation failed: ${JSON.stringify(state)}`);
  check(state.selected===next_family&&!state.disabled&&!state.importing&&state.home,`Interface activation did not settle: ${JSON.stringify(state)}`);
  active_stage=`complete:${geometry.id}/${family}`;
  check(await surface.locator('[data-node-id="shared_title"]').count()===0,'Interface switch did not leave the chooser');
  check(!await page.evaluate(()=>document.documentElement.scrollWidth>window.innerWidth),`${family}/${geometry.id}: page overflow`);
  check(errors.length===0,errors.join('; '));
  cases.push({family,geometry:geometry.id,result:'passed'});
  console.log(JSON.stringify({type:'progress',message:'Shared Wi-Fi and chooser browser flow qualified',family,geometry:geometry.id,cases_completed:cases.length,cases_total:geometries.length*2,checks}));
  await context.close();active_page=undefined;
 }
 const result={type:'summary',result:'passed',checks,cases,geometries,captures,activations,errors,pixel_review:'unverified',machine_connection:false,server_port:server.port};
 await Bun.write(resolve(output,'result.json'),JSON.stringify(result,null,2)+'\n');console.log(JSON.stringify(result));
}catch(error){
 const failure={type:'error',result:'failed',checks,cases,geometries,captures,activations,errors,stage:active_stage,message:String(error),pixel_review:'unverified'};
 await Bun.write(resolve(output,'result.json'),JSON.stringify(failure,null,2)+'\n');
 if(active_page&&!active_page.isClosed()){
  await Bun.write(resolve(output,'failure.html'),await active_page.content());
  await active_page.screenshot({path:resolve(output,'failure.png'),fullPage:true}).catch(()=>undefined);
 }
 console.error(JSON.stringify(failure));throw error;
}finally{try{await browser?.close();}finally{await server.stop(true);}}
