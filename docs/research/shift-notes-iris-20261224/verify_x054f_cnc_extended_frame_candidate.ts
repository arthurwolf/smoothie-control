import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const dir='docs/research/shift-notes-iris-20261224/X054F-cloud-cnc-extended-frame-20261229';
const paths=[dir+'/coordinate-g59-3-candidate.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(p).bytes()).digest('hex')])));
const before=await hashes(),records:any[]=[],errors:any[]=[];
const cases=[[1,'known'],[7,'known'],[8,'known'],[9,'known'],[0,'known'],[10,'known'],[7.5,'known'],[8,'stale'],[8,'unknown'],[undefined,undefined]] as const;
for(const [width,height,shape] of [[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
 const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
 let ts=1000;
 const snap=(value?:number,validity?:string)=>({session_id:1,connection_epoch:1,connection_state:'connected',machine_state:'Idle',timestamp:++ts,status_observed_at:ts,capabilities:{work_offset:false},axes:{},machine_axes:{},work_axes:{},...(value===undefined?{}:{work_offset:{value,unit:'index',validity,observed_at:ts}}),outputs:{},temperatures:{},alarms:[],job:{state:'idle'},interface_profile:{status:'ready',cnc:true}} as any);
 passive(d.send({kind:'machine_snapshot',snapshot:snap(1,'known')}));
 const n=passive(d.send({kind:'start',interface_id:'cnc',entry_screen:'coordinate-g59-3.yaml'})).find(e=>e.kind==='read_content');if(!n)throw Error('No request');
 let f=frame(passive(d.send({kind:'content_loaded',key:n.key,path:n.path,bytes:await Bun.file(paths[0]).bytes()})));
 for(const [value,validity] of cases){
 f=frame(passive(d.send({kind:'machine_snapshot',snapshot:snap(value,validity)})));
 const texts=f.nodes.filter(n=>n.text).map(n=>({id:n.id,text:n.text}));
 const buttons=f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled}));
 records.push({width,height,shape,value:value??null,validity:validity??null,texts,buttons,externalForwarded:0});
 }
 }catch(e){errors.push({width,height,shape,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-54-1 exact G59.3 reported status and relation, synthetic snapshots only, capability false, no native command or activation.',before,stable,records,errors},null,2));if(errors.length||!stable||records.length!==60)process.exitCode=1;
