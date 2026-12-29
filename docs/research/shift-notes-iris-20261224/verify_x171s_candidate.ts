import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X171S-cloud-lathe-turning-spindles-20261229';
const paths=[dir+'/candidate/turning.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const)for(const count of [0,1,2,16])for(const flag of [true,false]){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const safe=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind)))throw Error('Unexpected effect '+JSON.stringify(es.filter(e=>['machine_request','plugin_request','setting_write','diagnostic'].includes(e.kind))));return es};
 const devices=Array.from({length:count},(_,i)=>({kind:'spindle',id:'fixture-'+i,label:'Spindle '+i,unit:'rpm',role:'spindle',controllable:false}));
 safe(d.send({kind:'machine_snapshot',snapshot:{session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:1000,status_observed_at:1000,capabilities:{set_output:false},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',source:'synthetic',lathe:true,spindle:flag,spindle_output:'fixture-0',spindle_unit:'rpm',devices,tool_count:0,unmapped_count:0}}} as any));
 const req=safe(d.send({kind:'start',interface_id:'lathe',entry_screen:'turning.yaml'})).find(e=>e.kind==='read_content');if(!req)throw Error('No content request');
 const f=frame(safe(d.send({kind:'content_loaded',key:req.key,path:req.path,bytes:await Bun.file(paths[0]).bytes()})));
 const nodes=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text??null,enabled:n.interaction.enabled}));
 const node=f.nodes.find(n=>n.kind==='button'&&['Spindle','Spindles'].includes(n.text??''));let route:any=[],focus=null;
 if(node){const p=()=>({source:'button' as const,timestamp:d.now+1,repeat:false});const focused=frame(safe(d.send({kind:'input',event:{kind:'focus',node_id:node.id,...p()}})));focus=focused.focus_id;
 route=safe(d.send({kind:'input',event:{kind:'activate',...p()}})).filter(e=>e.kind==='read_content').map(e=>e.path);}
 records.push({width,height,shape,count,flag,nodes,route,focus,externalForwarded:0});
 }catch(e){errors.push({width,height,shape,count,flag,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-171-2 Turning setup spindle route only, no destination load, no device or output action.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==48)process.exitCode=1;
