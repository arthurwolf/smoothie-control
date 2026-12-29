import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X379C-cloud-cancel-context-20261229/cancel-confirm-report-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const path='/synthetic/shared-long-file-prefix-ABCDEFGHIJKLMNOPQRSTUVWXYZ-A.nc',other=path.replace('-A.nc','-B.nc');
const cases=[{name:'idle',state:'idle'},{name:'selected',state:'selected',path},{name:'complete',state:'complete',path},{name:'failed',state:'failed',path},{name:'unknown',state:'unknown'},{name:'blank',state:''},{name:'missing'},{name:'running-id',state:'running',path},{name:'running-name-only',state:'running',reported_name:'unverified.nc'},{name:'running-no-id',state:'running'},{name:'cancelling',state:'cancelling',path},{name:'changed-path',state:'running',path},{name:'changed-session',state:'running',path}];
for(const [width,height,shape] of sizes)for(const c of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('External effect discarded');return e;};
  const s=(c:any,id=1)=>({session_id:id,connection_state:'connected',machine_state:'Idle',timestamp:d.now+1000,status_observed_at:0,capabilities:{'job.cancel':false},axes:{},outputs:{},temperatures:{},alarms:[],job:{...('state'in c?{state:c.state}:{}),...('path'in c?{path:c.path}:{}),...('reported_name'in c?{reported_name:c.reported_name}:{})}}as any);
  passive(d.send({kind:'machine_snapshot',snapshot:s(c)}));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'cancel-confirm.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No review screen');
  let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  const sum=()=>({text:f.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text,kind:n.kind})),buttons:f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled}))});
  const initial=sum();if(c.name==='changed-path'||c.name==='changed-session'){
   const e=passive(d.send({kind:'machine_snapshot',snapshot:s(c.name==='changed-path'?{...c,path:other}:c,c.name==='changed-session'?2:1)}));if(e.some(x=>x.kind==='read_content'))throw Error('Automatic route');if(e.some(x=>x.kind==='render'))f=frame(e);
  }
  records.push({width,height,shape,case:c.name,initial,after:sum(),externalForwarded:0});
 }catch(e){errors.push({width,height,shape,case:c.name,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-379-1/2 cancel review inactive/unknown identity display only. Actual passive native WASM, cancel capability false, never activates any cancellation action.',before,stable,records,errors},null,2));if(errors.length||records.length!==78||!stable)process.exitCode=1;
