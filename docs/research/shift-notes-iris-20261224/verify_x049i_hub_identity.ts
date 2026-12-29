import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X049I-cloud-connection-hub-identity-20261229';
const paths=[dir+'/connection.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
const identity=[undefined,{status:'verifying'},{status:'verified',generation:'v2',firmware_version:'synthetic-1'},{status:'verified',generation:'v2'},{status:'verified',firmware_version:'synthetic-1'},{status:'rejected'},{status:'unavailable'}];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const pi of [true,false])for(const [ix,i] of identity.entries()){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 const snapshot={session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{},axes:{},machine_axes:{},work_axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',cnc:true}} as any;
 passive(d.send({kind:'machine_snapshot',snapshot}));passive(d.send({kind:'host_root_changed',root:'capabilities',value:{target_pi:pi}}));passive(d.send({kind:'host_root_changed',root:'live',value:{...(i?{controller_identity:i}:{})}} as any));
 const n=passive(d.send({kind:'start',interface_id:'cnc',entry_screen:'connection.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 const f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()})));
 const texts=f.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled}));
 records.push({width,height,shape,pi,ix,identity:i??null,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,pi,ix,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-49-1 hub Pi/non-Pi identity evidence and navigation visibility, passive synthetic host and machine state, no controller connection or action.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==84)process.exitCode=1;
