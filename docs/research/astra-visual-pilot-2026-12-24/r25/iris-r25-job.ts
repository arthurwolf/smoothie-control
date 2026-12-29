import { chromium, type Page, type Locator } from 'playwright-core';
import { resolve, sep } from 'node:path';
import { mkdir, rename } from 'node:fs/promises';
if (!process.env.NI_BUILD_REMOTE_JOB) throw Error('Only run from guarded ni-build');
const [exe,out]=process.argv.slice(2), dist=resolve('web/dist-redesign');
await mkdir(out,{recursive:true});
const cases=await Bun.file('iris-r25-job-plan.json').json();let active:any;const assets:any[]=[];const hash=(buf:ArrayBuffer)=>new Bun.CryptoHasher('sha256').update(buf).digest('hex');
type Entry={name:string;directory?:boolean;bytes?:number};
const standard:Entry[]=[{name:'zeta.nc',bytes:9000},{name:'Projects',directory:true},{name:'alpha.nc',bytes:100},{name:'Empty',directory:true},{name:'part beta.nc',bytes:3200},{name:'part alpha.nc',bytes:1800},{name:'notes.txt',bytes:80}];
const directories:Record<string,Entry[]>={'/sd/Projects':[{name:'face.nc',bytes:700},{name:'Sub',directory:true},{name:'ring one.nc',bytes:1200},{name:'ring two.nc',bytes:2200}],'/sd/Projects/Sub':[{name:'finish.nc',bytes:6300}],'/sd/Empty':[]};
let fixture={type:'cnc',axes:['X','Y','Z'],kind:'normal',modal:'G54',probe:false,status:'Idle',mode:'idle'};
const rootEntries=():Entry[]=>fixture.kind==='long'?Array.from({length:18},(_,i)=>({name:`Part-${String(i).padStart(2,'0')}-outer-contour-finish-revision-09.nc`,bytes:200+i})):fixture.kind==='large'?Array.from({length:60},(_,i)=>({name:`item-${String(i).padStart(2,'0')}.nc`,bytes:100+i})):fixture.kind==='case'?[{name:'Case-alpha.nc',bytes:100},{name:'case-beta.nc',bytes:200},{name:'CASE-upper.nc',bytes:300}]:fixture.kind==='partial'?[{name:'bad/name.nc',bytes:50},{name:'alpha.nc',bytes:100}]:standard;
const entries=(path:string)=>path==='/sd'?rootEntries():directories[path];
const lsReply=(folder:string)=>{const e=entries(folder);if(!e)return undefined;return e.map(item=>`${item.directory?'D----':'----A'} 2026/12/17 02:35      ${item.bytes??0}  ${item.name}\n`).join('')+`   ${e.filter(x=>!x.directory).length} File(s),      100000 bytes total\n   ${e.filter(x=>x.directory).length} Dir(s),   202400 bytes free\n`;};
const wire:{cmd:string,allowed:boolean,received_ms:number,replied_ms?:number,response?:string}[]=[];
function response(cmd:string):string|undefined{

 if(cmd==='cat /sd/config.ini -d')return 'ui.machine_type '+fixture.type+'\n'+(fixture.type==='cnc'||fixture.type==='lathe'?'spindle.enable true\n':'')+(fixture.probe?'[zprobe]\nenable = true\nprobe_pin = PA1\n':'')+'\x1a';
 if(cmd==='get status')return fixture.status+'|WPos:10,20,30|MPos:110,120,130\nok\n';
 if(cmd==='M114')return fixture.axes.map(a=>a+':'+(10*('XYZABC'.indexOf(a)+1))).join(' ')+'\nok\n';
 if(cmd==='M105')return 'T:24 /0 B:22 /0\nok\n';
 if(cmd==='M27')return fixture.mode==='running'||fixture.mode==='no-estimate'||fixture.mode==='paused'?'SD printing byte 250/1000\nok\n':'Not SD printing\nok\n';
 if(cmd==='progress')return fixture.mode==='paused'?'SD print is paused at 250/1000\nok\n':fixture.mode==='running'||fixture.mode==='no-estimate'?'file: /sd/report.nc, 25 % complete, elapsed time: 00:02:05'+(fixture.mode==='running'?', est time: 00:04:10':'')+'\nok\n':'Not currently playing\nok\n';
 if(cmd==='$G')return '[GC:G21 '+fixture.modal+']\nok\n';
 if(fixture.kind==='unavailable')return undefined;
 if(cmd==='M20')return 'Begin file list\n'+rootEntries().map(e=>e.name+(e.directory?'/':'')).join('\n')+'\nEnd file list\nok\n';
 if(['ls /sd','ls /sd/Projects','ls /sd/Projects/Sub','ls /sd/Empty'].includes(cmd))return lsReply(cmd.slice(3));
 return undefined;
}
const server=Bun.serve({hostname:'127.0.0.1',port:0,websocket:{message(socket,data){
 const cmd=(typeof data==='string'?data:new TextDecoder().decode(data)).trim(),reply=['cat /sd/config.ini -d','get status','M114','M105','$G','M27','progress'].includes(cmd)?response(cmd):undefined;
 const e={cmd,allowed:reply!==undefined,received_ms:performance.now(),response:reply,replied_ms:undefined as number|undefined};wire.push(e);
 setTimeout(()=>{e.replied_ms=performance.now();try{socket.send(reply??'error: read-only fixture refused request\n')}catch{}},120);
}},async fetch(req,server){
 const u=new URL(req.url);if(u.pathname==='/command'&&server.upgrade(req))return undefined;
 const p=resolve(dist,'.'+(u.pathname==='/'?'/scripts/interface-redesign-harness/index.html':decodeURIComponent(u.pathname)));
 if(!p.startsWith(dist+sep))return new Response('Forbidden',{status:403});
 if(active&&u.pathname==='/assets/'+active.asset){const f=Bun.file(active.side==='draft'?'iris-r25-drafts/job-draft.yaml':p),buf=await f.arrayBuffer(),sha=hash(buf);assets.push({case:active.id,asset:active.asset,sha});if(sha!==active[active.side==='draft'?'draft_sha256':'baseline_sha256'])return new Response('Exact source hash mismatch',{status:409});return new Response(buf,{headers:{'Content-Type':'text/yaml','Cache-Control':'no-store'}})} const f=Bun.file(p);return await f.exists()?new Response(f,{headers:{'Cache-Control':'no-store'}}):new Response('Missing',{status:404});
}});
const origin='http://127.0.0.1:'+server.port,wsUrl='ws://127.0.0.1:'+server.port+'/command';
const results:any[]=[];
const browser=await chromium.launch({executablePath:exe,headless:true,args:['--disable-dev-shm-usage','--disable-background-networking']});
const save=()=>Bun.write(resolve(out,'results.json'),JSON.stringify(results,null,2)+'\n');
const snap=async(page:Page)=>page.evaluate(()=>{const q=(window as any).interface_qualification?.snapshot(),m=q?.machine,r=q?.runtime;return {path:r?.screen_path,screen:r?.screen_id,pending:r?.pending_count,phase:q?.phase,connection:m?.connection_state,selected:q?.selected_interface_id,profile:m?.interface_profile?.status,capabilities:m?.capabilities,listing:m?.job_listing,job:m?.job,machine:m?.machine_state,focus:r?.focus_id,last_error:r?.last_error,workOffset:m?.work_offset,axes:m?.axes,machineAxes:m?.machine_axes,workAxes:m?.work_axes,probe:m?.probe,probeConfigured:m?.interface_profile?.probe,previewSettings:q?.host_preview?.settings,previewNetwork:q?.host_preview?.network,previewLive:q?.host_preview?.live,storageAvailable:q?.host_preview?.storage_available}});
async function assertPath(page:Page,path:string){await page.waitForFunction(p=>{const q=(window as any).interface_qualification?.snapshot();return q?.phase==='ready'&&q?.runtime?.screen_path===p&&q?.runtime?.pending_count===0},path,{timeout:14000});await page.waitForTimeout(60);}
async function visiblePoint(node:Locator,scene:Locator){
 const s=await scene.boundingBox(),r=await node.boundingBox();if(!s||!r)return null;
 const l=Math.max(r.x,s.x),rr=Math.min(r.x+r.width,s.x+s.width),t=Math.max(r.y,s.y),b=Math.min(r.y+r.height,s.y+s.height);
 if(rr-l<4||b-t<4)return null;const p={x:(l+rr)/2,y:(t+b)/2};
 const hit=await node.evaluate((el,p)=>{const h=document.elementFromPoint(p.x,p.y);return !!h&&(h===el||el.contains(h))},p);return hit?p:null;
}
const isList=(cmd:string)=>cmd==='M20'||cmd.startsWith('ls /sd');
function expectedPaths(folder:string,prefix=''){
 const es=entries(folder)??[];return [...(folder!=='/sd'?[folder.slice(0,folder.lastIndexOf('/')+1)]:[]),...es.filter(e=>!e.name.includes('/')&&e.name.startsWith(prefix)).map(e=>folder+'/'+e.name)].sort();
}
try{for(const c of cases){active=c;const assetStart=assets.length;
 fixture={type:['marlin','prusa','printer'].includes(c.family)?'printer':['smoothie-glcd','universal','universal-small','universal-large'].includes(c.family)?'cnc':c.family,axes:c.family==='lathe'?['X','Z']:c.family==='plotter'?['X','Y']:['X','Y','Z'],kind:c.fixture,modal:c.profile.modal,probe:c.profile.probe,status:c.profile.status,mode:c.profile.mode};fixture.axes=c.profile.axes;
 const wireStart=wire.length,started=performance.now(),rec:any={case:c,fixture:{...fixture,readOnly:true},steps:[],proofs:[],status:'running',errors:[],networkRefusals:[],expectedBlockedLiveFetches:[]};results.push(rec);
 let context:any,page:Page|undefined,scene:Locator|undefined,video:any;
 try{
 context=await browser.newContext({viewport:{width:1400,height:1020},recordVideo:{dir:resolve(out,'raw'),size:{width:1400,height:1020}},serviceWorkers:'block'});
 await context.route('**/*',async(route:any)=>{if(new URL(route.request().url()).origin===origin)await route.continue();else{const u=new URL(route.request().url());if(u.hostname==='api.open-notify.org')rec.expectedBlockedLiveFetches.push(u.origin+u.pathname);else rec.networkRefusals.push(u.origin);await route.abort()}});
 if(typeof context.routeWebSocket==='function')await context.routeWebSocket('**',(route:any)=>{if(route.url()===wsUrl)route.connectToServer();else{rec.networkRefusals.push('websocket outside loopback fixture');route.close()}});
 page=await context.newPage();page.setDefaultTimeout(8000);video=page.video();page.on('pageerror',err=>rec.errors.push(err.message));
 await page.goto(origin);await page.waitForFunction(()=>!!(window as any).interface_qualification?.snapshot(),undefined,{timeout:30000});
 scene=page.locator('.runtime-scene');const surface=page.locator('.runtime-surface');
  const connect=async(suffix='')=>{ const axis_map=Object.fromEntries(fixture.axes.map(a=>[a.toLowerCase(),a]));
 const profile={id:'r18-'+fixture.type,family:'smoothieware',firmware_generation:'v2',transport:{kind:'websocket',url:wsUrl},axis_map,units:Object.fromEntries(fixture.axes.map(a=>[a.toLowerCase(),'mm'])),output_map:[],capabilities:{'protocol.grbl_mode':false,'home':false,'jog':false,'tool':false,'work_offset':false,'z_offset':false,'probe_search':false,'probe_search.X':false,'probe_search.Y':false,'probe_search.Z':false,'set_output':false,'override':false,'job.list':false,'job.select':false,'job.start':false,'job.move':false,'job.delete':false,'query.status':true,'query.position':true,'query.temperature':true,'query.modal_state':true,'query.job_progress':true,'query.job_time':true,'job.pause':false,'job.resume':false,'job.cancel':false}};
 // Actual host connection setup, not the qualification bridge: the production form grants read-only observation/listing by default.
 await page.locator('.setup-toggle').click();const setup=page.locator('#platform-setup');
 await setup.locator('label.field').filter({hasText:/^Transport/}).locator('select').selectOption('websocket');
 await setup.locator('label.field').filter({hasText:/^Controller address/}).locator('input').fill(wsUrl);
 await setup.getByText('Documented machine profile',{exact:true}).click();
 await setup.locator('label.field').filter({hasText:/^Firmware generation/}).locator('select').selectOption('v2');
 await setup.locator('label.field').filter({hasText:/^Profile JSON/}).locator('textarea').fill(JSON.stringify(profile));
 const checkboxes=await setup.locator('.connection-actions').locator('xpath=../label[contains(@class,"check-field")]/input').all();if(checkboxes.length!==3)throw Error('Expected exactly three host permission controls');for(const checkbox of checkboxes)if(await checkbox.isChecked())throw Error('Unsafe host permission selected');
 const configShot=c.id+'-host-setup'+suffix+'.png';await setup.screenshot({path:resolve(out,configShot),timeout:8000});if(!suffix)rec.hostSetupShot=configShot;else rec.reloadHostSetupShot=configShot;await setup.getByRole('button',{name:'Connect',exact:true}).click();
 await page.waitForFunction(()=>{const m=(window as any).interface_qualification.snapshot()?.machine;return m?.connection_state==='connected'&&m.interface_profile?.status==='ready'},undefined,{timeout:30000});
 const ready=await snap(page);if(ready.capabilities?.['job.list']!==false||['job.select','job.start','job.move','job.delete','job.pause','job.resume','job.cancel','home','jog','tool','work_offset','z_offset','probe_search'].some(x=>ready.capabilities?.[x]===true))throw Error('Unexpected fixture capabilities '+JSON.stringify(ready.capabilities));
 rec.hostSetup={transport:'loopback websocket',allControlPermissionsUnchecked:true,capabilities:ready.capabilities};
 await page.getByRole('button',{name:'Close setup',exact:true}).click();
};await connect();
 await page.getByLabel('Display size',{exact:true}).selectOption(c.preset);
 await page.getByLabel('Interface',{exact:true}).selectOption(c.family);
 await page.waitForFunction((family:string)=>{const s=(window as any).interface_qualification.snapshot();return s?.phase==='ready'&&s.selected_interface_id==='builtin:'+family&&s.runtime.interface_id===s.selected_interface_id},c.family,{timeout:30000});
 const geometry=async()=>page!.evaluate(()=>{const f=(window as any).interface_qualification.frame();const list=['n53','n65','n66','n69','n72','n55','locked-job-pause','operator_pause','n58','n59','n60','n62','n73','n74','n79'];const out:any={focus:f.focus_id};for(const id of list){const n=f.nodes.find((x:any)=>x.id===id);if(!n){out[id]={present:false};continue;}const b=n.bounds,c=n.clip;out[id]={present:true,text:n.text,enabled:n.interaction?.enabled,bounds:b,clip:c,fullyVisible:!!b&&!!c&&b.width>0&&b.height>0&&b.x>=c.x-.5&&b.y>=c.y-.5&&b.x+b.width<=c.x+c.width+.5&&b.y+b.height<=c.y+c.height+.5}}return out});
 const capture=async(action:string,more:any={})=>{const png=c.id+'-'+String(rec.steps.length).padStart(2,'0')+'.png',f=resolve(out,png);await scene!.screenshot({path:f,timeout:15000});rec.steps.push({action,ms:Math.round(performance.now()-started),png,sha256:new Bun.CryptoHasher('sha256').update(await Bun.file(f).arrayBuffer()).digest('hex'),state:await snap(page!),text:await surface.innerText(),geometry:(await snap(page!)).path==='job.yaml'?await geometry():undefined,...more});await save()};
 const rowKeys=()=>scene!.locator('[data-node-id="controller_files"] [data-item-key]').evaluateAll(rows=>rows.map(r=>r.getAttribute('data-item-key')));
 const clickTargets=async(nodes:()=>Promise<Locator[]>,label:string,route:string,allowSameRoute=false)=>{
  for(let i=0;i<32;i++){
   const hits=[];for(const node of await nodes()){const pt=await visiblePoint(node,scene!);if(pt)hits.push(pt)}
   if(hits.length===1){await page!.mouse.click(hits[0].x,hits[0].y);return}
   if(hits.length>1){if(!allowSameRoute)throw Error('Ambiguous visible controls '+label);hits.sort((a,b)=>a.y-b.y||a.x-b.x);await page!.mouse.click(hits[0].x,hits[0].y);return;} // Every nav candidate prechecked pure same-route.
   const rect=await scene!.boundingBox();if(!rect)throw Error('Scene missing');
   if(label.includes('live-job-time.yaml')&&route==='job.yaml'){
      const panel=scene!.locator('[data-node-id="'+(c.side==='draft'&&c.preset==='long-bar-landscape'?'iris-r25-reading':'n6')+'"]');
      const box=await panel.boundingBox()??rect;const pt={x:box.x+box.width*.45,y:box.y+box.height*.55};await page!.mouse.move(pt.x,pt.y);
      if(i<12)await page!.mouse.wheel(0,Math.max(50,Math.round(box.height*.65)));
      else if(i<20)await page!.mouse.wheel(Math.round(box.width*.3),0);
      else if(i<26)await page!.mouse.wheel(0,-Math.max(50,Math.round(box.height*.65)));
      else await page!.mouse.wheel(-Math.round(box.width*.3),0);
   }else{await page!.mouse.move(rect.x+rect.width/2,rect.y+rect.height*.55);await page!.mouse.wheel(0,(i%20<10?1:-1)*Math.max(24,Math.round(rect.height*.23)));}
   await page!.waitForTimeout(180);await assertPath(page!,route);await capture('Visible scroll to seek '+label);
  }throw Error('No reachable '+label);
 };
 const control=async(ids:string[],label:string,route:string,allowSameRoute=false)=>clickTargets(async()=>{let out:Locator[]=[];for(const id of ids)out.push(...await scene!.locator('[data-node-id="'+id+'"]').all());return out},label,route,allowSameRoute);

 const navigate=async(s:any)=>{if(s.label){await clickTargets(async()=>{let candidates:Locator[]=[];for(const id of s.node_ids){for(const node of await scene!.locator('[data-node-id="'+id+'"]').all()){const t=(await node.innerText()).replace(/\s+/g,' ').trim();if(t===s.label||(s.label==='Job'&&/^Job(?: · [0-9]+%| paused)$/.test(t)))candidates.push(node)}}return candidates},s.label,s.from,false)}else if(s.param){
 const v=s.param.system??(s.param.tool!==undefined?'T'+s.param.tool+' details':s.param.axis.toUpperCase());
 await clickTargets(async()=>{let candidates:Locator[]=[];for(const id of s.node_ids){for(const node of await scene!.locator('[data-node-id="'+id+'"]').all()){
 const label=(await node.innerText()).replace(/\s+/g,' ').trim();
 if(label===v||(s.param.system&&label===v+' · active'))candidates.push(node)
 }}return candidates},v,s.from,false)
 }else await control(s.node_ids,s.action,s.from,true);await assertPath(page!,s.to);await capture('Visible navigation: '+s.action,{source:s.source,source_sha256:s.source_sha256,target_source:s.target_source,target_sha256:s.target_sha256})};


 const frame=async()=>await page!.evaluate(()=> (window as any).interface_qualification.frame());
 const readField=async(id:string)=>{const nodes=(await frame()).nodes??[];const n=nodes.find((n:any)=>n.id===id&&n.kind==='number_input')??nodes.find((n:any)=>n.id===id);return String(n?.value??n?.text??'');};
 const checkDisabled=async(labels:string[])=>{const nodes=(await frame()).nodes??[];for(const label of labels){const match=nodes.filter((n:any)=>n.text===label||n.accessibility?.label===label);if(!match.length||match.some((n:any)=>n.interaction?.enabled===true))throw Error('Expected existing disabled control '+label+'; matches '+JSON.stringify(match.map((n:any)=>({id:n.id,text:n.text,enabled:n.interaction?.enabled}))))}};
 const assertLocal=async()=>{if(wire.slice(wireStart).some(x=>!x.allowed))throw Error('Unexpected non-telemetry traffic');const x=await snap(page!);if(x.connection!=='connected'||['home','jog','tool','work_offset','z_offset','probe_search'].some(k=>x.capabilities?.[k]===true))throw Error('Fixture authorization invalid');return x};
 await assertPath(page,'home.yaml');await page.waitForFunction(mode=>{const j=(window as any).interface_qualification.snapshot()?.machine?.job;return mode==='paused'?j?.state==='paused':mode==='running'||mode==='no-estimate'?j?.state==='running'&&j.reported_name==='/sd/report.nc':j?.state==='unknown'},fixture.mode,{timeout:15000}); await capture('Home on selected panel');for(const s of c.route)await navigate(s);
 for(const a of c.actions){
  if(a.kind==='nav'||a.kind==='back'){await navigate(a.edge);if(a.path==='job.yaml'){rec.entryPair=rec.steps.at(-1);const g=await geometry();if(!g.operator_pause?.present||g.operator_pause.enabled===true||g.n58?.present)throw Error('Running read-only pause guard mismatch');if(g.n69.text!=='2m 05s'||g.n72.text!==(fixture.mode==='running'?'4m 10s':'No reading'))throw Error('Job summary observations mismatch');rec.proofs.push({label:'Exact job summary and disabled Pause',geometry:g});if(!assets.slice(assetStart).some(x=>x.case===c.id&&x.sha===c[c.side==='draft'?'draft_sha256':'baseline_sha256']))throw Error('Exact job source not served');}continue;}
  if(a.kind==='check'){
   const state=await assertLocal(),nodes=(await frame()).nodes??[],texts=nodes.map((n:any)=>n.text??'').join(' ');
   for(const t of [...(a.text??[]),...(a.require??[])])if(!texts.includes(t))throw Error('Expected text '+t+' in '+texts.slice(0,500));
   for(const t of a.absent??[])if(texts.includes(t))throw Error('Unexpected text '+t);
   await checkDisabled(a.disable??[]);
   if('modal' in a){const wanted=a.modal?(a.modal.includes('.')?6+Number(a.modal.slice(4)):Number(a.modal.slice(1))-53):null;const got=state.workOffset?.validity==='known'?state.workOffset.value:null;if(got!==wanted)throw Error('Expected observed modal '+wanted+' got '+got);}
   if(a.field&&Number(await readField(a.field))!==Number(a.value))throw Error('Draft did not persist '+await readField(a.field));
   if(a.job_state){if(state.job?.state!==a.job_state)throw Error('Expected job state '+a.job_state+' got '+state.job?.state);if(state.job?.path)throw Error('Read-only fixture incorrectly acquired confirmed job path');if(a.job_state==='running'&&state.job.reported_name!=='/sd/report.nc')throw Error('Reported job name missing');if(a.machine_state&&state.machine!==a.machine_state)throw Error('Machine state mismatch '+state.machine);}
   if(a.observed_time){const j=state.job;if(j.elapsed_s?.value!==125||j.elapsed_s?.validity!=='known'||(fixture.mode==='running'?j.remaining_s?.value!==250:j.remaining_s?.validity==='known'))throw Error('Timing mismatch '+JSON.stringify(j));}
   if(a.machine_axis){const axis=a.machine_axis;const x=state.machineAxes?.[axis],w=state.workAxes?.[axis]??state.axes?.[axis];if(x?.value!==110||x?.validity!=='known'||w?.value!==10||w?.validity!=='known')throw Error('Distinct axis observations missing '+JSON.stringify({x,w}));}
   rec.proofs.push({label:'read-only job observation',expected:a,actual:{text:texts,job:state.job,machine:state.machine,workOffset:state.workOffset,axes:state.axes,machineAxes:state.machineAxes,workAxes:state.workAxes,disabled:a.disable??[],field:a.field?await readField(a.field):undefined},noNonTelemetryTraffic:true});await capture('Verified job observation',{source:a.source,source_sha256:a.source_sha256,proof:rec.proofs.at(-1)});
  }else if(a.kind==='draft'){
   await checkDisabled(['Apply home Z offset']);const b=await readField(a.id);if(Number(b)!==Number(a.before))throw Error('Unexpected initial draft '+b);
   await control([a.id,a.id+'.entry'],'temporary draft entry',a.path);for(let i=0;i<String(a.before).length;i++)await page.keyboard.press('Backspace');await page.keyboard.type(a.after,{delay:30});await capture('Typed temporary synthetic draft '+a.after);await page.keyboard.press(a.cancel?'Escape':'Enter');await assertPath(page,a.path);const wanted=a.cancel?a.before:a.after;const got=await readField(a.id);if(Number(got)!==Number(wanted))throw Error('Draft readback '+got+' expected '+wanted);await checkDisabled(['Apply home Z offset']);await assertLocal();rec.proofs.push({label:'local unapplied draft',before:b,typed:a.after,cancel:a.cancel,actual:got,applyDisabled:true,noNonTelemetryTraffic:true});await capture('Verified '+(a.cancel?'cancelled':'local')+' draft '+got,{source:a.source,source_sha256:a.source_sha256,proof:rec.proofs.at(-1)});
  }else throw Error('Unexpected action '+a.kind);
 }
 for(const s of c.returns){await clickTargets(async()=>{let candidates:Locator[]=[];for(const id of s.node_ids){for(const node of await scene!.locator('[data-node-id="'+id+'"]').all()){if((await node.innerText()).trim()==='Back')candidates.push(node)}}return candidates},'Back',s.from,false);await assertPath(page,s.to);await capture('Visible navigation: back',{source:s.source,source_sha256:s.source_sha256,target_source:s.target_source,target_sha256:s.target_sha256})}
 rec.status='completed';
 }catch(err){rec.status='blocked';rec.failure=String(err);if(page&&scene)try{const png=c.id+'-blocked.png';await scene.screenshot({path:resolve(out,png),timeout:5000});rec.blockedFrame=png;rec.blockedState=await snap(page)}catch{}}
 finally{rec.assets=assets.slice(assetStart);rec.wire=wire.slice(wireStart);rec.unexpectedWire=rec.wire.filter((w:any)=>!w.allowed);if(rec.status==='completed'&&(rec.errors.length||rec.unexpectedWire.length||rec.networkRefusals.length))rec.status='completed-with-unexpected-observations';rec.elapsed_ms=Math.round(performance.now()-started);if(context)try{await context.close();if(video){const p=await video.path(),name=c.id+'.webm';await rename(p,resolve(out,name));rec.video=name}}catch(err){rec.video_error=String(err)}await save();console.log(JSON.stringify({id:c.id,status:rec.status,frames:rec.steps.length,failure:rec.failure,proofs:rec.proofs.length,wire:rec.wire.length,unexpectedWire:rec.unexpectedWire.length}))}
}}finally{await browser.close();server.stop(true)}
