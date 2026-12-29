import {createHash} from 'node:crypto';
import {COMPONENT_REGISTRY} from '../../../packages/contracts/src/index.ts';
import {config,Driver,frame} from '../../../packages/core/src/test/runtime_helpers.ts';
const root=new URL('../../../',import.meta.url),paths=['docs/research/shift-notes-iris-20261224/X438P-cloud-probe-observation-20261229/probe.yaml','packages/core/generated/engine.mjs','packages/core/generated/screen_compiler.wasm'];
const hashes=async()=>Object.fromEntries(await Promise.all(paths.map(async p=>[p,createHash('sha256').update(await Bun.file(new URL(p,root)).bytes()).digest('hex')])));
const before=await hashes(),bytes=await Bun.file(new URL(paths[0],root)).bytes(),records:any[]=[],errors:any[]=[];
const sizes=[[800,480,'rect'],[640,172,'rect'],[256,144,'rect'],[360,360,'round'],[240,240,'round'],[480,220,'rect']] as const;
const states=[['open','open',true,'connected'],['triggered','triggered',true,'connected'],['missing',undefined,true,'connected'],['unknown','unknown',true,'connected'],['unmapped','triggered',false,'connected'],['restored','open',true,'connected'],['disconnected',undefined,true,'disconnected']] as const;
for(const [width,height,shape] of sizes){
 const d=new Driver({registry:COMPONENT_REGISTRY,controls:'cross',viewport:{...config().viewport,width,height,shape,orientation:'landscape'}});
 try{
  const passive=(es:any[])=>{if(es.some(e=>['machine_request','plugin_request','setting_write'].includes(e.kind)))throw Error('External effect discarded');return es};
  let t=3000;const snap=(probe:any,mapped:boolean,connection_state:string)=>({session_id:1,connection_state,machine_state:'Idle',timestamp:++t,status_observed_at:t,capabilities:{},axes:{},outputs:{},temperatures:{},alarms:[],job:{state:'idle'},...(probe===undefined?{}:{probe}),interface_profile:{status:'ready',source:'synthetic',devices:[],probe:mapped,cnc:true}} as any);
  passive(d.send({kind:'machine_snapshot',snapshot:snap('open',true,'connected')}));
  const q=passive(d.send({kind:'start',interface_id:'universal-small',entry_screen:'probe.yaml'})).find(e=>e.kind==='read_content');if(!q)throw Error('No source');
  let f=frame(passive(d.send({kind:'content_loaded',key:q.key,path:q.path,bytes})));
  for(const [mode,value,mapped,connection] of states){
   const e=passive(d.send({kind:'machine_snapshot',snapshot:snap(value,mapped,connection)}));if(e.some(x=>x.kind==='render'))f=frame(e);if(e.some(x=>x.kind==='read_content'))throw Error('Unexpected route request');
   const label=f.nodes.find(n=>n.kind==='text'&&['Probe open','Probe triggered','Probe signal unavailable'].includes(n.text??''))?.text??null;
   const fallback=f.nodes.find(n=>n.id==='capability_text')?.text??null;
   records.push({width,height,shape,mode,label,fallback,buttons:f.nodes.filter(n=>n.kind==='button').map(n=>({id:n.id,text:n.text,enabled:n.interaction.enabled})),externalForwarded:0});
  }
 }catch(e){errors.push({width,height,shape,error:String(e)})}finally{d.runtime.dispose()}
}
const stable=JSON.stringify(before)===JSON.stringify(await hashes());console.log(JSON.stringify({scope:'Original astra-438-1 probe read-only observation transitions, no probing or actual device',before,stable,records,errors},null,2));if(errors.length||records.length!==42||!stable)process.exitCode=1;
