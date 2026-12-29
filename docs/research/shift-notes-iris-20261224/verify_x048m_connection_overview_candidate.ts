import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X048M-cloud-connection-overview-20261229';
const paths=[dir+'/review-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
const cases=[['no-response','Idle','idle',false,0],['unknown-no-response','unknown','idle',false,0],['fresh-idle','Idle','idle',false,1000],['fresh-run','Run','running',false,1000],['fresh-unknown','unknown','idle',false,1000],['response-not-mode','Idle','idle',false,1000]] as const;
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const [mode,machine_state,job,cap,timestamp] of cases){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const snap={session_id:1,connection_epoch:1,connection_state:'connected',machine_state,timestamp,status_observed_at:mode==='response-not-mode'?0:timestamp,capabilities:cap===undefined?{}:{work_offset:cap},axes:{},machine_axes:{},work_axes:{},work_offset:{value:1,unit:'index',validity:'known',observed_at:timestamp},outputs:{},temperatures:{},alarms:[],job:{state:job},interface_profile:{status:'ready',cnc:true}} as any;
 passive(d.send({kind:'machine_snapshot',snapshot:snap}));const n=passive(d.send({kind:'start',interface_id:'cnc',entry_screen:'review.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 const f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()})));
 const texts=f.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled,reason:n.a11y?.disabled_reason}));
 records.push({width,height,shape,mode,machine_state,job,cap:cap??null,timestamp,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,mode,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-48-1 passive diagnostic connection overview mode/response qualification, no real device connection or operation.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==36)process.exitCode=1;
