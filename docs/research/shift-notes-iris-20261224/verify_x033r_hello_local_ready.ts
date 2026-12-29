import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X033R-cloud-hello-local-ready-20261229';
const paths=[dir+'/home.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const source of ['button','keyboard','encoder']) {
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try {
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 const q=safe(d.send({kind:'start',interface_id:'hello',entry_screen:'home.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
 const f=frame(safe(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes:await Bun.file(paths[0]).bytes()})));
 if(f.nodes.some(n=>n.id==='result'))throw Error('Ready before local action');
 const event=()=>({source:source as any,timestamp:d.now+1,repeat:false});
 const ff=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:'ready',...event()}})));
 if(ff.focus_id!=='ready')throw Error('Wrong focus');
 const a=frame(safe(d.send({kind:'input',event:{kind:'activate',...event()}})));const b=frame(safe(d.send({kind:'input',event:{kind:'activate',...event()}})));
 const n=a.nodes.find(n=>n.id==='result');if(n?.text!=='Ready'||b.nodes.find(n=>n.id==='result')?.text!=='Ready')throw Error('Local result absent');
 const node=(f:any,id:string)=>{const n=f.nodes.find((n:any)=>n.id===id);return n?{bounds:n.bounds,clip:n.clip,whole:n.clip.width>=n.bounds.width&&n.clip.height>=n.bounds.height}:null};
 const p=node(f,'ready'),r=node(a,'ready');
 records.push({width,height,shape,source,beforeReady:p,afterReady:r,sameBounds:JSON.stringify(p?.bounds)===JSON.stringify(r?.bounds),result:node(a,'result'),focus:a.focus_id,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,source,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-33-2 exact local hello state only, focused activation via input source, repeat idempotence; no machine or external effect.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==18)process.exitCode=1;
