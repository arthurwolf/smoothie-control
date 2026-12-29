import { chromium, type Page, type Locator } from 'playwright-core';
import { resolve, sep } from 'node:path';
import { mkdir, rename } from 'node:fs/promises';
if (!process.env.NI_BUILD_REMOTE_JOB) throw Error('Only run from guarded ni-build');
const [exe,out]=process.argv.slice(2), dist=resolve('web/dist-redesign');
await mkdir(out,{recursive:true});
const plan=await Bun.file('iris-r19-files-plan.json').json(),cases=plan.cases;let active:any;const assets:any[]=[];const assetHash=(buf:ArrayBuffer)=>new Bun.CryptoHasher('sha256').update(buf).digest('hex');
type Entry={name:string;directory?:boolean;bytes?:number};
const standard:Entry[]=[{name:'zeta.nc',bytes:9000},{name:'Projects',directory:true},{name:'alpha.nc',bytes:100},{name:'Empty',directory:true},{name:'part beta.nc',bytes:3200},{name:'part alpha.nc',bytes:1800},{name:'notes.txt',bytes:80}];
const directories:Record<string,Entry[]>={'/sd/Projects':[{name:'face.nc',bytes:700},{name:'Sub',directory:true},{name:'ring one.nc',bytes:1200},{name:'ring two.nc',bytes:2200}],'/sd/Projects/Sub':[{name:'finish.nc',bytes:6300}],'/sd/Empty':[]};
let fixture={type:'cnc',axes:['X','Y','Z'],kind:'normal'};
const rootEntries=():Entry[]=>fixture.kind==='long'?Array.from({length:18},(_,i)=>({name:`Part-${String(i).padStart(2,'0')}-outer-contour-finish-revision-09.nc`,bytes:200+i})):fixture.kind==='large'?Array.from({length:60},(_,i)=>({name:`item-${String(i).padStart(2,'0')}.nc`,bytes:100+i})):fixture.kind==='case'?[{name:'Case-alpha.nc',bytes:100},{name:'case-beta.nc',bytes:200},{name:'CASE-upper.nc',bytes:300}]:fixture.kind==='partial'?[{name:'bad/name.nc',bytes:50},{name:'alpha.nc',bytes:100}]:standard;
const entries=(path:string)=>path==='/sd'?rootEntries():directories[path];
const lsReply=(folder:string)=>{const e=entries(folder);if(!e)return undefined;return e.map(item=>`${item.directory?'D----':'----A'} 2026/12/17 02:35      ${item.bytes??0}  ${item.name}\n`).join('')+`   ${e.filter(x=>!x.directory).length} File(s),      100000 bytes total\n   ${e.filter(x=>x.directory).length} Dir(s),   202400 bytes free\n`;};
const wire:{cmd:string,allowed:boolean,received_ms:number,replied_ms?:number,response?:string}[]=[];
function response(cmd:string):string|undefined{
 if(cmd==='cat /sd/config.ini -d')return 'ui.machine_type '+fixture.type+'\n'+(fixture.type==='cnc'||fixture.type==='lathe'?'spindle.enable true\nzprobe.enable true\n':'')+'\x1a';
 if(cmd==='get status')return 'Idle|WPos:'+fixture.axes.map((_,i)=>10*(i+1)).join(',')+'\nok\n';
 if(cmd==='M114')return fixture.axes.map((a,i)=>a+':'+(i+1)*10).join(' ')+'\nok\n';
 if(cmd==='M105')return 'T:24 /0 B:22 /0\nok\n';
 if(cmd==='$G')return '[GC:G21]\nok\n';
 if(fixture.kind==='unavailable')return undefined;
 if(cmd==='M20')return 'Begin file list\n'+rootEntries().map(e=>e.name+(e.directory?'/':'')).join('\n')+'\nEnd file list\nok\n';
 if(['ls /sd','ls /sd/Projects','ls /sd/Projects/Sub','ls /sd/Empty'].includes(cmd))return lsReply(cmd.slice(3));
 return undefined;
}
const server=Bun.serve({hostname:'127.0.0.1',port:0,websocket:{message(socket,data){
 const cmd=(typeof data==='string'?data:new TextDecoder().decode(data)).trim(),reply=response(cmd);
 const e={cmd,allowed:reply!==undefined,received_ms:performance.now(),response:reply,replied_ms:undefined as number|undefined};wire.push(e);
 setTimeout(()=>{e.replied_ms=performance.now();try{socket.send(reply??'error: read-only fixture refused request\n')}catch{}},120);
}},async fetch(req,server){
 const u=new URL(req.url);if(u.pathname==='/command'&&server.upgrade(req))return undefined;
 const p=resolve(dist,'.'+(u.pathname==='/'?'/scripts/interface-redesign-harness/index.html':decodeURIComponent(u.pathname)));
 if(!p.startsWith(dist+sep))return new Response('Forbidden',{status:403});
 if(active&&u.pathname==='/assets/'+active.asset){const file=Bun.file(active.side==='draft'?'iris-r19-drafts/'+active.basename+'-draft.yaml':p),buf=await file.arrayBuffer(),sha=assetHash(buf);assets.push({case:active.id,asset:active.asset,sha});if(sha!==active[active.side==='draft'?'draft_sha256':'baseline_sha256'])return new Response('Exact source hash mismatch',{status:409});return new Response(buf,{headers:{'Content-Type':'text/yaml','Cache-Control':'no-store'}})}const f=Bun.file(p);return await f.exists()?new Response(f,{headers:{'Cache-Control':'no-store'}}):new Response('Missing',{status:404});
}});
const origin='http://127.0.0.1:'+server.port,wsUrl='ws://127.0.0.1:'+server.port+'/command';
const results:any[]=[];
const browser=await chromium.launch({executablePath:exe,headless:true,args:['--disable-dev-shm-usage','--disable-background-networking']});
const save=()=>Bun.write(resolve(out,'results.json'),JSON.stringify(results,null,2)+'\n');
const snap=async(page:Page)=>page.evaluate(()=>{const q=(window as any).interface_qualification?.snapshot(),m=q?.machine,r=q?.runtime;return {path:r?.screen_path,screen:r?.screen_id,pending:r?.pending_count,phase:q?.phase,connection:m?.connection_state,selected:q?.selected_interface_id,profile:m?.interface_profile?.status,capabilities:m?.capabilities,listing:m?.job_listing,job:m?.job,machine:m?.machine_state,focus:(window as any).interface_qualification?.frame()?.focus_id,last_error:r?.last_error}});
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
try{for(const c of cases){
 active=c;const assetStart=assets.length;fixture={type:['marlin','prusa','printer'].includes(c.family)?'printer':['smoothie-glcd','universal','universal-small','universal-large'].includes(c.family)?'cnc':c.family,axes:c.family==='lathe'?['X','Z']:c.family==='plotter'?['X','Y']:['X','Y','Z'],kind:c.fixture};
 const wireStart=wire.length,started=performance.now(),rec:any={case:c,fixture:{...fixture,readOnly:true},steps:[],proofs:[],status:'running',errors:[],networkRefusals:[]};results.push(rec);
 let context:any,page:Page|undefined,scene:Locator|undefined,video:any;
 try{
 context=await browser.newContext({viewport:{width:1400,height:1020},recordVideo:{dir:resolve(out,'raw'),size:{width:1400,height:1020}},serviceWorkers:'block'});
 await context.route('**/*',async(route:any)=>{if(new URL(route.request().url()).origin===origin)await route.continue();else{rec.networkRefusals.push(new URL(route.request().url()).origin);await route.abort()}});
 if(typeof context.routeWebSocket==='function')await context.routeWebSocket('**',(route:any)=>{if(route.url()===wsUrl)route.connectToServer();else{rec.networkRefusals.push('websocket outside loopback fixture');route.close()}});
 page=await context.newPage();page.setDefaultTimeout(8000);video=page.video();page.on('pageerror',err=>rec.errors.push(err.message));
 await page.goto(origin);await page.waitForFunction(()=>!!(window as any).interface_qualification?.snapshot(),undefined,{timeout:30000});
 scene=page.locator('.runtime-scene');const surface=page.locator('.runtime-surface');
 const axis_map=Object.fromEntries(fixture.axes.map(a=>[a.toLowerCase(),a]));
 const profile={id:'r16-'+fixture.type,family:'smoothieware',firmware_generation:'v2',transport:{kind:'websocket',url:wsUrl},axis_map,units:Object.fromEntries(fixture.axes.map(a=>[a.toLowerCase(),'mm'])),output_map:[],capabilities:{'protocol.grbl_mode':false,'home':false,'jog':false,'set_output':false,'override':false,'job.list':c.fixture!=='unavailable','job.select':false,'job.start':false,'job.move':false,'job.delete':false,'query.status':true,'query.position':true,'query.temperature':true,'query.modal_state':true}};
 // Actual host connection setup, not the qualification bridge: the production form grants read-only observation/listing by default.
 await page.locator('.setup-toggle').click();const setup=page.locator('#platform-setup');
 await setup.locator('label.field').filter({hasText:/^Transport/}).locator('select').selectOption('websocket');
 await setup.locator('label.field').filter({hasText:/^Controller address/}).locator('input').fill(wsUrl);
 await setup.getByText('Documented machine profile',{exact:true}).click();
 await setup.locator('label.field').filter({hasText:/^Firmware generation/}).locator('select').selectOption('v2');
 await setup.locator('label.field').filter({hasText:/^Profile JSON/}).locator('textarea').fill(JSON.stringify(profile));
 const checkboxes=await setup.locator('.connection-actions').locator('xpath=../label[contains(@class,"check-field")]/input').all();if(checkboxes.length!==3)throw Error('Expected exactly three host permission controls');for(const checkbox of checkboxes)if(await checkbox.isChecked())throw Error('Unsafe host permission selected');
 const configShot=c.id+'-host-setup.png';await setup.screenshot({path:resolve(out,configShot),timeout:8000});rec.hostSetupShot=configShot;await setup.getByRole('button',{name:'Connect',exact:true}).click();
 await page.waitForFunction(()=>{const m=(window as any).interface_qualification.snapshot()?.machine;return m?.connection_state==='connected'&&m.interface_profile?.status==='ready'},undefined,{timeout:30000});
 const ready=await snap(page);if(ready.capabilities?.['job.list']!==(c.fixture!=='unavailable')||['job.select','job.start','job.move','job.delete','home','jog'].some(x=>ready.capabilities?.[x]===true))throw Error('Unexpected fixture capabilities '+JSON.stringify(ready.capabilities));
 rec.hostSetup={transport:'loopback websocket',allControlPermissionsUnchecked:true,capabilities:ready.capabilities};
 await page.getByRole('button',{name:'Close setup',exact:true}).click();
 await page.getByLabel('Display size',{exact:true}).selectOption(c.preset);
 await page.getByLabel('Interface',{exact:true}).selectOption(c.family);
 await page.waitForFunction((family:string)=>{const s=(window as any).interface_qualification.snapshot();return s?.phase==='ready'&&s.selected_interface_id==='builtin:'+family&&s.runtime.interface_id===s.selected_interface_id},c.family,{timeout:30000});
 const capture=async(action:string,more:any={})=>{const png=c.id+'-'+String(rec.steps.length).padStart(2,'0')+'.png',f=resolve(out,png);await scene!.screenshot({path:f,timeout:15000});rec.steps.push({action,ms:Math.round(performance.now()-started),png,sha256:new Bun.CryptoHasher('sha256').update(await Bun.file(f).arrayBuffer()).digest('hex'),state:await snap(page!),text:await surface.innerText(),...more});await save()};
 const fullyVisibleDismiss=async()=>{const nodes=scene!.locator('[data-node-id="file_dismiss"]');for(const node of await nodes.all()){const rect=await node.boundingBox();if(!rect)continue;const points=[{x:rect.x+rect.width*.5,y:rect.y+rect.height*.5},{x:rect.x+rect.width*.5,y:rect.y+3},{x:rect.x+rect.width*.5,y:rect.y+rect.height-3},{x:rect.x+3,y:rect.y+rect.height*.5},{x:rect.x+rect.width-3,y:rect.y+rect.height*.5}];const hits=await node.evaluate((el,points)=>points.map(pt=>{const h=document.elementFromPoint(pt.x,pt.y);return !!h&&(h===el||el.contains(h))}),points);if(hits.some(x=>x))return {rect,hits,fullyVisible:hits.every(x=>x)}}return {rect:null,hits:[],fullyVisible:false}};const readingGeometry=async()=>page!.evaluate((sizeId)=>{const frame=(window as any).interface_qualification.frame(),nodes=frame?.nodes??[];const geom=(id:string)=>{const n=nodes.find((x:any)=>x.id===id);if(!n)return {id,present:false,fullyVisible:false};const b=n.bounds,c=n.clip;return {id,present:true,bounds:b,clip:c,fullyVisible:!!b&&!!c&&b.width>0&&b.height>0&&b.x>=c.x-.5&&b.y>=c.y-.5&&b.x+b.width<=c.x+c.width+.5&&b.y+b.height<=c.y+c.height+.5}};return {path:geom('file_detail'),size:geom(sizeId)}},c.preset==='144p'?'n32':'n33');const rowKeys=()=>scene!.locator('[data-node-id="controller_files"] [data-item-key]').evaluateAll(rows=>rows.map(r=>r.getAttribute('data-item-key')));
 const clickTargets=async(nodes:()=>Promise<Locator[]>,label:string,route:string)=>{
  for(let i=0;i<14;i++){
   const hits=[];for(const node of await nodes()){const pt=await visiblePoint(node,scene!);if(pt)hits.push(pt)}
   if(hits.length===1){await page!.mouse.click(hits[0].x,hits[0].y);return}
   if(hits.length>1)throw Error('Ambiguous visible controls '+label);
   const rect=await scene!.boundingBox();if(!rect)throw Error('Scene missing');
   await page!.mouse.move(rect.x+rect.width/2,rect.y+rect.height*.55);await page!.mouse.wheel(0,Math.max(100,Math.round(rect.height*.6)));await page!.waitForTimeout(180);await assertPath(page!,route);await capture('Visible scroll to seek '+label);
  }throw Error('No reachable '+label);
 };
 const control=async(ids:string[],label:string,route:string)=>clickTargets(async()=>{let out:Locator[]=[];for(const id of ids)out.push(...await scene!.locator('[data-node-id="'+id+'"]').all());return out},label,route);
 const row=async(path:string,route:string)=>clickTargets(()=>scene!.locator('[data-node-id="controller_files"] [data-item-key="'+path+'"]').all(),'file row '+path,route);
 const readOnlyListing=async(click:()=>Promise<void>,folder:string,prefix='',label='Read-only folder listing')=>{
  const before=wire.length;await click();
  let pending=false;try{await page!.waitForFunction(()=>((window as any).interface_qualification.snapshot()?.runtime?.pending_count??0)>0,undefined,{timeout:2000,polling:'raf'});pending=true}catch{}
  await assertPath(page!,c.file_path);
  const state=await snap(page!),tx=wire.slice(before),listTx=tx.filter(t=>isList(t.cmd)),actual=(state.listing?.entries??[]).map((e:any)=>e.path).sort(),expected=expectedPaths(folder,prefix);
  const wantedCmd=listTx.some(t=>(t.cmd==='ls '+folder||folder==='/sd'&&t.cmd==='M20')&&t.allowed&&t.replied_ms!==undefined);
  const exact=JSON.stringify(actual)===JSON.stringify(expected),complete=state.listing?.complete===(c.fixture!=='partial'),prefixOk=(state.listing?.prefix??'')===prefix;
  const proof={label,pending,wantedCmd,actual,expected,complete,prefixOk,tx,rows:await rowKeys()};
  rec.proofs.push(proof);const pass=pending&&wantedCmd&&exact&&complete&&prefixOk&&tx.every(t=>t.allowed);
  await capture(pass?'Verified '+label:'Incomplete '+label,{proof});
  if(!pass)throw Error('Listing proof failed '+JSON.stringify({pending,wantedCmd,actual,expected,complete,prefixOk}));
 };
 await assertPath(page,'home.yaml');await capture('Home on selected panel');
 for(const s of c.route){await control(s.node_ids,s.action,s.from);await assertPath(page,s.to);await capture('Visible navigation: '+s.action,{source:s.source,source_sha256:s.source_sha256,target_source:s.target_source,target_sha256:s.target_sha256})}
 let folder='/sd',recent:string[]=[];
 for(const a of c.actions){
  if(a.kind==='root'){folder=(a.path??folder).replace(/\/$/,'')||'/sd';await readOnlyListing(()=>control(c.refresh_ids,'Refresh files',c.file_path),folder,'','directory read '+folder)}
  else if(a.kind==='folder'){const target=a.path.replace(/\/$/,'')||'/sd';await readOnlyListing(()=>row(a.path,c.file_path),target,'','folder navigation '+target);folder=target}
  else if(a.kind==='prefix'){
   await control(['file_find'],'Find',c.file_path);await assertPath(page,c.file_path);await capture('Find input opened');
   const input=scene.locator('[data-node-id="file_prefix.entry"],[data-node-id="file_prefix"] input').filter({visible:true});
   await clickTargets(()=>input.all(),'filename prefix input',c.file_path);
   await page.keyboard.type(a.value,{delay:25});await page.waitForTimeout(100);await capture('Entered prefix '+a.value);
   await clickTargets(()=>scene!.getByRole('button',{name:'Done',exact:true}).all(),'visible keyboard Done',c.file_path);
   await page!.waitForFunction(()=>!(document.querySelector('.runtime-surface')?.textContent??'').includes('Edit value'),undefined,{timeout:8000});
   await assertPath(page,c.file_path);await capture('Committed prefix '+a.value);
   await readOnlyListing(()=>control(['file_search'],'Find in folder',c.file_path),folder,a.value,'prefix search '+a.value);
  }else if(a.kind==='review'){
   const before=wire.filter(t=>isList(t.cmd)).length;await row(a.path,c.file_path);await assertPath(page,c.file_path);
   const text=await surface.innerText(),state=await snap(page),frame=await page.evaluate(()=> (window as any).interface_qualification.frame());const choose=frame?.nodes?.find((n:any)=>n.id==='file_choose');
   const exactDetail=frame?.nodes?.find((n:any)=>n.id==='file_detail')?.text;if(exactDetail!==a.path||state.capabilities?.['job.select']===true||choose?.interaction?.enabled===true||wire.filter(t=>isList(t.cmd)).length!==before)throw Error('Review did not preserve read-only file details '+JSON.stringify({expected:a.path,exactDetail,text,select:choose?.interaction?.enabled,listBefore:before,listAfter:wire.filter(t=>isList(t.cmd)).length}));
   recent=[a.path,...recent.filter(x=>x!==a.path)];rec.proofs.push({label:'file review',path:a.path,selectEnabled:choose?.interaction?.enabled??false,noListRequest:true,detail:text});const geometry=await fullyVisibleDismiss(),reading=await readingGeometry();await capture('Verified local file detail '+a.path,{dismissGeometry:geometry,readingGeometry:reading});rec.proofs.push({label:'Back to files visibility',path:a.path,...geometry,reading});if(!rec.reviewFrames)rec.reviewFrames=[];rec.reviewFrames.push(rec.steps.at(-1));if(c.side==='draft'&&!geometry.fullyVisible)throw Error('Draft Back to files not fully hit-test visible: '+JSON.stringify(geometry));if(c.side==='draft'&&c.fixture==='normal'&&(!reading.path.fullyVisible||!reading.size.fullyVisible))throw Error('Short filename or size clipped: '+JSON.stringify(reading));if(c.fixture==='long'){let view=await readingGeometry(),scrolls=0;while(!view.size.fullyVisible&&scrolls<7){const owner=scene!.locator('[data-node-id="'+(c.side==='draft'?'iris-r19-reading':'file_candidate')+'"]'),box=await owner.boundingBox();if(!box)throw Error('Reading viewport missing');await page!.mouse.move(box.x+box.width*.45,box.y+box.height*.5);await page!.mouse.wheel(0,Math.max(70,Math.round(box.height*.7)));await page!.waitForTimeout(200);await assertPath(page!,c.file_path);view=await readingGeometry();scrolls++;const back=await fullyVisibleDismiss();await capture('Read-only scroll to reveal file size',{readingGeometry:view,dismissGeometry:back});if(c.side==='draft'&&!back.fullyVisible)throw Error('Fixed Back lost during reading scroll')}rec.proofs.push({label:'Long file detail size reachable',sizeVisible:view.size.fullyVisible,scrolls,reading:view});if(!view.size.fullyVisible)throw Error('Long detail size not reachable')}
  }else if(a.kind==='dismiss'){
   const before=wire.filter(t=>isList(t.cmd)).length;const geometry=await fullyVisibleDismiss();await control(['file_dismiss'],'Back to files',c.file_path);await assertPath(page,c.file_path);if(wire.filter(t=>isList(t.cmd)).length!==before)throw Error('Back to files incorrectly sends a new listing request');rec.proofs.push({label:'Local return to list',noListRequest:true,geometry,restoredFocus:(await snap(page)).focus});
   if((await rowKeys()).length===0)throw Error('No file rows after returning');
   await capture('Verified return to files');
  }else if(a.kind==='sort'){
   const before=wire.filter(t=>isList(t.cmd)).length;await control(['file_sort'],'Sort',c.file_path);await assertPath(page,c.file_path);const keys=await rowKeys(),text=await surface.innerText();
   const labelOk=a.mode==='Card'?text.includes('Sort'):text.includes(a.mode);
   // Verify meaningful file ordering using exact rendered list keys, independent of presentation text.
   const fileKeys=keys.filter((k:any)=>standard.some(e=>!e.directory&&'/sd/'+e.name===k));
   let order=true;
   if(a.mode==='Name')order=JSON.stringify(fileKeys)===JSON.stringify([...fileKeys].sort((a,b)=>a.localeCompare(b)));
   if(a.mode==='Size')order=fileKeys.every((k,i)=>i===0||(standard.find(e=>'/sd/'+e.name===fileKeys[i-1])?.bytes??0)>=(standard.find(e=>'/sd/'+e.name===k)?.bytes??0));
   if(a.mode==='Recent')order=JSON.stringify(keys)===JSON.stringify(recent);
   if(!labelOk||!order||wire.filter(t=>isList(t.cmd)).length!==before)throw Error('Sort proof failed '+JSON.stringify({mode:a.mode,keys,text,labelOk,order,recent}));
   rec.proofs.push({label:'local sort',mode:a.mode,keys,noListRequest:true});await capture('Verified '+a.mode+' order',{keys});
  }else if(a.kind==='unavailable'){
   const state=await snap(page),text=await surface.innerText();
   if(state.capabilities?.['job.list']===true||!text.includes('File commands unavailable')||wire.slice(wireStart).some(t=>isList(t.cmd)))throw Error('Unavailable listing state did not match capability');
   await capture('Verified unavailable file commands');
  }else throw Error('Unhandled safe action '+a.kind);
 }
 for(const s of c.returns){await control(s.node_ids,'Back',s.from);await assertPath(page,s.to);await capture('Visible navigation: back',{source:s.source,source_sha256:s.source_sha256,target_source:s.target_source,target_sha256:s.target_sha256})}
 const matching=assets.slice(assetStart).filter(x=>x.case===c.id&&x.asset===c.asset&&x.sha===c[c.side==='draft'?'draft_sha256':'baseline_sha256']);if(!matching.length)throw Error('Exact candidate source was not served');rec.status='completed';
 }catch(err){rec.status='blocked';rec.failure=String(err);if(page&&scene)try{const png=c.id+'-blocked.png';await scene.screenshot({path:resolve(out,png),timeout:5000});rec.blockedFrame=png;rec.blockedState=await snap(page)}catch{}}
 finally{rec.assets=assets.slice(assetStart);rec.wire=wire.slice(wireStart);rec.unexpectedWire=rec.wire.filter((w:any)=>!w.allowed);if(rec.status==='completed'&&(rec.errors.length||rec.unexpectedWire.length||rec.networkRefusals.length))rec.status='completed-with-unexpected-observations';rec.elapsed_ms=Math.round(performance.now()-started);if(context)try{await context.close();if(video){const p=await video.path(),name=c.id+'.webm';await rename(p,resolve(out,name));rec.video=name}}catch(err){rec.video_error=String(err)}await save();console.log(JSON.stringify({id:c.id,status:rec.status,frames:rec.steps.length,failure:rec.failure,proofs:rec.proofs.length,wire:rec.wire.length,unexpectedWire:rec.unexpectedWire.length}))}
}}finally{await browser.close();server.stop(true)}
