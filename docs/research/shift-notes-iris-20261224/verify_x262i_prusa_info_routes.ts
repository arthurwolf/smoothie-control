import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X262I-cloud-prusa-info-routes-20261229';
const paths=[dir+'/info.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const status of ['ready','unknown','error'])for(const [label,target] of [['Sensor info','shared/machine-v1/diagnostics/overview.yaml'],['Machine profile','shared/machine-v1/connection/discovery.yaml']]){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status,source:'synthetic',printer:true,devices:[]}}} as any));
 const req=safe(d.send({kind:'start',interface_id:'prusa',entry_screen:'info.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 const f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(paths[0]).bytes()})));
 const node=f.nodes.find(n=>n.kind==='button'&&n.text===label);if(!node)throw Error('Missing label '+label);
 const p=()=>({source:'button' as const,timestamp:d.now+1,repeat:false});const focused=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:node.id,...p()}})));const n=focused.nodes.find(x=>x.id===node.id);if(!n)throw Error('Missing focus target');
 const route=safe(d.send({kind:'input',event:{kind:'activate',...p()}})).filter(e=>e.kind==='read_content').map(e=>e.path);
 records.push({width,height,shape,status,label,target,route,focus:focused.focus_id,id:node.id,whole:n.clip.width>=n.bounds.width&&n.clip.height>=n.bounds.height,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,status,label,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-262-1 exact Prusa info two passive local routes and focus, stop before destination content; no controller.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==36)process.exitCode=1;
