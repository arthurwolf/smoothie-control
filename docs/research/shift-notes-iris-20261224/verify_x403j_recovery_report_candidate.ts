import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X403J-cloud-recovery-report-20261229/job-recovery-report-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const path='/synthetic/long-shared-file-prefix-ABCDEFGHIJKLMNOPQRSTUVWXYZ-only.nc';
const cases=[{name:'idle-no-status',state:'idle',observed:0,connection:'connected'},{name:'idle-fresh-machine-status',state:'idle',observed:3000,connection:'connected'},{name:'idle-disconnected',state:'idle',observed:3000,connection:'disconnected'},{name:'idle-stale',state:'idle',observed:1,connection:'connected'},{name:'selected-no-path',state:'selected',observed:0,connection:'connected'},{name:'selected-path',state:'selected',path,observed:3000,connection:'connected'},...['starting','running','pause_requested','paused','suspended','resume_requested','cancelling','failed','complete','unknown'].map(state=>({name:state,state,path,observed:0,connection:'connected'})),{name:'complete-future-clock',state:'complete',path,observed:999999,connection:'connected'}];
for(const [width,height,shape] of sizes)for(const c of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(e:any[])=>{if(e.some(x=>['machine_request','plugin_request','setting_write'].includes(x.kind)))throw Error('External effect discarded');return e;};
  const s={session_id:1,connection_state:c.connection,machine_state:c.state==='idle'?'Idle':'Run',timestamp:3000,...(c.observed?{status_observed_at:c.observed}:{}),capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:c.state,...('path'in c?{path:c.path}:{})}} as any;
  passive(d.send({kind:'machine_snapshot',snapshot:s},3000));const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'job-recovery.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No recovery screen');
  const f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  records.push({width,height,shape,case:c.name,text:f.nodes.filter(n=>n.kind==='text').map(n=>({id:n.id,text:n.text})),buttons:f.nodes.filter(n=>n.kind==='button').map(n=>({text:n.text,enabled:n.interaction.enabled})),externalForwarded:0});
 }catch(e){errors.push({width,height,shape,case:c.name,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-403-2/3 passive recovery report state and path only, actual native WASM with synthetic observation; no refresh/restart/commands.',before,stable,records,errors},null,2));if(errors.length||records.length!==102||!stable)process.exitCode=1;
