import { chromium, type Page, type Locator } from 'playwright-core';
import { resolve, sep } from 'node:path';
import { mkdir, rename } from 'node:fs/promises';

if (!process.env.NI_BUILD_REMOTE_JOB) throw Error('Only run from the qualified queued browser job.');
const [exe, out] = process.argv.slice(2);
const dist = resolve('web/dist-redesign');
await mkdir(out, {recursive:true});
const cases = await Bun.file('iris-stories-r15-plan.json').json();
let fixture = {type:'cnc',axes:['X','Y','Z']};
const wire:{cmd:string,allowed:boolean,received_ms:number,replied_ms?:number,response?:string}[]=[];
const response = (cmd:string):string|undefined => {
  if (/^cat \/sd\/config\.ini -d$/.test(cmd)) {
    const extra = fixture.type === 'cnc' || fixture.type === 'lathe' ? 'spindle.enable true\nzprobe.enable true\n' : '';
    return 'ui.machine_type '+fixture.type+'\n'+extra+'\x1a';
  }
  if (cmd === 'get status') return 'Idle|WPos:'+fixture.axes.map((_,i)=>10*(i+1)).join(',')+'\nok\n';
  if (cmd === 'M114') return fixture.axes.map((a,i)=>a+':'+(i+1)*10).join(' ')+'\nok\n';
  if (cmd === 'M105') return 'T:24 /0 B:22 /0\nok\n';
  if (cmd === '$G') return '[GC:G21]\nok\n';
  return undefined;
};
const server=Bun.serve({
  hostname:'127.0.0.1',port:0,
  websocket:{message(socket,data){
    const raw=typeof data==='string'?data:new TextDecoder().decode(data), cmd=raw.trim();
    const reply=response(cmd);const entry={cmd,allowed:reply!==undefined,received_ms:performance.now(),replied_ms:undefined as number|undefined,response:reply};wire.push(entry);
    // Bounded mock latency makes a genuinely pending UI refresh observable; no state change is simulated.
    setTimeout(()=>{entry.replied_ms=performance.now();try{socket.send(reply??'error: read-only fixture refused request\n')}catch{}},120);
  }},
  async fetch(req,server){
    const u=new URL(req.url);
    if(u.pathname==='/command'&&server.upgrade(req)) return undefined;
    const path=resolve(dist,'.'+(u.pathname==='/'?'/scripts/interface-redesign-harness/index.html':decodeURIComponent(u.pathname)));
    if(!path.startsWith(dist+sep))return new Response('Forbidden',{status:403});
    const f=Bun.file(path);return await f.exists()?new Response(f):new Response('Missing',{status:404});
  }
});
const origin='http://127.0.0.1:'+server.port, wsUrl='ws://127.0.0.1:'+server.port+'/command';
const results:any[]=[];
const browser=await chromium.launch({executablePath:exe,headless:true,args:['--disable-dev-shm-usage','--disable-background-networking']});
const save=async()=>Bun.write(resolve(out,'results.json'),JSON.stringify(results,null,2)+'\n');
const delay=async(page:Page)=>page.evaluate(()=>new Promise<void>(r=>requestAnimationFrame(()=>requestAnimationFrame(()=>r()))));
const snapState=async(page:Page)=>page.evaluate(()=>{const q=(window as any).interface_qualification?.snapshot();return {path:q?.runtime?.screen_path,screen:q?.runtime?.screen_id,phase:q?.phase,pending:q?.runtime?.pending_count,selected:q?.selected_interface_id,machine:q?.machine?.machine_state,connection:q?.machine?.connection_state,profile:q?.machine?.interface_profile?.status,status_observed_at:q?.machine?.status_observed_at,focus:q?.runtime?.focus_id,last_error:q?.runtime?.last_error,diagnostics:q?.diagnostics?.slice(-3)}});
async function assertPath(page:Page,path:string){
  await page.waitForFunction(p=>{const q=(window as any).interface_qualification?.snapshot();return q?.phase==='ready'&&q?.runtime?.screen_path===p&&q?.runtime?.pending_count===0;},path,{timeout:12000});
  await delay(page);
}
async function visiblePoint(node:Locator,scene:Locator){
  const s=await scene.boundingBox();if(!s)return null;
  const r=await node.boundingBox();if(!r)return null;
  const left=Math.max(r.x,s.x),right=Math.min(r.x+r.width,s.x+s.width),top=Math.max(r.y,s.y),bottom=Math.min(r.y+r.height,s.y+s.height);
  if(right-left<5||bottom-top<5)return null;
  const point={x:(left+right)/2,y:(top+bottom)/2};
  // Require actual pointer hit; a clip or overlay is an observed obstruction.
  const hit=await node.evaluate((el,p)=>{const h=document.elementFromPoint(p.x,p.y);return !!h&&(h===el||el.contains(h));},point);
  return hit?point:null;
}
try {
  for(const c of cases){
    fixture={type:['marlin','prusa','printer'].includes(c.family)?'printer':['smoothie-glcd','universal','universal-small','universal-large'].includes(c.family)?'cnc':c.family,axes:c.family==='lathe'?['X','Z']:c.family==='plotter'?['X','Y']:['X','Y','Z']};
    const wireStart=wire.length, started=performance.now();
    const rec:any={case:c,fixture:{...fixture,readOnly:true},steps:[],status:'running',errors:[],networkRefusals:[]};
    results.push(rec);let context:any,page:Page|undefined,video:any,scene:Locator|undefined;
    try {
      context=await browser.newContext({viewport:{width:1400,height:1020},recordVideo:{dir:resolve(out,'raw'),size:{width:1400,height:1020}},serviceWorkers:'block'});
      await context.route('**/*',async(route:any)=>{if(new URL(route.request().url()).origin===origin)await route.continue();else{rec.networkRefusals.push(new URL(route.request().url()).origin);await route.abort();}});
      if(typeof context.routeWebSocket==='function')await context.routeWebSocket('**', (route:any)=>{if(route.url()===wsUrl)route.connectToServer();else{rec.networkRefusals.push('websocket outside isolated fixture');route.close();}});
      page=await context.newPage();video=page.video();page.on('pageerror',err=>rec.errors.push(err.message));
      const surface=page.locator('.runtime-surface');scene=page.locator('.runtime-scene');
      await page.goto(origin);await page.waitForFunction(()=>!!(window as any).interface_qualification?.snapshot(),undefined,{timeout:30000});
      const axis_map=Object.fromEntries(fixture.axes.map(a=>[a.toLowerCase(),a]));
      const profile={id:'r13-'+fixture.type,family:'smoothieware',firmware_generation:'v2',transport:{kind:'websocket',url:wsUrl},axis_map,units:Object.fromEntries(fixture.axes.map(a=>[a.toLowerCase(),'mm'])),output_map:[],capabilities:{'protocol.grbl_mode':false,home:false,jog:false,set_output:false,override:false,'query.status':true,'query.position':true,'query.temperature':true,'query.modal_state':true}};
      const conn=await page.evaluate((p:any)=>(window as any).interface_qualification.connect_readonly(p),profile);
      if(!conn?.ok)throw Error('Fixture connection rejected '+JSON.stringify(conn));
      await page.waitForFunction(()=>{const m=(window as any).interface_qualification.snapshot()?.machine;return m?.connection_state==='connected'&&m.interface_profile?.status==='ready';},undefined,{timeout:30000});
      await page.getByLabel('Display size',{exact:true}).selectOption(c.preset);
      await page.getByLabel('Interface',{exact:true}).selectOption(c.family);
      await page.waitForFunction((family:string)=>{const s=(window as any).interface_qualification.snapshot();return s?.phase==='ready'&&s.selected_interface_id==='builtin:'+family&&s.runtime.interface_id===s.selected_interface_id;},c.family,{timeout:30000});
      const capture=async(action:string,details:any={})=>{
        const png=c.id+'-'+String(rec.steps.length).padStart(2,'0')+'.png';
        const file=resolve(out,png);await scene!.screenshot({path:file,timeout:15000});
        rec.steps.push({action,ms:Math.round(performance.now()-started),png,sha256:new Bun.CryptoHasher('sha256').update(await Bun.file(file).arrayBuffer()).digest('hex'),state:await snapState(page!),text:await surface.innerText(),...details});
        await save();
      };
      await assertPath(page,'home.yaml');await capture('Home on selected panel');
      for(const step of c.steps){
        await assertPath(page,step.from);
        let clicked=false;
        for(let attempt=0;attempt<6&&!clicked;attempt++){
          const points=[];
          for(const id of step.node_ids){
            const nodes=scene.locator('[data-node-id="'+id+'"]');
            for(const node of await nodes.all()){
              const point=await visiblePoint(node,scene);
              if(point)points.push({id,point});
            }
          }
          if(points.length===1){
            const {id,point}=points[0];
            if(step.action==='refresh_status'){
              const before=await snapState(page);
              if(before.pending!==0)throw Error('Refresh precondition: no pending authored request');
              await capture('Before visible read-only Refresh',{node:id,from:step.from,expected:step.to});
              const startWire=wire.length, clickAt=performance.now();
              await page.mouse.click(point.x,point.y);
              let pendingSeen=false;
              try{await page.waitForFunction(()=>{const q=(window as any).interface_qualification?.snapshot();return q?.runtime?.pending_count>0;},undefined,{timeout:2000,polling:'raf'});pendingSeen=true}catch{}
              await assertPath(page,step.to);
              const after=await snapState(page),finishedAt=performance.now(),tx=wire.slice(startWire);
              const expected=['get status','M114','M105'];
              const matched=expected.every(cmd=>tx.some(t=>t.cmd===cmd&&t.allowed&&t.replied_ms!==undefined&&t.replied_ms<=finishedAt));
              const timeAdvanced=typeof before.status_observed_at==='number'&&typeof after.status_observed_at==='number'&&after.status_observed_at>before.status_observed_at;
              const proof={pendingSeen,before,after,clickAt,finishedAt,tx,matched,timeAdvanced};
              (rec.refreshProofs??=[]).push(proof);
              const pass=pendingSeen&&matched&&timeAdvanced&&tx.every(t=>t.allowed);
              await capture(pass?'Visible read-only Refresh: verified query responses':'Read-only Refresh attempted; proof incomplete',{node:id,from:step.from,expected:step.to,source:step.source,source_sha256:step.source_sha256,target_source:step.target_source,target_sha256:step.target_sha256,proof});
              if(!pass)throw Error('Refresh proof incomplete: '+JSON.stringify({pendingSeen,matched,timeAdvanced,tx:tx.map(t=>t.cmd)}));
            }else{
              await page.mouse.click(point.x,point.y);
              try{await assertPath(page,step.to)}catch(e){await capture('Unexpected destination after visible click',{expected:step.to,node:id});throw e}
              await capture('Visible navigation: '+step.action,{node:id,from:step.from,expected:step.to,source:step.source,source_sha256:step.source_sha256,target_source:step.target_source,target_sha256:step.target_sha256});
            }
            clicked=true;
          } else if(points.length>1){
            await capture('Ambiguous controls; no click',{expected:step.to,ids:points.map(p=>p.id)});
            throw Error('More than one matching visible authored control');
          } else {
            if(attempt===5)break;
            const rect=await scene.boundingBox();if(!rect)throw Error('No scene bounds');
            await page.mouse.move(rect.x+rect.width/2,rect.y+rect.height/2);
            await page.mouse.wheel(0,Math.max(130,Math.round(rect.height*.72)));
            await page.waitForTimeout(250);await assertPath(page,step.from);
            await capture('Visible scroll to seek authored navigation control',{expected:step.to,ids:step.node_ids});
          }
        }
        if(!clicked)throw Error('No reachable matching authored control '+step.node_ids.join(',')+' on '+step.from);
      }
      rec.status='completed';
    }catch(err){
      rec.status='blocked';rec.failure=String(err);
      if(page&&scene)try{const png=c.id+'-blocked.png';await scene.screenshot({path:resolve(out,png),timeout:5000});rec.blockedFrame=png;rec.blockedState=await snapState(page);}catch{}
    }finally{
      rec.wire=wire.slice(wireStart);rec.unexpectedWire=rec.wire.filter((x:any)=>!x.allowed);
      if(rec.status==='completed'&&(rec.errors.length||rec.unexpectedWire.length))rec.status='completed-with-unexpected-observations';
      rec.elapsed_ms=Math.round(performance.now()-started);
      if(context)try{await context.close();if(video){const p=await video.path();const name=c.id+'.webm';await rename(p,resolve(out,name));rec.video=name;}}catch(err){rec.video_error=String(err);}
      await save();
      console.log(JSON.stringify({id:c.id,status:rec.status,frames:rec.steps.length,failure:rec.failure,wire:rec.wire.length,unexpectedWire:rec.unexpectedWire.length}));
    }
  }
}finally{await browser.close();server.stop(true);}
