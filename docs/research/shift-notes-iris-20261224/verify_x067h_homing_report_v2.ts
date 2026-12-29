import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X067H-cloud-homing-report-20261229';
const paths=[dir+'/homing.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];

const axes=['X','Y','Z','A','B','C'];const statuses=['known_homed','known_unhomed','unknown',undefined];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const alias of [false,true])for(const cycle of [0,1,2,3]){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 const map=Object.fromEntries(axes.map((k,i)=>[k,alias?'axis-'+i:k.toLowerCase()]));
 const homed=Object.fromEntries(axes.map((k,i)=>[map[k],statuses[(cycle+i)%4]]).filter(([_,s])=>s!==undefined));
 const snapshot={session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{},configured_axes:map,axes:Object.fromEntries(axes.map(k=>[map[k],{value:0,unit:"mm",validity:"known",observed_at:1000}])),machine_axes:{},work_axes:{},homed,outputs:{},temperatures:{},alarms:[],job:{state:'idle'}} as any;
 safe(d.send({kind:'machine_snapshot',snapshot}));
 const req=safe(d.send({kind:'start',interface_id:'cnc',entry_screen:'homing.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 const f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(paths[0]).bytes()})));
 const texts=f.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text,kind:n.kind}));const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled}));
 records.push({width,height,shape,alias,cycle,map,homed,texts,buttons,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,alias,cycle,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-67-1 six configured-axis homing observation captions, canonical and aliased IDs, rotating known/unhomed/unknown/omitted; no reference control activation.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==48)process.exitCode=1;
