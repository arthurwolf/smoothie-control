import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X052L-cloud-cnc-offset-lock-20261229';
const paths=[dir+'/coordinate-g59-1-candidate-v2.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
const cases=[['permitted','Idle','idle',true,1000],['unreported-capability','Idle','idle',undefined,1001],['capability-false','Idle','idle',false,1002],['no-status','Idle','idle',true,0],['run','Run','idle',true,1003],['running','Idle','running',true,1004],['starting','Idle','starting',true,1005],['paused','Idle','paused',true,1006],['pause-requested','Idle','pause_requested',true,1007],['resume-requested','Idle','resume_requested',true,1008],['cancelling','Idle','cancelling',true,1009],['suspended','Idle','suspended',true,1010],['unknown-job','Idle','unknown',true,1011]] as const;
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [mode,machine_state,job,cap,timestamp] of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const snap={session_id:1,connection_epoch:1,connection_state:'connected',machine_state,timestamp,status_observed_at:timestamp,capabilities:cap===undefined?{}:{work_offset:cap},axes:{},machine_axes:{},work_axes:{},work_offset:{value:1,unit:'index',validity:'known',observed_at:timestamp},outputs:{},temperatures:{},alarms:[],job:{state:job},interface_profile:{status:'ready',cnc:true}} as any;
 passive(d.send({kind:'machine_snapshot',snapshot:snap}));const n=passive(d.send({kind:'start',interface_id:'cnc',entry_screen:'coordinate-g59-1.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 const f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()})));
 const texts=f.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled,reason:n.a11y?.disabled_reason}));
 records.push({width,height,shape,mode,machine_state,job,cap:cap??null,timestamp,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-52-1 passive visible guard and reason matrix, isolated synthetic snapshots, no Select, no origin or machine request.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==78)process.exitCode=1;
